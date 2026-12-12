#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/Css/SVG/Computed/PointerEvents.hpp"

namespace krys::web::css
{
  class ComputedStyle;
}

namespace krys::web::css::used
{
  /// @brief The used `pointer-events`: `none` for an inert element.
  KRYS_NODISCARD computed::PointerEvents PointerEvents(const ComputedStyle &style) noexcept;
}
