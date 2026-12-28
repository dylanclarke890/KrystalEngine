#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutBoxGeometry.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutElementBox.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutUnit.hpp"

namespace krys::web::layout
{
  /// @brief Whether the inline formatting context takes the horizontal edges of @p box, which is in inline
  /// content, from its line-right side, as they're from its inline start: an inline box's own, or an atomic
  /// inline-level box's parent's. (A list marker's margins are set that way round.)
  KRYS_NODISCARD bool HasEdgesFromLineRight(const Box &box) noexcept;

  /// @brief The baseline of a flex or grid item @p size across its lines without one of its own, from its
  /// border box's top in its container's flow: the middle of it where the container's lines are centred,
  /// or its line-under edge.
  /// @see https://drafts.csswg.org/css-align-3/#synthesize-baseline
  KRYS_NODISCARD LayoutUnit SynthesizedItemBaseline(const ElementBox &container, LayoutUnit size) noexcept;

  /// @brief Whether the inline formatting context takes the vertical margins of @p box, an atomic
  /// inline-level box, from its bottom: its lines' over edge, where they're inverted.
  KRYS_NODISCARD bool HasMarginsFromBottom(const Box &box) noexcept;

  /// @brief Turns the horizontal edges in @p geometry, @p box's, round if they're from its line-right side,
  /// and its vertical margins if they're from its bottom.
  void SetInlineContentEdgeOrder(BoxGeometry &geometry, const Box &box) noexcept;

  /// @brief Whether @p box holds inline-level content rather than block-level boxes (which a box's children
  /// never mix, once anonymous block boxes wrap the inline-level ones).
  KRYS_NODISCARD bool HasInlineContent(const ElementBox &box) noexcept;

  /// @brief Whether @p box's content is lines: it has no in-flow block-level children.
  KRYS_NODISCARD bool HoldsLines(const ElementBox &box) noexcept;

  /// @brief Whether @p box establishes a block formatting context, which contains its floats and keeps its
  /// children's margins from collapsing with its own.
  KRYS_NODISCARD bool IsBlockFormattingContextRoot(const ElementBox &box) noexcept;

  /// @brief Whether @p box, block-level and in normal flow, mustn't overlap the floats beside it: it
  /// establishes a block formatting context, or it's replaced or a table.
  /// @see https://www.w3.org/TR/CSS2/visuren.html#bfc-next-to-float
  KRYS_NODISCARD bool AvoidsFloats(const ElementBox &box) noexcept;

  /// @brief The box establishing the block formatting context @p box is in, or @p box if it establishes
  /// one.
  KRYS_NODISCARD const ElementBox &BlockFormattingContextRootOf(const ElementBox &box) noexcept;

  /// @brief The innermost box that @p box is in but for anonymous ones, which stand between it and what it's
  /// a child of.
  KRYS_NODISCARD const ElementBox &NamedParentOf(const Box &box) noexcept;

  /// @brief @p box, or the text box in the tree it stands for on a first line.
  KRYS_NODISCARD const Box &BoxInTree(const Box &box) noexcept;

  /// @brief Whether @p box is a block-level table's, which holds its captions too.
  KRYS_NODISCARD bool IsBlockLayoutTable(const Box &box) noexcept;

  /// @brief Whether @p box, @p element's if it's one's, is monolithic: a column never breaks in it. It's
  /// replaced, or a control or math, scrolls its overflow, clips it to a height of its own, has size
  /// containment, or is in another writing mode than its parent.
  /// @see https://drafts.csswg.org/css-break-3/#monolithic
  KRYS_NODISCARD bool IsMonolithic(const ElementBox &box, const Element *element) noexcept;
}
