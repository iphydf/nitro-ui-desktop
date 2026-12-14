#pragma once

#include <NitroUIRenderer/HybridAppearanceStub.hpp>

namespace margelo::nitro::renderer {

/** The app's light or dark theme. Light only on Linux for now. */
class HybridAppearance final : public HybridAppearanceStub {
public:
  HybridAppearance() = default;

  ColorSchemeName getColorScheme() override {
    return ColorSchemeName::LIGHT;
  }
  ListenerSubscription addOnColorSchemeChangedListener(const Callback<void(ColorSchemeName)>& listener) override;
  void setColorScheme(ColorSchemeOverride colorScheme) override;
};

} // namespace margelo::nitro::renderer
