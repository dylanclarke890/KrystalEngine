#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/NumericRange.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Specified/NumericVariant.hpp"

namespace krys::web::css::specified
{
  // <line-width> = <length [0,∞]> | thin | medium | thick
  // https://drafts.csswg.org/css-backgrounds/#typedef-line-width
  struct LineWidth : NumericVariant<Length<NonNegative>, keywords::Thin, keywords::Medium, keywords::Thick>
  {
    using NumericVariant::NumericVariant;

    KRYS_NODISCARD bool operator==(const LineWidth &) const noexcept = default;
  };
}
