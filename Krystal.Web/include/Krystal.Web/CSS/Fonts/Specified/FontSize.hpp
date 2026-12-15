#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/Number.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/NumericVariant.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'font-size'> = <absolute-size> | <relative-size> | <length-percentage [0,∞]> | math
  /// @brief With the user agent's own `-internal-ruby-text`.
  /// @see https://drafts.csswg.org/css-fonts-4/#propdef-font-size
  struct FontSize : NumericVariant<keywords::XxSmall, keywords::XSmall, keywords::Small, keywords::Medium,
                                   keywords::Large, keywords::XLarge, keywords::XxLarge, keywords::XxxLarge,
                                   keywords::Larger, keywords::Smaller, keywords::Math,
                                   keywords::InternalRubyText, LengthPercentage<NonNegative>>
  {
    using NumericVariant::NumericVariant;

    KRYS_NODISCARD bool operator==(const FontSize &) const noexcept = default;
  };
}
