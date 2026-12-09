#pragma once

#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/CounterStyles/Specified/CounterStyleSymbol.hpp"
#include "Krystal.Web/Css/Images/Specified/Image.hpp"
#include "Krystal.Web/Css/Values/Generic/CustomIdentifier.hpp"
#include "Krystal.Web/Css/Values/Modifiers/ParseParts.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"

namespace krys::web::css::specified
{
  // <'negative'> = <symbol> <symbol>?
  // https://drafts.csswg.org/css-counter-styles-3/#descdef-counter-style-negative
  struct CounterStyleNegative
  {
    CounterStyleSymbol Prefix;
    Maybe<CounterStyleSymbol> Suffix;

    KRYS_NODISCARD bool operator==(const CounterStyleNegative &) const noexcept = default;
  };

  template <size_t I>
  KRYS_NODISCARD const auto &get(const CounterStyleNegative &value) noexcept
  {
    if constexpr (!I)
    {
      return value.Prefix;
    }
    else if constexpr (I == 1)
    {
      return value.Suffix;
    }
  }
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::CounterStyleNegative> : ParseParts<specified::CounterStyleNegative>
  {
  };

  template <>
  struct Serialise<specified::CounterStyleNegative> : SerialiseSeparated<ValueSeparator::Space>
  {
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::CounterStyleNegative, 2)
