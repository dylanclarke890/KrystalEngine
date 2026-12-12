#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/NumericRange.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Specified/NumericVariant.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  // <'vertical-align'> = baseline | sub | super | top | text-top | middle | bottom | text-bottom |
  //                      <length-percentage>
  // https://drafts.csswg.org/css2/#propdef-vertical-align
  struct VerticalAlign
      : NumericVariant<LengthPercentage<>, keywords::Baseline, keywords::Sub, keywords::Super, keywords::Top,
                       keywords::TextTop, keywords::Middle, keywords::Bottom, keywords::TextBottom,
                       keywords::InternalBaselineMiddle>
  {
    using NumericVariant::NumericVariant;

    KRYS_NODISCARD bool operator==(const VerticalAlign &) const noexcept = default;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::VerticalAlign>
  {
    KRYS_NODISCARD Maybe<specified::VerticalAlign> operator()(TokenRange &, PropertyParserState &,
                                                              const NumberParsingOptions &) noexcept;
  };
}

KRYS_DEFINE_VARIANT_LIKE_CONFORMANCE(krys::web::css::specified::VerticalAlign)
