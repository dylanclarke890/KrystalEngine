#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/NumericRange.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/Number.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/NumericVariant.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'fit-tolerance'> = normal | <length-percentage [0,∞]> | infinite
  /// @see https://drafts.csswg.org/css-grid-3/#propdef-fit-tolerance
  struct FitTolerance : NumericVariant<LengthPercentage<NonNegative>, keywords::Normal, keywords::Infinite>
  {
    using NumericVariant::NumericVariant;

    KRYS_NODISCARD bool operator==(const FitTolerance &) const noexcept = default;
  };
}
