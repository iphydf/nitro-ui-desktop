#include <NitroModules/LinuxUIThread.hpp>
#include <NitroUICore/HybridAnimationFrameScheduler.hpp>
#include <QTimer>
#include <chrono>
#include <cmath>
#include <mutex>

namespace margelo::nitro::core {

namespace {
  std::mutex sourceMutex;
  std::shared_ptr<FrameSource> frameSource;

  double nowMs() {
    return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count();
  }
} // namespace

void setFrameSource(std::shared_ptr<FrameSource> source) {
  std::scoped_lock lock(sourceMutex);
  frameSource = std::move(source);
}

struct HybridAnimationFrameScheduler::State : std::enable_shared_from_this<State> {
  std::map<uint32_t, Callback<void(double)>> pending;
  uint32_t nextId = 1;
  double origin = nowMs();
  bool running = false;
  bool disposed = false;
  std::shared_ptr<FrameSource> source;
  // Without a frame source: a 16 ms timer on the UI thread.
  QTimer* fallback = nullptr;

  void tick() {
    if (disposed || pending.empty()) {
      stop();
      return;
    }
    const double timestamp = nowMs() - origin;
    auto callbacks = std::move(pending);
    pending.clear();
    for (auto& [id, callback] : callbacks) {
      callback(timestamp);
    }
    if (pending.empty()) {
      stop();
    }
  }

  void start() {
    if (running || disposed) {
      return;
    }
    running = true;
    {
      std::scoped_lock lock(sourceMutex);
      source = frameSource;
    }
    std::weak_ptr<State> weak = weak_from_this();
    if (source != nullptr) {
      source->start([weak] {
        if (auto state = weak.lock()) {
          state->tick();
        }
      });
      return;
    }
    fallback = new QTimer();
    fallback->setTimerType(Qt::PreciseTimer);
    QObject::connect(fallback, &QTimer::timeout, [weak] {
      if (auto state = weak.lock()) {
        state->tick();
      }
    });
    fallback->start(16);
  }

  void stop() {
    if (!running) {
      return;
    }
    running = false;
    if (source != nullptr) {
      source->stop();
      source.reset();
    }
    if (fallback != nullptr) {
      fallback->stop();
      fallback->deleteLater();
      fallback = nullptr;
    }
  }
};

HybridAnimationFrameScheduler::HybridAnimationFrameScheduler() : _state(std::make_shared<State>()) {}

HybridAnimationFrameScheduler::~HybridAnimationFrameScheduler() {
  if (qt::onUIThread()) {
    dispose();
    return;
  }
  // Finalized on Hermes' thread: the frame source and the timer belong to the UI thread.
  qt::enqueueOnUIThread([state = _state] {
    state->disposed = true;
    state->pending.clear();
    state->stop();
  });
}

double HybridAnimationFrameScheduler::requestAnimationFrame(const Callback<void(double)>& callback) {
  const uint32_t id = _state->nextId++;
  _state->pending.emplace(id, callback);
  _state->start();
  return static_cast<double>(id);
}

void HybridAnimationFrameScheduler::cancelAnimationFrame(double id) {
  if (!std::isfinite(id) || id < 1) {
    return;
  }
  _state->pending.erase(static_cast<uint32_t>(id));
}

void HybridAnimationFrameScheduler::dispose() {
  if (_state->disposed) {
    return;
  }
  _state->disposed = true;
  _state->pending.clear();
  _state->stop();
}

} // namespace margelo::nitro::core
