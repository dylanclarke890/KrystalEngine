#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/Graphics/Geometry/BoxExtents.hpp"

namespace krys::web::css
{
  class ComputedStyle;
}

namespace krys::web::css::computed
{
  struct BorderImage;
  struct MaskBorder;
}

namespace krys::web::css::used
{
  /// @brief How far a border image reaches beyond each side of the border box.
  KRYS_NODISCARD LayoutBoxExtent BorderImageOutsets(const ComputedStyle &style) noexcept;

  /// @brief How far a mask border reaches beyond each side of the border box.
  KRYS_NODISCARD LayoutBoxExtent MaskBorderOutsets(const ComputedStyle &style) noexcept;

  /// @brief How far @p image, drawn with the style's border widths, reaches beyond each side of the border
  /// box.
  KRYS_NODISCARD LayoutBoxExtent ImageOutsets(const ComputedStyle &style,
                                              const computed::BorderImage &image) noexcept;

  KRYS_NODISCARD LayoutBoxExtent ImageOutsets(const ComputedStyle &style,
                                              const computed::MaskBorder &image) noexcept;
}
