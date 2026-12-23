/*
 * Copyright (C) 2019 Apple Inc. All rights reserved.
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
#include "Krystal.Core/Containers/EnumSet.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Memory/UniquePtr.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/CSS/CSS2/Computed/Float.hpp"
#include "Krystal.Web/CSS/CSS2/Used/Float.hpp"
#include "Krystal.Web/Layout/Floats/FloatingContext.hpp"
#include "Krystal.Web/Layout/FormattingContexts/Inline/AbstractLineBuilder.hpp"

namespace krys::web::layout
{
  struct LineCandidate;
  struct LineContent;

  /// @brief The general line builder: places inline items, floats and blocks in inline content on lines,
  /// breaking content that doesn't fit at its wrap opportunities.
  class LineBuilder final : public AbstractLineBuilder
  {
    enum class SkipFloats : bool
    {
      No,
      Yes,
    };

    struct Result
    {
      InlineContentBreaker::IsEndOfLine EndOfLine {InlineContentBreaker::IsEndOfLine::No};

      struct CommittedContentCount
      {
        size_t Value {0};
        bool IsRevert {false};
      };

      CommittedContentCount CommittedCount {};
      size_t PartialTrailingContentLength {0};
      Maybe<InlineLayoutUnit> OverflowLogicalWidth;
    };

    enum MayOverConstrainLine : uint8
    {
      No,
      Yes,
      OnlyWhenFirstFloatOnLine,
    };

    struct RectAndFloatConstraints
    {
      InlineRect LogicalRect;
      EnumSet<css::used::FloatSide> ConstrainedSideSet;
    };

    struct InitialLetterOffsets
    {
      LayoutUnit CapHeightOffset;
      LayoutUnit SunkenBelowFirstLineOffset;
    };

  private:
    const FloatingContext &_floatingContext;
    InlineRect _lineInitialLogicalRect;
    InlineLayoutUnit _lineMarginStart {0.f};

    /// @brief How far the margins of the blocks before the line move it down, until it's clear whether it has
    /// content to take them up.
    LayoutUnit _marginBefore;

    InlineLayoutUnit _initialIntrusiveFloatsWidth {0.f};
    InlineLayoutUnit _candidateContentMaximumHeight {0.f};
    LineLayoutResult::PlacedFloatList _placedFloats;
    LineLayoutResult::SuspendedFloatList _suspendedFloats;
    Maybe<InlineLayoutUnit> _overflowingLogicalWidth;
    SmallList<InlineItem, 1> _lineSpanningInlineBoxes;
    EnumSet<css::used::FloatSide> _lineIsConstrainedByFloat;
    Maybe<InlineLayoutUnit> _initialLetterClearGap;
    TextSpacingContext _textSpacingContext {};

  public:
    LineBuilder(InlineFormattingContext &inlineFormattingContext,
                HorizontalConstraints rootHorizontalConstraints, const InlineItemList &inlineItemList,
                TextSpacingContext textSpacingContext = {}) noexcept;

    ~LineBuilder() noexcept override;

    KRYS_NODISCARD LineLayoutResult LayoutInlineContent(const LineInput &lineInput,
                                                        const Maybe<PreviousLine> &previousLine,
                                                        bool isFirstFormattedLineCandidate) noexcept final;

  private:
    void CandidateContentForLine(LineCandidate &lineCandidate, std::pair<size_t, size_t> startEndIndex,
                                 const InlineItemRange &needsLayoutRange,
                                 InlineLayoutUnit currentLogicalRight,
                                 SkipFloats skipFloats = SkipFloats::No) noexcept;

    void ApplyShapingIfNeeded(LineCandidate &lineCandidate) noexcept;

    KRYS_NODISCARD List<std::pair<size_t, size_t>>
      CollectShapeRanges(const LineCandidate &lineCandidate) const noexcept;

    void ApplyShapingOnRunRange(LineCandidate &lineCandidate, std::pair<size_t, size_t> range) const noexcept;

    void ShapePartialLineCandidate(LineCandidate &lineCandidate, size_t trailingRunIndex) const noexcept;

    KRYS_NODISCARD InlineLayoutUnit
      LeadingPunctuationWidthForLineCandiate(const LineCandidate &lineCandidate) const noexcept;

    KRYS_NODISCARD InlineLayoutUnit TrailingPunctuationOrStopOrCommaWidthForLineCandiate(
      const LineCandidate &lineCandidate, size_t startIndexAfterCandidateContent,
      size_t layoutRangeEnd) const noexcept;

    KRYS_NODISCARD bool TryPlacingFloatBox(const Box &floatBox,
                                           MayOverConstrainLine mayOverConstrainLine) noexcept;

    /// @brief Takes up the margins of the blocks before the line, which has content.
    void TakeMarginBefore() noexcept;

    /// @brief Moves the line back up to where those blocks end, as it has no content, leaving their margins
    /// to what comes after it. For example, the margin below the first block in
    /// `<span><div>a</div><div>b</div></span>` collapses with the second's.
    void LeaveMarginBefore() noexcept;

    KRYS_NODISCARD Result HandleInlineContent(const InlineItemRange &needsLayoutRange,
                                              LineCandidate &lineCandidate) noexcept;

    void HandleBlockContent(const InlineItem &blockItem) noexcept;

    KRYS_NODISCARD Result
      ProcessLineBreakingResult(LineCandidate &lineCandidate, const InlineItemRange &layoutRange,
                                const InlineContentBreaker::Result &lineBreakingResult) noexcept;

    KRYS_NODISCARD RectAndFloatConstraints FloatAvoidingRect(const InlineRect &lineLogicalRect,
                                                             InlineLayoutUnit lineMarginStart) const noexcept;

    KRYS_NODISCARD RectAndFloatConstraints
      AdjustedLineRectWithCandidateInlineContent(const LineCandidate &lineCandidate) const noexcept;

    KRYS_NODISCARD Result ApplyLineBreakingOnCandidateInlineContent(const InlineItemRange &needsLayoutRange,
                                                                    LineCandidate &lineCandidate) noexcept;

    void CommitCandidateContent(
      LineCandidate &lineCandidate,
      Maybe<InlineContentBreaker::Result::PartialTrailingContent> partialTrailingContent) noexcept;

    KRYS_NODISCARD size_t RebuildLineWithInlineContent(const InlineItemRange &needsLayoutRange,
                                                       const InlineItem &lastInlineItemToAdd) noexcept;

    KRYS_NODISCARD size_t RebuildLineForTrailingSoftHyphen(const InlineItemRange &layoutRange) noexcept;

    void Initialize(InlineRect initialLineLogicalRect, const InlineItemRange &needsLayoutRange,
                    const Maybe<PreviousLine> &previousLine, bool isFirstFormattedLineCandidate) noexcept;

    KRYS_NODISCARD UniquePtr<LineContent>
      PlaceInlineAndFloatContent(const InlineItemRange &needsLayoutRange) noexcept;

    KRYS_NODISCARD Maybe<InitialLetterOffsets>
      AdjustLineRectForInitialLetterIfApplicable(const Box &floatBox) noexcept;

    KRYS_NODISCARD bool IsLastLineWithInlineContent(const LineContent &lineContent, size_t needsLayoutEnd,
                                                    const Line::RunList &lineRuns) const noexcept;

    KRYS_NODISCARD InlineContentBreaker::Result
      HandleInlineContentWithClonedDecoration(const LineCandidate &lineCandidate,
                                              InlineContentBreaker::LineStatus lineStatus) noexcept;

    KRYS_NODISCARD InlineLayoutUnit ClonedDecorationAtBreakingPosition(
      const InlineContentBreaker::ContinuousContent::RunList &runs,
      const InlineContentBreaker::Result::PartialTrailingContent &trailingContent) const noexcept;

    KRYS_NODISCARD InlineLayoutUnit PlacedClonedDecorationWidth(
      const InlineContentBreaker::ContinuousContent::RunList &runs) const noexcept;

    KRYS_NODISCARD bool IsFloatLayoutSuspended() const noexcept
    {
      return !_suspendedFloats.empty();
    }

    KRYS_NODISCARD bool ShouldTryToPlaceFloatBox(const Box &floatBox, LayoutUnit floatBoxMarginBoxWidth,
                                                 MayOverConstrainLine mayOverConstrainLine) const noexcept;

    KRYS_NODISCARD bool IsLineConstrainedByFloat() const noexcept
    {
      return !_lineIsConstrainedByFloat.empty();
    }

    KRYS_NODISCARD const FloatingContext &GetFloatingContext() const noexcept
    {
      return _floatingContext;
    }
  };
}
