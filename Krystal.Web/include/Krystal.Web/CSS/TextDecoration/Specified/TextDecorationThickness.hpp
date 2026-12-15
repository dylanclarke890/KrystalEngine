#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/NumericRange.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/Number.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/NumericVariant.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'text-decoration-thickness'> = auto | from-font | <length-percentage> | <line-width>
  /// @see https://drafts.csswg.org/css-text-decor-4/#propdef-text-decoration-thickness
  // FIXME: Take <line-width>; and support text-decoration-inset.
  struct TextDecorationThickness : NumericVariant<LengthPercentage<All>, keywords::Auto, keywords::FromFont>
  {
    using NumericVariant::NumericVariant;

    KRYS_NODISCARD bool operator==(const TextDecorationThickness &) const noexcept = default;
  };
}
