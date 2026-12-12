#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Images/Specified/Image.hpp"
#include "Krystal.Web/Css/Values/Generic/CustomIdentifier.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/ParseParts.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"

namespace krys::web::css::specified
{
  // <integer> | infinite
  using CounterStyleRangeBound = Variant<keywords::Infinite, Integer<>>;

  // [ <integer> | infinite ]{2}
  struct CounterStyleRange
  {
    CounterStyleRangeBound Lower;
    CounterStyleRangeBound Upper;

    KRYS_NODISCARD bool operator==(const CounterStyleRange &) const noexcept = default;
  };

  template <size_t I>
  KRYS_NODISCARD const auto &get(const CounterStyleRange &value) noexcept
  {
    if constexpr (!I)
    {
      return value.Lower;
    }
    else if constexpr (I == 1)
    {
      return value.Upper;
    }
  }

  // <'range'> = [ [ <integer> | infinite ]{2} ]# | auto
  // https://drafts.csswg.org/css-counter-styles-3/#counter-style-range
  struct CounterStyleRangeDescriptor
  {
    Variant<keywords::Auto, CommaSeparated<SmallList<CounterStyleRange, 0>>> Value;

    KRYS_NODISCARD bool operator==(const CounterStyleRangeDescriptor &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(CounterStyleRangeDescriptor, Value);
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::CounterStyleRange>
  {
    KRYS_NODISCARD Maybe<specified::CounterStyleRange> operator()(TokenRange &, PropertyParserState &,
                                                                  const NumberParsingOptions &) noexcept;
  };

  template <>
  struct Parse<specified::CounterStyleRangeDescriptor> : ParseParts<specified::CounterStyleRangeDescriptor>
  {
  };

  template <>
  struct Serialise<specified::CounterStyleRange> : SerialiseSeparated<ValueSeparator::Space>
  {
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::CounterStyleRange, 2)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::CounterStyleRangeDescriptor);
