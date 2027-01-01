/*
 * Copyright (C) 2023 Apple Inc. All rights reserved.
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

#include "Krystal.Web/BoxLayout/Inline/AbstractLineBuilder.hpp"
#include "Krystal.Web/BoxLayout/Inline/InlineFormattingContext.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Graphics/Fonts/Cascade/FontCascade.hpp"

namespace krys::web::layout
{
  AbstractLineBuilder::AbstractLineBuilder(InlineFormattingContext &inlineFormattingContext,
                                           const ElementBox &rootBox,
                                           HorizontalConstraints rootHorizontalConstraints,
                                           const InlineItemList &inlineItemList) noexcept
      : _line(inlineFormattingContext), _inlineItemList(inlineItemList.data(), inlineItemList.size()),
        _inlineFormattingContext(inlineFormattingContext), _rootBox(rootBox),
        _rootHorizontalConstraints(rootHorizontalConstraints)
  {
  }

  void AbstractLineBuilder::Reset() noexcept
  {
    _wrapOpportunityList.clear();
    _partialLeadingTextItem = {};
    _previousLine = {};
    _isFirstFormattedLineCandidate = false;
  }

  void AbstractLineBuilder::SetIsFirstFormattedLineCandidate(bool isCandidate) noexcept
  {
    _isFirstFormattedLineCandidate = isCandidate;
    _inlineFormattingContext.SetIsOnFirstLine(isCandidate);
  }

  Maybe<InlineLayoutUnit> AbstractLineBuilder::OverflowWidthAsLeadingForNextLine(
    const InlineContentBreaker::ContinuousContent::RunList &candidateRuns,
    const InlineContentBreaker::Result &lineBreakingResult) const noexcept
  {
    using Action = InlineContentBreaker::Result::Action;
    auto trailingTextRunIndexAsLeadingCandidate = [&]() -> Maybe<size_t>
    {
      krys_debug_assert(lineBreakingResult.ResultAction == Action::Wrap
                        || lineBreakingResult.ResultAction == Action::Break);

      auto trailingRunIndex = [&]() -> Maybe<size_t>
      {
        if (candidateRuns.size() == 1)
        {
          return 0;
        }
        if (lineBreakingResult.ResultAction == Action::Break && lineBreakingResult.PartialTrailing)
        {
          return lineBreakingResult.PartialTrailing->TrailingRunIndex;
        }
        return {};
      };
      auto candidateIndex = trailingRunIndex();
      if (!candidateIndex || !candidateRuns[*candidateIndex].Item.IsText())
      {
        return {};
      }
      auto &inlineTextItem = Downcast<InlineTextItem>(candidateRuns[*candidateIndex].Item);
      // For whitespace content we can only re-use measured width when no position dependent character(s) is
      // present.
      return !inlineTextItem.IsWhitespace() || inlineTextItem.Width().has_value() ? candidateIndex : null;
    };

    auto index = trailingTextRunIndexAsLeadingCandidate();
    if (!index)
    {
      return {};
    }

    auto &overflowingRun = candidateRuns[*index];
    auto *inlineTextItem = DynamicDowncast<InlineTextItem>(overflowingRun.Item);
    if (!inlineTextItem)
    {
      krys_debug_assert(false);
      return {};
    }
    if (IsFirstFormattedLineCandidate())
    {
      auto &usedStyle = overflowingRun.Style;
      auto &style = overflowingRun.Item.Style();
      if (&usedStyle != &style && !usedStyle.FontCascadeEqual(style))
      {
        // We may have the incorrect text width when styles differ. Just re-measure the text content when we
        // place it on the next line.
        return {};
      }
    }
    auto logicalWidthForNextLineAsLeading = overflowingRun.ContentWidth();
    if (lineBreakingResult.ResultAction == Action::Wrap)
    {
      return logicalWidthForNextLineAsLeading;
    }
    if (lineBreakingResult.ResultAction == Action::Break && lineBreakingResult.PartialTrailing->Partial)
    {
      return logicalWidthForNextLineAsLeading - lineBreakingResult.PartialTrailing->Partial->LogicalWidth;
    }
    return {};
  }

  void AbstractLineBuilder::SetIntrinsicWidthMode(IntrinsicWidthMode intrinsicWidthMode) noexcept
  {
    _intrinsicWidthMode = intrinsicWidthMode;
    _inlineContentBreaker.SetIsMinimumInIntrinsicWidthMode(_intrinsicWidthMode
                                                           == IntrinsicWidthMode::Minimum);
  }

  const css::ComputedStyle &AbstractLineBuilder::RootStyle() const noexcept
  {
    return IsFirstFormattedLineCandidate() ? Root().FirstLineStyle() : Root().Style();
  }

  const InlineLayoutState &AbstractLineBuilder::GetLayoutState() const noexcept
  {
    return GetFormattingContext().GetLayoutState();
  }

  InlineLayoutState &AbstractLineBuilder::GetLayoutState() noexcept
  {
    return GetFormattingContext().GetLayoutState();
  }

  AbstractLineBuilder::RectAndFloatConstraints
    AbstractLineBuilder::FloatAvoidingRect(const InlineRect &logicalRect,
                                           InlineLayoutUnit lineMarginStart) const noexcept
  {
    if (IsInIntrinsicWidthMode() || GetFormattingContext().GetFloatingContext().IsEmpty())
    {
      return {logicalRect, {}};
    }

    auto constraints = GetFormattingContext().FormattingUtils().FloatConstraintsForLine(
      logicalRect.Top(), logicalRect.Height(), GetFormattingContext().GetFloatingContext());
    if (!constraints.Start && !constraints.End)
    {
      return {logicalRect, {}};
    }

    auto constrainedSideSet = EnumSet<css::used::FloatSide> {};
    // text-indent acts as (start)margin on the line. When looking for intrusive floats we need to check
    // against the line's _margin_ box.
    auto marginBoxRect = InlineRect {logicalRect.Top(), logicalRect.Left() - lineMarginStart,
                                     logicalRect.Width() + lineMarginStart, logicalRect.Height()};

    if (constraints.Start && constraints.Start->X.ToFloat() > marginBoxRect.Left())
    {
      marginBoxRect.ShiftLeftTo(constraints.Start->X.ToFloat());
      constrainedSideSet.Add(css::used::FloatSide::Left);
    }
    if (constraints.End && constraints.End->X.ToFloat() < marginBoxRect.Right())
    {
      marginBoxRect.SetRight(std::max<InlineLayoutUnit>(marginBoxRect.Left(), constraints.End->X.ToFloat()));
      constrainedSideSet.Add(css::used::FloatSide::Right);
    }

    auto lineLogicalRect = InlineRect {marginBoxRect.Top(), marginBoxRect.Left() + lineMarginStart,
                                       marginBoxRect.Width() - lineMarginStart, marginBoxRect.Height()};
    return {lineLogicalRect, constrainedSideSet};
  }
}
