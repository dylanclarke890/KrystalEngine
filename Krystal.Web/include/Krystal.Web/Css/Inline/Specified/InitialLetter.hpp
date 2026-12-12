#pragma once

#include "Krystal.Core/Containers/Array.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Coalescing.hpp"
#include "Krystal.Web/Css/Values/Modifiers/ParseParts.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  // <'initial-letter'> = normal | <number [0,∞]>{1,2}
  // https://drafts.csswg.org/css-inline-3/#propdef-initial-letter
  /// @brief `normal`, or the letter's size in lines and how many it sinks (its size when left out).
  struct InitialLetter
  {
    Variant<keywords::Normal, SpaceSeparated<Coalescing<Array<Number<NonNegative>, 2>>>> Value;

    KRYS_NODISCARD bool operator==(const InitialLetter &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(InitialLetter, Value);
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::InitialLetter> : ParseParts<specified::InitialLetter>
  {
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::InitialLetter);
