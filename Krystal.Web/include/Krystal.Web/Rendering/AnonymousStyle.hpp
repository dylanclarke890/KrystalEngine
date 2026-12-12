#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/Css/Display/Computed/Display.hpp"

namespace krys::web::css
{
  class ComputedStyle;
}

namespace krys::web
{
  /// @brief The style of an anonymous box with @p display in a box with @p parentStyle: the inherited
  /// properties and `unicode-bidi` from the parent, and the initial values of the rest.
  KRYS_NODISCARD css::ComputedStyle CreateAnonymousStyleWithDisplay(const css::ComputedStyle &parentStyle,
                                                                    css::computed::Display display) noexcept;

  /// @brief The style of the content a `::before` or `::after` with @p pseudoStyle generates.
  KRYS_NODISCARD css::ComputedStyle
    CreateStyleInheritingFromPseudoStyle(const css::ComputedStyle &pseudoStyle) noexcept;
}
