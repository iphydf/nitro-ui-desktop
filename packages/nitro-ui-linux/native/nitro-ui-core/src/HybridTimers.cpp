#include <NitroModules/LinuxUIThread.hpp>
#include <NitroUICore/HybridTimers.hpp>
#include <QTimer>
#include <cmath>
#include <limits>

namespace margelo::nitro::core {

namespace {
  // Same normalization as the spec: non-finite, negative or > 2^31-1 become zero.
  int normalize(double ms) {
    if (!std::isfinite(ms) || ms < 0 || ms > static_cast<double>(std::numeric_limits<int32_t>::max())) {
      return 0;
    }
    return static_cast<int>(ms);
  }
} // namespace

HybridTimers::HybridTimers() : _timers(std::make_shared<std::unordered_map<uint32_t, QTimer*>>()) {}

HybridTimers::~HybridTimers() {
  if (qt::onUIThread()) {
    dispose();
    return;
  }
  // Finalized on Hermes' thread: QTimers belong to the UI thread.
  qt::enqueueOnUIThread([timers = _timers] {
    for (auto& [id, timer] : *timers) {
      delete timer;
    }
    timers->clear();
  });
}

double HybridTimers::schedule(const Callback<void()>& callback, double ms, bool repeats) {
  int delay = normalize(ms);
  if (repeats && delay < 1) {
    delay = 1;
  }
  const uint32_t id = _nextId++;
  auto* timer = new QTimer();
  timer->setSingleShot(!repeats);
  timer->setTimerType(Qt::PreciseTimer);
  std::weak_ptr<std::unordered_map<uint32_t, QTimer*>> owner = _timers;
  QObject::connect(timer, &QTimer::timeout, [callback, repeats, id, owner, timer] {
    if (!repeats) {
      if (auto timers = owner.lock()) {
        timers->erase(id);
      }
      // Fired once: delete it once the callback returned.
      timer->deleteLater();
    }
    callback();
  });
  (*_timers)[id] = timer;
  timer->start(delay);
  return static_cast<double>(id);
}

void HybridTimers::cancel(double id) {
  if (!std::isfinite(id) || id < 1) {
    return;
  }
  auto found = _timers->find(static_cast<uint32_t>(id));
  if (found == _timers->end()) {
    return;
  }
  QTimer* timer = found->second;
  _timers->erase(found);
  timer->stop();
  timer->deleteLater();
}

double HybridTimers::setTimeout(const Callback<void()>& callback, double ms) {
  return schedule(callback, ms, false);
}

void HybridTimers::clearTimeout(double id) {
  cancel(id);
}

double HybridTimers::setInterval(const Callback<void()>& callback, double ms) {
  return schedule(callback, ms, true);
}

void HybridTimers::clearInterval(double id) {
  cancel(id);
}

void HybridTimers::dispose() {
  auto timers = std::move(*_timers);
  _timers->clear();
  for (auto& [id, timer] : timers) {
    timer->stop();
    timer->deleteLater();
  }
}

} // namespace margelo::nitro::core
