#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutRect.hpp"

namespace krys::web
{
  class GraphicsContext;
  class HTMLSelectElement;
}

namespace krys::web::css
{
  class ComputedStyle;
}

namespace krys::web::painting
{
  /// @brief Paints the rows of a list box: the backgrounds and text of its options and groups.
  class ListBoxPainter
  {
    GraphicsContext &_context;
    const HTMLSelectElement &_select;
    const css::ComputedStyle &_style;
    const LayoutRect &_contentBox;
    const LayoutRect &_paddingBox;
    LayoutUnit _scrolled;

  public:
    /// @brief For @p select, whose style is @p style, its content box at @p contentBox (which its rows are
    /// as wide as) and its padding box at @p paddingBox (which clips them), scrolled down by @p scrolled.
    ListBoxPainter(GraphicsContext &context, const HTMLSelectElement &select, const css::ComputedStyle &style,
                   const LayoutRect &contentBox, const LayoutRect &paddingBox, LayoutUnit scrolled) noexcept;

    void PaintBackgrounds() const noexcept;

    void PaintText() const noexcept;

    /// @brief The row a focus ring goes around, if @p select can have several apart selected, rather than
    /// around it: the active one, or else its first enabled option's.
    KRYS_NODISCARD Maybe<LayoutRect> FocusedRow() const noexcept;

  private:
    KRYS_NODISCARD LayoutRect RowRect(int32 index) const noexcept;

    /// @brief Whether the selected rows are shown as active: it's focused, in an active window.
    KRYS_NODISCARD bool IsActive() const noexcept;

    /// @brief Calls @p paint with the index of each row any of which shows in the padding box.
    template <typename TFunc>
    void ForEachVisibleRow(TFunc &&paint) const noexcept;
  };
}
