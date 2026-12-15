#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/NumericVariant.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'perspective'> = none | <length [0,∞]>
  /// @see https://drafts.csswg.org/css-transforms-2/#propdef-perspective
  struct Perspective : NumericVariant<Length<NonNegative>, keywords::None>
  {
    using NumericVariant::NumericVariant;

    KRYS_NODISCARD bool operator==(const Perspective &) const noexcept = default;
  };
}
