#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Function.hpp"
#include "Krystal.Web/Css/Values/Specified/Numbers/Number.hpp"
#include "Krystal.Web/Css/Values/Specified/Numbers/NumericVariant.hpp"

namespace krys::web::css::specified
{
  /// @grammar superellipse( <number [0,∞]> | infinity )
  /// @see https://drafts.csswg.org/css-borders-4/#funcdef-superellipse
  // FIXME: The spec takes any <number> and -infinity too.
  struct SuperellipseFunction
      : Function<keywords::Superellipse, NumericVariant<Number<NonNegative>, keywords::Infinity>>
  {
  };
}
