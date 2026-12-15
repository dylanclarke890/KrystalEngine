#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'stroke-linejoin'> = miter | miter-clip | round | bevel | arcs
  /// @see https://svgwg.org/svg2-draft/painting.html#StrokeLinejoinProperty
  // FIXME: Take `miter-clip` and `arcs`.
  struct StrokeLinejoin : OneOf<keywords::Miter, keywords::Round, keywords::Bevel>
  {
    using OneOf::OneOf;
  };
}
