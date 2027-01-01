#pragma once

#include "Krystal.Core/Types/Func.hpp"
#include "Krystal.Web/BoxLayout/Fragments/BoxFragment.hpp"
#include "Krystal.Web/BoxLayout/Inline/TextChunkStarts.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutGeometryForward.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutUnit.hpp"

namespace krys::web::layout
{
  class Box;
  class BoxTree;
  class InitialContainingBlock;

  class ElementBox;

  /// @brief Lays out @p tree in a viewport of @p viewportSize, producing its fragment tree: the initial
  /// containing block's fragment, the viewport less its scrollbars.
  /// @note Block, inline and table layout, in `horizontal-tb`. Sticky boxes are where they'd be in flow:
  /// ApplyStickyPositions moves them for how far things are scrolled.
  /// The viewport has scrollbars for the document at @p pageScale.
  /// @see https://www.w3.org/TR/CSS2/visudet.html
  KRYS_NODISCARD BoxFragment LayoutBoxTree(const BoxTree &tree, LayoutSize viewportSize,
                                           float pageScale = 1) noexcept;

  /// @brief How wide the border box of @p box, in @p tree, is with none of its lines wrapping.
  /// @see https://drafts.csswg.org/css-sizing-3/#max-content-inline-size
  KRYS_NODISCARD LayoutUnit MaxContentWidthOf(const BoxTree &tree, const ElementBox &box) noexcept;

  /// @brief Lays out what's in @p root, the initial containing block of a `<foreignObject>` in @p tree, which
  /// is @p size in size, but for the content of the `<svg>`s in it.
  /// @param viewportSize The size of the document's initial containing block, which limits its orthogonal
  /// flows.
  /// @see https://svgwg.org/svg2-draft/embedded.html#ForeignObjectElement
  KRYS_NODISCARD BoxFragment LayoutForeignContent(const BoxTree &tree, const InitialContainingBlock &root,
                                                  LayoutSize size, LayoutSize viewportSize) noexcept;

  /// @brief Lays out the lines of a `<text>` in @p tree, whose block box is in @p root, @p inlineSize long.
  /// @param chunkStarts Where text chunks start: text in one isn't shaped or reordered with what's in others.
  /// @see https://svgwg.org/svg2-draft/text.html#TextLayoutAlgorithm
  KRYS_NODISCARD BoxFragment LayoutSVGTextLines(const BoxTree &tree, const InitialContainingBlock &root,
                                                LayoutUnit inlineSize, TextChunkStarts chunkStarts) noexcept;

  /// @brief Moves the sticky boxes under @p root, a laid out initial containing block's fragment, and what's
  /// in them, to keep them in their scrollports, with each scroll container, and the viewport (the initial
  /// containing block), scrolled by @p scrollOffset.
  /// @param viewport Where the viewport is from @p root, if that's a `<foreignObject>`'s.
  /// @see https://drafts.csswg.org/css-position-3/#stickypos-insets
  void ApplyStickyPositions(BoxFragment &root, const Func<LayoutSize(const Box &)> &scrollOffset = {},
                            const Maybe<LayoutRect> &viewport = null) noexcept;

  /// @brief How far `position: relative` moves @p box from where it's laid out, in a containing block
  /// @p containingBlockWidth wide and @p containingBlockHeight high if that's definite.
  /// @see https://drafts.csswg.org/css-position-3/#relpos-insets
  KRYS_NODISCARD LayoutSize BoxRelativePositionOffset(const Box &box, LayoutUnit containingBlockWidth,
                                                      Maybe<LayoutUnit> containingBlockHeight) noexcept;
}
