#include "NitroItem.hpp"
#include <NitroLinux/NotImplemented.hpp>
#include <NitroUIRenderer/HybridLabel.hpp>
#include <algorithm>
#include <cmath>
#include <limits>

namespace margelo::nitro::renderer {

namespace {

  QFont::Weight toQtWeight(FontWeight weight) {
    switch (weight) {
      case FontWeight::REGULAR:
        return QFont::Normal;
      case FontWeight::MEDIUM:
        return QFont::Medium;
      case FontWeight::SEMIBOLD:
        return QFont::DemiBold;
      case FontWeight::BOLD:
        return QFont::Bold;
    }
    return QFont::Normal;
  }

} // namespace

HybridLabel::HybridLabel(const std::optional<IOSTextRenderer>& iosRenderer)
    : QtView(Kind::Label), _iosRenderer(iosRenderer.value_or(IOSTextRenderer::LABEL)) {
  NLSetMeasureCallback(node(), this, &HybridLabel::measure);
  textChanged();
}

static TextStyle styleOf(const std::optional<std::string>& text, double color, double fontSize, FontWeight weight,
                         const std::optional<double>& lineHeight, const std::optional<TextAlignment>& align, double numberOfLines,
                         EllipsizeMode ellipsize) {
  TextStyle style;
  style.text = QString::fromStdString(text.value_or(""));
  style.font.setPixelSize(std::max(1, static_cast<int>(std::lround(fontSize))));
  style.font.setWeight(toQtWeight(weight));
  style.color = toQColor(color);
  switch (align.value_or(TextAlignment::START)) {
    case TextAlignment::START:
      style.alignment = Qt::AlignLeft;
      break;
    case TextAlignment::CENTER:
      style.alignment = Qt::AlignHCenter;
      break;
    case TextAlignment::END:
      style.alignment = Qt::AlignRight;
      break;
    case TextAlignment::JUSTIFY:
      style.justify = true;
      break;
  }
  style.maxLines = numberOfLines > 0 ? static_cast<int>(numberOfLines) : 0;
  style.ellipsize = ellipsize == EllipsizeMode::TAIL;
  style.lineHeight = lineHeight;
  return style;
}

NLSize HybridLabel::measure(void* context, float width, NLConstraintMode widthMode, float height, NLConstraintMode heightMode) {
  auto* self = static_cast<HybridLabel*>(context);
  constexpr float infinity = std::numeric_limits<float>::infinity();
  const float availableWidth = widthMode == NLMeasureUndefined || !std::isfinite(width) ? infinity : width;
  const auto style = styleOf(self->_text, self->_color, self->_fontSize, self->_fontWeight, self->_lineHeight, self->_textAlign,
                             self->_numberOfLines, self->_ellipsizeMode);
  const TextMetrics metrics = measureText(style, availableWidth);
  float resultWidth = static_cast<float>(metrics.width);
  float resultHeight = static_cast<float>(metrics.height);
  if (widthMode == NLMeasureExactly) {
    resultWidth = width;
  } else if (widthMode == NLMeasureAtMost && std::isfinite(width)) {
    resultWidth = std::min(resultWidth, width);
  }
  if (heightMode == NLMeasureExactly) {
    resultHeight = height;
  } else if (heightMode == NLMeasureAtMost && std::isfinite(height)) {
    resultHeight = std::min(resultHeight, height);
  }
  return NLSize{resultWidth, resultHeight};
}

void HybridLabel::textChanged() {
  _item->setText(styleOf(_text, _color, _fontSize, _fontWeight, _lineHeight, _textAlign, _numberOfLines, _ellipsizeMode));
  NLMarkDirty(node());
}

std::optional<std::string> HybridLabel::getText() {
  return _text;
}

void HybridLabel::setText(const std::optional<std::string>& text) {
  if (_text == text) {
    return;
  }
  _text = text;
  textChanged();
}

double HybridLabel::getColor() {
  return _color;
}

void HybridLabel::setColor(double color) {
  _color = color;
  textChanged();
}

double HybridLabel::getFontSize() {
  return _fontSize;
}

void HybridLabel::setFontSize(double fontSize) {
  _fontSize = fontSize;
  textChanged();
}

FontWeight HybridLabel::getFontWeight() {
  return _fontWeight;
}

void HybridLabel::setFontWeight(FontWeight fontWeight) {
  _fontWeight = fontWeight;
  textChanged();
}

std::optional<std::string> HybridLabel::getFont() {
  return _font;
}

void HybridLabel::setFont(const std::optional<std::string>& font) {
  // Custom fonts are not implemented on Linux yet: the label keeps the default family.
  _font = font;
}

std::optional<double> HybridLabel::getLineHeight() {
  return _lineHeight;
}

void HybridLabel::setLineHeight(const std::optional<double>& lineHeight) {
  _lineHeight = lineHeight;
  textChanged();
}

std::optional<TextAlignment> HybridLabel::getTextAlign() {
  return _textAlign;
}

void HybridLabel::setTextAlign(const std::optional<TextAlignment>& textAlign) {
  _textAlign = textAlign;
  textChanged();
}

double HybridLabel::getNumberOfLines() {
  return _numberOfLines;
}

void HybridLabel::setNumberOfLines(double numberOfLines) {
  _numberOfLines = numberOfLines;
  textChanged();
}

EllipsizeMode HybridLabel::getEllipsizeMode() {
  return _ellipsizeMode;
}

void HybridLabel::setEllipsizeMode(EllipsizeMode ellipsizeMode) {
  _ellipsizeMode = ellipsizeMode;
  textChanged();
}

IOSTextRenderer HybridLabel::getIosRenderer() {
  return _iosRenderer;
}

double HybridLabel::getLineCount() {
  const auto style = styleOf(_text, _color, _fontSize, _fontWeight, _lineHeight, _textAlign, _numberOfLines, _ellipsizeMode);
  return measureText(style, frame().width).lineCount;
}

} // namespace margelo::nitro::renderer
