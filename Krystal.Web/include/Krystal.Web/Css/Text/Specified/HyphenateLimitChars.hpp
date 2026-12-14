#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Tuple.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/NumericRange.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Specified/NumericVariant.hpp"

namespace krys::web::css::specified
{
  // [ auto | <integer [0,∞]> ]
  struct HyphenateLimitEdge : NumericVariant<Integer<NonNegative>, keywords::Auto>
  {
    using NumericVariant::NumericVariant;

    KRYS_NODISCARD bool operator==(const HyphenateLimitEdge &) const noexcept = default;
  };

  // <'hyphenate-limit-chars'> = [ auto | <integer [0,∞]> ]{1,3}
  // https://drafts.csswg.org/css-text-4/#propdef-hyphenate-limit-chars
  /// @brief The longest is first, as it starts with the others.
  using HyphenateLimitChars =
    Variant<SpaceSeparated<Tuple<HyphenateLimitEdge, HyphenateLimitEdge, HyphenateLimitEdge>>,
            SpaceSeparated<Tuple<HyphenateLimitEdge, HyphenateLimitEdge>>, HyphenateLimitEdge>;
}
