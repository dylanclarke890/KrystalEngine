#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"
#include "Krystal.Maths/Geometry/Size.hpp"

namespace krys::web
{
  /// @brief Where a filter applies: the box it's relative to, the region it draws into, and its scale.
  struct FilterGeometry
  {
    RectF ReferenceBox;
    RectF FilterRegion;
    SizeF Scale;

    /// @brief What shows of the result, which is all that needs drawing.
    RectF VisibleRect {RectF::InfiniteRect()};

    KRYS_NODISCARD bool operator==(const FilterGeometry &) const noexcept = default;
  };
}
