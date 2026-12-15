#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'vector-effect'> = none | non-scaling-stroke
  /// @see https://svgwg.org/svg2-draft/coords.html#VectorEffectProperty
  // FIXME: Take `non-scaling-size`, `non-rotation` and `fixed-position` (at risk in SVG 2).
  struct VectorEffect : OneOf<keywords::None, keywords::NonScalingStroke>
  {
    using OneOf::OneOf;
  };
}
