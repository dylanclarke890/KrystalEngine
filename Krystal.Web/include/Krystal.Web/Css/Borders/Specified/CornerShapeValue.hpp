#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/NumericRange.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/Function.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Specified/NumericVariant.hpp"

namespace krys::web::css::specified
{
  // superellipse(<number [0,∞]> | infinity)
  struct SuperellipseFunction
      : Function<keywords::Superellipse, NumericVariant<Number<NonNegative>, keywords::Infinity>>
  {
  };

  // <corner-shape-value> = round | scoop | bevel | notch | straight | squircle | <superellipse()>
  // https://drafts.csswg.org/css-borders-4/#typedef-corner-shape-value
  struct CornerShapeValue : OneOf<keywords::Round, keywords::Scoop, keywords::Bevel, keywords::Notch,
                                  keywords::Straight, keywords::Squircle, SuperellipseFunction>
  {
    using OneOf::OneOf;
  };
}
