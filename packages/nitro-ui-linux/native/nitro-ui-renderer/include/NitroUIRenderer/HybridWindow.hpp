#pragma once

#include <NitroUIRenderer/HybridWindowStub.hpp>
#include <functional>
#include <map>
#include <memory>
#include <string>

class QQuickWindow;

namespace margelo::nitro::renderer {

class HybridViewController;

/** A `QQuickWindow` whose content is the root view controller's view, sized to the window. */
class HybridWindow final : public HybridWindowStub {
public:
  HybridWindow(const std::shared_ptr<HybridWindowSceneSpec>& scene, const std::shared_ptr<HybridViewControllerSpec>& rootViewController);
  ~HybridWindow() override;

  void makeKeyAndVisible() override;
  void showSplashScreen(const std::string&) override {}
  void hideSplashScreen() override {}
  ListenerSubscription addOnClosedListener(const Callback<void()>& listener) override;
  void notifyClosed();

  // Host side. UI thread only.
  QQuickWindow& window() {
    return *_window;
  }
  const std::shared_ptr<HybridViewController>& controller() const {
    return _controller;
  }
  /** The title and the initial size (points) of windows created from now on. */
  static void setDefaults(std::string title, double width, double height);
  /** Invoked once, on the UI thread, after the first window closed. */
  static void setOnClosed(std::function<void()> onClosed);

private:
  QQuickWindow* _window;
  std::shared_ptr<HybridViewController> _controller;
  std::weak_ptr<HybridWindowSceneSpec> _scene;
  std::shared_ptr<std::map<int, Callback<void()>>> _closedListeners = std::make_shared<std::map<int, Callback<void()>>>();
  int _nextClosedListener = 1;
};

} // namespace margelo::nitro::renderer
