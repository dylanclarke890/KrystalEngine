/*
 * Copyright (C) 2018 Apple Inc. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. AND ITS CONTRIBUTORS ``AS IS''
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
 * THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL APPLE INC. OR ITS CONTRIBUTORS
 * BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF
 * THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Macros.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/BoxLayout/Floats/FloatingContext.hpp"
#include "Krystal.Web/BoxLayout/Inline/Display/InlineDisplayContent.hpp"
#include "Krystal.Web/BoxLayout/Inline/InlineFormattingConstraints.hpp"
#include "Krystal.Web/BoxLayout/Inline/InlineFormattingUtils.hpp"
#include "Krystal.Web/BoxLayout/Inline/InlineLayoutState.hpp"
#include "Krystal.Web/BoxLayout/Inline/InlineQuirks.hpp"
#include "Krystal.Web/BoxLayout/Inline/LineLayoutResult.hpp"
#include "Krystal.Web/Layout/Integration/LayoutIntegrationUtils.hpp"

namespace krys::web::layout
{
  class AbstractLineBuilder;
  class InlineContentCache;
  class InlineDamage;
  class LayoutState;
  class LineBox;

  struct InlineLayoutResult
  {
    inline_display::Content DisplayContent;

    enum class Range : uint8
    {
      Full, // Display content represents the complete inline content -result of full layout
      // Display content represents part of the inline content starting from damaged line until the end of
      // inline content -result of partial layout with continuous damage all the way to the end of the inline
      // content
      FullFromDamage,
      // Display content represents part of the inline content starting from damaged line until damage stops
      // -result of partial layout with damage that does not cover the entire inline content
      PartialFromDamage,
    };

    Range ContentRange {Range::Full};
    bool DidDiscardContent {false};
  };

  /// @brief Which lines to lay out of content that's only text and line breaks, the others being known.
  struct InlineLinesToLayOut
  {
    /// @brief Where the first starts: at @p Offset in @p First, one of the block container's children.
    const Box *First {nullptr};
    size_t Offset {0};

    /// @brief How many lines there are before it, and where it goes along the block axis.
    size_t LinesBefore {0};
    float Top {0.f};

    /// @brief How far to look at the content, or null for all of it. The lines go no further, and the last is
    /// as if nothing followed.
    const Box *End {nullptr};
    size_t EndOffset {0};

    /// @brief Whether the line that would start at an offset in a box, and go at a position along the block
    /// axis, and those after it, are known.
    Func<bool(const Box &, size_t, float)> IsKnownFrom;
  };

  /// @brief Lists that laying out lines fills, which it can be given again so that they aren't made for each.
  struct InlineLayoutLists
  {
    inline_display::Content DisplayContent;
    inline_display::Boxes LineBoxes;
  };

  // This class implements the layout logic for inline formatting context.
  // https://www.w3.org/TR/CSS22/visuren.html#inline-formatting
  class InlineFormattingContext
  {
    KRYS_NON_COPY_MOVABLE(InlineFormattingContext);

  public:
    enum class EscapeReason : uint8
    {
      InkOverflowNeedsInitialContiningBlockForStrokeWidth,
    };

  private:
    const ElementBox &_rootBlockContainer;
    LayoutState &_globalLayoutState;
    const FloatingContext _floatingContext;
    const InlineFormattingUtils _inlineFormattingUtils;
    const InlineQuirks _inlineQuirks;
    const IntegrationUtils _integrationUtils;
    InlineContentCache &_inlineContentCache;
    InlineLayoutState _inlineLayoutState;

    /// @brief Whether the line being laid out is the first formatted one.
    bool _isOnFirstLine {false};

    InlineLayoutLists _lists {};

    const InlineLinesToLayOut *_linesToLayOut {nullptr};

    /// @brief Whether the last lines laid out ended where the rest are known.
    bool _hasReachedKnownLines {false};

  public:
    InlineFormattingContext(const ElementBox &rootBlockContainer, LayoutState &globalLayoutState,
                            BlockLayoutState &parentBlockLayoutState) noexcept;

    /// @brief Has it fill @p lists, which are empty but have room, rather than its own.
    void UseLists(InlineLayoutLists lists) noexcept
    {
      _lists = krys::move(lists);
    }

    /// @brief Gives back what it had for its lines, for the next to use; what it laid out has the others.
    KRYS_NODISCARD inline_display::Boxes TakeLineBoxes() noexcept
    {
      return krys::move(_lists.LineBoxes);
    }

    KRYS_NODISCARD InlineLayoutResult Layout(const ConstraintsForInlineContent &constraints,
                                             InlineDamage *lineDamage = nullptr) noexcept;

    /// @brief Lays out @p lines alone, if that's all that decides them.
    KRYS_NODISCARD Maybe<InlineLayoutResult> LayoutLines(const ConstraintsForInlineContent &constraints,
                                                         const InlineLinesToLayOut &lines) noexcept;

    KRYS_NODISCARD bool HasReachedKnownLines() const noexcept
    {
      return _hasReachedKnownLines;
    }

    KRYS_NODISCARD std::pair<LayoutUnit, LayoutUnit>
      MinimumMaximumContentSize(InlineDamage *lineDamage = nullptr) noexcept;

    KRYS_NODISCARD LayoutUnit MinimumContentSize(InlineDamage *lineDamage = nullptr) noexcept;

    KRYS_NODISCARD LayoutUnit MaximumContentSize(InlineDamage *lineDamage = nullptr) noexcept;

    KRYS_NODISCARD const ElementBox &Root() const noexcept
    {
      return _rootBlockContainer;
    }

    KRYS_NODISCARD const InlineFormattingUtils &FormattingUtils() const noexcept
    {
      return _inlineFormattingUtils;
    }

    KRYS_NODISCARD const InlineQuirks &Quirks() const noexcept
    {
      return _inlineQuirks;
    }

    KRYS_NODISCARD const FloatingContext &GetFloatingContext() const noexcept
    {
      return _floatingContext;
    }

    KRYS_NODISCARD InlineLayoutState &GetLayoutState() noexcept
    {
      return _inlineLayoutState;
    }

    KRYS_NODISCARD const InlineLayoutState &GetLayoutState() const noexcept
    {
      return _inlineLayoutState;
    }

    /// @brief @p layoutBox's geometry, on the line being laid out.
    KRYS_NODISCARD const BoxGeometry &GeometryForBox(const Box &layoutBox,
                                                     Maybe<EscapeReason> escapeReason = null) const noexcept;

    KRYS_NODISCARD BoxGeometry &GeometryForBox(const Box &layoutBox) noexcept;

    /// @brief @p layoutBox's geometry on the first formatted line, if @p isOnFirstLine, or on any other.
    KRYS_NODISCARD const BoxGeometry &GeometryForBoxOnLine(const Box &layoutBox,
                                                           bool isOnFirstLine) const noexcept;

    KRYS_NODISCARD BoxGeometry &GeometryForBoxOnLine(const Box &layoutBox, bool isOnFirstLine) noexcept;

    /// @brief Sets whether the line being laid out is the first formatted one, where inline boxes take the
    /// margins, borders and padding of their first-line styles.
    void SetIsOnFirstLine(bool isOnFirstLine) noexcept
    {
      _isOnFirstLine = isOnFirstLine;
    }

    KRYS_NODISCARD const IntegrationUtils &GetIntegrationUtils() const noexcept
    {
      return _integrationUtils;
    }

  private:
    KRYS_NODISCARD InlineLayoutResult LineLayout(AbstractLineBuilder &lineBuilder,
                                                 const InlineItemList &inlineItemList,
                                                 InlineItemRange needsLayoutRange,
                                                 Maybe<PreviousLine> previousLine,
                                                 const ConstraintsForInlineContent &constraints,
                                                 const InlineDamage *lineDamage,
                                                 AbstractLineBuilder *firstLineTextBuilder = nullptr,
                                                 AbstractLineBuilder *builderPastFloats = nullptr) noexcept;

    void LayoutFloatContentOnly(const ConstraintsForInlineContent &constraints) noexcept;

    InlineRect CreateDisplayContentForInlineContent(const LineBox &lineBox,
                                                    const LineLayoutResult &lineLayoutResult,
                                                    const ConstraintsForInlineContent &constraints,
                                                    inline_display::Content &displayContent) noexcept;

    void UpdateLayoutStateWithLineLayoutResult(const LineLayoutResult &lineLayoutResult,
                                               const InlineRect &lineLogicalRect,
                                               const FloatingContext &floatingContext) noexcept;

    void UpdateBoxGeometryForPlacedFloats(const LineLayoutResult::PlacedFloatList &placedFloats) noexcept;

    void ResetBoxGeometriesForDiscardedContent(
      const InlineItemRange &discardedRange,
      const LineLayoutResult::SuspendedFloatList &suspendedFloats) noexcept;

    KRYS_NODISCARD bool
      CreateDisplayContentForLineFromCachedContent(const ConstraintsForInlineContent &constraints,
                                                   InlineLayoutResult &layoutResult) noexcept;

    KRYS_NODISCARD bool
      CreateDisplayContentForEmptyInlineContent(const ConstraintsForInlineContent &constraints,
                                                const InlineItemList &inlineItemList,
                                                InlineLayoutResult &layoutResult) noexcept;

    void InitializeInlineLayoutState(const LayoutState &globalLayoutState) noexcept;

    void RebuildInlineItemListIfNeeded(InlineDamage *lineDamage) noexcept;

    KRYS_NODISCARD InlineContentCache &GetInlineContentCache() noexcept
    {
      return _inlineContentCache;
    }
  };
}
