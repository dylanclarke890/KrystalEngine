#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/Number.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/NumericVariant.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'flex-basis'> = content | <'width'>
  /// @see https://drafts.csswg.org/css-flexbox-1/#propdef-flex-basis
  // FIXME: Take what <'width'> lacks, as PreferredSize notes: contain, fit-content() and calc-size().
  struct FlexBasis
      : NumericVariant<LengthPercentage<NonNegative>, keywords::Content, keywords::Auto, keywords::MinContent,
                       keywords::MaxContent, keywords::FitContent, keywords::Stretch>
  {
    using NumericVariant::NumericVariant;

    KRYS_NODISCARD bool operator==(const FlexBasis &) const noexcept = default;
  };
}
