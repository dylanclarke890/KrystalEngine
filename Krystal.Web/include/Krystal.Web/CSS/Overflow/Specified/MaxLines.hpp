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
  /// @grammar <'max-lines'> = none | <integer [1,∞]>
  /// @see https://drafts.csswg.org/css-overflow-4/#propdef-max-lines
  // FIXME: Follow the draft's `<integer [1,∞]> || auto`, whose initial value is `auto`.
  struct MaxLines : NumericVariant<Integer<Positive>, keywords::None>
  {
    using NumericVariant::NumericVariant;

    KRYS_NODISCARD bool operator==(const MaxLines &) const noexcept = default;
  };
}
