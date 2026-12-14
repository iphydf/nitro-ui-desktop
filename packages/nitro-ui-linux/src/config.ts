import { readFile } from 'node:fs/promises'
import { join } from 'node:path'
import { z } from 'zod'
import { displayPath, isMissingFile } from '#tooling/files'
/** One line per problem, such as `  appId: ...`. */
export function formatIssues(error: z.ZodError): string {
  return error.issues
    .map((issue) => (issue.path.length === 0 ? `  ${issue.message}` : `  ${issue.path.join('.')}: ${issue.message}`))
    .join('\n')
}

/** Parses JSON or JSONC file contents against a schema, naming the file and each problem when they don't match. */
export function parseConfigContents<T extends z.ZodType>(path: string, contents: string, schema: T): z.output<T> {
  let parsed: unknown
  try {
    parsed = Bun.JSONC.parse(contents)
  } catch (error) {
    throw new Error(`Could not parse ${displayPath(path)}: ${error instanceof Error ? error.message : String(error)}`)
  }
  const result = schema.safeParse(parsed)
  if (result.success === false) {
    throw new Error(`Invalid ${displayPath(path)}:\n${formatIssues(result.error)}`)
  }
  return result.data
}

/** Why `value` can't be the executable's file name, or undefined when it can. */
export function fileNameIssue(value: string): string | undefined {
  if (value.trim().length === 0) return 'must not be empty or whitespace-only'
  if (value.includes('/')) return 'must not contain a slash'
  if (/[\x00-\x1f]/.test(value)) return 'must not contain control characters'
  if (value === '.' || value === '..') return `must not be "${value}"`
  if (value.length > 200) return 'must be at most 200 characters'
  return undefined
}

export const linuxConfigSchema = z.strictObject({
  /** Editor schema reference; ignored. */
  $schema: z.string().optional(),
  /** File name of the executable. */
  name: z.string().superRefine((value, ctx) => {
    const issue = fileNameIssue(value)
    if (issue !== undefined) ctx.addIssue({ code: 'custom', message: `name ${issue}` })
  }),
  /** Window title. Defaults to `name`. */
  displayName: z.string().trim().min(1, 'displayName must not be empty').optional(),
  /** Application identity, such as `com.example.myapp`: the Wayland app id and the desktop file's name. */
  appId: z.string().regex(
    /^[A-Za-z][A-Za-z0-9_-]*(?:\.[A-Za-z][A-Za-z0-9_-]*)+$/,
    'appId must be dot-separated names of letters, digits, hyphens and underscores (e.g. com.example.myapp)',
  ),
  /** App version. */
  version: z.string().regex(/^\d+(?:\.\d+)*$/, 'version must be numbers separated by dots (e.g. 1.0.0)').default('1.0.0'),
  /** Native modules to link or leave out by package name, overriding detection. */
  nativeModules: z.strictObject({
    include: z.array(z.string().min(1)).default([]),
    exclude: z.array(z.string().min(1)).default([]),
  }).prefault({}),
  /** Entry file relative to the app root (falls back to app.json `entry`, then `src/index.tsx`). */
  entry: z.string().min(1).optional(),
  /**
   * Node-API addons for `requireNodeAddon`, each as a path in a package, such as
   * `js-toxcore-c/build/Release/toxcore.node`. `build` copies each to that path in `node_addons/` next to the
   * executable.
   */
  nodeAddons: z.array(z.string().regex(
    /^(?:@[^/.][^/]*\/)?[^/.][^/]*(?:\/(?!\.\.?(?:\/|$))[^/]+)+\.node$/,
    'nodeAddons entries must be a .node file\'s path in its package (e.g. my-addon/build/Release/addon.node)',
  )).default([]),
})

type LinuxConfig = z.infer<typeof linuxConfigSchema>

/** An entry of app.json's `bundler.plugins`: a module path or package name, optionally with JSON options. */
export const bundlerPluginEntrySchema = z.union([z.string().min(1), z.tuple([z.string().min(1), z.unknown()])])

export type BundlerPluginEntry = z.infer<typeof bundlerPluginEntrySchema>

const optionalAppConfigSchema = z.object({
  name: z.string().min(1).optional(),
  layoutEngine: z.string().min(1).default('nitro-ui-layout-starlight'),
  reactCompiler: z.boolean().default(true),
  entry: z.string().min(1).default('src/index.tsx'),
  bundler: z.object({
    plugins: z.array(bundlerPluginEntrySchema).default([]),
  }).prefault({}),
  modules: z.array(z.string().min(1)).default(['Modules/*']),
  // The dev server `start` runs takes the iOS project for its `i` key.
  ios: z.object({
    project: z.string().min(1).default('ios/NitroUI.xcodeproj'),
    scheme: z.string().min(1).default('NitroUI'),
  }).prefault({}),
})

type OptionalAppConfig = z.infer<typeof optionalAppConfigSchema>

export interface ResolvedLinuxConfig extends LinuxConfig {
  displayName: string
  version: string
  entry: string
  layoutEngine: string
  reactCompiler: boolean
  bundlerPlugins: BundlerPluginEntry[]
  modules: string[]
}

export function deriveAppId(appName: string): string {
  const slug = appName
    .toLowerCase()
    .replace(/[^a-z0-9]+/g, '-')
    .replace(/^-+|-+$/g, '')
  const segment = slug.length > 0 ? slug : 'nitrouiapp'
  return `com.example.${segment}`.slice(0, 50).replace(/[.-]+$/, '')
}

/** A file name from a display name: slashes and control characters are dropped. */
export function deriveExecutableName(appName: string): string {
  const cleaned = appName.replace(/[/\x00-\x1f]/g, '').trim()
  if (cleaned.length === 0 || cleaned === '.' || cleaned === '..') return 'NitroUIApp'
  return cleaned
}

export async function readOptionalAppConfig(root: string): Promise<OptionalAppConfig> {
  const path = join(root, 'app.json')
  let raw: string
  try {
    raw = await readFile(path, 'utf8')
  } catch (error) {
    if (isMissingFile(error)) return optionalAppConfigSchema.parse({})
    throw error
  }
  return parseConfigContents(path, raw, optionalAppConfigSchema)
}

export const LINUX_CONFIG_PATH = 'linux/config.json'

export async function readLinuxConfig(root: string): Promise<ResolvedLinuxConfig> {
  const configPath = join(root, LINUX_CONFIG_PATH)
  let raw: string
  try {
    raw = await readFile(configPath, 'utf8')
  } catch (error) {
    if (isMissingFile(error)) {
      throw new Error(`Missing ${configPath}. Run \`nitro-ui-linux init\` first to add Linux support to this app.`)
    }
    throw error
  }
  const config = parseConfigContents(configPath, raw, linuxConfigSchema)
  const appConfig = await readOptionalAppConfig(root)
  return {
    ...config,
    displayName: config.displayName ?? config.name,
    entry: config.entry ?? appConfig.entry,
    layoutEngine: appConfig.layoutEngine,
    reactCompiler: appConfig.reactCompiler,
    bundlerPlugins: appConfig.bundler.plugins,
    modules: appConfig.modules,
  }
}
