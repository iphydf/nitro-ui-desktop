import { mkdir, readdir, readFile } from 'node:fs/promises'
import { join } from 'node:path'
import { z } from 'zod'
import { directoryExists, isMissingFile, writeChanged } from '#tooling/files'
import { readPackageManifest, tryPackageDirectory } from '#tooling/packageDirectory'
import { SUPPORTED_NITRO_CORE_VERSION } from '#tooling/versions'
import { cmakeLists, modulesSource } from './cmake'
import { readLinuxConfig, type ResolvedLinuxConfig } from './config'
import { handWrittenClasses } from './implementations'
import { discoverModules, type LinuxModule } from './modules'
import { runNitrogenPass, type PassResult } from './nitrogenPass'
import { packageRoot, resolutionRoots } from './packageDirectory'
import { assertNotInNodeModules, linkDirectory, pruneEntries, removeStaged } from './staging'
import { generateStubs, type GeneratedLibrary, type StubReport } from './stubs'
import { verifyInstalledVersions } from './versions'

export const STAGE_DIRECTORY = '.nitro/linux'

/** C++ sources of the app itself, compiled into its executable (with the host's AppHost API). */
export const APP_NATIVE_DIRECTORY = 'linux/native'

export interface PrepareResult {
  config: ResolvedLinuxConfig
  stageRoot: string
  modules: LinuxModule[]
  stubs: StubReport[]
  /** Each staged package (STAGED_PACKAGES) as `<version> <directory>`: what the native build compiles from. */
  packages: Record<string, string>
}

/** The installed packages staged as symlinks in `.nitro/linux/packages/`, which the generated CMakeLists builds from. */
export const STAGED_PACKAGES = [
  'nitro-core',
  'nitro-hermes',
  'nitro-hermes-compilers',
  'nitro-ui-layout',
  'layout-provider',
  'nitro-ui-core',
  'nitro-ui-runtime',
  'nitro-ui-linux',
] as const

async function readTextFiles(directory: string, pattern: RegExp): Promise<Map<string, string>> {
  const files = new Map<string, string>()
  let entries: string[]
  try {
    entries = await readdir(directory)
  } catch (error) {
    if (isMissingFile(error)) return files
    throw error
  }
  for (const name of entries.filter((entry) => pattern.test(entry)).sort()) {
    files.set(name, await readFile(join(directory, name), 'utf8'))
  }
  return files
}

/** The version in `directory`'s package.json, or `unknown`. */
async function packageVersion(directory: string): Promise<string> {
  const manifest = z.object({ version: z.string() }).safeParse(await readPackageManifest(join(directory, 'package.json')).catch(() => undefined))
  return manifest.success ? manifest.data.version : 'unknown'
}

/** nitrogen from this package's own dependencies, at the pinned version. */
async function pinnedNitrogen(searchRoots: string[]): Promise<{ entry: string; version: string }> {
  const directory = tryPackageDirectory('nitrogen', [packageRoot(), ...searchRoots])
  if (directory === undefined) throw new Error('Cannot find nitrogen. Run `bun install`.')
  const manifest = z.object({ version: z.string() }).parse(await readPackageManifest(join(directory, 'package.json')))
  if (manifest.version !== SUPPORTED_NITRO_CORE_VERSION) {
    throw new Error(`nitrogen ${manifest.version} is installed, but nitro-ui-linux needs ${SUPPORTED_NITRO_CORE_VERSION}.`)
  }
  return { entry: join(directory, 'lib', 'index.js'), version: manifest.version }
}

/** Writes the stubs for every generated library, replacing the previous ones. */
async function writeStubs(passes: readonly PassResult[], stageRoot: string): Promise<StubReport[]> {
  const libraries: GeneratedLibrary[] = []
  for (const pass of passes) {
    libraries.push({
      lib: pass.module.lib,
      namespace: pass.module.namespace,
      specHeaders: await readTextFiles(join(pass.generatedDirectory, 'shared', 'c++', 'include', pass.module.lib), /^Hybrid\w+Spec\.hpp$/),
      bindings: await readTextFiles(join(pass.generatedDirectory, 'android', 'c++'), /^Hybrid\w+SpecClass\.cpp$/),
      handWritten: handWrittenClasses(pass.module.lib),
    })
  }
  const { files, reports } = generateStubs(libraries)
  for (const pass of passes) {
    const stubsDirectory = join(pass.generatedDirectory, 'stubs')
    const expected = new Set<string>()
    for (const file of files.get(pass.module.lib) ?? []) {
      expected.add(file.path.split('/').pop() ?? file.path)
      await writeChanged(join(stubsDirectory, 'include', file.path), file.contents)
    }
    await pruneEntries(join(stubsDirectory, 'include', pass.module.lib), expected, stageRoot)
  }
  return reports
}

export function prepareSummary(config: Pick<ResolvedLinuxConfig, 'displayName'>, modules: readonly LinuxModule[], stubs: readonly StubReport[]): string {
  const throwing = stubs.reduce((total, report) => total + report.throwing.length, 0)
  const implemented = stubs.reduce((total, report) => total + report.implemented.length, 0)
  const appModules = modules.filter((module) => module.framework === false).map((module) => module.packageName)
  return (
    `Prepared ${config.displayName} for Linux: ${modules.length} native modules` +
    `${appModules.length > 0 ? ` (app: ${appModules.join(', ')})` : ''}, ` +
    `${implemented} classes implemented on Linux, ${throwing} throwing "not implemented on Linux yet".`
  )
}

/**
 * Stages everything the Linux build needs in `.nitro/linux/`: symlinks to the installed packages, the Linux nitrogen
 * pass and stubs for every module, the module registration source and the CMake project. Never writes to node_modules.
 */
export async function prepareLinux(
  root: string,
  options: { clean?: boolean; quiet?: boolean; verbose?: boolean } = {},
): Promise<PrepareResult> {
  const config = await readLinuxConfig(root)
  const searchRoots = resolutionRoots(root)
  const resolved = await verifyInstalledVersions({ root: root, searchRoots: searchRoots, layoutEngine: config.layoutEngine })
  const directoryOf = (name: string): string => {
    const entry = resolved.get(name)
    if (entry === undefined) throw new Error(`Internal error: package "${name}" was not resolved.`)
    return entry.directory
  }

  const stageRoot = join(root, STAGE_DIRECTORY)
  await mkdir(stageRoot, { recursive: true })
  await assertNotInNodeModules(stageRoot, root)
  if (options.clean === true) {
    for (const entry of ['codegen', 'generated', 'build']) await removeStaged(join(stageRoot, entry), stageRoot)
  }

  // Installed packages, as junctions.
  const packagesDirectory = join(stageRoot, 'packages')
  // hermesc and shermes: NITRO_HERMES_COMPILERS (a directory with bin/hermesc and bin/shermes), else nitro-hermes'
  // prebuilt ones. Those need a usual glibc system; on NixOS, build them from the Hermes commit nitro-hermes ships and
  // point NITRO_HERMES_COMPILERS at them.
  const hermesCompilers = process.env.NITRO_HERMES_COMPILERS || tryPackageDirectory('nitro-hermes-linux-x64', [directoryOf('nitro-hermes'), root])
  const staged: Record<string, string | undefined> = {
    'nitro-core': directoryOf('nitro-core'),
    'nitro-hermes': directoryOf('nitro-hermes'),
    'nitro-hermes-compilers': hermesCompilers,
    'nitro-ui-layout': directoryOf('nitro-ui-layout'),
    'layout-provider': directoryOf(config.layoutEngine),
    'nitro-ui-core': directoryOf('nitro-ui-core'),
    'nitro-ui-runtime': directoryOf('nitro-ui-runtime'),
    'nitro-ui-linux': packageRoot(),
  }
  const packages: Record<string, string> = {}
  for (const [name, target] of Object.entries(staged)) {
    if (target === undefined) {
      throw new Error(
        `Cannot find nitro-hermes-linux-x64, nitro-hermes' prebuilt hermesc and shermes for Linux x64. ` +
        'It installs as an optional dependency on Linux x64: run `bun install`, or set NITRO_HERMES_COMPILERS.',
      )
    }
    await linkDirectory(join(packagesDirectory, name), target, stageRoot)
    packages[name] = `${await packageVersion(target)} ${target}`
  }
  await pruneEntries(packagesDirectory, new Set(Object.keys(staged)), stageRoot)

  // The Linux nitrogen pass and stubs.
  const discovery = await discoverModules({
    root: root,
    searchRoots: searchRoots,
    modulePatterns: config.modules,
    include: config.nativeModules.include,
    exclude: config.nativeModules.exclude,
  })
  for (const skipped of discovery.skipped) {
    console.warn(`[nitro-ui-linux] Skipping native module "${skipped.packageName}": ${skipped.reason}.`)
  }
  const nitrogen = await pinnedNitrogen(searchRoots)
  const passes: PassResult[] = []
  for (const module of discovery.modules) {
    const started = performance.now()
    const pass = await runNitrogenPass({
      module: module,
      appRoot: root,
      stageRoot: stageRoot,
      nitrogenEntry: nitrogen.entry,
      nitrogenVersion: nitrogen.version,
      rewritten: passes,
      clean: options.clean,
      verbose: options.verbose,
    })
    if (pass.reused === false && options.quiet !== true) {
      console.log(`Linux nitrogen pass: ${module.packageName} (${pass.classes.length} ${pass.classes.length === 1 ? 'spec' : 'specs'}) in ${((performance.now() - started) / 1000).toFixed(1)}s`)
    }
    passes.push(pass)
  }
  await pruneEntries(join(stageRoot, 'codegen'), new Set(discovery.modules.map((module) => module.lib)), stageRoot)
  const stubs = await writeStubs(passes, stageRoot)

  // Sources and the CMake project.
  const generated = join(stageRoot, 'generated')
  const cmakeModules = discovery.modules.map((module) => ({ lib: module.lib, namespace: module.namespace, debugOnly: module.debugOnly }))
  await writeChanged(
    join(generated, 'NitroLinuxModules.cpp'),
    modulesSource(cmakeModules, { displayName: config.displayName }),
  )
  // The app's own native sources (linux/native/**/*.cpp), compiled into the executable.
  const appNative = join(root, APP_NATIVE_DIRECTORY)
  if (await directoryExists(appNative)) await linkDirectory(join(stageRoot, 'app-native'), appNative, stageRoot)
  else await removeStaged(join(stageRoot, 'app-native'), stageRoot)
  const coreVersion = resolved.get('nitro-ui-core')?.version ?? '0.0.0'
  await writeChanged(join(stageRoot, 'CMakeLists.txt'), cmakeLists({ executableName: config.name, coreVersion: coreVersion, modules: cmakeModules }))
  const expectedGenerated = new Set([...discovery.modules.map((module) => module.lib), 'NitroLinuxModules.cpp'])
  await pruneEntries(generated, expectedGenerated, stageRoot)

  if (options.quiet !== true) console.log(prepareSummary(config, discovery.modules, stubs))
  return { config: config, stageRoot: stageRoot, modules: discovery.modules, stubs: stubs, packages: packages }
}
