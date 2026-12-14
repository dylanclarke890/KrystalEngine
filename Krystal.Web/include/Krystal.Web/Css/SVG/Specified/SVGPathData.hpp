#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Shapes/Specified/PathFunction.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  // <'d'> = none | <path()>
  // https://svgwg.org/svg2-draft/paths.html#TheDProperty
  struct SVGPathData : OneOf<keywords::None, PathFunction>
  {
    using OneOf::OneOf;
  };
}
