#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/CSS/Values/Specified/Url.hpp"
#include "Krystal.Web/CSS/Values/Traits/Internals/VariantLike.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'marker-start'> = none | <marker-ref>, and likewise marker-mid and marker-end
  /// @grammar <marker-ref> = <url>
  /// @see https://svgwg.org/svg2-draft/painting.html#VertexMarkerProperties
  struct SVGMarkerResource : OneOf<keywords::None, Url>
  {
    using OneOf::OneOf;
  };
}
