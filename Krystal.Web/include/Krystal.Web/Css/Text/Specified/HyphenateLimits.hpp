#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Generic/Range.hpp"
#include "Krystal.Web/Css/Values/Generic/Separated.hpp"
#include "Krystal.Web/Css/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Values/Keywords/ValueId.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Specified/NumericVariant.hpp"
#include <tuple>

namespace krys::web::css::specified
{
  // [ auto | <integer [0,∞]> ]
  using HyphenateLimitEdge = NumericVariant<Integer<NonNegative>, keywords::Auto>;

  // <'hyphenate-limit-chars'> = [ auto | <integer [0,∞]> ]{1,3}
  // https://drafts.csswg.org/css-text-4/#propdef-hyphenate-limit-chars
  using HyphenateLimitChars =
    Variant<HyphenateLimitEdge, SpaceSeparated<std::tuple<HyphenateLimitEdge, HyphenateLimitEdge>>,
            SpaceSeparated<std::tuple<HyphenateLimitEdge, HyphenateLimitEdge, HyphenateLimitEdge>>>;

  // <'hyphenate-limit-lines'> = no-limit | <integer [0,∞]>
  // https://drafts.csswg.org/css-text-4/#propdef-hyphenate-limit-lines
  using HyphenateLimitLines = NumericVariant<Integer<NonNegative>, keywords::NoLimit>;
}

namespace krys::web::css
{
  // Instantiated in HyphenateLimits.cpp.
  extern template struct SpecifiedType<specified::HyphenateLimitChars>;
  extern template struct SpecifiedType<specified::HyphenateLimitLines>;
}
