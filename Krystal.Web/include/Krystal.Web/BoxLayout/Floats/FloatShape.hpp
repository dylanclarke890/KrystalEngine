#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutSize.hpp"
#include "Krystal.Web/Graphics/Geometry/RectEdges.hpp"
#include "Krystal.Web/Rendering/Shapes/LayoutShape.hpp"
#include "Krystal.Web/Text/WritingMode.hpp"

namespace krys::web::css
{
  class ComputedStyle;
}

namespace krys::web::layout
{
  /// @brief The physical size of a float's border box and the edges around and in it.
  struct FloatShapeBox
  {
    LayoutSize BorderBox;
    RectEdges<LayoutUnit> Margin;
    RectEdges<LayoutUnit> Border;
    RectEdges<LayoutUnit> Padding;
  };

  /// @brief The shape that the `shape-outside` of a float with @p style has content flow around, in the
  /// logical coordinates of the flow it's in, in writing mode @p flowWritingMode, from its border box's
  /// corner there; or null if it has none. Percentages in its `shape-margin` are of @p containingBlockWidth.
  /// @see https://drafts.csswg.org/css-shapes-1/#shape-outside-property
  KRYS_NODISCARD RefPtr<const LayoutShape> MakeFloatShape(const css::ComputedStyle &style,
                                                          const FloatShapeBox &box,
                                                          WritingMode flowWritingMode,
                                                          LayoutUnit containingBlockWidth) noexcept;
}
