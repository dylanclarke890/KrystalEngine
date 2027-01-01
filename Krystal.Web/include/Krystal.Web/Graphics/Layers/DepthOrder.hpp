#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Containers/Span.hpp"
#include "Krystal.Maths/Geometry/Point.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"
#include "Krystal.Maths/Geometry/Size.hpp"
#include "Krystal.Maths/Geometry/TransformationMatrix.hpp"

namespace krys::web
{
  /// @brief Something flat in a 3D rendering context.
  struct PlaneInSpace
  {
    TransformationMatrix ToView;
    /// @brief How much of its plane it takes up.
    RectF Bounds;
  };

  /// @brief A line in the view that a plane is cut along, where another goes through it.
  struct PlaneCut
  {
    PointF Through;
    SizeF Along;
    /// @brief Whether what's kept is on its left, looking along it with y down, rather than its right.
    bool IsLeft {false};
  };

  /// @brief What's drawn of a plane at once.
  struct PlanePart
  {
    /// @brief Which of the planes it's of.
    size_t Plane {0};
    /// @brief What it's cut along, all of it if there's none. A cut's sides are different parts.
    SmallList<PlaneCut, 2> Cuts;
  };

  /// @brief The parts of @p planes that are seen, from the furthest from the viewer to the nearest. Those
  /// that go through each other are cut where they do, and those that are as near are in the order they're
  /// given in.
  /// @see https://drafts.csswg.org/css-transforms-2/#3d-rendering-contexts
  KRYS_NODISCARD List<PlanePart> OrderByDepth(Span<const PlaneInSpace> planes) noexcept;
}
