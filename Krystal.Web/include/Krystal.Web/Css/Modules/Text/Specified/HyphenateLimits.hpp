#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/Aggregates.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/ValueId.hpp"
#include "Krystal.Web/Css/Modules/Values/Range.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypes.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/PrimitiveNumericOrKeyword.hpp"

namespace krys::web::css::specified
{
  // [ auto | <integer [0,∞]> ]
  using HyphenateLimitEdge = PrimitiveNumericOrKeyword<Integer<NonNegative, short>, keywords::Auto>;

  // <'hyphenate-limit-chars'> = [ auto | <integer [0,∞]> ]{1,3}
  // https://drafts.csswg.org/css-text-4/#propdef-hyphenate-limit-chars
  using HyphenateLimitChars =
    Variant<HyphenateLimitEdge, SpaceSeparatedTuple<HyphenateLimitEdge, HyphenateLimitEdge>,
            SpaceSeparatedTuple<HyphenateLimitEdge, HyphenateLimitEdge, HyphenateLimitEdge>>;

  // <'hyphenate-limit-lines'> = no-limit | <integer [0,∞]>
  // https://drafts.csswg.org/css-text-4/#propdef-hyphenate-limit-lines
  using HyphenateLimitLines = PrimitiveNumericOrKeyword<Integer<NonNegative, short>, keywords::NoLimit>;
}

namespace krys::web::css
{
  // Instantiated in HyphenateLimits.cpp.
  extern template struct SpecifiedType<specified::HyphenateLimitChars>;
  extern template struct SpecifiedType<specified::HyphenateLimitLines>;
}
