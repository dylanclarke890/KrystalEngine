#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Shapes/Specified/Types/PathFunction.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/Css/Values/Traits/Internals/VariantLike.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'d'> = none | <path()>
  /// @see https://svgwg.org/svg2-draft/paths.html#TheDProperty
  /// @brief Takes `path()`, as Chrome does, rather than SVG 2's path data <string>.
  struct SVGPathData : OneOf<keywords::None, PathFunction>
  {
    using OneOf::OneOf;
  };
}
