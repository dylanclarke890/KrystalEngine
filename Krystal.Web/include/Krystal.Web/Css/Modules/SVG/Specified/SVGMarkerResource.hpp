#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/Types.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/ValueId.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/Url.hpp"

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

namespace krys::web::css
{
  // Instantiated in SVGMarkerResource.cpp.
  extern template struct SpecifiedType<specified::SVGMarkerResource>;
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::SVGMarkerResource);
