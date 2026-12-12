#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/ParseParts.hpp"
#include "Krystal.Web/Css/Values/Specified/Url.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  // <'marker-start'> = none | <marker-ref>, and likewise marker-mid and marker-end
  // <marker-ref> = <url>
  // https://svgwg.org/svg2-draft/painting.html#MarkerProperties
  struct SVGMarkerResource
  {
    Variant<keywords::None, Url> Value;

    KRYS_NODISCARD bool operator==(const SVGMarkerResource &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(SVGMarkerResource, Value);
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::SVGMarkerResource> : ParseParts<specified::SVGMarkerResource>
  {
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::SVGMarkerResource);
