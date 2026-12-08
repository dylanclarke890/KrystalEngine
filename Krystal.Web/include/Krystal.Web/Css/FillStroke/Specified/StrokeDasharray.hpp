#pragma once

#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/FillStroke/Specified/StrokeLength.hpp"
#include "Krystal.Web/Css/Values/Keywords/ValueId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/NumericRange.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  // <'stroke-dasharray'> = none | [ [ <length-percentage [0,∞]> | <number [0,∞]> ]+ ]#
  // https://drafts.csswg.org/fill-stroke-3/#propdef-stroke-dasharray
  using StrokeDasharray = Variant<keywords::None, CommaSeparated<SmallList<StrokeLength<NonNegative>, 0>>>;
}
