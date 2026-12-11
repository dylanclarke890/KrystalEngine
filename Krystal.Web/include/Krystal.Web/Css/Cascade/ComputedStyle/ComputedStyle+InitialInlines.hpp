#pragma once

#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle.hpp"

#define KRYS_COMPUTED_STYLE_PROPERTIES_INITIAL_INLINES_INCLUDE_TRAP 1
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyleProperties+InitialInlines.hpp"
#undef KRYS_COMPUTED_STYLE_PROPERTIES_INITIAL_INLINES_INCLUDE_TRAP

namespace krys::web::css
{
  constexpr computed::ZIndex ComputedStyle::InitialUsedZIndex() noexcept
  {
    return keywords::Auto {};
  }
}
