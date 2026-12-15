#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/CounterStyles/Specified/Types/CounterStyleRangeBound.hpp"
#include "Krystal.Web/Css/Values/Specified/Pair.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"

namespace krys::web::css::specified
{
  /// @grammar [ <integer> | infinite ]{2}
  /// @see https://drafts.csswg.org/css-counter-styles-3/#descdef-counter-style-range
  struct CounterStyleRange : Pair<CounterStyleRangeBound>
  {
    using Pair::Pair;

    KRYS_NODISCARD const CounterStyleRangeBound &Lower() const noexcept
    {
      return Get<0>();
    }

    KRYS_NODISCARD const CounterStyleRangeBound &Upper() const noexcept
    {
      return Get<1>();
    }
  };
}

namespace krys::web::css::traits
{
  /// @brief As its bounds, the lower of which can't be higher than the upper.
  template <>
  struct Parse<specified::CounterStyleRange>
  {
    KRYS_NODISCARD Maybe<specified::CounterStyleRange> operator()(TokenRange &, PropertyParserState &,
                                                                  const NumberParsingOptions &) noexcept;
  };
}
