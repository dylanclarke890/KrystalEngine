#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/CSS2/Computed/ZIndex.hpp"

namespace krys::web::css
{
  class ComputedStyle;
}

namespace krys::web::css::used
{
  /// @brief The used `z-index` a style starts with, before `AdjustComputedStyle` works it out.
  KRYS_NODISCARD constexpr computed::ZIndex InitialZIndex() noexcept
  {
    return keywords::Auto {};
  }

  /// @brief Whether a property of the box other than `z-index` makes it a stacking context.
  KRYS_NODISCARD bool HasStackingContextProperty(const ComputedStyle &style) noexcept;

  /// @brief The used `z-index`: `auto` where it doesn't apply, and 0 in place of `auto` on a stacking
  /// context, which is painted with the positioned boxes.
  /// @param isFlexOrGridItem Whether `z-index` applies without the box being positioned.
  /// @param isStackingContext Whether the box is a stacking context whatever its style says.
  /// @see https://drafts.csswg.org/css2/#propdef-z-index
  KRYS_NODISCARD computed::ZIndex ZIndex(const ComputedStyle &style, bool isFlexOrGridItem,
                                         bool isStackingContext) noexcept;
}
