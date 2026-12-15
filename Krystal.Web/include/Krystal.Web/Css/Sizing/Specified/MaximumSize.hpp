#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Numbers/Number.hpp"
#include "Krystal.Web/Css/Values/Specified/Numbers/NumericVariant.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'max-width'> = none | <box-size>
  /// @see https://drafts.csswg.org/css-sizing-3/#propdef-max-width
  // FIXME: Support css-sizing-4's <box-size> additions: contain, stretch(), fit-content() and calc-size().
  struct MaximumSize : NumericVariant<LengthPercentage<NonNegative>, keywords::None, keywords::MinContent,
                                      keywords::MaxContent, keywords::FitContent, keywords::Stretch>
  {
    using NumericVariant::NumericVariant;

    KRYS_NODISCARD bool operator==(const MaximumSize &) const noexcept = default;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::MaximumSize>
  {
    KRYS_NODISCARD Maybe<specified::MaximumSize> operator()(TokenRange &, PropertyParserState &,
                                                            const NumberParsingOptions &) noexcept;
  };
}
