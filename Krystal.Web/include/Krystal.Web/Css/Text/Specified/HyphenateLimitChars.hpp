#pragma once

#include "Krystal.Core/Types/Tuple.hpp"
#include "Krystal.Web/Css/Text/Specified/Types/HyphenateLimitEdge.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'hyphenate-limit-chars'> = [ auto | <integer [0,∞]> ]{1,3}
  /// @see https://drafts.csswg.org/css-text-4/#propdef-hyphenate-limit-chars
  // FIXME: Support css-text-4's hyphenate-limit-zone and hyphenate-limit-last.
  /// @brief The longest is first, as it starts with the others.
  struct HyphenateLimitChars
      : OneOf<SpaceSeparated<Tuple<HyphenateLimitEdge, HyphenateLimitEdge, HyphenateLimitEdge>>,
              SpaceSeparated<Tuple<HyphenateLimitEdge, HyphenateLimitEdge>>, HyphenateLimitEdge>
  {
    using OneOf::OneOf;
  };
}
