#pragma once

#include "Krystal.Paint/BlendMode.hpp"
#include "Krystal.Paint/CompositeOperator.hpp"
#include "Krystal.Paint/GradientSpreadMethod.hpp"
#include "Krystal.Paint/StrokeStyle.hpp"
#include "Krystal.Paint/WindRule.hpp"

namespace krys
{
  class TextStream;
  struct DropShadow;
  enum class FilterColourSpace : uint8;
  enum class FilterEdgeMode : uint8;
  struct LayerFilter;

  TextStream &operator<<(TextStream &ts, BlendMode blendMode) noexcept;

  TextStream &operator<<(TextStream &ts, GradientSpreadMethod spreadMethod) noexcept;

  TextStream &operator<<(TextStream &ts, CompositeOperator op) noexcept;

  TextStream &operator<<(TextStream &ts, CompositeMode compositeMode) noexcept;

  TextStream &operator<<(TextStream &ts, WindRule rule) noexcept;

  TextStream &operator<<(TextStream &ts, LineCap capStyle) noexcept;

  TextStream &operator<<(TextStream &ts, LineJoin joinStyle) noexcept;

  TextStream &operator<<(TextStream &ts, FilterColourSpace colourSpace) noexcept;

  TextStream &operator<<(TextStream &ts, FilterEdgeMode edgeMode) noexcept;

  /// @brief Writes the shadow's offset, blur radius and colour as properties.
  TextStream &operator<<(TextStream &ts, const DropShadow &shadow) noexcept;

  /// @brief Writes the filter's type and what that type uses as properties.
  TextStream &operator<<(TextStream &ts, const LayerFilter &filter) noexcept;
}
