#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutPoint.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutRect.hpp"

namespace krys::web
{
  class Element;
  class HTMLSelectElement;
}

namespace krys::web::painting
{
  class FragmentPlacement;

  /// @brief The rows a list box shows its options and groups in, where they're scrolled to: they generate no
  /// boxes. Places are from the top left of its border box.
  class ListBoxRows
  {
  private:
    const HTMLSelectElement &_select;
    LayoutRect _contentBox;
    LayoutRect _clientBox;
    LayoutUnit _rowHeight;
    int32 _scrolled;

  public:
    /// @brief @p select's, or null if it isn't a list box with a box in @p placement.
    KRYS_NODISCARD static Maybe<ListBoxRows> Of(const FragmentPlacement &placement,
                                                const HTMLSelectElement &select) noexcept;

    KRYS_NODISCARD int32 Count() const noexcept;

    /// @brief How high each is, with the space after it.
    KRYS_NODISCARD LayoutUnit RowHeight() const noexcept
    {
      return _rowHeight;
    }

    KRYS_NODISCARD LayoutRect RectOf(int32 index) const noexcept;

    /// @brief Where @p item is, an option, or a group with the options in it. It's null if it's not in the
    /// list box.
    KRYS_NODISCARD Maybe<LayoutRect> RectOf(const Element &item) const noexcept;

    /// @brief The index of the one at @p point, or -1 if there's none.
    KRYS_NODISCARD int32 IndexAt(LayoutPoint point) const noexcept;

    /// @brief The index of the first one that's all in view.
    KRYS_NODISCARD int32 FirstInView() const noexcept
    {
      return FirstInView(_scrolled);
    }

    /// @brief The index after that of the last one that's all in view.
    KRYS_NODISCARD int32 EndInView() const noexcept;

    /// @brief How many fit in view at once, at least one.
    KRYS_NODISCARD int32 CountInView() const noexcept;

    /// @brief How far to scroll to bring the one at @p index into view, from being scrolled by @p scrolled:
    /// to its start if it's before what's in view, or else to its end. It's null if it's in view already, or
    /// there isn't one.
    KRYS_NODISCARD Maybe<int32> PositionRevealing(int32 index, int32 scrolled) const noexcept;

  private:
    ListBoxRows(const HTMLSelectElement &select, const LayoutRect &contentBox, const LayoutRect &clientBox,
                LayoutUnit rowHeight) noexcept;

    KRYS_NODISCARD int32 FirstInView(int32 scrolled) const noexcept;
  };
}
