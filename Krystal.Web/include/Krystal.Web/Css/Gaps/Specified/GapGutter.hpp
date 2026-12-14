#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/NumericRange.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Specified/NumericVariant.hpp"

namespace krys::web::css::specified
{
  // <'row-gap'> = normal | <length-percentage [0,∞]> | <line-width>
  // https://drafts.csswg.org/css-gaps-1/#propdef-row-gap
  // FIXME: No <line-width> (thin, medium and thick).
  struct GapGutter : NumericVariant<LengthPercentage<NonNegative>, keywords::Normal>
  {
    using NumericVariant::NumericVariant;

    KRYS_NODISCARD bool operator==(const GapGutter &) const noexcept = default;
  };
}
