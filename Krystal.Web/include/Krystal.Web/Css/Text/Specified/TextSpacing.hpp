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
  // <'letter-spacing'> = normal | <length-percentage>, and the same for word-spacing.
  // https://drafts.csswg.org/css-text-4/#propdef-letter-spacing
  struct TextSpacing : NumericVariant<LengthPercentage<All>, keywords::Normal>
  {
    using NumericVariant::NumericVariant;

    KRYS_NODISCARD bool operator==(const TextSpacing &) const noexcept = default;
  };
}
