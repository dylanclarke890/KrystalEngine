#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Maths/Geometry/Point.hpp"
#include "Krystal.Web/Editing/Selection/VisiblePosition.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutPoint.hpp"

namespace krys::web
{
  class HitTestResult;
  class Node;
}

namespace krys::web::layout
{
  class Box;
  struct BoxFragment;
}

namespace krys::web::painting
{
  class FragmentPlacement;
}

namespace krys::web
{
  /// @brief The position in @p node, or beside it, that's closest to @p result's point: where a caret goes
  /// when it's clicked. It's null if @p node isn't rendered.
  KRYS_NODISCARD VisiblePosition PositionAtPoint(const Node &node, const HitTestResult &result) noexcept;

  /// @brief The same at @p pointInDocument, from the top left of the document, which is @p localPoint from
  /// @p node 's renderer.
  // FIXME: The local point goes with the render tree.
  KRYS_NODISCARD VisiblePosition PositionAtPoint(const Node &node, PointF pointInDocument,
                                                 const LayoutPoint &localPoint) noexcept;

  /// @brief The position in @p box, which has a fragment in @p container, or beside it, that's closest to
  /// @p point from the container's border box's top left, once it's scrolled.
  KRYS_NODISCARD VisiblePosition PositionInChildAt(const painting::FragmentPlacement &placement,
                                                   const layout::BoxFragment &container,
                                                   const layout::Box &box, LayoutPoint point) noexcept;
}
