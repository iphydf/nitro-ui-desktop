#include <NitroModules/GlobalErrorHandler.hpp>
#include <NitroModules/LinuxUIThread.hpp>
#include <NitroModules/ThreadUtils.hpp>
#include <NitroModules/detail/UIThreadDispatcher.hpp>
#include <atomic>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <thread>
#include <vector>

namespace margelo::nitro::qt {

namespace {
  std::atomic<std::thread::id> registeredThread{};
  std::mutex enqueueMutex;
  std::shared_ptr<const UIThreadEnqueue> registeredEnqueue;
  std::mutex teardownMutex;
  std::vector<std::function<void()>> teardownHooks;
} // namespace

void registerUIThread(UIThreadEnqueue enqueue) {
  std::scoped_lock lock(enqueueMutex);
  registeredEnqueue = std::make_shared<const UIThreadEnqueue>(std::move(enqueue));
  registeredThread = std::this_thread::get_id();
}

bool onUIThread() noexcept {
  return registeredThread.load() == std::this_thread::get_id();
}

bool enqueueOnUIThread(std::function<void()>&& task) {
  std::shared_ptr<const UIThreadEnqueue> enqueue;
  {
    std::scoped_lock lock(enqueueMutex);
    enqueue = registeredEnqueue;
  }
  if (enqueue == nullptr) {
    return false;
  }
  return (*enqueue)(std::move(task));
}

void addRuntimeTeardownHook(std::function<void()> hook) {
  std::scoped_lock lock(teardownMutex);
  teardownHooks.push_back(std::move(hook));
}

void runRuntimeTeardownHooks() {
  std::vector<std::function<void()>> hooks;
  {
    std::scoped_lock lock(teardownMutex);
    hooks = teardownHooks;
  }
  for (const auto& hook : hooks) {
    try {
      hook();
    } catch (...) {
      GlobalErrorHandler::reportError(ErrorSource::NativeCallback, std::current_exception());
    }
  }
}

} // namespace margelo::nitro::qt

namespace margelo::nitro::detail {

void UIThreadDispatcher::runSync(std::function<void()>&&) {
  // Same as Apple and Windows: synchronous hops to the UI thread are not supported.
  throw std::runtime_error("UIThreadDispatcher::runSync() is not implemented!");
}

void UIThreadDispatcher::runAsync(std::function<void()>&& function) {
  if (!qt::enqueueOnUIThread(std::move(function))) {
    throw std::runtime_error("UIThreadDispatcher::runAsync(): the UI thread queue is not available!");
  }
}

bool UIThreadDispatcher::isOnDispatcher() {
  return ThreadUtils::isUIThread();
}

} // namespace margelo::nitro::detail
