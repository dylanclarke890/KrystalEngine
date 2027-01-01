#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/BoxLayout/Fragments/BoxFragment.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/Graphics/Geometry/BoxSides.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutRect.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutSize.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutUnit.hpp"
#include "Krystal.Web/Graphics/Geometry/RectEdges.hpp"
#include "Krystal.Web/Text/WritingMode.hpp"

namespace krys::web::layout
{
  // Block layout works in each box's logical coordinates, as the inline formatting context and floats do:
  // x runs along the inline axis from its line-left end (the left, or in vertical writing modes the top,
  // but in `sideways-lr` the bottom), y along the block axis from its start, a width is an inline size and
  // a height a block size. Edges' left and right are the line-left and line-right sides, their top and
  // bottom the block start and end. Fragments are turned into physical coordinates once they're all laid
  // out.

  /// @brief A box's edges on its logical sides: top and bottom its block start and end, left and right its
  /// line-left and line-right.
  struct BlockLayoutEdges
  {
    LayoutUnit Top;
    LayoutUnit Right;
    LayoutUnit Bottom;
    LayoutUnit Left;

    KRYS_NODISCARD bool operator==(const BlockLayoutEdges &) const noexcept = default;
  };

  /// @brief The physical side of logical side @p side in writing mode @p writingMode, where the logical
  /// left and right are the line-left and line-right.
  KRYS_NODISCARD BoxSide BlockLayoutPhysicalSide(WritingMode writingMode, LogicalBoxSide side) noexcept;

  /// @brief The logical sides of physical edges @p physical in writing mode @p writingMode.
  KRYS_NODISCARD BlockLayoutEdges BlockLayoutLogicalEdges(const BlockLayoutEdges &physical,
                                                          WritingMode writingMode) noexcept;

  /// @brief @p rect, in the logical coordinates of a box in writing mode @p writingMode whose border box is
  /// @p physicalSize, in physical coordinates.
  KRYS_NODISCARD LayoutRect BlockLayoutPhysicalRect(const LayoutRect &rect, WritingMode writingMode,
                                                    LayoutSize physicalSize) noexcept;

  /// @brief @p rect, in physical coordinates within a box in writing mode @p writingMode whose border box
  /// is
  /// @p physicalSize, in the box's logical coordinates.
  KRYS_NODISCARD LayoutRect BlockLayoutLogicalRect(const LayoutRect &rect, WritingMode writingMode,
                                                   LayoutSize physicalSize) noexcept;

  /// @brief @p rect, in the logical coordinates of a box in writing mode @p writingMode whose border box is
  /// @p size there, in those of the flow it's in, in writing mode @p flowWritingMode.
  KRYS_NODISCARD LayoutRect BlockLayoutRectInFlow(const LayoutRect &rect, WritingMode writingMode,
                                                  WritingMode flowWritingMode, LayoutSize size) noexcept;

  /// @brief The physical sides of edges @p logical on the logical sides of writing mode @p writingMode.
  KRYS_NODISCARD RectEdges<LayoutUnit> BlockLayoutPhysicalEdges(const RectEdges<LayoutUnit> &logical,
                                                                WritingMode writingMode) noexcept;

  /// @brief The writing mode of the coordinates @p box's border box is in: its parent's (the root element's
  /// own, as the initial containing block's is).
  KRYS_NODISCARD WritingMode BlockLayoutParentWritingMode(const Box &box) noexcept;

  /// @brief The writing mode @p box is laid out in: its parent's, which its margins and insets follow (the
  /// root element's own, as the initial containing block's is). An absolutely positioned box whose writing
  /// mode is perpendicular to its parent's is placed in its own.
  /// @see https://drafts.csswg.org/css-position-3/#abspos-layout
  KRYS_NODISCARD WritingMode BlockLayoutFlowWritingMode(const Box &box) noexcept;

  /// @brief Turns what's in @p fragment, laid out in the logical coordinates of writing mode
  /// @p writingMode, and its children, into physical coordinates, its own border box being physical
  /// already.
  void ConvertBlockLayoutFragmentToPhysical(BoxFragment &fragment, WritingMode writingMode) noexcept;

  /// @brief Whether @p box's writing mode is perpendicular to that of the flow it's in.
  KRYS_NODISCARD bool BlockLayoutIsOrthogonal(const Box &box) noexcept;

  /// @brief Edges @p edges on the logical sides of writing mode @p writingMode, on those of
  /// @p flowWritingMode.
  KRYS_NODISCARD BlockLayoutEdges BlockLayoutEdgesInFlow(const BlockLayoutEdges &edges,
                                                         WritingMode writingMode,
                                                         WritingMode flowWritingMode) noexcept;

  /// @brief @p edges, on @p box's own logical sides, on those of the flow it's in.
  KRYS_NODISCARD BlockLayoutEdges BlockLayoutEdgesOnFlowSides(const Box &box,
                                                              const BlockLayoutEdges &edges) noexcept;

  /// @brief @p box's width along its flow's inline axis from its style: its height in an orthogonal flow.
  KRYS_NODISCARD const css::computed::PreferredSize &BlockLayoutFlowWidth(const Box &box) noexcept;

  /// @brief The same along its flow's block axis.
  KRYS_NODISCARD const css::computed::PreferredSize &BlockLayoutFlowHeight(const Box &box) noexcept;

  /// @brief @p box's min width along its flow's inline axis.
  KRYS_NODISCARD const css::computed::MinimumSize &BlockLayoutFlowMinWidth(const Box &box) noexcept;

  /// @brief The same along its flow's block axis.
  KRYS_NODISCARD const css::computed::MinimumSize &BlockLayoutFlowMinHeight(const Box &box) noexcept;

  /// @brief @p box's max width along its flow's inline axis.
  KRYS_NODISCARD const css::computed::MaximumSize &BlockLayoutFlowMaxWidth(const Box &box) noexcept;

  /// @brief The same along its flow's block axis.
  KRYS_NODISCARD const css::computed::MaximumSize &BlockLayoutFlowMaxHeight(const Box &box) noexcept;

  /// @brief @p box's margin on the logical side @p side of the flow it's in.
  KRYS_NODISCARD const css::computed::MarginEdge &BlockLayoutMargin(const Box &box,
                                                                    LogicalBoxSide side) noexcept;

  /// @brief @p box's inset on the logical side @p side of the flow it's in.
  KRYS_NODISCARD const css::computed::InsetEdge &
    BlockLayoutLogicalInset(const Box &box, const css::ComputedStyle &style, LogicalBoxSide side) noexcept;

  /// @brief @p style's `overflow` along its inline axis.
  KRYS_NODISCARD css::computed::Overflow BlockLayoutInlineOverflow(const css::ComputedStyle &style) noexcept;

  /// @brief @p style's `overflow` along its block axis.
  KRYS_NODISCARD css::computed::Overflow BlockLayoutBlockOverflow(const css::ComputedStyle &style) noexcept;
}
