#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/AggregateTuple.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Tuple.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/NumericRange.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/Number.hpp"
#include "Krystal.Web/CSS/Values/Traits/Parse.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'text-indent'> = <length-percentage> && hanging? && each-line?
  /// @see https://drafts.csswg.org/css-text-3/#propdef-text-indent
  struct TextIndent
      : OneOf<LengthPercentage<All>,
              SpaceSeparated<
                AggregateTuple<LengthPercentage<All>, Maybe<keywords::Hanging>, Maybe<keywords::EachLine>>>>
  {
    using OneOf::OneOf;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::TextIndent>
  {
    KRYS_NODISCARD Maybe<specified::TextIndent> operator()(TokenRange &, PropertyParserState &,
                                                           const NumberParsingOptions &) noexcept;
  };
}
