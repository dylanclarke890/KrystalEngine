#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Containers/Span.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"
#include "Krystal.Web/Graphics/DisplayLists/DisplayListItem.hpp"

namespace krys::web::display_list
{
  /// @brief How far some items of a display list, which draw and leave the state as it was, reach: one that
  /// draws, or a save or transparency layer with all that's in it up to where it ends.
  struct Reach
  {
    /// @brief The first of them, and what's after the last.
    uint32 First;
    uint32 End;

    /// @brief A rectangle around all that they draw, in the coordinates that the list is drawn in.
    RectF Bounds;
  };

  /// @brief How far what's in @p items reaches, in order of the first items: a group before what's in it.
  /// Those that may draw anywhere are left out, and all of them are if the list doesn't keep to its
  /// coordinates.
  KRYS_NODISCARD List<Reach> FindReaches(Span<const Item> items) noexcept;
}
