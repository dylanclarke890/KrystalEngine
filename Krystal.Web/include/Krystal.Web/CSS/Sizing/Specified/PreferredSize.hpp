#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/Number.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/NumericVariant.hpp"
#include "Krystal.Web/CSS/Values/Traits/Parse.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'width'> = auto | <box-size>
  /// @grammar <box-size> = <length-percentage [0,∞]> | stretch | min-content | max-content | fit-content
  /// @see https://drafts.csswg.org/css-sizing-3/#propdef-width
  // FIXME: Support css-sizing-4's <box-size> additions: contain, stretch(), fit-content() and calc-size()
  // (with interpolate-size); and its size, min-size and max-size shorthands, frame-sizing and
  // min-intrinsic-sizing.
  struct PreferredSize : NumericVariant<LengthPercentage<NonNegative>, keywords::Auto, keywords::MinContent,
                                        keywords::MaxContent, keywords::FitContent, keywords::Stretch>
  {
    using NumericVariant::NumericVariant;

    KRYS_NODISCARD bool operator==(const PreferredSize &) const noexcept = default;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::PreferredSize>
  {
    KRYS_NODISCARD Maybe<specified::PreferredSize> operator()(TokenRange &, PropertyParserState &,
                                                              const NumberParsingOptions &) noexcept;
  };
}
