#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Images/Specified/Image.hpp"
#include "Krystal.Web/Css/Values/Generic/CustomIdentifier.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/Sequence.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"

namespace krys::web::css::specified
{
  // <integer> | infinite
  using CounterStyleRangeBound = Variant<keywords::Infinite, Integer<>>;

  // [ <integer> | infinite ]{2}
  struct CounterStyleRange : Sequence<CounterStyleRangeBound, CounterStyleRangeBound>
  {
    using Sequence::Sequence;

    KRYS_NODISCARD const CounterStyleRangeBound &Lower() const noexcept
    {
      return Get<0>();
    }

    KRYS_NODISCARD const CounterStyleRangeBound &Upper() const noexcept
    {
      return Get<1>();
    }
  };

  // <'range'> = [ [ <integer> | infinite ]{2} ]# | auto
  // https://drafts.csswg.org/css-counter-styles-3/#counter-style-range
  struct CounterStyleRangeDescriptor : OneOf<keywords::Auto, CommaSeparated<SmallList<CounterStyleRange, 0>>>
  {
    using OneOf::OneOf;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::CounterStyleRange>
  {
    KRYS_NODISCARD Maybe<specified::CounterStyleRange> operator()(TokenRange &, PropertyParserState &,
                                                                  const NumberParsingOptions &) noexcept;
  };
}
