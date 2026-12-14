#pragma once
#include <NitroUICore/HybridPerformanceSpec.hpp>
#include <chrono>

namespace margelo::nitro::core {
class HybridPerformance final : public HybridPerformanceSpec {
public:
  HybridPerformance();
  double getTimeOrigin() override;
  double now() override;

private:
  std::chrono::steady_clock::time_point _origin;
  double _timeOrigin;
};
} // namespace margelo::nitro::core
