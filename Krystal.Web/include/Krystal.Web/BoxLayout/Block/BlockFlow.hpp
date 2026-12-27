#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/BoxLayout/Block/FlowCoordinates.hpp"
#include "Krystal.Web/BoxLayout/Columns/ColumnFlow.hpp"
#include "Krystal.Web/BoxLayout/Fragments/BoxFragment.hpp"
#include "Krystal.Web/CSS/Scrollbars/Computed/ScrollbarWidth.hpp"
#include "Krystal.Web/Graphics/Geometry/BoxSides.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutUnit.hpp"
#include "Krystal.Web/MathML/Elements/MathMLElement.hpp"

#include <algorithm>
#include <cstddef>

namespace krys::web::layout
{
  /// @brief A set of adjoining margins, which collapse into one: the largest positive margin plus the most
  /// negative one.
  /// @see https://www.w3.org/TR/CSS2/box.html#collapsing-margins
  struct AdjoiningMargins
  {
    LayoutUnit Positive;
    LayoutUnit Negative;

    void Add(LayoutUnit margin) noexcept
    {
      Positive = std::max(Positive, margin);
      Negative = std::min(Negative, margin);
    }

    void Add(const AdjoiningMargins &margins) noexcept
    {
      Add(margins.Positive);
      Add(margins.Negative);
    }

    KRYS_NODISCARD LayoutUnit Collapsed() const noexcept
    {
      return Positive + Negative;
    }
  };

  /// @brief What `break-before` or `break-after` asks for between columns, in the order that they win where
  /// several meet.
  /// @see https://drafts.csswg.org/css-break-3/#break-between
  enum class ColumnBreak : uint8
  {
    Auto,
    Avoid,
    Force,
  };

  consteval ColumnBreak MaxEnumValue(ColumnBreak) noexcept
  {
    return ColumnBreak::Force;
  }

  KRYS_NODISCARD ColumnBreak ColumnBreakOf(css::computed::BreakBetween value) noexcept;

  /// @brief How far the content of a block container has got, as the blocks in its flow, or the lines that
  /// blocks inside its inline boxes are on, are laid out one after another.
  struct BlockFlow
  {
    /// @brief The margins adjoining the container's top border edge: its own, and those of its content that
    /// collapse with it.
    AdjoiningMargins TopMargins;

    /// @brief The margins below the content so far, which those of what comes next collapse with.
    AdjoiningMargins PendingMargins;

    /// @brief The bottom of the content so far, less those margins, from the content box's top.
    LayoutUnit Height;

    /// @brief Whether nothing but margins has come so far.
    bool IsAtTop {true};

    /// @brief Whether a line or a block has come so far, if only an empty one, so that columns can break
    /// after it.
    bool HasContentBefore {false};

    /// @brief What the last block to come asks for after it.
    ColumnBreak BreakAfter {ColumnBreak::Auto};

    /// @brief Whether the container's top margin adjoins those at the top of its content.
    bool TopAdjoins {false};

    /// @brief How high its content is once its bottom margin adjoins those at the end of it, if it ever
    /// does.
    Maybe<LayoutUnit> BottomAdjoinsFrom {};

    /// @brief Whether `margin-trim` trims the margins at the top of its content.
    /// @see https://drafts.csswg.org/css-box-4/#margin-trim-block
    bool TrimsTop {false};

    /// @brief Whether the margins of what comes next collapse with the container's.
    KRYS_NODISCARD bool CollapsesWithTop() const noexcept
    {
      return IsAtTop && TopAdjoins;
    }

    /// @brief Whether the container's bottom margin adjoins those below the content so far, if that's all.
    KRYS_NODISCARD bool BottomAdjoins() const noexcept
    {
      return BottomAdjoinsFrom && Height >= *BottomAdjoinsFrom;
    }

    /// @brief Where something with no margins of its own goes next, from the content box's top.
    KRYS_NODISCARD LayoutUnit NextTop() const noexcept
    {
      return CollapsesWithTop() ? 0_lu : Height + PendingMargins.Collapsed();
    }

    /// @brief Moves it past something reaching down to @p height, with @p margins below it.
    void MoveTo(LayoutUnit height, const AdjoiningMargins &margins = {}) noexcept
    {
      if (CollapsesWithTop())
      {
        TopMargins.Add(PendingMargins);
      }
      Height = height;
      PendingMargins = margins;
      IsAtTop = false;
    }
  };

  /// @brief A block box's fragment, still to be positioned by its parent, with the margins it was laid out
  /// with.
  struct LaidOutBlockBox
  {
    BoxFragment Fragment;
    BlockLayoutEdges Margin;

    /// @brief The margins adjoining the box's top border edge: its own top margin, and those of the
    /// descendants it collapses with.
    AdjoiningMargins TopMargins;

    /// @brief The same for its bottom border edge.
    AdjoiningMargins BottomMargins;

    /// @brief Whether its top and bottom margins adjoin, so that its margins collapse through it.
    bool CollapsesThrough {false};

    /// @brief The baseline of its last line box in normal flow, from its border box's top, if it has one.
    Maybe<LayoutUnit> Baseline;

    /// @brief The same for its first line box.
    Maybe<LayoutUnit> FirstBaseline;

    /// @brief How high its content is, from the top of its content box, before its own height applies.
    LayoutUnit ContentHeight;

    /// @brief The baseline it aligns with as a flex or grid item or a button's content, from its border
    /// box's top: its last line box's as Baseline is, or its last table row's.
    Maybe<LayoutUnit> LastBaseline;

    /// @brief The first and last line boxes' in an orthogonal flow, from its border box's line-left.
    Maybe<LayoutUnit> FirstBaselineAcross;
    Maybe<LayoutUnit> LastBaselineAcross;

    /// @brief Whether its fragment has what's in it: one that was only measured may not.
    bool HasContent {true};
  };

  /// @brief What a block container needs to know about its inline content's lines.
  struct InlineContentLayout
  {
    /// @brief The last line with content's baseline, from the container's border box's top.
    Maybe<LayoutUnit> Baseline;

    /// @brief The first line with content's.
    Maybe<LayoutUnit> FirstBaseline;

    /// @brief How many lines it has.
    size_t LineCount {0};
  };

  /// @brief A box's minimum and maximum content widths.
  /// @see https://drafts.csswg.org/css-sizing-3/#intrinsic-sizes
  struct IntrinsicWidths
  {
    LayoutUnit Minimum;
    LayoutUnit Maximum;

    friend bool operator==(const IntrinsicWidths &, const IntrinsicWidths &) noexcept = default;
  };
}
