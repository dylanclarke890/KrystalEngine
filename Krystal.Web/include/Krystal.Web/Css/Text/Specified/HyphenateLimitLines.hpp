#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/NumericRange.hpp"
#include "Krystal.Web/Css/Values/Specified/Numbers/Number.hpp"
#include "Krystal.Web/Css/Values/Specified/Numbers/NumericVariant.hpp"
#include "Krystal.Web/Css/Values/Traits/Internals/VariantLike.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'hyphenate-limit-lines'> = no-limit | <integer [0,∞]>
  /// @see https://drafts.csswg.org/css-text-4/#propdef-hyphenate-limit-lines
  struct HyphenateLimitLines : NumericVariant<Integer<NonNegative>, keywords::NoLimit>
  {
    using NumericVariant::NumericVariant;

    KRYS_NODISCARD bool operator==(const HyphenateLimitLines &) const noexcept = default;
  };
}
