#include "NitroItem.hpp"
#include <NitroUIErrors/UncaughtErrorReporter.hpp>
#include <NitroUIRenderer/HybridViewController.hpp>

namespace margelo::nitro::renderer {

static ListenerSubscription noopSubscription() {
  return ListenerSubscription(Callback<void()>::make([] {}));
}

HybridViewController::HybridViewController()
    : _view(std::make_shared<HybridContainerView>()), _sizeListeners(std::make_shared<std::map<int, Callback<void(const Size&)>>>()) {}

std::shared_ptr<HybridViewSpec> HybridViewController::getView() {
  return _view;
}

ListenerSubscription HybridViewController::addOnKeyboardInsetChangedListener(const Callback<void(double)>&) {
  // No on-screen keyboard covers a desktop window.
  return noopSubscription();
}

ListenerSubscription HybridViewController::addOnSafeAreaInsetsChangedListener(const Callback<void(const EdgeInsets&)>&) {
  // A desktop window has no safe area insets.
  return noopSubscription();
}

ListenerSubscription HybridViewController::addOnSizeChangedListener(const Callback<void(const Size&)>& listener) {
  const int id = _nextListener++;
  _sizeListeners->insert_or_assign(id, listener);
  std::weak_ptr<std::map<int, Callback<void(const Size&)>>> weak = _sizeListeners;
  return ListenerSubscription(Callback<void()>::make([weak, id] {
    if (auto listeners = weak.lock()) {
      listeners->erase(id);
    }
  }));
}

void HybridViewController::setSize(double width, double height) {
  const auto& frame = _view->frame();
  if (frame.width == width && frame.height == height) {
    return;
  }
  _view->applyLayoutFrame(0, 0, width, height);
  notifySizeChanged();
}

void HybridViewController::notifySizeChanged() {
  const auto& frame = _view->frame();
  const Size size(frame.width, frame.height);
  auto listeners = *_sizeListeners;
  for (auto& [id, listener] : listeners) {
    try {
      listener.callSync(size);
    } catch (...) {
      nitroui::UncaughtErrorReporter::report(ErrorSource::UICallback, std::current_exception());
    }
  }
}

} // namespace margelo::nitro::renderer
