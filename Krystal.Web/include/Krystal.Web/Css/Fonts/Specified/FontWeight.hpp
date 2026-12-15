#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Fonts/Specified/Types/FontWeightNumber.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Numbers/NumericVariant.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'font-weight'> = normal | bold | <number [1,1000]> | bolder | lighter
  /// @see https://drafts.csswg.org/css-fonts-4/#propdef-font-weight
  struct FontWeight : NumericVariant<keywords::Normal, keywords::Bold, keywords::Bolder, keywords::Lighter,
                                     FontWeightNumber>
  {
    using NumericVariant::NumericVariant;

    KRYS_NODISCARD bool operator==(const FontWeight &) const noexcept = default;
  };
}
