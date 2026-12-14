#pragma once

#include <NitroUIRenderer/HybridContainerView.hpp>
#include <NitroUIRenderer/HybridViewControllerStub.hpp>
#include <map>
#include <memory>

namespace margelo::nitro::renderer {

/** Owns a root container view sized by whoever hosts the controller: a window's content area. */
class HybridViewController final : public HybridViewControllerStub {
public:
  HybridViewController();

  std::shared_ptr<HybridViewSpec> getView() override;
  double getKeyboardInset() override {
    return 0;
  }
  ListenerSubscription addOnKeyboardInsetChangedListener(const Callback<void(double)>& listener) override;
  ListenerSubscription addOnSafeAreaInsetsChangedListener(const Callback<void(const EdgeInsets&)>& listener) override;
  ListenerSubscription addOnSizeChangedListener(const Callback<void(const Size&)>& listener) override;

  const std::shared_ptr<HybridContainerView>& rootView() const {
    return _view;
  }
  /** Gives the root view the size of what hosts it, and tells the size listeners (JS lays out again). */
  void setSize(double width, double height);

private:
  void notifySizeChanged();

  std::shared_ptr<HybridContainerView> _view;
  std::shared_ptr<std::map<int, Callback<void(const Size&)>>> _sizeListeners;
  int _nextListener = 1;
};

} // namespace margelo::nitro::renderer
