#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/CSS2/Computed/ZIndex.hpp"

namespace krys::web::css
{
  class ComputedStyle;
}

namespace krys::web::css::used
{
  /// @brief The used `z-index` a style starts with, before the style adjuster works it out.
  KRYS_NODISCARD constexpr computed::ZIndex InitialZIndex() noexcept
  {
    return keywords::Auto {};
  }

  /// @brief Whether a property of the box other than `z-index` makes it a stacking context.
  KRYS_NODISCARD bool HasStackingContextProperty(const ComputedStyle &style) noexcept;

  /// @brief The used `z-index`: `auto` where it doesn't apply, and 0 in place of `auto` on a stacking
  /// context, which is painted with the positioned boxes.
  /// @param isRootOrTopLayer Whether the box is the document element's, or in the top layer.
  /// @see https://drafts.csswg.org/css2/#propdef-z-index
  KRYS_NODISCARD computed::ZIndex ZIndex(const ComputedStyle &style, const ComputedStyle &parentBoxStyle,
                                         bool isRootOrTopLayer) noexcept;
}
