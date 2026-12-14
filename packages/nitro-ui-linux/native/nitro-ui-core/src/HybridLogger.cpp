#include <NitroUICore/HybridLogger.hpp>
#include <cstdio>

namespace margelo::nitro::core {

namespace {
  void write(const char* level, const std::string& message) {
    std::fprintf(stderr, "[NitroUI %s] %s\n", level, message.c_str());
    std::fflush(stderr);
  }
} // namespace

void HybridLogger::debug(const std::string& message) {
  write("debug", message);
}

void HybridLogger::info(const std::string& message) {
  write("info", message);
}

void HybridLogger::warn(const std::string& message) {
  write("warn", message);
}

void HybridLogger::error(const std::string& message) {
  write("error", message);
}

} // namespace margelo::nitro::core
