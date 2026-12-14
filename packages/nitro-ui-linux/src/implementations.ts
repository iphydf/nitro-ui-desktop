/**
 * Implementation classes nitro-ui-linux provides, by C++ library. The stub generator writes a throwing class for every
 * other implementation the generated bindings reference.
 *
 * NitroUICore: the classes in native/nitro-ui-core, plus upstream's portable C++ URL classes (Sources/NitroUIURL).
 * NitroUIRenderer: the Qt Quick classes in native/nitro-ui-renderer.
 */
export const LINUX_IMPLEMENTATIONS: Readonly<Record<string, readonly string[]>> = {
  NitroUICore: [
    'HybridAnimationFrameScheduler',
    'HybridLogger',
    'HybridNativeURL',
    'HybridNativeURLSearchParams',
    'HybridPerformance',
    'HybridPlatform',
    'HybridTimers',
  ],
  NitroUIRenderer: [
    'HybridAppearance',
    'HybridApplication',
    'HybridFonts',
    'HybridLabel',
    'HybridViewController',
    'HybridWindow',
  ],
}

/** The headers of the classes above that live in this package's native/ directory, by library. */
export const NATIVE_IMPLEMENTATION_DIRECTORIES: Readonly<Record<string, string>> = {
  NitroUICore: 'nitro-ui-core/include/NitroUICore',
  NitroUIRenderer: 'nitro-ui-renderer/include/NitroUIRenderer',
}

/** Implementations that come from the upstream package instead of native/. */
export const UPSTREAM_IMPLEMENTATIONS = new Set(['HybridNativeURL', 'HybridNativeURLSearchParams'])

/**
 * The Qt sources of each library with Linux implementations besides NitroUICore, relative to native/. The generated
 * CMakeLists compiles the ones of the app's modules into one library linked with Qt Quick.
 */
export const QT_SOURCES: Readonly<Record<string, { directory: string; sources: readonly string[] }>> = {
  NitroUIRenderer: {
    directory: 'nitro-ui-renderer',
    sources: [
      'Appearance.cpp',
      'Application.cpp',
      'Fonts.cpp',
      'Label.cpp',
      'NitroItem.cpp',
      'QtView.cpp',
      'ViewController.cpp',
      'Window.cpp',
    ],
  },
}

export function handWrittenClasses(lib: string): Set<string> {
  return new Set(LINUX_IMPLEMENTATIONS[lib] ?? [])
}
