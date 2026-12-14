#pragma once

#include <stdexcept>
#include <string>

// The namespace is `qt`, not `linux`: GNU C++ predefines `linux` as a macro.
namespace margelo::nitro::qt {

/**
 Thrown by every member of a spec class that has no Linux implementation yet. The generated stubs call it with
 `"<Class>.<member>"`, so JS sees `Error: <Class>.<member> is not implemented on Linux yet`.
 */
[[noreturn]] inline void notImplemented(const char* what) {
  throw std::runtime_error(std::string(what) + " is not implemented on Linux yet");
}

} // namespace margelo::nitro::qt
