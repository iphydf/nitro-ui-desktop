#pragma once

#include <NitroUICore/HybridAnimationFrameSchedulerSpec.hpp>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>

namespace margelo::nitro::core {

/**
 A per-frame tick source on the UI thread. The Qt host installs one driven by its window's frames. Without one (the
 probe) the scheduler falls back to a 16 ms timer.
 */
struct FrameSource {
  // Starts delivering ticks to `onFrame` until `stop` is called.
  std::function<void(std::function<void()> onFrame)> start;
  std::function<void()> stop;
};

void setFrameSource(std::shared_ptr<FrameSource> source);

class HybridAnimationFrameScheduler final : public HybridAnimationFrameSchedulerSpec {
public:
  HybridAnimationFrameScheduler();
  ~HybridAnimationFrameScheduler() override;

  double requestAnimationFrame(const Callback<void(double)>& callback) override;
  void cancelAnimationFrame(double id) override;
  void dispose() override;

  struct State;

private:
  std::shared_ptr<State> _state;
};

} // namespace margelo::nitro::core
