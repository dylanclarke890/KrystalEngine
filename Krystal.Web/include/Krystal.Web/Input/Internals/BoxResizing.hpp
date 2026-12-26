#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Maths/Geometry/Point.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutGeometryForward.hpp"

namespace krys::web
{
  class Element;

  /// @brief Whether @p pointInDocument is over the resizer of @p element's box in its box layout: the corner
  /// that dragging resizes it by.
  /// @see https://drafts.csswg.org/css-ui-4/#resize
  KRYS_NODISCARD bool IsOverResizer(const Element &element, PointF pointInDocument) noexcept;

  /// @brief How far @p pointInDocument is from the corner that @p element's resizer is in.
  KRYS_NODISCARD LayoutSize OffsetFromResizeCorner(const Element &element, PointF pointInDocument) noexcept;

  /// @brief Gives @p element the width and height, as `resize` allows, that put the corner its resizer is in
  /// @p offset from @p pointInDocument, and lays it out.
  void ResizeBoxTo(Element &element, PointF pointInDocument, const LayoutSize &offset) noexcept;
}
