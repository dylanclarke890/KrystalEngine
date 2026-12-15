#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @brief A layer of `paint-order`.
  /// @grammar fill | stroke | markers
  /// @see https://svgwg.org/svg2-draft/painting.html#PaintOrderProperty
  struct PaintOrderKeyword : OneOf<keywords::Fill, keywords::Stroke, keywords::Markers>
  {
    using OneOf::OneOf;
  };
}
