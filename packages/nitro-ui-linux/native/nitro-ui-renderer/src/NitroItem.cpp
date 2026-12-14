#include "NitroItem.hpp"
#include <QPainter>
#include <QPainterPath>
#include <QTextLayout>
#include <cmath>
#include <cstdint>
#include <limits>

namespace margelo::nitro::renderer {

QColor toQColor(double packed) {
  const auto value = static_cast<uint32_t>(packed);
  return QColor(static_cast<int>(value >> 24), static_cast<int>((value >> 16) & 0xff), static_cast<int>((value >> 8) & 0xff),
                static_cast<int>(value & 0xff));
}

namespace {

  /** Lays out the text in `layout` at most `width` wide. Returns the size and line count. */
  TextMetrics layoutText(const TextStyle& style, double width, QTextLayout& layout) {
    QTextOption option;
    option.setWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
    option.setAlignment(style.justify ? Qt::AlignJustify : style.alignment);
    layout.setText(style.text);
    layout.setFont(style.font);
    layout.setTextOption(option);
    const QFontMetricsF metrics(style.font);
    const double lineHeight = style.lineHeight.value_or(metrics.lineSpacing());
    const double lineWidth = std::isfinite(width) ? width : std::numeric_limits<qreal>::max() / 4;
    TextMetrics result;
    layout.beginLayout();
    for (;;) {
      if (style.maxLines > 0 && result.lineCount == style.maxLines) {
        break;
      }
      QTextLine line = layout.createLine();
      if (!line.isValid()) {
        break;
      }
      line.setLineWidth(lineWidth);
      line.setPosition(QPointF(0, result.height));
      result.height += lineHeight;
      result.width = std::max(result.width, line.naturalTextWidth());
      ++result.lineCount;
    }
    layout.endLayout();
    // An empty label still takes a line's height, as on iOS.
    if (result.lineCount == 0) {
      result.height = lineHeight;
    }
    result.width = std::ceil(result.width);
    result.height = std::ceil(result.height);
    return result;
  }

} // namespace

TextMetrics measureText(const TextStyle& style, double width) {
  QTextLayout layout;
  return layoutText(style, width, layout);
}

NitroItem::NitroItem(QQuickItem* parent) : QQuickPaintedItem(parent) {
  setAntialiasing(true);
}

void NitroItem::paint(QPainter* painter) {
  painter->setRenderHint(QPainter::Antialiasing);
  const QRectF bounds(0, 0, width(), height());
  QPainterPath shape;
  shape.addRoundedRect(bounds, _cornerRadius, _cornerRadius);
  if (_background.has_value()) {
    painter->fillPath(shape, *_background);
  }
  if (_text.has_value()) {
    QTextLayout layout;
    layoutText(*_text, width(), layout);
    painter->setPen(_text->color);
    // A label taller than its text centers it, as UILabel does.
    const double textHeight = measureText(*_text, width()).height;
    layout.draw(painter, QPointF(0, std::max(0.0, (height() - textHeight) / 2)));
  }
  if (_borderWidth > 0 && _borderColor.has_value()) {
    const double inset = _borderWidth / 2;
    QPainterPath border;
    border.addRoundedRect(bounds.adjusted(inset, inset, -inset, -inset), std::max(0.0, _cornerRadius - inset),
                          std::max(0.0, _cornerRadius - inset));
    painter->setPen(QPen(*_borderColor, _borderWidth));
    painter->drawPath(border);
  }
}

void NitroItem::setBackground(std::optional<QColor> color) {
  _background = color;
  update();
}

void NitroItem::setBorder(double width, std::optional<QColor> color) {
  _borderWidth = width;
  _borderColor = color;
  update();
}

void NitroItem::setCornerRadius(double radius) {
  _cornerRadius = radius;
  update();
}

void NitroItem::setText(const TextStyle& style) {
  _text = style;
  update();
}

} // namespace margelo::nitro::renderer
