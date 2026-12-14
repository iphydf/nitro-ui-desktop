import { basename, join } from 'node:path'
import { fileExists } from '#tooling/files'
import { appManifestSchema, updateGitignore, updatePackageScripts, writeIfMissing, type InitResult } from '#tooling/init'
import { readPackageManifest } from '#tooling/packageDirectory'
import { deriveAppId, deriveExecutableName, formatIssues, LINUX_CONFIG_PATH, linuxConfigSchema, readOptionalAppConfig } from './config'

export interface InitOptions {
  root: string
  name?: string
  appId?: string
  quiet?: boolean
}

export const LINUX_SCRIPTS = {
  'linux': 'nitro-ui-linux run',
  'linux:start': 'nitro-ui-linux start',
  'linux:build': 'nitro-ui-linux build',
}

export const LINUX_GITIGNORE_ENTRIES = ['.nitro/linux/', 'linux/build/']

export async function initLinux(options: InitOptions): Promise<InitResult & { scriptsAdded: string[]; gitignoreUpdated: boolean }> {
  const { root } = options
  const appConfig = await readOptionalAppConfig(root)

  let fallbackName = basename(root)
  let nameSource = 'the directory name'
  const manifestPath = join(root, 'package.json')
  if (await fileExists(manifestPath)) {
    const parsed = appManifestSchema.safeParse(await readPackageManifest(manifestPath))
    if (parsed.success && parsed.data.name !== undefined && parsed.data.name !== '') {
      fallbackName = parsed.data.name
      nameSource = 'the package.json name'
    }
  }
  if (options.name !== undefined) nameSource = '--name'
  else if (appConfig.name !== undefined) nameSource = 'the app.json name'

  const displayName = options.name ?? appConfig.name ?? fallbackName
  const config = {
    name: deriveExecutableName(displayName),
    displayName: displayName,
    appId: options.appId ?? deriveAppId(displayName),
    version: '1.0.0',
    nativeModules: { include: [], exclude: [] },
  }
  const validated = linuxConfigSchema.safeParse(config)
  if (validated.success === false) {
    throw new Error(
      `Cannot create a Linux app named "${displayName}" (from ${nameSource}):\n${formatIssues(validated.error)}\n` +
      'Pass --name <Name> or --app-id <id> to choose them.',
    )
  }

  const result: InitResult = { created: [], skipped: [] }
  await writeIfMissing(root, LINUX_CONFIG_PATH, `${JSON.stringify(config, undefined, 2)}\n`, result)
  const gitignoreUpdated = await updateGitignore(root, LINUX_GITIGNORE_ENTRIES)
  const scriptsAdded = await updatePackageScripts(root, LINUX_SCRIPTS)

  if (options.quiet !== true) {
    if (result.created.length > 0) console.log(`Created:\n${result.created.map((file) => `  - ${file}`).join('\n')}`)
    if (result.skipped.length > 0) console.log(`Skipped existing:\n${result.skipped.map((file) => `  - ${file}`).join('\n')}`)
    if (gitignoreUpdated) console.log('Updated .gitignore with the Linux build directories.')
    if (scriptsAdded.length > 0) console.log(`Added package.json scripts: ${scriptsAdded.join(', ')}`)
    console.log('Next: `nitro-ui-linux doctor`, then `bun run linux`.')
  }
  return { ...result, scriptsAdded: scriptsAdded, gitignoreUpdated: gitignoreUpdated }
}
