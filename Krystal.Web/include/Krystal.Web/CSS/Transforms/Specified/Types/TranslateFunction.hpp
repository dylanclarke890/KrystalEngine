#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/AggregateTuple.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Tuple.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/CSS/Values/Specified/Function.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/Number.hpp"
#include "Krystal.Web/CSS/Values/Traits/Parse.hpp"

namespace krys::web::css::specified
{
  // translate( <length-percentage> , <length-percentage>? ), the second left out when it's known to be zero
  struct TranslateFunction
      : Function<keywords::Translate,
                 CommaSeparated<AggregateTuple<LengthPercentage<>, Maybe<LengthPercentage<>>>>>
  {
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::TranslateFunction>
  {
    KRYS_NODISCARD Maybe<specified::TranslateFunction> operator()(TokenRange &, PropertyParserState &,
                                                                  const NumberParsingOptions &) noexcept;
  };
}
