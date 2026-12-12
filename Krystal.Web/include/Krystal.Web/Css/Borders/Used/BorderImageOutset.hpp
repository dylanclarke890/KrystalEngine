#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/Graphics/Geometry/BoxExtents.hpp"

namespace krys::web
{
  class RenderStyle;
}

namespace krys::web::css::used
{
  /// @brief How far a border image reaches beyond each side of the border box.
  KRYS_NODISCARD LayoutBoxExtent BorderImageOutsets(const RenderStyle &style) noexcept;

  /// @brief How far a mask border reaches beyond each side of the border box.
  KRYS_NODISCARD LayoutBoxExtent MaskBorderOutsets(const RenderStyle &style) noexcept;
}
