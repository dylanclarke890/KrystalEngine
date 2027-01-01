#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/BoxLayout/Fragments/BoxFragment.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutBox.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContext.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutPoint.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutRect.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutUnit.hpp"
#include "Krystal.Web/Painting/FragmentPaintScope.hpp"

namespace krys::web::painting
{
  /// @brief Whether @p box is @p inlineBox or in it.
  KRYS_NODISCARD bool IsInInlineBox(const layout::Box &box, const layout::Box &inlineBox) noexcept;

  /// @brief Whether a text box's emphasis marks, which @p style gives it, go above it rather than below, or
  /// nothing if it has none.
  /// @see https://drafts.csswg.org/css-text-decor-4/#text-emphasis-position-property
  KRYS_NODISCARD Maybe<bool> FragmentEmphasisMarkIsAbove(const css::ComputedStyle &style) noexcept;

  /// @brief How far along the block axis a highlight's background reaches on @p line, one of
  /// @p fragment's: from its content's top to its bottom, its line-over edge out to the line next to it on
  /// that side, as the render tree's line selection has it; but not across a column break, which the
  /// render tree's columns leave out, painting only the lines in each.
  KRYS_NODISCARD Pair<LayoutUnit, LayoutUnit>
    FragmentLineHighlightExtent(const layout::BoxFragment &fragment,
                                const layout::LineFragment &line) noexcept;

  /// @brief Paints @p item, a text fragment on @p line of @p fragment (which is at @p offset), at @p rect:
  /// its text with its shadows, strokes and emphasis marks, the underlines and overlines of its decorating
  /// boxes under it and its line-through over it, as the render tree's text box painter does.
  /// @see https://drafts.csswg.org/css-text-decor-4/
  void PaintDecoratedFragmentText(GraphicsContext &context, const layout::BoxFragment &fragment,
                                  const layout::LineFragment &line, const layout::InlineFragment &item,
                                  const RectF &rect, const FragmentPaintScope &scope,
                                  float deviceScaleFactor) noexcept;

  /// @brief Paints the ellipsis `text-overflow` put at the end of @p line, of @p fragment (which is at
  /// @p offset), in the line's style, with its first text shadow, over the selection's background where the
  /// selection covers it, as the render tree's ellipsis painter does.
  void PaintFragmentEllipsis(GraphicsContext &context, const layout::BoxFragment &fragment,
                             const layout::LineFragment &line, LayoutPoint offset,
                             const FragmentPaintScope &scope, float deviceScaleFactor) noexcept;
}
