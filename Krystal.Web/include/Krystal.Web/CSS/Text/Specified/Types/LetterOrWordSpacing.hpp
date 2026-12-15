#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/NumericRange.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/Number.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/NumericVariant.hpp"

namespace krys::web::css::specified
{
  /// @brief `normal | <length-percentage>`, the value of both letter-spacing and word-spacing.
  struct LetterOrWordSpacing : NumericVariant<LengthPercentage<All>, keywords::Normal>
  {
    using NumericVariant::NumericVariant;

    KRYS_NODISCARD bool operator==(const LetterOrWordSpacing &) const noexcept = default;
  };
}
