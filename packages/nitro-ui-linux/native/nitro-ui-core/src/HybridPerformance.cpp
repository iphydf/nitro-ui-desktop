#include <NitroUICore/HybridPerformance.hpp>

namespace margelo::nitro::core {

// steady_clock is monotonic (CLOCK_MONOTONIC).
HybridPerformance::HybridPerformance() : _origin(std::chrono::steady_clock::now()) {
  const auto wallTime = std::chrono::system_clock::now().time_since_epoch();
  _timeOrigin = std::chrono::duration<double, std::milli>(wallTime).count();
}

double HybridPerformance::getTimeOrigin() {
  return _timeOrigin;
}

double HybridPerformance::now() {
  return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - _origin).count();
}

} // namespace margelo::nitro::core
