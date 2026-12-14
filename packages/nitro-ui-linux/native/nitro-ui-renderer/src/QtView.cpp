#include "NitroItem.hpp"
#include <NitroModules/LinuxUIThread.hpp>
#include <NitroUIRenderer/QtView.hpp>
#include <algorithm>
#include <bit>
#include <cstdint>
#include <stdexcept>

namespace margelo::nitro::renderer {

QtView::QtView(Kind kind) : _item(new NitroItem()), _kind(kind), _node(NLCreate(1.0f)) {
  NLSetFrameCallback(_node, this, &QtView::onFrame);
}

QtView::~QtView() {
  // Hermes destroys HybridObjects on its finalizer thread. Qt items, and Starlight (not thread-safe), may only be
  // touched on the UI thread, so hand both over. A finalized view is already detached from its parent, so nothing lays
  // it out in the meantime.
  auto release = [item = _item, node = _node] {
    NLSetFrameCallback(node, nullptr, nullptr);
    NLSetMeasureCallback(node, nullptr, nullptr);
    NLDestroy(node);
    // Its children are views of their own, which release their items themselves.
    for (QQuickItem* child : item->childItems()) {
      child->setParentItem(nullptr);
    }
    delete item;
  };
  if (qt::onUIThread()) {
    release();
  } else {
    qt::enqueueOnUIThread(std::move(release));
  }
}

void QtView::onFrame(void* context, float x, float y, float width, float height) {
  static_cast<QtView*>(context)->applyLayoutFrame(x, y, width, height);
}

void QtView::applyLayoutFrame(double x, double y, double width, double height) {
  const Frame next{x, y, width, height};
  if (next.x == _frame.x && next.y == _frame.y && next.width == _frame.width && next.height == _frame.height) {
    return;
  }
  _frame = next;
  _item->setPosition(QPointF(x, y));
  _item->setSize(QSizeF(width, height));
  frameChanged();
}

std::optional<std::shared_ptr<HybridViewSpec>> QtView::getParent() {
  if (auto parent = _parent.lock()) {
    return std::static_pointer_cast<HybridViewSpec>(parent);
  }
  return std::nullopt;
}

EdgeInsets QtView::getSafeAreaInsets() {
  return EdgeInsets(0, 0, 0, 0);
}

double QtView::getLayoutNodePtr() {
  static_assert(sizeof(uintptr_t) == sizeof(double));
  return std::bit_cast<double>(reinterpret_cast<uintptr_t>(_node));
}

bool QtView::getClipsToBounds() {
  return _clipsToBounds;
}

void QtView::setClipsToBounds(bool clipsToBounds) {
  _clipsToBounds = clipsToBounds;
  _item->setClip(clipsToBounds);
}

std::optional<double> QtView::getBackgroundColor() {
  return _backgroundColor;
}

void QtView::setBackgroundColor(const std::optional<double>& color) {
  _backgroundColor = color;
  _item->setBackground(color.has_value() ? std::optional(toQColor(*color)) : std::nullopt);
}

double QtView::getOpacity() {
  return _opacity;
}

void QtView::setOpacity(double opacity) {
  _opacity = opacity;
  _item->setOpacity(opacity);
}

std::optional<double> QtView::getBorderWidth() {
  return _borderWidth;
}

void QtView::setBorderWidth(const std::optional<double>& borderWidth) {
  _borderWidth = borderWidth;
  _item->setBorder(_borderWidth.value_or(0), _borderColor.has_value() ? std::optional(toQColor(*_borderColor)) : std::nullopt);
}

std::optional<double> QtView::getBorderColor() {
  return _borderColor;
}

void QtView::setBorderColor(const std::optional<double>& color) {
  _borderColor = color;
  _item->setBorder(_borderWidth.value_or(0), _borderColor.has_value() ? std::optional(toQColor(*_borderColor)) : std::nullopt);
}

double QtView::getCornerRadius() {
  return _cornerRadius;
}

void QtView::setCornerRadius(double cornerRadius) {
  _cornerRadius = cornerRadius;
  _item->setCornerRadius(cornerRadius);
}

bool QtView::getIsUserInteractionEnabled() {
  return _userInteractionEnabled;
}

void QtView::setIsUserInteractionEnabled(bool enabled) {
  _userInteractionEnabled = enabled;
  _item->setEnabled(enabled);
}

void QtView::setHidden(bool hidden) {
  _item->setVisible(!hidden);
}

Frame QtView::getFrame() {
  return _frame;
}

Frame QtView::getFrameInWindow() {
  const QPointF point = _item->mapToScene(QPointF(0, 0));
  return Frame(point.x(), point.y(), _frame.width, _frame.height);
}

void QtView::setFrame(const Frame& frame) {
  applyLayoutFrame(frame.x, frame.y, frame.width, frame.height);
}

static std::shared_ptr<QtView> asQtView(const std::shared_ptr<HybridViewSpec>& view) {
  auto result = std::dynamic_pointer_cast<QtView>(view);
  if (result == nullptr) {
    throw std::invalid_argument("Only Qt views can be added to a Qt view.");
  }
  return result;
}

void QtView::appendChild(const std::shared_ptr<HybridViewSpec>& child) {
  if (_kind != Kind::Container) {
    throw std::logic_error(std::string(typeName()) + " cannot have children.");
  }
  auto view = asQtView(child);
  // Like UIKit's addSubview: a view that has another parent (or this one) leaves it first.
  view->detachFromParent();
  view->_parent = sharedView();
  _children.push_back(view);
  view->_item->setParentItem(_item);
}

void QtView::insertBefore(const std::shared_ptr<HybridViewSpec>& child, const std::shared_ptr<HybridViewSpec>& beforeChild) {
  if (_kind != Kind::Container) {
    throw std::logic_error(std::string(typeName()) + " cannot have children.");
  }
  auto view = asQtView(child);
  auto before = asQtView(beforeChild);
  if (view == before) {
    return;
  }
  if (std::find(_children.begin(), _children.end(), before) == _children.end()) {
    throw std::invalid_argument("insertBefore: the reference view is not a child of this view.");
  }
  // Moving a view, from this parent or another one: detach it first.
  view->detachFromParent();
  view->_parent = sharedView();
  _children.insert(std::find(_children.begin(), _children.end(), before), view);
  view->_item->setParentItem(_item);
  // Qt paints children in the order of childItems(): put it just below `before`.
  view->_item->stackBefore(before->_item);
}

void QtView::removeChild(const std::shared_ptr<HybridViewSpec>& child) {
  auto view = asQtView(child);
  auto position = std::find(_children.begin(), _children.end(), view);
  if (position == _children.end()) {
    return;
  }
  _children.erase(position);
  view->_item->setParentItem(nullptr);
  view->_parent.reset();
}

void QtView::detachFromParent() {
  if (auto parent = _parent.lock()) {
    parent->removeChild(sharedView());
  }
}

} // namespace margelo::nitro::renderer
