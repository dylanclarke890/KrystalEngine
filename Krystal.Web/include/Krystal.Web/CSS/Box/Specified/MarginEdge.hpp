#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/Number.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/NumericVariant.hpp"
#include "Krystal.Web/CSS/Values/Traits/Parse.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'margin-top'> = <length-percentage> | auto
  /// @see https://drafts.csswg.org/css-box-4/#margin-physical
  struct MarginEdge : NumericVariant<LengthPercentage<All>, keywords::Auto>
  {
    using NumericVariant::NumericVariant;

    KRYS_NODISCARD bool operator==(const MarginEdge &) const noexcept = default;
  };
}

namespace krys::web::css::traits
{
  /// @brief As `NumericVariant`'s, with `anchor-size()` allowed, as css-anchor-position allows it in margins.
  template <>
  struct Parse<specified::MarginEdge>
  {
    KRYS_NODISCARD Maybe<specified::MarginEdge> operator()(TokenRange &, PropertyParserState &,
                                                           const NumberParsingOptions &) noexcept;
  };
}
