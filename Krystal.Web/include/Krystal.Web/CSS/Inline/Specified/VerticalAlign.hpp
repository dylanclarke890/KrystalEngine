#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/NumericRange.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/Number.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/NumericVariant.hpp"
#include "Krystal.Web/CSS/Values/Traits/Internals/VariantLike.hpp"
#include "Krystal.Web/CSS/Values/Traits/Parse.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'vertical-align'> = baseline | sub | super | top | text-top | middle | bottom | text-bottom | <length-percentage>
  /// @see https://drafts.csswg.org/css2/#propdef-vertical-align
  // FIXME: Make it css-inline-3's shorthand, `[ first | last ] || <'alignment-baseline'> ||
  // <'baseline-shift'>`, with baseline-source, `auto | first | last`. `-internal-baseline-middle` is the user
  // agent sheet's only.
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
