#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutRect.hpp"

namespace krys::web::layout
{
  struct BoxFragment;
}

namespace krys::web::painting
{
  /// @brief Where a scroll container's scrollbars are, the corner between them and its resizer, along the
  /// inside of its borders: empty for those it hasn't got.
  struct FragmentScrollbarRects
  {
    /// @brief What they're in: its padding box with its scrollbars, which may not have room for them.
    RectI Inside;

    RectI Horizontal;

    RectI Vertical;

    RectI Corner;

    RectI Resizer;
  };

  /// @brief Finds those of @p fragment with its border box at @p borderBox. A list box's have no resizer.
  /// @see https://drafts.csswg.org/css-overflow-3/#scrollbar-layout
  KRYS_NODISCARD FragmentScrollbarRects FragmentScrollbarRectsOf(const layout::BoxFragment &fragment,
                                                                 const LayoutRect &borderBox,
                                                                 bool isListBox = false) noexcept;
}
