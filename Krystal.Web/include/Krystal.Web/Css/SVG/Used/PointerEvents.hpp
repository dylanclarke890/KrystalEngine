#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/Css/SVG/Computed/PointerEvents.hpp"

namespace krys::web
{
  class RenderStyle;
}

namespace krys::web::css::used
{
  /// @brief The used `pointer-events`: `none` for an inert element.
  KRYS_NODISCARD computed::PointerEvents PointerEvents(const RenderStyle &style) noexcept;
}
