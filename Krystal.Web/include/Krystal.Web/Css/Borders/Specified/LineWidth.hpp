#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Numbers/Number.hpp"
#include "Krystal.Web/Css/Values/Specified/Numbers/NumericVariant.hpp"

namespace krys::web::css::specified
{
  /// @grammar <line-width> = <length [0,∞]> | thin | medium | thick
  /// @see https://drafts.csswg.org/css-borders-4/#typedef-line-width
  // FIXME: Take `hairline`.
  struct LineWidth : NumericVariant<Length<NonNegative>, keywords::Thin, keywords::Medium, keywords::Thick>
  {
    using NumericVariant::NumericVariant;

    KRYS_NODISCARD bool operator==(const LineWidth &) const noexcept = default;
  };
}
