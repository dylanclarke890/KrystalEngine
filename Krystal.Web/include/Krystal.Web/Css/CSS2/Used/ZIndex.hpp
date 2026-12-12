#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/Css/CSS2/Computed/ZIndex.hpp"

namespace krys::web::css::used
{
  /// @brief The used `z-index` a style starts with, before the style adjuster works it out.
  KRYS_NODISCARD constexpr computed::ZIndex InitialZIndex() noexcept
  {
    return keywords::Auto {};
  }
}
