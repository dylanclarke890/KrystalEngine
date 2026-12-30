/*
 * Copyright (C) 2018-2024 Apple Inc. All rights reserved.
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

#include "Krystal.Web/BoxLayout/Inline/InlineFormattingContext.hpp"
#include "Krystal.Core/Utils/ScopeExit.hpp"
#include "Krystal.Core/Utils/SetForScope.hpp"
#include "Krystal.Web/BoxLayout/Inline/Display/InlineDisplayContentBuilder.hpp"
#include "Krystal.Web/BoxLayout/Inline/Display/InlineDisplayLineBuilder.hpp"
#include "Krystal.Web/BoxLayout/Inline/InlineContentCache.hpp"
#include "Krystal.Web/BoxLayout/Inline/InlineContentConstrainer.hpp"
#include "Krystal.Web/BoxLayout/Inline/InlineItemsBuilder.hpp"
#include "Krystal.Web/BoxLayout/Inline/InlineLineBox.hpp"
#include "Krystal.Web/BoxLayout/Inline/InlineLineBoxBuilder.hpp"
#include "Krystal.Web/BoxLayout/Inline/InlineLineBuilder.hpp"
#include "Krystal.Web/BoxLayout/Inline/InlineSoftLineBreakItem.hpp"
#include "Krystal.Web/BoxLayout/Inline/InlineTextItem.hpp"
#include "Krystal.Web/BoxLayout/Inline/IntrinsicWidthHandler.hpp"
#include "Krystal.Web/BoxLayout/Inline/Invalidation/InlineInvalidation.hpp"
#include "Krystal.Web/BoxLayout/Inline/RangeBasedLineBuilder.hpp"
#include "Krystal.Web/BoxLayout/Inline/TextOnlySimpleLineBuilder.hpp"
#include "Krystal.Web/BoxLayout/LayoutState.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutBoxGeometry.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutBoxInlines.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutInitialContainingBlock.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutInlineTextBox.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"

namespace krys::web::layout
{
  namespace
  {
    KRYS_NODISCARD size_t EstimatedDisplayBoxSize(size_t inlineItemSize) noexcept
    {
      if (inlineItemSize == 1)
      {
        // Common case of blocks with only one word where we produce 2 boxes (root inline and text box)
        return 2;
      }
      // Let's try not to overwhelm the list's initial reserve.
      constexpr static size_t MaximumEstimatedDisplayBoxSize = 1'000;
      // This value represents a simple average derived from typical web page content.
      return std::min<size_t>(MaximumEstimatedDisplayBoxSize, static_cast<size_t>(inlineItemSize * 0.6));
    }

    KRYS_NODISCARD Maybe<InlineItemRange> PartialRangeForDamage(const InlineItemList &inlineItemList,
                                                                const InlineDamage &lineDamage) noexcept
    {
      auto layoutStartPosition = lineDamage.LayoutStartPosition()->InlineItemPos;
      if (layoutStartPosition.Index >= inlineItemList.size())
      {
        krys_debug_assert(false);
        return {};
      }
      auto *damagedInlineTextItem =
        DynamicDowncast<InlineTextItem>(inlineItemList[layoutStartPosition.Index]);
      if (layoutStartPosition.Offset
          && (!damagedInlineTextItem || layoutStartPosition.Offset >= damagedInlineTextItem->Length()))
      {
        krys_debug_assert(false);
        return {};
      }
      return InlineItemRange {layoutStartPosition, {inlineItemList.size(), 0}};
    }

    KRYS_NODISCARD bool MayExitFromPartialLayout(const InlineDamage &lineDamage, size_t lineIndex,
                                                 const inline_display::Boxes &newContent) noexcept
    {
      if (lineDamage.LayoutStartPosition()->LineIndex == lineIndex)
      {
        // Never stop at the damaged line. Adding trailing overflowing content could easily produce the
        // same set of display boxes for the first damaged line.
        return false;
      }
      auto trailingContentFromPreviousLayout = lineDamage.TrailingContentForLine(lineIndex);
      return trailingContentFromPreviousLayout
               ? (!newContent.empty() && *trailingContentFromPreviousLayout == newContent.back())
               : false;
    }

    KRYS_NODISCARD bool IsEmptyInlineContent(const InlineItemList &inlineItemList) noexcept
    {
      // Very common, pseudo before/after empty content.
      if (inlineItemList.size() != 1)
      {
        return false;
      }

      auto *inlineTextItem = DynamicDowncast<InlineTextItem>(inlineItemList[0]);
      return inlineTextItem && !inlineTextItem->Length();
    }

    inline void HandleAfterSideMargin(BlockLayoutState::MarginState &marginState,
                                      inline_display::Content &displayContent) noexcept
    {
      if (!InlineDisplayLineBuilder::HasTrailingLineWithBlockContent(displayContent.LineList))
      {
        marginState.CanCollapseMarginAfterWithChildren = false;
      }
    }

#ifndef NDEBUG
    KRYS_NODISCARD bool
      IsOkToAccessBoxGeometry(const Box &layoutBox, const ElementBox &rootBlockContainer,
                              Maybe<InlineFormattingContext::EscapeReason> escapeReason) noexcept
    {
      if (escapeReason
            == InlineFormattingContext::EscapeReason::InkOverflowNeedsInitialContiningBlockForStrokeWidth
          && Is<InitialContainingBlock>(layoutBox))
      {
        return true;
      }
      // This is the non-escape case of accessing a box's geometry information within the same formatting
      // context when computing static position for out-of-flow boxes.
      if (layoutBox.IsOutOfFlowPositioned())
      {
        return true;
      }
      auto containingBlock = [&]() -> const Box *
      {
        for (auto *ancestor = &layoutBox.Parent(); !Is<InitialContainingBlock>(*ancestor);
             ancestor = &ancestor->Parent())
        {
          if (ancestor->IsContainingBlockForInFlow())
          {
            return ancestor;
          }
        }
        return nullptr;
      };
      // This is the non-escape case of accessing a box's geometry information within the same formatting
      // context.
      return containingBlock() == &rootBlockContainer;
    }
#endif
  }

  InlineFormattingContext::InlineFormattingContext(const ElementBox &rootBlockContainer,
                                                   LayoutState &globalLayoutState,
                                                   BlockLayoutState &parentBlockLayoutState) noexcept
      : _rootBlockContainer(rootBlockContainer), _globalLayoutState(globalLayoutState),
        _floatingContext(rootBlockContainer, globalLayoutState, parentBlockLayoutState.GetPlacedFloats()),
        _inlineFormattingUtils(*this), _inlineQuirks(*this), _integrationUtils(globalLayoutState),
        _inlineContentCache(globalLayoutState.GetInlineContentCache(rootBlockContainer)),
        _inlineLayoutState(parentBlockLayoutState)
  {
    InitializeInlineLayoutState(globalLayoutState);
  }

  InlineLayoutResult InlineFormattingContext::Layout(const ConstraintsForInlineContent &constraints,
                                                     InlineDamage *lineDamage) noexcept
  {
    RebuildInlineItemListIfNeeded(lineDamage);

    if (FormattingUtils().ShouldDiscardRemainingContentInBlockDirection())
    {
      // This inline content may be completely collapsed (i.e. after clamped block container)
      ResetBoxGeometriesForDiscardedContent(
        {{}, {GetInlineContentCache().GetInlineItems().Content().size(), {}}}, {});
      return {};
    }

    if (!Root().HasInFlowChild() && !Root().HasOutOfFlowChild())
    {
      // Float only content does not support partial layout.
      krys_debug_assert(!InlineInvalidation::MayOnlyNeedPartialLayout(lineDamage));
      LayoutFloatContentOnly(constraints);
      return {{}, InlineLayoutResult::Range::Full};
    }

    auto &inlineItems = GetInlineContentCache().GetInlineItems();
    auto &inlineItemList = inlineItems.Content();
    auto needsLayoutRange = [&]() -> InlineItemRange
    {
      if (!InlineInvalidation::MayOnlyNeedPartialLayout(lineDamage))
      {
        return {{}, {inlineItemList.size(), {}}};
      }
      if (auto partialRange = PartialRangeForDamage(inlineItemList, *lineDamage))
      {
        return *partialRange;
      }
      // We should be able to produce partial range for partial layout.
      krys_debug_assert(false);
      // Let's turn this unexpected state to full layout.
      lineDamage = nullptr;
      return {{}, {inlineItemList.size(), {}}};
    }();

    if (needsLayoutRange.IsEmpty())
    {
      krys_debug_assert(false);
      return {};
    }

    auto previousLine = [&]() -> Maybe<PreviousLine>
    {
      if (!needsLayoutRange.Start)
      {
        return {};
      }
      if (!lineDamage || !lineDamage->LayoutStartPosition())
      {
        krys_debug_assert(false);
        return {};
      }
      auto lastLineIndex = lineDamage->LayoutStartPosition()->LineIndex - 1;
      // FIXME: We should be able to extract the last line information and provide it to layout as "previous
      // line" (ends in line break and inline direction).
      return PreviousLine {lastLineIndex, {}, {}, {}, {}};
    }();

    auto &inlineLayoutState = GetLayoutState();
    inlineLayoutState.SetLineCount(previousLine ? previousLine->LineIndex + 1 : 0);
    // FIXME: This needs partial support when line-clamped content has nested blocks.
    inlineLayoutState.SetLineCountWithInlineContentIncludingNestedBlocks(inlineLayoutState.LineCount());

    auto textWrapStyle = Root().Style().TextWrapStyle();
    // FIXME: Lines aren't balanced where the first has other text.
    if (!GetInlineContentCache().FirstLineText()
        && Root().Style().TextWrapMode() == css::computed::TextWrapMode::Wrap
        && (textWrapStyle == css::computed::TextWrapStyle::Balance
            || textWrapStyle == css::computed::TextWrapStyle::Pretty))
    {
      auto constrainer = InlineContentConstrainer {*this, inlineItemList, constraints.Horizontal()};
      auto constrainedLineWidths = constrainer.ComputeParagraphLevelConstraints(textWrapStyle);
      if (constrainedLineWidths)
      {
        inlineLayoutState.SetAvailableLineWidthOverride({krys::move(*constrainedLineWidths)});
      }
    }

    // The first line can have other text.
    auto firstLineTextBuilder = Maybe<LineBuilder> {};
    if (const auto *firstLineText = GetInlineContentCache().FirstLineText(); firstLineText && !previousLine)
    {
      firstLineTextBuilder.emplace(*this, constraints.Horizontal(), firstLineText->GetInlineItems().Content(),
                                   firstLineText->GetTextSpacingContext());
    }
    auto *builderOfFirstLineText = firstLineTextBuilder ? &*firstLineTextBuilder : nullptr;

    // Those that end above it make no difference to it.
    const auto isBesideFloats = GetFloatingContext().HasFloatsBelow(constraints.LogicalTop());
    if (TextOnlySimpleLineBuilder::IsEligibleForSimplifiedTextOnlyInlineLayoutByContent(inlineItems,
                                                                                        isBesideFloats)
        && TextOnlySimpleLineBuilder::IsEligibleForSimplifiedInlineLayoutByStyle(Root()))
    {
      auto simplifiedLineBuilder =
        TextOnlySimpleLineBuilder {*this, Root(), constraints.Horizontal(), inlineItemList};
      return LineLayout(simplifiedLineBuilder, inlineItemList, needsLayoutRange, previousLine, constraints,
                        lineDamage, builderOfFirstLineText);
    }
    if (RangeBasedLineBuilder::IsEligibleForRangeInlineLayout(*this, needsLayoutRange, inlineItems,
                                                              isBesideFloats))
    {
      auto rangeBasedLineBuilder = RangeBasedLineBuilder {*this, constraints.Horizontal(), inlineItems};
      return LineLayout(rangeBasedLineBuilder, inlineItemList, needsLayoutRange, previousLine, constraints,
                        lineDamage, builderOfFirstLineText);
    }
    auto lineBuilder = LineBuilder {*this, constraints.Horizontal(), inlineItemList,
                                    GetInlineContentCache().GetTextSpacingContext()};
    // Floats only narrow lines of text, unless nothing fits on them.
    auto builderBesideFloats = Maybe<TextOnlySimpleLineBuilder> {};
    if (isBesideFloats
        && TextOnlySimpleLineBuilder::IsEligibleForSimplifiedTextOnlyInlineLayoutByContent(inlineItems, false)
        && TextOnlySimpleLineBuilder::IsEligibleForSimplifiedInlineLayoutByStyle(Root()))
    {
      builderBesideFloats.emplace(*this, Root(), constraints.Horizontal(), inlineItemList);
    }
    return LineLayout(lineBuilder, inlineItemList, needsLayoutRange, previousLine, constraints, lineDamage,
                      builderOfFirstLineText, builderBesideFloats ? &*builderBesideFloats : nullptr);
  }

  Maybe<InlineLayoutResult>
    InlineFormattingContext::LayoutLines(const ConstraintsForInlineContent &constraints,
                                         const InlineLinesToLayOut &lines) noexcept
  {
    _hasReachedKnownLines = false;
    auto &cache = GetInlineContentCache();
    if (!cache.GetInlineItems().IsEmpty()
        || !TextOnlySimpleLineBuilder::IsEligibleForSimplifiedInlineLayoutByStyle(Root()))
    {
      return null;
    }
    InlineItemsBuilder {cache, Root()}.BuildPart(*lines.First, lines.Offset, lines.End, lines.EndOffset);
    // They aren't all of the content's, which is what anything else would take them for.
    const auto forget = MakeScopeExit(
      [&] { cache.GetInlineItems().Set({}, {}, InlineContentCache::InlineItems::IsPopulatedFromCache::No); });
    const auto &items = cache.GetInlineItems();
    if (!TextOnlySimpleLineBuilder::IsEligibleForSimplifiedTextOnlyInlineLayoutByContent(items, false))
    {
      return null;
    }
    SetForScope linesToLayOut(_linesToLayOut, &lines);
    GetLayoutState().SetLineCount(lines.LinesBefore);
    GetLayoutState().SetLineCountWithInlineContentIncludingNestedBlocks(lines.LinesBefore);
    auto builder = TextOnlySimpleLineBuilder {*this, Root(), constraints.Horizontal(), items.Content()};
    auto previousLine =
      lines.LinesBefore ? Maybe(PreviousLine {lines.LinesBefore - 1, {}, {}, {}, {}}) : null;
    return LineLayout(builder, items.Content(), {{}, {items.Size(), {}}}, krys::move(previousLine),
                      constraints, nullptr);
  }

  std::pair<LayoutUnit, LayoutUnit>
    InlineFormattingContext::MinimumMaximumContentSize(InlineDamage *lineDamage) noexcept
  {
    auto &inlineContentCache = GetInlineContentCache();
    auto minimumContentSize = inlineContentCache.MinimumContentSize();
    auto maximumContentSize = inlineContentCache.MaximumContentSize();

    if (minimumContentSize && maximumContentSize)
    {
      return {LayoutUnit::FromFloatCeil(*minimumContentSize), LayoutUnit::FromFloatCeil(*maximumContentSize)};
    }

    RebuildInlineItemListIfNeeded(lineDamage);
    auto &inlineItems = inlineContentCache.GetInlineItems();

    if (!IsEmptyInlineContent(inlineItems.Content()))
    {
      auto intrinsicWidthHandler =
        IntrinsicWidthHandler {*this, inlineItems, inlineContentCache.FirstLineText()};

      if (!minimumContentSize)
      {
        minimumContentSize = intrinsicWidthHandler.MinimumContentSize();
      }
      if (!maximumContentSize)
      {
        maximumContentSize = intrinsicWidthHandler.MaximumContentSize();
        if (intrinsicWidthHandler.MaximumIntrinsicWidthLineContent())
        {
          inlineContentCache.SetMaximumIntrinsicWidthLineContent(
            krys::move(*intrinsicWidthHandler.MaximumIntrinsicWidthLineContent()));
        }
      }
    }
    else
    {
      minimumContentSize = minimumContentSize.value_or(0.f);
      maximumContentSize = maximumContentSize.value_or(0.f);
    }
    // FIXME: "Nominally, the smallest size a box could take that doesn't lead to overflow that could be
    // avoided by choosing a larger size. Formally, the size of the box when sized under a min-content
    // constraint" 'nominally' seems to overrule 'formally' when inline content has negative text indent. This
    // also undermines the idea of computing min/max values independently.
    minimumContentSize = std::min(*minimumContentSize, *maximumContentSize);

    inlineContentCache.SetMinimumContentSize(*minimumContentSize);
    inlineContentCache.SetMaximumContentSize(*maximumContentSize);
    return {LayoutUnit::FromFloatCeil(*minimumContentSize), LayoutUnit::FromFloatCeil(*maximumContentSize)};
  }

  LayoutUnit InlineFormattingContext::MinimumContentSize(InlineDamage *lineDamage) noexcept
  {
    auto &inlineContentCache = GetInlineContentCache();
    if (inlineContentCache.MinimumContentSize())
    {
      return LayoutUnit::FromFloatCeil(*inlineContentCache.MinimumContentSize());
    }

    RebuildInlineItemListIfNeeded(lineDamage);
    auto &inlineItems = inlineContentCache.GetInlineItems();
    auto minimumContentSize = InlineLayoutUnit {};
    if (!IsEmptyInlineContent(inlineItems.Content()))
    {
      minimumContentSize =
        IntrinsicWidthHandler {*this, inlineItems, inlineContentCache.FirstLineText()}.MinimumContentSize();
    }
    inlineContentCache.SetMinimumContentSize(minimumContentSize);
    return LayoutUnit::FromFloatCeil(minimumContentSize);
  }

  LayoutUnit InlineFormattingContext::MaximumContentSize(InlineDamage *lineDamage) noexcept
  {
    auto &inlineContentCache = GetInlineContentCache();
    if (inlineContentCache.MaximumContentSize())
    {
      return LayoutUnit::FromFloatCeil(*inlineContentCache.MaximumContentSize());
    }

    RebuildInlineItemListIfNeeded(lineDamage);
    auto &inlineItems = inlineContentCache.GetInlineItems();
    auto maximumContentSize = InlineLayoutUnit {};
    if (!IsEmptyInlineContent(inlineItems.Content()))
    {
      auto intrinsicWidthHandler =
        IntrinsicWidthHandler {*this, inlineItems, inlineContentCache.FirstLineText()};

      maximumContentSize = intrinsicWidthHandler.MaximumContentSize();
      if (intrinsicWidthHandler.MaximumIntrinsicWidthLineContent())
      {
        inlineContentCache.SetMaximumIntrinsicWidthLineContent(
          krys::move(*intrinsicWidthHandler.MaximumIntrinsicWidthLineContent()));
      }
    }
    inlineContentCache.SetMaximumContentSize(maximumContentSize);
    return LayoutUnit::FromFloatCeil(maximumContentSize);
  }

  InlineLayoutResult InlineFormattingContext::LineLayout(
    AbstractLineBuilder &lineBuilder, const InlineItemList &inlineItemList, InlineItemRange needsLayoutRange,
    Maybe<PreviousLine> previousLine, const ConstraintsForInlineContent &constraints,
    const InlineDamage *lineDamage, AbstractLineBuilder *firstLineTextBuilder,
    TextOnlySimpleLineBuilder *builderBesideFloats) noexcept
  {
    krys_debug_assert(!needsLayoutRange.IsEmpty());
    auto layoutResult = InlineLayoutResult {.DisplayContent = std::exchange(_lists.DisplayContent, {})};
    auto &inlineLayoutState = GetLayoutState();
    auto &marginState = inlineLayoutState.ParentBlockLayoutState().GetMarginState();

    auto isPartialLayout = InlineInvalidation::MayOnlyNeedPartialLayout(lineDamage);
    krys_debug_assert(isPartialLayout || _linesToLayOut || !previousLine);

    auto isFirstFormattedLineCandidate = !previousLine || !previousLine->LineIndex;
    SetIsOnFirstLine(isFirstFormattedLineCandidate);
    const auto &linePlacement = inlineLayoutState.ParentBlockLayoutState().GetLinePlacement();
    if (!isPartialLayout && !_linesToLayOut
        && ((!linePlacement && !firstLineTextBuilder
             && CreateDisplayContentForLineFromCachedContent(constraints, layoutResult))
            || CreateDisplayContentForEmptyInlineContent(constraints, inlineItemList, layoutResult)))
    {
      layoutResult.ContentRange = InlineLayoutResult::Range::Full;
      HandleAfterSideMargin(marginState, layoutResult.DisplayContent);
      return layoutResult;
    }

    if (!needsLayoutRange.Start)
    {
      layoutResult.DisplayContent.BoxList.reserve(EstimatedDisplayBoxSize(inlineItemList.size()));
    }

    // The first line is laid out from items of its own if it has other text.
    auto *currentLineBuilder = firstLineTextBuilder ? firstLineTextBuilder : &lineBuilder;
    auto contentEnd = needsLayoutRange.End;
    if (firstLineTextBuilder)
    {
      needsLayoutRange.End = {GetInlineContentCache().FirstLineText()->GetInlineItems().Size(), {}};
    }
    auto positionInContent = [&](InlineItemPosition position)
    {
      return currentLineBuilder == firstLineTextBuilder
               ? InlineFormattingUtils::PositionAfterFirstLineText(
                   GetInlineContentCache().FirstLineText()->GetInlineItems().Content(), position,
                   inlineItemList)
               : position;
    };

    auto &floatingContext = GetFloatingContext();
    auto lineLogicalTop = _linesToLayOut ? _linesToLayOut->Top : constraints.LogicalTop().ToFloat();
    // Where the first line with content goes: one that nothing fits on beside the floats is empty.
    auto contentLogicalTop = lineLogicalTop;
    auto previousLineEnd = Maybe<InlineItemPosition> {};
    auto leadingInlineItemPosition = needsLayoutRange.Start;
    while (true)
    {
      auto lineInitialRect = InlineRect {lineLogicalTop, constraints.Horizontal().LogicalLeft.ToFloat(),
                                         constraints.Horizontal().LogicalWidth.ToFloat(),
                                         FormattingUtils().InitialLineHeight(!previousLine.has_value())};
      auto lineInput = LineInput {{leadingInlineItemPosition, needsLayoutRange.End}, lineInitialRect};
      auto lineIndex = previousLine ? (previousLine->LineIndex + 1) : size_t {0};
      auto marginBefore = marginState.MarginBeforeContent();

      auto lineBesideFloats = Maybe<LineLayoutResult> {};
      if (builderBesideFloats && currentLineBuilder == &lineBuilder && !marginBefore)
      {
        if (floatingContext.HasFloatsBelow(LayoutUnit::FromFloatFloor(lineLogicalTop)))
        {
          lineBesideFloats = builderBesideFloats->LayoutLineBesideFloats(lineInput, previousLine,
                                                                         isFirstFormattedLineCandidate);
        }
        else
        {
          currentLineBuilder = builderBesideFloats;
        }
      }
      auto lineLayoutResult =
        lineBesideFloats
          ? krys::move(*lineBesideFloats)
          : currentLineBuilder->LayoutInlineContent(lineInput, previousLine, isFirstFormattedLineCandidate);
      inlineLayoutState.ParentBlockLayoutState().BeginLine(LayoutUnit(lineLogicalTop));
      auto lineBox = LineBoxBuilder {*this, lineLayoutResult}.Build(lineIndex);
      if (linePlacement && !lineLayoutResult.IsBlockContent())
      {
        auto top = LayoutUnit(lineBox.LogicalRect().Top());
        auto placedTop =
          linePlacement({top, LayoutUnit(lineBox.LogicalRect().Height()), marginBefore, lineBox.HasContent(),
                         top > LayoutUnit(contentLogicalTop) + std::max(marginBefore, 0_lu)});
        if (!placedTop || *placedTop != top)
        {
          // It's laid out again there, as the floats beside it may be others.
          for (const auto &floatItem : lineLayoutResult.Floats.PlacedFloats)
          {
            (void)inlineLayoutState.GetPlacedFloats().Remove(*floatItem.LayoutBox());
          }
          if (placedTop)
          {
            lineLogicalTop = placedTop->ToFloat();
            contentLogicalTop = lineLogicalTop;
          }
          continue;
        }
      }
      inlineLayoutState.SetLineCount(inlineLayoutState.LineCount() + (lineBox.HasContent() ? 1 : 0));
      auto lineLogicalRect = CreateDisplayContentForInlineContent(lineBox, lineLayoutResult, constraints,
                                                                  layoutResult.DisplayContent);
      UpdateBoxGeometryForPlacedFloats(lineLayoutResult.Floats.PlacedFloats);
      UpdateLayoutStateWithLineLayoutResult(lineLayoutResult, lineLogicalRect, floatingContext);

      auto lineContentEnd = lineLayoutResult.ItemRange.End;
      leadingInlineItemPosition = InlineFormattingUtils::LeadingInlineItemPositionForNextLine(
        lineContentEnd, previousLineEnd,
        !lineLayoutResult.Floats.HasIntrusiveFloat.empty() || !lineLayoutResult.Floats.PlacedFloats.empty(),
        needsLayoutRange.End);

      auto isEndOfContent =
        leadingInlineItemPosition == needsLayoutRange.End && lineLayoutResult.Floats.SuspendedFloats.empty();
      if (isEndOfContent)
      {
        layoutResult.ContentRange =
          !isPartialLayout ? InlineLayoutResult::Range::Full : InlineLayoutResult::Range::FullFromDamage;
        break;
      }
      if (isPartialLayout
          && MayExitFromPartialLayout(*lineDamage, lineIndex, layoutResult.DisplayContent.BoxList))
      {
        layoutResult.ContentRange = InlineLayoutResult::Range::PartialFromDamage;
        break;
      }

      if (FormattingUtils().ShouldDiscardRemainingContentInBlockDirection())
      {
        ResetBoxGeometriesForDiscardedContent({positionInContent(leadingInlineItemPosition), contentEnd},
                                              lineLayoutResult.Floats.SuspendedFloats);
        layoutResult.ContentRange =
          !isPartialLayout ? InlineLayoutResult::Range::Full : InlineLayoutResult::Range::FullFromDamage;
        layoutResult.DidDiscardContent = true;
        break;
      }

      previousLine = PreviousLine {lineIndex, lineLayoutResult.Content.TrailingOverflowingContentWidth,
                                   lineLayoutResult.EndsWithLineBreak(),
                                   lineLayoutResult.BidiDirectionality.InlineBaseDirection,
                                   krys::move(lineLayoutResult.Floats.SuspendedFloats)};
      previousLineEnd = lineContentEnd;
      isFirstFormattedLineCandidate &= !lineLayoutResult.HasContentfulInFlowContent();
      if (!isFirstFormattedLineCandidate && firstLineTextBuilder
          && currentLineBuilder == firstLineTextBuilder)
      {
        leadingInlineItemPosition = positionInContent(leadingInlineItemPosition);
        previousLineEnd = positionInContent(*previousLineEnd);
        needsLayoutRange.End = contentEnd;
        currentLineBuilder = &lineBuilder;
        // What's left of a word is as wide as its own text.
        previousLine->TrailingOverflowingContentWidth = null;
      }
      lineLogicalTop = FormattingUtils().LogicalTopForNextLine(lineLayoutResult, lineLogicalRect,
                                                               floatingContext, marginState);
      marginState.ContentOffsetAfterSelfCollapsingBlock = LayoutUnit {};
      if (_linesToLayOut && _linesToLayOut->IsKnownFrom)
      {
        const auto &item = inlineItemList[leadingInlineItemPosition.Index];
        const auto *text = DynamicDowncast<InlineTextItem>(item);
        const auto *lineBreak = DynamicDowncast<InlineSoftLineBreakItem>(item);
        const auto start = text ? text->Start() : lineBreak ? lineBreak->Position() : 0u;
        if (_linesToLayOut->IsKnownFrom(item.LayoutBox(), start + leadingInlineItemPosition.Offset,
                                        lineLogicalTop))
        {
          _hasReachedKnownLines = true;
          layoutResult.ContentRange = InlineLayoutResult::Range::PartialFromDamage;
          break;
        }
      }
    }
    HandleAfterSideMargin(marginState, layoutResult.DisplayContent);

    return layoutResult;
  }

  void
    InlineFormattingContext::LayoutFloatContentOnly(const ConstraintsForInlineContent &constraints) noexcept
  {
    krys_debug_assert(!Root().HasInFlowChild());

    auto &inlineContentCache = GetInlineContentCache();
    auto &floatingContext = GetFloatingContext();
    auto &placedFloats = GetLayoutState().GetPlacedFloats();

    InlineItemsBuilder {inlineContentCache, Root()}.Build({});

    for (auto &inlineItem : inlineContentCache.GetInlineItems().Content())
    {
      if (inlineItem.IsFloat())
      {
        auto &floatBox = inlineItem.LayoutBox();

        GetIntegrationUtils().LayoutWithFormattingContextForBox(Downcast<ElementBox>(floatBox));

        auto &floatBoxGeometry = GeometryForBox(floatBox);
        auto staticPosition = LayoutPoint {constraints.Horizontal().LogicalLeft, constraints.LogicalTop()};
        staticPosition.Move(floatBoxGeometry.MarginStart(), floatBoxGeometry.MarginBefore());
        floatBoxGeometry.SetTopLeft(staticPosition);

        auto floatBoxTopLeft =
          floatingContext.PositionForFloat(floatBox, floatBoxGeometry, constraints.Horizontal());
        floatBoxGeometry.SetTopLeft(floatBoxTopLeft);
        placedFloats.Add(floatingContext.MakeFloatItem(floatBox, floatBoxGeometry));
        continue;
      }
      krys_debug_assert(false);
    }
  }

  void InlineFormattingContext::UpdateLayoutStateWithLineLayoutResult(
    const LineLayoutResult &lineLayoutResult, const InlineRect &lineLogicalRect,
    const FloatingContext &floatingContext) noexcept
  {
    auto &layoutState = GetLayoutState();
    if (auto firstLineGap = lineLayoutResult.Geometry.InitialLetterClearGap)
    {
      krys_debug_assert(!layoutState.ClearGapBeforeFirstLine());
      layoutState.SetClearGapBeforeFirstLine(*firstLineGap);
    }

    if (lineLayoutResult.FirstLast.IsLastLineWithInlineContent)
    {
      auto logicalTopCandidate =
        FormattingUtils().LogicalTopForNextLine(lineLayoutResult, lineLogicalRect, floatingContext,
                                                layoutState.ParentBlockLayoutState().GetMarginState());
      layoutState.SetClearGapAfterLastLine(std::max(0.f, logicalTopCandidate - lineLogicalRect.Bottom()));
    }

    if (lineLayoutResult.EndsWithHyphen())
    {
      layoutState.IncrementSuccessiveHyphenatedLineCount();
    }
    else
    {
      layoutState.ResetSuccessiveHyphenatedLineCount();
    }
    layoutState.SetFirstLineStartTrimForInitialLetter(lineLayoutResult.FirstLineStartTrim);
  }

  void InlineFormattingContext::UpdateBoxGeometryForPlacedFloats(
    const LineLayoutResult::PlacedFloatList &placedFloats) noexcept
  {
    for (auto &floatItem : placedFloats)
    {
      if (!floatItem.LayoutBox())
      {
        krys_debug_assert(false);
        // We should not be placing intrusive floats coming from parent BFC.
        continue;
      }
      auto &boxGeometry = GeometryForBox(*floatItem.LayoutBox());
      auto usedGeometry = floatItem.GetBoxGeometry();
      boxGeometry.SetTopLeft(BoxGeometry::BorderBoxTopLeft(usedGeometry));
      // Adopt trimmed inline direction margin.
      boxGeometry.SetHorizontalMargin(usedGeometry.HorizontalMargin());
    }
  }

  InlineRect InlineFormattingContext::CreateDisplayContentForInlineContent(
    const LineBox &lineBox, const LineLayoutResult &lineLayoutResult,
    const ConstraintsForInlineContent &constraints, inline_display::Content &displayContent) noexcept
  {
    auto &inlineLayoutState = GetLayoutState();
    auto lineClamp = inlineLayoutState.ParentBlockLayoutState().GetLineClamp();
    // Eligible lines from nested block containers are already included (see
    // LayoutWithFormattingContextForBlockInInline).
    auto numberOfLinesWithInlineContent = inlineLayoutState.LineCountWithInlineContentIncludingNestedBlocks()
                                          + (lineLayoutResult.HasContentfulInlineContent() ? 1 : 0);
    auto numberOfVisibleLinesAllowed = lineClamp ? Maybe<size_t> {lineClamp->MaximumLines} : null;

    auto lineIsFullyTruncatedInBlockDirection =
      numberOfVisibleLinesAllowed ? numberOfLinesWithInlineContent > *numberOfVisibleLinesAllowed : false;
    auto displayLine = InlineDisplayLineBuilder {*this, constraints}.Build(
      lineLayoutResult, lineBox, lineIsFullyTruncatedInBlockDirection);
    auto boxes = InlineDisplayContentBuilder {*this, constraints, lineBox, displayLine}.Build(
      lineLayoutResult, std::exchange(_lists.LineBoxes, {}));
    displayLine.SetBoxCount(boxes.size());

    auto addTrailingEllipsisIfApplicable = [&]
    {
      if (lineLayoutResult.IsBlockContent())
      {
        // When a block line is clamped, its content gets clamped and not this line itself.
        return;
      }
      auto truncationPolicy = InlineFormattingUtils::GetLineEndingTruncationPolicy(
        Root().Style(), numberOfLinesWithInlineContent, numberOfVisibleLinesAllowed, lineBox.HasContent());
      InlineDisplayLineBuilder::ApplyEllipsisIfNeeded(truncationPolicy, displayLine, boxes);
    };
    addTrailingEllipsisIfApplicable();

    displayContent.BoxList.insert(displayContent.BoxList.end(), std::make_move_iterator(boxes.begin()),
                                  std::make_move_iterator(boxes.end()));
    boxes.clear();
    _lists.LineBoxes = krys::move(boxes);
    displayContent.LineList.push_back(krys::move(displayLine));
    inlineLayoutState.SetLineCountWithInlineContentIncludingNestedBlocks(numberOfLinesWithInlineContent);
    return InlineFormattingUtils::FlipVisualRectToLogicalForWritingMode(
      displayContent.LineList.back().LineBoxRect(), Root().GetWritingMode());
  }

  void InlineFormattingContext::ResetBoxGeometriesForDiscardedContent(
    const InlineItemRange &discardedRange,
    const LineLayoutResult::SuspendedFloatList &suspendedFloats) noexcept
  {
    if (discardedRange.IsEmpty() && suspendedFloats.empty())
    {
      return;
    }

    auto &inlineItemList = GetInlineContentCache().GetInlineItems().Content();
    for (auto index = discardedRange.StartIndex(); index < discardedRange.EndIndex(); ++index)
    {
      auto &inlineItem = inlineItemList[index];
      auto hasBoxGeometry = inlineItem.IsAtomicInlineBox() || inlineItem.IsFloat()
                            || inlineItem.IsHardLineBreak() || inlineItem.IsInlineBoxStart()
                            || inlineItem.IsOpaque();
      if (!hasBoxGeometry)
      {
        continue;
      }
      GeometryForBox(inlineItem.LayoutBox()).Reset();
    }

    for (auto *floatBox : suspendedFloats)
    {
      GeometryForBox(*floatBox).Reset();
    }
  }

  bool InlineFormattingContext::CreateDisplayContentForLineFromCachedContent(
    const ConstraintsForInlineContent &constraints, InlineLayoutResult &layoutResult) noexcept
  {
    auto &inlineContentCache = GetInlineContentCache();

    if (!inlineContentCache.MaximumIntrinsicWidthLineContent() || !inlineContentCache.MaximumContentSize())
    {
      return false;
    }

    auto horizontalAvailableSpace = constraints.Horizontal().LogicalWidth;
    if (*inlineContentCache.MaximumContentSize() > horizontalAvailableSpace.ToFloat())
    {
      inlineContentCache.ClearMaximumIntrinsicWidthLineContent();
      return false;
    }
    if (GetFloatingContext().HasFloatsBelow(constraints.LogicalTop()))
    {
      inlineContentCache.ClearMaximumIntrinsicWidthLineContent();
      return false;
    }

    auto &lineContent = *inlineContentCache.MaximumIntrinsicWidthLineContent();
    auto restoreTrimmedTrailingWhitespaceIfApplicable = [&]() -> Maybe<bool>
    {
      // Special 'line-break: -internal-after-white-space' behavior where min/max width trims trailing
      // whitespace, while layout should preserve _overflowing_ trailing whitespace.
      if (Root().Style().LineBreak() != css::computed::LineBreak::InternalAfterWhiteSpace
          || !lineContent.TrimmedTrailingWhitespaceWidth)
      {
        return null;
      }
      if (LayoutUnit::FromFloatCeil(lineContent.Content.LogicalWidth).ToFloat() + LayoutUnit::Epsilon()
          <= horizontalAvailableSpace.ToFloat())
      {
        return null;
      }
      if (!Line::RestoreTrimmedTrailingWhitespace(lineContent.TrimmedTrailingWhitespaceWidth,
                                                  lineContent.Runs, lineContent.ItemRange,
                                                  inlineContentCache.GetInlineItems().Content()))
      {
        krys_debug_assert(false);
        return false;
      }
      lineContent.Content.LogicalWidth += lineContent.TrimmedTrailingWhitespaceWidth;
      lineContent.Content.LogicalRightIncludingNegativeMargin += lineContent.TrimmedTrailingWhitespaceWidth;
      lineContent.TrimmedTrailingWhitespaceWidth = {};
      return true;
    };
    auto successfullyTrimmed = restoreTrimmedTrailingWhitespaceIfApplicable();
    if (successfullyTrimmed && !*successfullyTrimmed)
    {
      inlineContentCache.ClearMaximumIntrinsicWidthLineContent();
      return false;
    }

    lineContent.Geometry.LogicalTopLeft = {constraints.Horizontal().LogicalLeft.ToFloat(),
                                           constraints.LogicalTop().ToFloat()};
    lineContent.Geometry.LogicalWidth = constraints.Horizontal().LogicalWidth.ToFloat();
    lineContent.Content.LogicalLeft = InlineFormattingUtils::HorizontalAlignmentOffset(
      Root().Style(), lineContent.Content.LogicalWidth, lineContent.Geometry.LogicalWidth,
      lineContent.Hanging.LogicalWidth, true);
    auto lineBox = LineBoxBuilder {*this, lineContent}.Build({});
    (void)CreateDisplayContentForInlineContent(lineBox, lineContent, constraints,
                                               layoutResult.DisplayContent);
    return true;
  }

  bool InlineFormattingContext::CreateDisplayContentForEmptyInlineContent(
    const ConstraintsForInlineContent &constraints, const InlineItemList &inlineItemList,
    InlineLayoutResult &layoutResult) noexcept
  {
    if (!IsEmptyInlineContent(inlineItemList))
    {
      return false;
    }

    auto emptyLineBreakingResult = LineLayoutResult {};
    emptyLineBreakingResult.Geometry.LogicalTopLeft = {constraints.Horizontal().LogicalLeft.ToFloat(),
                                                       constraints.LogicalTop().ToFloat()};
    emptyLineBreakingResult.Geometry.LogicalWidth = constraints.Horizontal().LogicalWidth.ToFloat();
    auto lineBox = LineBoxBuilder {*this, emptyLineBreakingResult}.Build({});
    (void)CreateDisplayContentForInlineContent(lineBox, emptyLineBreakingResult, constraints,
                                               layoutResult.DisplayContent);
    return true;
  }

  void InlineFormattingContext::InitializeInlineLayoutState(const LayoutState &globalLayoutState) noexcept
  {
    auto &inlineLayoutState = GetLayoutState();

    if (auto limitLinesValue = Root().Style().HyphenateLimitLines().TryValue())
    {
      inlineLayoutState.SetHyphenationLimitLines(static_cast<size_t>(limitLinesValue->Value));
    }
    // FIXME: Remove when IFC takes care of running layout on inline-blocks.
    inlineLayoutState.SetShouldNotSynthesizeInlineBlockBaseline();
    if (globalLayoutState.InStandardsMode())
    {
      inlineLayoutState.SetInStandardsMode();
    }
    if (globalLayoutState.InQuirksMode())
    {
      inlineLayoutState.SetInQuirksMode();
    }
    if (globalLayoutState.IsTextShapingAcrossInlineBoxesEnabled())
    {
      inlineLayoutState.SetShouldShapeTextAcrossInlineBoxes();
    }
  }

  const BoxGeometry &InlineFormattingContext::GeometryForBox(const Box &layoutBox,
                                                             Maybe<EscapeReason> escapeReason) const noexcept
  {
#ifndef NDEBUG
    krys_debug_assert(IsOkToAccessBoxGeometry(layoutBox, Root(), escapeReason));
#else
    (void)escapeReason;
#endif
    return GeometryForBoxOnLine(layoutBox, _isOnFirstLine);
  }

  const BoxGeometry &InlineFormattingContext::GeometryForBoxOnLine(const Box &layoutBox,
                                                                   bool isOnFirstLine) const noexcept
  {
    const auto *geometry = isOnFirstLine ? _globalLayoutState.FirstLineGeometryForBox(layoutBox) : nullptr;
    return geometry ? *geometry : _globalLayoutState.GeometryForBox(layoutBox);
  }

  BoxGeometry &InlineFormattingContext::GeometryForBox(const Box &layoutBox) noexcept
  {
#ifndef NDEBUG
    krys_debug_assert(IsOkToAccessBoxGeometry(layoutBox, Root(), null));
#endif
    return GeometryForBoxOnLine(layoutBox, _isOnFirstLine);
  }

  BoxGeometry &InlineFormattingContext::GeometryForBoxOnLine(const Box &layoutBox,
                                                             bool isOnFirstLine) noexcept
  {
    auto *geometry = isOnFirstLine ? _globalLayoutState.FirstLineGeometryForBox(layoutBox) : nullptr;
    return geometry ? *geometry : _globalLayoutState.EnsureGeometryForBox(layoutBox);
  }

  void InlineFormattingContext::RebuildInlineItemListIfNeeded(InlineDamage *lineDamage) noexcept
  {
    auto &inlineContentCache = GetInlineContentCache();
    auto inlineItemListNeedsUpdate =
      inlineContentCache.GetInlineItems().IsEmpty() || (lineDamage && lineDamage->IsInlineItemListDirty());
    if (!inlineItemListNeedsUpdate)
    {
      return;
    }

    auto startPositionForInlineItemsBuilding = [&]() -> InlineItemPosition
    {
      if (!lineDamage)
      {
        krys_debug_assert(inlineContentCache.GetInlineItems().IsEmpty());
        return {};
      }
      if (auto startPosition = lineDamage->LayoutStartPosition())
      {
        if (lineDamage->Reasons().contains(InlineDamage::Reason::Pagination))
        {
          // FIXME: We don't support partial rebuild with certain types of content. Let's just re-collect
          // inline items.
          return {};
        }
        return startPosition->InlineItemPos;
      }
      // Unsupported damage. Need to run full build/layout.
      return {};
    };
    InlineItemsBuilder {inlineContentCache, Root()}.Build(startPositionForInlineItemsBuilding());
    inlineContentCache.SetFirstLineText(nullptr);
    if (&Root().FirstLineStyle() != &Root().Style()
        && std::ranges::any_of(inlineContentCache.GetInlineItems().Content(),
                               [](const InlineItem &item)
                               {
                                 const auto *text = DynamicDowncast<InlineTextBox>(item.LayoutBox());
                                 return text && text->FirstLineText();
                               }))
    {
      auto firstLineText = CreateUnique<InlineContentCache>();
      InlineItemsBuilder {*firstLineText, Root(), true}.Build({});
      inlineContentCache.SetFirstLineText(krys::move(firstLineText));
    }
    if (lineDamage)
    {
      lineDamage->SetInlineItemListClean();
    }
    inlineContentCache.ClearMaximumIntrinsicWidthLineContent();
  }
}
