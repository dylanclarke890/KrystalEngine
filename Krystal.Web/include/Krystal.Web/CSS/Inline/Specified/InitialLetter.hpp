#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Coalescing.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/Number.hpp"
#include "Krystal.Web/CSS/Values/Specified/Pair.hpp"
#include "Krystal.Web/CSS/Values/Traits/Internals/VariantLike.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'initial-letter'> = normal | <number [0,∞]>{1,2}
  /// @see https://drafts.csswg.org/css-inline-3/#propdef-initial-letter
  // FIXME: Follow css-inline-3's `normal | <number [1,∞]> <integer [1,∞]> | <number [1,∞]> && [ drop | raise
  // ]?`; and support initial-letter-align and initial-letter-wrap.
  /// @brief `normal`, or the letter's size in lines and how many it sinks (its size when left out).
  struct InitialLetter : OneOf<keywords::Normal, SpaceSeparated<Coalescing<Pair<Number<NonNegative>>>>>
  {
    using OneOf::OneOf;
  };
}
