#pragma once

#include <NitroUICore/HybridTimersSpec.hpp>
#include <memory>
#include <unordered_map>

class QTimer;

namespace margelo::nitro::core {

/**
 Timers on QTimers of the UI thread, where JS runs: all bookkeeping happens there. Hermes may finalize this object on
 its own thread, so the destructor hands the QTimers to the UI thread.
 */
class HybridTimers final : public HybridTimersSpec {
public:
  HybridTimers();
  ~HybridTimers() override;

  double setTimeout(const Callback<void()>& callback, double ms) override;
  void clearTimeout(double id) override;
  double setInterval(const Callback<void()>& callback, double ms) override;
  void clearInterval(double id) override;
  void dispose() override;

private:
  double schedule(const Callback<void()>& callback, double ms, bool repeats);
  void cancel(double id);

  std::shared_ptr<std::unordered_map<uint32_t, QTimer*>> _timers;
  uint32_t _nextId = 1;
};

} // namespace margelo::nitro::core
