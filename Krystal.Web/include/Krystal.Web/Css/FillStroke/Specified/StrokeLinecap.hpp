#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'stroke-linecap'> = butt | round | square
  /// @see https://svgwg.org/svg2-draft/painting.html#StrokeLinecapProperty
  struct StrokeLinecap : OneOf<keywords::Butt, keywords::Round, keywords::Square>
  {
    using OneOf::OneOf;
  };
}
