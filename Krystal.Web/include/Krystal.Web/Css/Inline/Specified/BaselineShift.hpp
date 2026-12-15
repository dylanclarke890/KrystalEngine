#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/NumericRange.hpp"
#include "Krystal.Web/Css/Values/Specified/Numbers/Number.hpp"
#include "Krystal.Web/Css/Values/Specified/Numbers/NumericVariant.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'baseline-shift'> = <length-percentage> | sub | super | top | center | bottom
  /// @see https://drafts.csswg.org/css-inline-3/#propdef-baseline-shift
  // FIXME: Take `top`, `center` and `bottom`.
  struct BaselineShift : NumericVariant<LengthPercentage<>, keywords::Sub, keywords::Super>
  {
    using NumericVariant::NumericVariant;

    KRYS_NODISCARD bool operator==(const BaselineShift &) const noexcept = default;
  };
}
