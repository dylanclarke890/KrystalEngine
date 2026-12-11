#pragma once

#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle.hpp"

#include "Krystal.Web/Css/Properties/Computed/InitialValues.hpp"

namespace krys::web::css
{
  constexpr computed::ZIndex ComputedStyle::InitialUsedZIndex() noexcept
  {
    return keywords::Auto {};
  }
}
