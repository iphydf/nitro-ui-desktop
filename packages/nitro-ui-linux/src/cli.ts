#!/usr/bin/env bun
import { spawnSync } from 'node:child_process'
import { realpathSync } from 'node:fs'
import { resolve } from 'node:path'
import { parseArgs } from 'node:util'
import { isMissingFile } from '#tooling/files'
import { SUPPORTED_NITRO_UI_VERSION } from '#tooling/versions'
import { parseArch, parseJobs } from './build'

const usage = `Usage: nitro-ui-linux <command> [options]

Spike: Linux support for NitroUI ${SUPPORTED_NITRO_UI_VERSION}. Apps run in a Qt Quick window; a class that is not there
yet throws "not implemented on Linux yet".

Commands:
  init [--name <Name>] [--app-id <id>]
      Add linux/config.json to an existing NitroUI app (never overwrites existing files).
  prepare [--clean]
      Verify NitroUI/nitro-core versions, run the Linux nitrogen pass, and stage .nitro/linux (CMake project, stubs).
  build [--release] [--jobs <n>] [--clean]
      Bundle JS and build linux/build/<Debug|Release>/<name>.
  run [--release] [--skip-build] [-- <app args...>]
      Build and run the app in the foreground, with its bundled JS, and exit with its exit code.

Global options:
  --root <directory>  Run against a specific app directory instead of the current directory.
  --verbose           Print each tool command and all of its output.
  --version, -v       Print the nitro-ui-linux version.
  --help, -h          Show this help message.
`

const GLOBAL_OPTIONS = ['verbose', 'help', 'version']

/** The options each command takes, besides the global ones. */
export const COMMAND_OPTIONS: Record<string, readonly string[]> = {
  init: ['root', 'name', 'app-id'],
  prepare: ['root', 'clean'],
  build: ['root', 'release', 'clean', 'arch', 'jobs'],
  run: ['root', 'release', 'skip-build', 'arch', 'jobs'],
}

function appRoot(path: string): string {
  try {
    return realpathSync(path)
  } catch (error) {
    if (isMissingFile(error)) throw new Error(`Directory not found: ${path}`)
    throw error
  }
}

try {
  const rawArgs = process.argv.slice(2)
  const separatorIndex = rawArgs.indexOf('--')
  const cliArgs = separatorIndex === -1 ? rawArgs : rawArgs.slice(0, separatorIndex)
  const passthroughArgs = separatorIndex === -1 ? [] : rawArgs.slice(separatorIndex + 1)

  const { values, positionals, tokens } = parseArgs({
    args: cliArgs,
    allowPositionals: true,
    tokens: true,
    options: {
      root: { type: 'string' },
      name: { type: 'string' },
      'app-id': { type: 'string' },
      clean: { type: 'boolean', default: false },
      release: { type: 'boolean', default: false },
      arch: { type: 'string' },
      jobs: { type: 'string', short: 'j' },
      'skip-build': { type: 'boolean', default: false },
      verbose: { type: 'boolean', default: false },
      help: { type: 'boolean', short: 'h', default: false },
      version: { type: 'boolean', short: 'v', default: false },
    },
  })

  const [command, ...extra] = positionals
  const verbose = values.verbose
  const commandOptions = command === undefined ? undefined : COMMAND_OPTIONS[command]
  if (commandOptions !== undefined && values.help === false) {
    for (const token of tokens) {
      if (token.kind === 'option' && GLOBAL_OPTIONS.includes(token.name) === false && commandOptions.includes(token.name) === false) {
        throw new Error(`${command} doesn't take ${token.rawName}. Run \`nitro-ui-linux --help\` for each command's options.`)
      }
    }
    if (extra.length > 0) throw new Error(`Unexpected argument for ${command}: ${extra.join(' ')}`)
    if (passthroughArgs.length > 0 && command !== 'run') throw new Error('Only run takes app arguments after --.')
  }

  if (values.version) {
    const { version } = await import('../package.json')
    console.log(version)
  } else if (values.help || command === undefined) {
    console.log(usage)
  } else {
    const root = appRoot(resolve(values.root ?? process.cwd()))
    switch (command) {
      case 'init': {
        const { initLinux } = await import('./init')
        await initLinux({ root: root, name: values.name, appId: values['app-id'] })
        break
      }
      case 'prepare': {
        const { prepareLinux } = await import('./prepare')
        await prepareLinux(root, { clean: values.clean, verbose: verbose })
        break
      }
      case 'build':
      case 'run': {
        const { buildLinux, configurationName, executablePath } = await import('./build')
        const { readLinuxConfig } = await import('./config')
        const options = { root: root, release: values.release, arch: parseArch(values.arch), jobs: parseJobs(values.jobs), verbose: verbose }
        const executable = command === 'run' && values['skip-build']
          ? executablePath(root, await readLinuxConfig(root), configurationName(values.release))
          : (await buildLinux({ ...options, clean: command === 'build' ? values.clean : false })).executablePath
        if (command === 'run') {
          const child = spawnSync(executable, passthroughArgs, { stdio: 'inherit' })
          if (child.error !== undefined) throw child.error
          process.exitCode = child.status ?? 1
        }
        break
      }
      default:
        throw new Error(`Unknown command: ${command}. Run \`nitro-ui-linux --help\` for available commands.`)
    }
  }
} catch (error) {
  const message = error instanceof Error ? error.message : String(error)
  console.error(message)
  process.exitCode = 1
}
