// Force-included (`-include NitroLinux/Prelude.h`) into the upstream C++ sources the generated CMakeLists builds.
//
// Some upstream headers use standard names without including their header: Apple's and Android's libc++, and MSVC's
// library, bring those in through other headers, but libstdc++ doesn't.
#pragma once

#ifdef __cplusplus
#include <cstdint>
#include <memory>
#endif
