#include <NitroLinux/NotImplemented.hpp>
#include <NitroUIRenderer/HybridFonts.hpp>

namespace margelo::nitro::renderer {

bool HybridFonts::hasFont(const std::string&) {
  return false;
}

void HybridFonts::expectFont(const std::string&) {}

void HybridFonts::rejectFont(const std::string&, const std::string&) {}

void HybridFonts::registerFont(const std::string&, const ArrayBuffer&) {
  qt::notImplemented("Fonts.registerFont");
}

} // namespace margelo::nitro::renderer
