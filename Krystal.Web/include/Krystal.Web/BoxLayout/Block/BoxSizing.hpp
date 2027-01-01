#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/BoxLayout/Block/FlowCoordinates.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutBoxGeometry.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutElementBox.hpp"
#include "Krystal.Web/CSS/AnchorPosition/Computed/PositionArea.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/CSS/Values/Traits/ToUsed.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutUnit.hpp"
#include "Krystal.Web/Text/WritingMode.hpp"

#include <algorithm>

namespace krys::web::layout
{
  /// @brief Gives @p box's auto margins on the line-left and line-right, @p margin there, what's left of
  /// its containing block @p containingBlockWidth wide beside its border box @p borderBoxWidth wide: shared
  /// if both are auto. Over-constrained, the end margin gives way: the right one, which doesn't move the
  /// box, or in a right-to-left containing block the left one, which does.
  /// @see https://www.w3.org/TR/CSS2/visudet.html#blockwidth
  /// HTML's `align` attribute and `<center>` go before that where neither is auto.
  /// @see https://html.spec.whatwg.org/multipage/rendering.html#align-descendants
  void SolveBlockLayoutInlineMargins(const Box &box, BlockLayoutEdges &margin,
                                     LayoutUnit containingBlockWidth, LayoutUnit borderBoxWidth) noexcept;

  /// @brief The content-box size a sizing property gives, or nothing if it's a keyword or a percentage of
  /// an indefinite size.
  template <typename TSize>
  KRYS_NODISCARD Maybe<LayoutUnit> BlockLayoutContentSize(const TSize &size, Maybe<LayoutUnit> basis,
                                                          LayoutUnit borderAndPadding,
                                                          const css::ComputedStyle &style) noexcept
  {
    auto lengthPercentage = size.TryLengthPercentage();
    if (!lengthPercentage || (lengthPercentage->IsPercentOrCalculated() && !basis))
    {
      return {};
    }
    auto used = css::ToUsed<LayoutUnit>(*lengthPercentage, basis.value_or(0_lu), style.UsedZoomForLength());
    if (style.BoxSizing() == css::computed::BoxSizing::BorderBox)
    {
      used = std::max(0_lu, used - borderAndPadding);
    }
    return used;
  }

  /// @brief Whether @p size is one of the keywords for a box's content's size, which are all alike along
  /// its block axis: `min-content`, `max-content` or `fit-content`.
  /// @see https://drafts.csswg.org/css-sizing-3/#sizing-values
  template <typename TSize>
  KRYS_NODISCARD bool BlockLayoutIsContentSize(const TSize &size) noexcept
  {
    return size.IsMinContent() || size.IsMaxContent() || size.IsFitContent();
  }

  KRYS_NODISCARD LayoutUnit BlockLayoutClamp(LayoutUnit size, Maybe<LayoutUnit> minimum,
                                             Maybe<LayoutUnit> maximum) noexcept;

  /// @brief A box's used margins, borders and padding, and the room its scrollbars take between its
  /// borders and its padding.
  struct BlockLayoutBoxEdges
  {
    BlockLayoutEdges Margin;
    BlockLayoutEdges Border;
    BlockLayoutEdges Padding;
    BlockLayoutEdges Scrollbar;

    KRYS_NODISCARD LayoutUnit HorizontalBorderAndPadding() const noexcept
    {
      return Border.Left + Scrollbar.Left + Padding.Left + Padding.Right + Scrollbar.Right + Border.Right;
    }

    KRYS_NODISCARD LayoutUnit VerticalBorderAndPadding() const noexcept
    {
      return Border.Top + Scrollbar.Top + Padding.Top + Padding.Bottom + Scrollbar.Bottom + Border.Bottom;
    }
  };

  /// @brief The content-box size @p size gives, less @p scrollbars, the room the box's scrollbars take
  /// across that axis, which is part of @p borderAndPadding: scrollbars take room from its content and
  /// never add to its border box, as the render tree has it. It's negative for a box too small for its
  /// scrollbars, by as much as they don't fit.
  template <typename TSize>
  KRYS_NODISCARD Maybe<LayoutUnit>
    BlockLayoutSizeLessScrollbars(const TSize &size, Maybe<LayoutUnit> basis, LayoutUnit borderAndPadding,
                                  LayoutUnit scrollbars, const css::ComputedStyle &style) noexcept
  {
    auto content = BlockLayoutContentSize(size, basis, borderAndPadding - scrollbars, style);
    return content ? Maybe<LayoutUnit>(*content - scrollbars) : null;
  }

  /// @brief @p size, or 0 if it's negative.
  KRYS_NODISCARD Maybe<LayoutUnit> BlockLayoutNonNegative(Maybe<LayoutUnit> size) noexcept;

  /// @brief A box's preferred aspect ratio, from its `aspect-ratio`, and its borders and padding, which a
  /// ratio of its content box leaves out.
  /// @see https://drafts.csswg.org/css-sizing-4/#aspect-ratio
  struct BlockLayoutAspectRatio
  {
    /// @brief Its width over its height.
    double Ratio;
    LayoutUnit HorizontalBorderAndPadding;
    LayoutUnit VerticalBorderAndPadding;

    /// @brief Whether the ratio is of its border box: `box-sizing: border-box` with a ratio alone.
    bool OfBorderBox;

    /// @brief The border box height a border box @p width wide gives, as the render tree works it out, by
    /// @p ratio if given rather than its own.
    KRYS_NODISCARD LayoutUnit HeightFor(LayoutUnit width, Maybe<double> ratio = null) const noexcept
    {
      auto used = ratio.value_or(Ratio);
      if (OfBorderBox)
      {
        return std::max(VerticalBorderAndPadding, LayoutUnit(width.ToDouble() / used));
      }
      return LayoutUnit((width - HorizontalBorderAndPadding).ToDouble() / used) + VerticalBorderAndPadding;
    }

    /// @brief The border box width a border box @p height high gives.
    KRYS_NODISCARD LayoutUnit WidthFor(LayoutUnit height) const noexcept
    {
      if (OfBorderBox)
      {
        return std::max(HorizontalBorderAndPadding, LayoutUnit(height.ToDouble() * Ratio));
      }
      return LayoutUnit((height - VerticalBorderAndPadding).ToDouble() * Ratio) + HorizontalBorderAndPadding;
    }
  };

  /// @brief @p box's preferred aspect ratio with its edges @p edges, if it applies: not to a replaced box,
  /// whose own sizing takes it, or a table cell.
  KRYS_NODISCARD Maybe<BlockLayoutAspectRatio>
    BlockLayoutAspectRatioOf(const ElementBox &box, const BlockLayoutBoxEdges &edges) noexcept;

  /// @brief A box's limits along one axis, of its border box.
  struct BlockLayoutSizeLimits
  {
    LayoutUnit Minimum;
    LayoutUnit Maximum {LayoutUnit::Max()};
  };

  /// @brief @p limits on a size @p size along an axis, adjusted for an aspect ratio: an automatic minimum
  /// (@p isAutomatic) no more than the size if it's specified (@p sizeIsSpecified), nor than the maximum
  /// its style gives; and unless the size is specified, a min or max that isn't (@p minIsSpecified,
  /// @p maxIsSpecified) taking the limits of the other axis carried through the ratio, @p transferred. An
  /// automatic minimum is above a maximum carried through the ratio.
  /// @see https://drafts.csswg.org/css-sizing-4/#aspect-ratio-size-transfers
  /// @see https://drafts.csswg.org/css-sizing-4/#aspect-ratio-minimum
  KRYS_NODISCARD BlockLayoutSizeLimits ConstrainLimitsByAspectRatio(BlockLayoutSizeLimits limits,
                                                                    BlockLayoutSizeLimits transferred,
                                                                    LayoutUnit size, bool isAutomatic,
                                                                    bool sizeIsSpecified, bool minIsSpecified,
                                                                    bool maxIsSpecified) noexcept;

  /// @brief The limits along one axis that a box's min and max sizes along the other, @p otherMinimum and
  /// @p otherMaximum (of its content box, with @p otherBorderAndPadding round it), give through its ratio
  /// @p ratio: widths from heights if @p toWidth, else heights from widths. The maximum is never below the
  /// minimum.
  KRYS_NODISCARD BlockLayoutSizeLimits TransferredAspectRatioLimits(const BlockLayoutAspectRatio &ratio,
                                                                    Maybe<LayoutUnit> otherMinimum,
                                                                    Maybe<LayoutUnit> otherMaximum,
                                                                    LayoutUnit otherBorderAndPadding,
                                                                    bool toWidth) noexcept;

  /// @brief How thick the scrollbars of a box with @p style are, as the theme draws them: 0 for overlay
  /// scrollbars, which take no room.
  KRYS_NODISCARD LayoutUnit BlockLayoutScrollbarThickness(const css::ComputedStyle &style) noexcept;

  /// @brief The scrollbars a scroll container shows on each axis.
  struct BlockLayoutScrollbarAxes
  {
    bool Vertical {false};
    bool Horizontal {false};

    KRYS_NODISCARD bool operator==(const BlockLayoutScrollbarAxes &) const noexcept = default;
  };

  /// @brief A box's margins, on the logical sides of the flow it's in, which is in @p flowWritingMode, and
  /// its borders and padding, on its own, in a containing block @p containingBlockWidth wide (in its inline
  /// axis), which percentages of margins and padding refer to. Auto margins are 0.
  KRYS_NODISCARD BlockLayoutBoxEdges ResolveBlockLayoutBoxEdges(const css::ComputedStyle &style,
                                                                LayoutUnit containingBlockWidth,
                                                                WritingMode flowWritingMode) noexcept;

  /// @brief Whether any of a box's margins and padding go by how wide its containing block is.
  KRYS_NODISCARD bool BlockLayoutEdgesDependOnWidth(const css::ComputedStyle &style) noexcept;

  /// @brief @p box's margins, borders and padding, its margins on the logical sides of the flow it's in.
  KRYS_NODISCARD BlockLayoutBoxEdges ResolveBlockLayoutBoxEdges(const Box &box,
                                                                LayoutUnit containingBlockWidth) noexcept;

  void SetBlockLayoutGeometryEdges(BoxGeometry &geometry, const BlockLayoutBoxEdges &edges) noexcept;
}
