#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Specified/NumericVariant.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  // <'max-width'> = none | min-content | max-content | fit-content | stretch | <length-percentage [0,∞]>
  // https://drafts.csswg.org/css-sizing-3/#max-size-properties
  // FIXME: Support contain, fit-content() and calc-size().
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

KRYS_DEFINE_VARIANT_LIKE_CONFORMANCE(krys::web::css::specified::MaximumSize)
