#include <NitroUIRenderer/HybridAppearance.hpp>

namespace margelo::nitro::renderer {

ListenerSubscription HybridAppearance::addOnColorSchemeChangedListener(const Callback<void(ColorSchemeName)>&) {
  // The scheme never changes yet: always light.
  return ListenerSubscription(Callback<void()>::make([] {}));
}

void HybridAppearance::setColorScheme(ColorSchemeOverride) {
  // Light only for now.
}

} // namespace margelo::nitro::renderer
