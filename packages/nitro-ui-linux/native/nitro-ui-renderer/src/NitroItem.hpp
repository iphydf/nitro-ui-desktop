#pragma once

#include <QColor>
#include <QFont>
#include <QQuickPaintedItem>
#include <QString>
#include <QTextOption>
#include <optional>

namespace margelo::nitro::renderer {

/** A NitroUI color, 0xRRGGBBAA in a double, as a QColor. */
QColor toQColor(double packed);

/** How a label lays its text out: the same for measuring and painting. */
struct TextStyle {
  QString text;
  QFont font;
  QColor color{Qt::black};
  Qt::Alignment alignment = Qt::AlignLeft;
  bool justify = false;
  /** 0 means no limit. */
  int maxLines = 0;
  bool ellipsize = true;
  std::optional<double> lineHeight;
};

/** The size `style`'s text takes at most `width` wide (infinity: no limit), and its line count. */
struct TextMetrics {
  double width = 0;
  double height = 0;
  int lineCount = 0;
};
TextMetrics measureText(const TextStyle& style, double width);

/**
 The Qt Quick item of a NitroUI view. Paints the view's background, border and corner radius, and a label's text.
 Its children are the items of the view's children, at their frames.
 */
class NitroItem final : public QQuickPaintedItem {
  Q_OBJECT

public:
  explicit NitroItem(QQuickItem* parent = nullptr);

  void paint(QPainter* painter) override;

  void setBackground(std::optional<QColor> color);
  void setBorder(double width, std::optional<QColor> color);
  void setCornerRadius(double radius);
  /** Makes this a label's item, drawing `style`'s text. */
  void setText(const TextStyle& style);

  /** The view's type name and text, for the view dump. */
  QString typeName;

private:
  std::optional<QColor> _background;
  double _borderWidth = 0;
  std::optional<QColor> _borderColor;
  double _cornerRadius = 0;
  std::optional<TextStyle> _text;
};

} // namespace margelo::nitro::renderer
