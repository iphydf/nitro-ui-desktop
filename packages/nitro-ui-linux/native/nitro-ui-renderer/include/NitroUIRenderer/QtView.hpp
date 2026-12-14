#pragma once

#include <NitroLayout/Layout.h>
#include <NitroUIRenderer/HybridViewStub.hpp>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

class QQuickItem;

namespace margelo::nitro::renderer {

class NitroItem;

/**
 Shared base of every Qt Quick-backed NitroUI view: a `NitroItem` placed at the view's Starlight frame inside its
 parent's item. NitroUI points are Qt's device-independent pixels.

 Create, use and destroy the Qt side on the UI thread only. Hermes finalizes HybridObjects on its own thread, so the
 destructor hands the item and the Starlight node to the UI thread instead of releasing them itself.
 */
class QtView : public HybridViewStub {
public:
  enum class Kind { Container, Label };
  explicit QtView(Kind kind);
  ~QtView() override;

  // View
  std::optional<std::shared_ptr<HybridViewSpec>> getParent() override;
  EdgeInsets getSafeAreaInsets() override;
  double getLayoutNodePtr() override;
  bool getClipsToBounds() override;
  void setClipsToBounds(bool clipsToBounds) override;
  std::optional<double> getBackgroundColor() override;
  void setBackgroundColor(const std::optional<double>& color) override;
  double getOpacity() override;
  void setOpacity(double opacity) override;
  std::optional<double> getBorderWidth() override;
  void setBorderWidth(const std::optional<double>& borderWidth) override;
  std::optional<double> getBorderColor() override;
  void setBorderColor(const std::optional<double>& color) override;
  double getCornerRadius() override;
  void setCornerRadius(double cornerRadius) override;
  bool getIsUserInteractionEnabled() override;
  void setIsUserInteractionEnabled(bool isUserInteractionEnabled) override;
  void setHidden(bool hidden) override;
  Frame getFrame() override;
  Frame getFrameInWindow() override;
  void setFrame(const Frame& frame) override;
  void appendChild(const std::shared_ptr<HybridViewSpec>& child) override;
  void insertBefore(const std::shared_ptr<HybridViewSpec>& child, const std::shared_ptr<HybridViewSpec>& beforeChild) override;
  void removeChild(const std::shared_ptr<HybridViewSpec>& child) override;
  void afterUpdate() override {}

  // Qt side. UI thread only.
  NitroItem& item() {
    return *_item;
  }
  Kind kind() const {
    return _kind;
  }
  const std::vector<std::shared_ptr<QtView>>& children() const {
    return _children;
  }
  /** The frame Starlight (or `setFrame`) gave this view, in points relative to its parent. */
  const Frame& frame() const {
    return _frame;
  }
  std::shared_ptr<QtView> sharedView() {
    return std::dynamic_pointer_cast<QtView>(shared_from_this());
  }
  NLNodeRef node() const {
    return _node;
  }
  /** Text of this view itself, for the view dump. */
  virtual std::string ownText() const {
    return {};
  }
  /** The class name the view dump reports, such as `ContainerView`. */
  virtual const char* typeName() const {
    return "View";
  }
  /** Sets the frame from layout. */
  void applyLayoutFrame(double x, double y, double width, double height);

protected:
  /** Called after the frame changed. */
  virtual void frameChanged() {}

  NitroItem* _item;

private:
  static void onFrame(void* context, float x, float y, float width, float height);
  void detachFromParent();

  Kind _kind;
  NLNodeRef _node;
  std::weak_ptr<QtView> _parent;
  std::vector<std::shared_ptr<QtView>> _children;
  Frame _frame{0, 0, 0, 0};
  std::optional<double> _backgroundColor;
  std::optional<double> _borderWidth;
  std::optional<double> _borderColor;
  double _cornerRadius = 0;
  double _opacity = 1;
  bool _clipsToBounds = false;
  bool _userInteractionEnabled = true;
};

} // namespace margelo::nitro::renderer
