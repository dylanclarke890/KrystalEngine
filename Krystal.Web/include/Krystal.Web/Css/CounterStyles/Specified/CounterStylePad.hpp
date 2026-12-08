#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/CounterStyles/Specified/CounterStyleSymbol.hpp"
#include "Krystal.Web/Css/Images/Specified/Image.hpp"
#include "Krystal.Web/Css/Values/Generic/CustomIdentifier.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"

namespace krys::web::css::specified
{
  // <'pad'> = <integer [0,∞]> && <symbol>
  // https://drafts.csswg.org/css-counter-styles-3/#descdef-counter-style-pad
  struct CounterStylePad
  {
    Integer<NonNegative> MinimumLength;
    CounterStyleSymbol Symbol;

    KRYS_NODISCARD bool operator==(const CounterStylePad &) const noexcept = default;
  };

  template <size_t I>
  KRYS_NODISCARD const auto &get(const CounterStylePad &value) noexcept
  {
    if constexpr (!I)
    {
      return value.MinimumLength;
    }
    else if constexpr (I == 1)
    {
      return value.Symbol;
    }
  }
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::CounterStylePad>
  {
    KRYS_NODISCARD Maybe<specified::CounterStylePad> operator()(TokenRange &, PropertyParserState &,
                                                                const NumberParsingOptions &) noexcept;
  };

  template <>
  struct Serialise<specified::CounterStylePad> : SerialiseSeparated<ValueSeparator::Space>
  {
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::CounterStylePad, 2)
