#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/AggregateTuple.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Tuple.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/Number.hpp"
#include "Krystal.Web/CSS/Values/Traits/Parse.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'translate'> = none | <length-percentage> [ <length-percentage> <length>? ]?
  /// @brief In its shortest form: without trailing lengths known to be zero.
  /// @see https://drafts.csswg.org/css-transforms-2/#propdef-translate
  struct Translate : OneOf<keywords::None, LengthPercentage<>,
                           SpaceSeparated<AggregateTuple<LengthPercentage<>, LengthPercentage<>>>,
                           SpaceSeparated<AggregateTuple<LengthPercentage<>, LengthPercentage<>, Length<>>>>
  {
    using OneOf::OneOf;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::Translate>
  {
    KRYS_NODISCARD Maybe<specified::Translate> operator()(TokenRange &, PropertyParserState &,
                                                          const NumberParsingOptions &) noexcept;
  };
}
