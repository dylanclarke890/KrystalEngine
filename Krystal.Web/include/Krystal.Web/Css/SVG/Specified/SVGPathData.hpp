#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Shapes/Specified/PathFunction.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/ParseParts.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  // <'d'> = none | <path()>
  // https://svgwg.org/svg2-draft/paths.html#TheDProperty
  struct SVGPathData
  {
    Variant<keywords::None, PathFunction> Value;

    KRYS_NODISCARD bool operator==(const SVGPathData &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(SVGPathData, Value);
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::SVGPathData> : ParseParts<specified::SVGPathData>
  {
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::SVGPathData);
