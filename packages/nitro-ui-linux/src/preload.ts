import { overrideBundlerPlatform } from '#tooling/bundlerOverride'

overrideBundlerPlatform({
  name: 'nitro-ui-linux-bundler-override',
  inlinePlatform: new URL('./inlinePlatform.ts', import.meta.url),
  resolveOptions: new URL('./resolveOptions.ts', import.meta.url),
  directoryVariable: 'NITRO_UI_LINUX_BUNDLER_DIRECTORY',
})
