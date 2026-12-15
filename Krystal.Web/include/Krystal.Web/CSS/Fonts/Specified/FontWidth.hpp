#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/Number.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/NumericVariant.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'font-width'> = normal | <percentage [0,∞]> | ultra-condensed | extra-condensed | condensed | semi-condensed | semi-expanded | expanded | extra-expanded | ultra-expanded
  /// @see https://drafts.csswg.org/css-fonts-4/#propdef-font-width
  struct FontWidth : NumericVariant<keywords::Normal, keywords::UltraCondensed, keywords::ExtraCondensed,
                                    keywords::Condensed, keywords::SemiCondensed, keywords::SemiExpanded,
                                    keywords::Expanded, keywords::ExtraExpanded, keywords::UltraExpanded,
                                    Percentage<NonNegative>>
  {
    using NumericVariant::NumericVariant;

    KRYS_NODISCARD bool operator==(const FontWidth &) const noexcept = default;
  };
}
