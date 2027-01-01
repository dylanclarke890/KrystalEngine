#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"

namespace krys::web
{
  class Position;
}

namespace krys::web::painting
{
  class FragmentPlacement;

  /// @brief The rectangle in the view around the highlight of the selection from @p start to @p end, with
  /// what fills the gaps in it: only what overflow clips leave of it if @p isClipped.
  KRYS_NODISCARD RectF SelectionBoundsIn(const FragmentPlacement &placement, const Position &start,
                                         const Position &end, bool isClipped) noexcept;
}
