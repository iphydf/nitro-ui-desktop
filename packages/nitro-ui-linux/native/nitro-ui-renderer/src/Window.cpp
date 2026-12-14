#include "NitroItem.hpp"
#include <NitroModules/LinuxUIThread.hpp>
#include <NitroUIErrors/UncaughtErrorReporter.hpp>
#include <NitroUIRenderer/HybridViewController.hpp>
#include <NitroUIRenderer/HybridWindow.hpp>
#include <QQuickWindow>
#include <stdexcept>

namespace margelo::nitro::renderer {

namespace {
  std::string defaultTitle = "NitroUI";
  double defaultWidth = 480;
  double defaultHeight = 800;
  std::function<void()> onClosed;
} // namespace

void HybridWindow::setDefaults(std::string title, double width, double height) {
  defaultTitle = std::move(title);
  defaultWidth = width;
  defaultHeight = height;
}

void HybridWindow::setOnClosed(std::function<void()> callback) {
  onClosed = std::move(callback);
}

HybridWindow::HybridWindow(const std::shared_ptr<HybridWindowSceneSpec>& scene, const std::shared_ptr<HybridViewControllerSpec>& rootViewController)
    : _window(new QQuickWindow()), _controller(std::dynamic_pointer_cast<HybridViewController>(rootViewController)), _scene(scene) {
  if (_controller == nullptr) {
    throw std::invalid_argument("Window: the root view controller must be a Linux ViewController.");
  }
  _window->setTitle(QString::fromStdString(defaultTitle));
  _window->setColor(Qt::white);
  _window->resize(static_cast<int>(defaultWidth), static_cast<int>(defaultHeight));
  _controller->rootView()->item().setParentItem(_window->contentItem());
  std::weak_ptr<HybridViewController> controller = _controller;
  auto resized = [this, controller] {
    if (auto strong = controller.lock()) {
      strong->setSize(_window->width(), _window->height());
    }
  };
  QObject::connect(_window, &QWindow::widthChanged, resized);
  QObject::connect(_window, &QWindow::heightChanged, resized);
  QObject::connect(_window, &QWindow::visibleChanged, [closedListeners = _closedListeners](bool visible) {
    if (!visible) {
      while (!closedListeners->empty()) {
        const auto listener = closedListeners->extract(closedListeners->begin());
        try {
          listener.mapped().callSync();
        } catch (...) {
          nitroui::UncaughtErrorReporter::report(ErrorSource::UICallback, std::current_exception());
        }
      }
      if (onClosed) {
        auto callback = std::move(onClosed);
        onClosed = nullptr;
        callback();
      }
    }
  });
}

HybridWindow::~HybridWindow() {
  // The root view's item belongs to the view, not to the window.
  auto release = [window = _window, view = _controller->rootView()] {
    view->item().setParentItem(nullptr);
    delete window;
  };
  if (qt::onUIThread()) {
    release();
  } else {
    qt::enqueueOnUIThread(std::move(release));
  }
}

void HybridWindow::makeKeyAndVisible() {
  _controller->setSize(_window->width(), _window->height());
  _window->show();
  _window->requestActivate();
}

ListenerSubscription HybridWindow::addOnClosedListener(const Callback<void()>& listener) {
  const int id = _nextClosedListener++;
  _closedListeners->insert_or_assign(id, listener);
  std::weak_ptr<std::map<int, Callback<void()>>> weak = _closedListeners;
  return ListenerSubscription(Callback<void()>::make([weak, id] {
    if (auto listeners = weak.lock()) {
      listeners->erase(id);
    }
  }));
}

void HybridWindow::notifyClosed() {
  while (!_closedListeners->empty()) {
    const auto listener = _closedListeners->extract(_closedListeners->begin());
    try {
      listener.mapped().callSync();
    } catch (...) {
      nitroui::UncaughtErrorReporter::report(ErrorSource::UICallback, std::current_exception());
    }
  }
}

} // namespace margelo::nitro::renderer
