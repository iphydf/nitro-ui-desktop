#pragma once
#include <NitroUICore/HybridPlatformSpec.hpp>

namespace margelo::nitro::core {
class HybridPlatform final : public HybridPlatformSpec {
public:
  // `PlatformOS` is 'ios' | 'android'. Linux bundles are built as `ios` with Platform inlined as
  // `linux`, so the non-inlined `Platform.select` path must see `ios` to pick the shared values.
  static PlatformOS getOS() {
    return PlatformOS::IOS;
  }
};
} // namespace margelo::nitro::core
