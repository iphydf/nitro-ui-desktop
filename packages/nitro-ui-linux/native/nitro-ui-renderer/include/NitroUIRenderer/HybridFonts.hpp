#pragma once

#include <NitroUIRenderer/HybridFontsSpec.hpp>
#include <string>

namespace margelo::nitro::renderer {

/** Fonts for `Text.font`. Not implemented on Linux yet: labels use the default font. */
class HybridFonts final : public HybridFontsSpec {
public:
  HybridFonts() = delete;
  static bool hasFont(const std::string& name);
  static void expectFont(const std::string& name);
  static void rejectFont(const std::string& name, const std::string& reason);
  static void registerFont(const std::string& name, const ArrayBuffer& data);
};

} // namespace margelo::nitro::renderer
