#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/NumericRange.hpp"
#include "Krystal.Web/Css/Values/Specified/Numbers/Number.hpp"
#include "Krystal.Web/Css/Values/Specified/Numbers/NumericVariant.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'z-index'> = auto | <integer>
  /// @see https://drafts.csswg.org/css2/#propdef-z-index
  struct ZIndex : NumericVariant<Integer<>, keywords::Auto>
  {
    using NumericVariant::NumericVariant;

    KRYS_NODISCARD bool operator==(const ZIndex &) const noexcept = default;
  };
}
