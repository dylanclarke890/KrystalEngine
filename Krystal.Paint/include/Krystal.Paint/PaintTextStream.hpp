#pragma once

#include "Krystal.Paint/BlendMode.hpp"
#include "Krystal.Paint/CompositeOperator.hpp"
#include "Krystal.Paint/GradientSpreadMethod.hpp"
#include "Krystal.Paint/StrokeStyle.hpp"
#include "Krystal.Paint/WindRule.hpp"

namespace krys
{
  class TextStream;

  TextStream &operator<<(TextStream &ts, BlendMode blendMode) noexcept;

  TextStream &operator<<(TextStream &ts, GradientSpreadMethod spreadMethod) noexcept;

  TextStream &operator<<(TextStream &ts, CompositeOperator op) noexcept;

  TextStream &operator<<(TextStream &ts, CompositeMode compositeMode) noexcept;

  TextStream &operator<<(TextStream &ts, WindRule rule) noexcept;

  TextStream &operator<<(TextStream &ts, LineCap capStyle) noexcept;

  TextStream &operator<<(TextStream &ts, LineJoin joinStyle) noexcept;
}
