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

#include "Krystal.Web/BoxLayout/Tree/LayoutInlineTextBox.hpp"
#include <algorithm>

#include "Krystal.Web/BoxLayout/Inline/InlineFormattingContext.hpp"
#include "Krystal.Web/BoxLayout/Inline/InlineLineBuilder.hpp"
#include "Krystal.Web/BoxLayout/Inline/IntrinsicWidthHandler.hpp"
#include "Krystal.Web/BoxLayout/Inline/Text/TextUtil.hpp"
#include "Krystal.Web/BoxLayout/Inline/TextOnlySimpleLineBuilder.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutBoxGeometry.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutElementBox.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Properties/Computed/InitialValues.hpp"
#include "Krystal.Web/Graphics/Fonts/Cascade/FontCascade.hpp"

namespace krys::web::layout
{
  namespace
  {
    KRYS_NODISCARD bool IsBoxEligibleForNonLineBuilderMinimumWidth(const ElementBox &box) noexcept
    {
      // Note that hanging trailing content needs line builder (combination of wrapping is allowed but
      // whitespace is preserved).
      auto &style = box.Style();
      return TextUtil::IsWrappingAllowed(style)
             && (style.LineBreak() == css::computed::LineBreak::Anywhere
                 || style.WordBreak() == css::computed::WordBreak::BreakAll
                 || style.WordBreak() == css::computed::WordBreak::BreakWord)
             && !TextUtil::ShouldTrailingWhitespaceHang(style);
    }

    KRYS_NODISCARD bool
      IsContentEligibleForNonLineBuilderMaximumWidth(const ElementBox &rootBox,
                                                     const InlineItemList &inlineItemList) noexcept
    {
      if (inlineItemList.size() != 1 || rootBox.Style().TextIndent() != css::computed::InitialTextIndent())
      {
        return false;
      }

      auto *inlineTextItem = DynamicDowncast<InlineTextItem>(inlineItemList[0]);
      return inlineTextItem && !inlineTextItem->IsWhitespace();
    }

    KRYS_NODISCARD bool IsSubtreeEligibleForNonLineBuilderMinimumWidth(const ElementBox &root) noexcept
    {
      auto isSimpleBreakableContent = IsBoxEligibleForNonLineBuilderMinimumWidth(root);
      for (auto *child = root.FirstChild(); child && isSimpleBreakableContent; child = child->NextSibling())
      {
        if (child->IsFloatingPositioned())
        {
          isSimpleBreakableContent = false;
          break;
        }
        auto isInlineBoxWithInlineContent =
          child->IsInlineBox() && !child->IsInlineTextBox() && !child->IsLineBreakBox();
        if (isInlineBoxWithInlineContent)
        {
          isSimpleBreakableContent =
            IsSubtreeEligibleForNonLineBuilderMinimumWidth(Downcast<ElementBox>(*child));
        }
      }
      return isSimpleBreakableContent;
    }

    KRYS_NODISCARD bool
      IsContentEligibleForNonLineBuilderMinimumWidth(const ElementBox &rootBox,
                                                     bool mayUseSimplifiedTextOnlyInlineLayout) noexcept
    {
      return (mayUseSimplifiedTextOnlyInlineLayout && IsBoxEligibleForNonLineBuilderMinimumWidth(rootBox))
             || (!mayUseSimplifiedTextOnlyInlineLayout
                 && IsSubtreeEligibleForNonLineBuilderMinimumWidth(rootBox));
    }

    KRYS_NODISCARD bool
      MayUseContentWidthBetweenLineBreaksAsMaximumSize(const ElementBox &rootBox,
                                                       const InlineItemList &inlineItemList) noexcept
    {
      if (!TextUtil::ShouldPreserveSpacesAndTabs(rootBox))
      {
        return false;
      }
      for (auto &inlineItem : inlineItemList)
      {
        if (auto *inlineTextItem = DynamicDowncast<InlineTextItem>(inlineItem);
            inlineTextItem && !inlineTextItem->Width())
        {
          // We can't accumulate individual inline items when width depends on position (e.g. tab).
          return false;
        }
      }
      return true;
    }
  }

  IntrinsicWidthHandler::IntrinsicWidthHandler(InlineFormattingContext &inlineFormattingContext,
                                               const InlineContentCache::InlineItems &inlineItems,
                                               const InlineContentCache *firstLineText) noexcept
      : _inlineFormattingContext(inlineFormattingContext), _inlineItems(inlineItems)
  {
    auto initializeRangeAndTextOnlyBuilderEligibility = [&]
    {
      _inlineItemRange = {0, inlineItems.Content().size()};
      if (firstLineText)
      {
        _firstLineItems = &firstLineText->GetInlineItems().Content();
        return;
      }
      _mayUseSimplifiedTextOnlyInlineLayoutInRange =
        TextOnlySimpleLineBuilder::IsEligibleForSimplifiedInlineLayoutByStyle(FormattingContextRoot());
      if (!_mayUseSimplifiedTextOnlyInlineLayoutInRange)
      {
        return;
      }

      _mayUseSimplifiedTextOnlyInlineLayoutInRange =
        inlineItems.HasTextAndLineBreakOnlyContent() && !inlineItems.RequiresVisualReordering();
      if (!_mayUseSimplifiedTextOnlyInlineLayoutInRange)
      {
        return;
      }
      // Non-bidi text only content maybe nested inside inline boxes e.g. <div>simple text</div>,
      // <div><span>simple text inside inline box</span></div> or <div>some text<span>and some more inside
      // inline box</span></div>
      auto inlineBoxCount = inlineItems.InlineBoxCount();
      if (!inlineBoxCount)
      {
        return;
      }

      auto &inlineItemList = inlineItems.Content();
      auto inlineBoxStartAndEndInlineItemsCount = 2 * inlineBoxCount;
      krys_debug_assert(inlineBoxStartAndEndInlineItemsCount <= inlineItemList.size());

      _mayUseSimplifiedTextOnlyInlineLayoutInRange =
        inlineBoxStartAndEndInlineItemsCount < inlineItemList.size();
      if (!_mayUseSimplifiedTextOnlyInlineLayoutInRange)
      {
        return;
      }

      for (size_t index = 0; index < inlineBoxCount; ++index)
      {
        auto &inlineItem = inlineItemList[index];
        auto isNestingInlineBox =
          inlineItem.IsInlineBoxStart() && inlineItemList[inlineItems.Size() - 1 - index].IsInlineBoxEnd();
        _mayUseSimplifiedTextOnlyInlineLayoutInRange =
          isNestingInlineBox
          && !GetFormattingContext().GeometryForBox(inlineItem.LayoutBox()).HorizontalMarginBorderAndPadding()
          && TextOnlySimpleLineBuilder::IsEligibleForSimplifiedInlineLayoutByStyle(inlineItem.LayoutBox());
        if (!_mayUseSimplifiedTextOnlyInlineLayoutInRange)
        {
          return;
        }
      }
      _inlineItemRange = {inlineBoxCount, inlineItemList.size() - inlineBoxCount};
    };
    initializeRangeAndTextOnlyBuilderEligibility();
  }

  Maybe<InlineLayoutUnit> IntrinsicWidthHandler::WidestWord() const noexcept
  {
    if (_firstLineItems || !_mayUseSimplifiedTextOnlyInlineLayoutInRange || _inlineItemRange.IsEmpty())
    {
      return null;
    }
    const auto items =
      Span(GetInlineItemList())
        .subspan(_inlineItemRange.StartIndex(), _inlineItemRange.EndIndex() - _inlineItemRange.StartIndex());
    // Words may go on from one box into another.
    const auto &box = items.front().LayoutBox();
    const auto &style = box.Style();
    if (&style != &box.FirstLineStyle() || !TextUtil::IsWrappingAllowed(style)
        || TextUtil::ShouldPreserveSpacesAndTabs(box)
        || (style.WordBreak() != css::computed::WordBreak::Normal
            && style.WordBreak() != css::computed::WordBreak::KeepAll)
        || style.LineBreak() == css::computed::LineBreak::Anywhere
        || style.OverflowWrap() == css::computed::OverflowWrap::Anywhere)
    {
      return null;
    }
    auto widest = InlineLayoutUnit {};
    for (const auto &item : items)
    {
      const auto *text = DynamicDowncast<InlineTextItem>(item);
      if (!text || &text->LayoutBox() != &box || text->HasTrailingSoftHyphen())
      {
        return null;
      }
      if (text->IsWhitespace())
      {
        continue;
      }
      const auto width = text->Width();
      if (!width)
      {
        return null;
      }
      widest = std::max(widest, *width);
    }
    return widest;
  }

  InlineLayoutUnit IntrinsicWidthHandler::MinimumContentSize() noexcept
  {
    if (const auto widest = WidestWord())
    {
      return *widest;
    }

    auto minimumContentSize = InlineLayoutUnit {};

    if (!_firstLineItems
        && IsContentEligibleForNonLineBuilderMinimumWidth(FormattingContextRoot(),
                                                          _mayUseSimplifiedTextOnlyInlineLayoutInRange))
    {
      minimumContentSize = SimplifiedMinimumWidth(FormattingContextRoot());
    }
    else if (_mayUseSimplifiedTextOnlyInlineLayoutInRange)
    {
      auto simplifiedLineBuilder =
        TextOnlySimpleLineBuilder {GetFormattingContext(), LineBuilerRoot(), {}, GetInlineItemList()};
      minimumContentSize = ComputedIntrinsicWidthForConstraint(
        IntrinsicWidthMode::Minimum, simplifiedLineBuilder, MayCacheLayoutResult::No);
    }
    else
    {
      // Floats are placed in a content box with no room.
      auto lineBuilder = LineBuilder {GetFormattingContext(), {}, GetInlineItemList()};
      auto firstLineTextBuilder = Maybe<LineBuilder> {};
      if (_firstLineItems)
      {
        firstLineTextBuilder.emplace(GetFormattingContext(), HorizontalConstraints {}, *_firstLineItems);
      }
      minimumContentSize = ComputedIntrinsicWidthForConstraint(
        IntrinsicWidthMode::Minimum, lineBuilder, MayCacheLayoutResult::No,
        firstLineTextBuilder ? &*firstLineTextBuilder : nullptr);
    }

    return minimumContentSize;
  }

  InlineLayoutUnit IntrinsicWidthHandler::MaximumContentSize() noexcept
  {
    auto mayCacheLayoutResult = _mayUseSimplifiedTextOnlyInlineLayoutInRange && !_inlineItemRange.StartIndex()
                                  ? MayCacheLayoutResult::Yes
                                  : MayCacheLayoutResult::No;
    auto maximumContentSize = InlineLayoutUnit {};

    if (!_firstLineItems
        && IsContentEligibleForNonLineBuilderMaximumWidth(FormattingContextRoot(), GetInlineItemList()))
    {
      maximumContentSize = SimplifiedMaximumWidth(mayCacheLayoutResult);
    }
    else if (_mayUseSimplifiedTextOnlyInlineLayoutInRange)
    {
      if (_maximumContentWidthBetweenLineBreaks
          && MayUseContentWidthBetweenLineBreaksAsMaximumSize(FormattingContextRoot(), GetInlineItemList()))
      {
        maximumContentSize = *_maximumContentWidthBetweenLineBreaks;
      }
      else
      {
        auto simplifiedLineBuilder =
          TextOnlySimpleLineBuilder {GetFormattingContext(), LineBuilerRoot(), {}, GetInlineItemList()};
        maximumContentSize = ComputedIntrinsicWidthForConstraint(IntrinsicWidthMode::Maximum,
                                                                 simplifiedLineBuilder, mayCacheLayoutResult);
      }
    }
    else
    {
      // Floats are placed in a content box with all the room there can be.
      auto lineBuilder =
        LineBuilder {GetFormattingContext(), HorizontalConstraints {0_lu, LayoutUnit {MaxInlineLayoutUnit()}},
                     GetInlineItemList()};
      auto firstLineTextBuilder = Maybe<LineBuilder> {};
      if (_firstLineItems)
      {
        firstLineTextBuilder.emplace(GetFormattingContext(),
                                     HorizontalConstraints {0_lu, LayoutUnit {MaxInlineLayoutUnit()}},
                                     *_firstLineItems);
      }
      maximumContentSize =
        ComputedIntrinsicWidthForConstraint(IntrinsicWidthMode::Maximum, lineBuilder, mayCacheLayoutResult,
                                            firstLineTextBuilder ? &*firstLineTextBuilder : nullptr);
    }

    return maximumContentSize;
  }

  InlineLayoutUnit IntrinsicWidthHandler::ComputedIntrinsicWidthForConstraint(
    IntrinsicWidthMode intrinsicWidthMode, AbstractLineBuilder &lineBuilder,
    MayCacheLayoutResult mayCacheLayoutResult, AbstractLineBuilder *firstLineTextBuilder) noexcept
  {
    auto layoutRange = _inlineItemRange;
    auto *currentLineBuilder = &lineBuilder;
    if (firstLineTextBuilder)
    {
      currentLineBuilder = firstLineTextBuilder;
      layoutRange = {0, _firstLineItems->size()};
      firstLineTextBuilder->SetIntrinsicWidthMode(intrinsicWidthMode);
    }
    if (layoutRange.IsEmpty())
    {
      return {};
    }

    auto availableWidth = intrinsicWidthMode == IntrinsicWidthMode::Maximum ? MaxInlineLayoutUnit() : 0.f;
    auto maximumContentWidth = InlineLayoutUnit {};

    struct ContentWidthBetweenLineBreaks
    {
      InlineLayoutUnit Maximum {};
      InlineLayoutUnit Current {};
    };

    auto contentWidthBetweenLineBreaks = ContentWidthBetweenLineBreaks {};
    auto previousLineEnd = Maybe<InlineItemPosition> {};
    auto previousLine = Maybe<PreviousLine> {};
    size_t lineIndex = 0;
    auto isFirstFormattedLineCandidate = true;
    lineBuilder.SetIntrinsicWidthMode(intrinsicWidthMode);

    while (true)
    {
      auto lineLayoutResult = currentLineBuilder->LayoutInlineContent(
        {layoutRange, {0.f, 0.f, availableWidth, 0.f}}, previousLine, isFirstFormattedLineCandidate);
      // The line's floats on each side sit side by side, wherever the floats before them left room for them;
      // for the minimum, there's no room for any two, nor for one beside the content.
      auto floatContentWidth = [&]
      {
        auto startEdges = Maybe<Pair<LayoutUnit, LayoutUnit>> {};
        auto endEdges = Maybe<Pair<LayoutUnit, LayoutUnit>> {};
        for (auto &floatItem : lineLayoutResult.Floats.PlacedFloats)
        {
          mayCacheLayoutResult = MayCacheLayoutResult::No;
          auto marginBoxRect = BoxGeometry::MarginBoxRect(floatItem.GetBoxGeometry());
          auto &edges = floatItem.IsStartPositioned() ? startEdges : endEdges;
          edges = edges ? Pair<LayoutUnit, LayoutUnit> {std::min(edges->first, marginBoxRect.Left()),
                                                        std::max(edges->second, marginBoxRect.Right())}
                        : Pair<LayoutUnit, LayoutUnit> {marginBoxRect.Left(), marginBoxRect.Right()};
        }
        auto widthBetween = [](const auto &edges) -> InlineLayoutUnit
        {
          return edges ? std::max(0.f, (edges->second - edges->first).ToFloat()) : 0.f;
        };
        auto startWidth = widthBetween(startEdges);
        auto endWidth = widthBetween(endEdges);
        return intrinsicWidthMode == IntrinsicWidthMode::Minimum ? std::max(startWidth, endWidth)
                                                                 : startWidth + endWidth;
      };

      auto lineContentLogicalWidth = [&]
      {
        auto contentWidth =
          lineLayoutResult.Geometry.LogicalTopLeft.X() + lineLayoutResult.Content.LogicalWidth;
        contentWidth = intrinsicWidthMode == IntrinsicWidthMode::Minimum
                         ? std::max(contentWidth, floatContentWidth())
                         : contentWidth + floatContentWidth();
        if (lineLayoutResult.Runs.empty())
        {
          return contentWidth;
        }
        auto &leadingRun = lineLayoutResult.Runs.front();
        if (leadingRun.IsListMarkerOutside())
        {
          contentWidth -= leadingRun.LogicalRight();
        }
        return contentWidth;
      }();
      maximumContentWidth = std::max(maximumContentWidth, lineContentLogicalWidth);
      contentWidthBetweenLineBreaks.Current +=
        (lineContentLogicalWidth + lineLayoutResult.Hanging.LogicalWidth);
      if (lineLayoutResult.EndsWithLineBreak())
      {
        contentWidthBetweenLineBreaks = {
          std::max(contentWidthBetweenLineBreaks.Maximum, contentWidthBetweenLineBreaks.Current), {}};
      }

      layoutRange.Start = InlineFormattingUtils::LeadingInlineItemPositionForNextLine(
        lineLayoutResult.ItemRange.End, previousLineEnd,
        !lineLayoutResult.Floats.HasIntrusiveFloat.empty() || !lineLayoutResult.Floats.PlacedFloats.empty(),
        layoutRange.End);
      if (layoutRange.IsEmpty())
      {
        auto cacheLineBreakingResultForSubsequentLayoutIfApplicable = [&]
        {
          _maximumIntrinsicWidthResultForSingleLine = {};
          if (mayCacheLayoutResult == MayCacheLayoutResult::No)
          {
            return;
          }
          _maximumIntrinsicWidthResultForSingleLine = krys::move(lineLayoutResult);
        };
        cacheLineBreakingResultForSubsequentLayoutIfApplicable();
        break;
      }

      // Support single line only.
      mayCacheLayoutResult = MayCacheLayoutResult::No;
      previousLineEnd = layoutRange.Start;
      previousLine = PreviousLine {lineIndex++,
                                   lineLayoutResult.Content.TrailingOverflowingContentWidth,
                                   lineLayoutResult.EndsWithLineBreak(),
                                   {},
                                   krys::move(lineLayoutResult.Floats.SuspendedFloats)};
      isFirstFormattedLineCandidate &= !lineLayoutResult.HasContentfulInFlowContent();
      if (!isFirstFormattedLineCandidate && currentLineBuilder != &lineBuilder)
      {
        layoutRange = {InlineFormattingUtils::PositionAfterFirstLineText(*_firstLineItems, layoutRange.Start,
                                                                         GetInlineItemList()),
                       _inlineItemRange.End};
        previousLineEnd = layoutRange.Start;
        currentLineBuilder = &lineBuilder;
        previousLine->TrailingOverflowingContentWidth = null;
      }
    }
    _maximumContentWidthBetweenLineBreaks =
      std::max(contentWidthBetweenLineBreaks.Current, contentWidthBetweenLineBreaks.Maximum);
    return maximumContentWidth;
  }

  InlineLayoutUnit IntrinsicWidthHandler::SimplifiedMinimumWidth(const ElementBox &root) const noexcept
  {
    auto maximumWidth = InlineLayoutUnit {};

    for (auto *child = root.FirstChild(); child; child = child->NextInFlowSibling())
    {
      if (auto *inlineTextBox = DynamicDowncast<InlineTextBox>(*child))
      {
        krys_debug_assert(!TextUtil::ShouldTrailingWhitespaceHang(inlineTextBox->Style()));
        auto &fontCascade = inlineTextBox->Style().GetFontCascade();
        auto &content = inlineTextBox->Content();
        auto contentLength = content.length();
        size_t index = 0;
        auto isTreatedAsSpaceCharacter = [&](char8 character)
        {
          return character == u8' ' || character == u8'\n' || character == u8'\t';
        };
        while (index < contentLength)
        {
          auto characterLength =
            TextUtil::FirstUserPerceivedCharacterLength(*inlineTextBox, index, contentLength - index);
          krys_debug_assert(characterLength);
          auto isCollapsedWhitespace = characterLength == 1 && isTreatedAsSpaceCharacter(content[index]);
          if (!isCollapsedWhitespace)
          {
            maximumWidth = std::max(
              maximumWidth, TextUtil::Width(*inlineTextBox, fontCascade, static_cast<uint32>(index),
                                            static_cast<uint32>(index + characterLength), {},
                                            TextUtil::UseTrailingWhitespaceMeasuringOptimization::No));
          }
          index += characterLength;
        }
        continue;
      }
      if (child->IsAtomicInlineBox() || child->IsReplacedBox())
      {
        maximumWidth = std::max<InlineLayoutUnit>(
          maximumWidth, GetFormattingContext().GeometryForBox(*child).MarginBoxWidth().ToFloat());
        continue;
      }
      auto isInlineBoxWithInlineContent = child->IsInlineBox() && !child->IsLineBreakBox();
      if (isInlineBoxWithInlineContent)
      {
        auto &boxGeometry = GetFormattingContext().GeometryForBox(*child);
        maximumWidth = std::max({maximumWidth, boxGeometry.MarginBorderAndPaddingStart().ToFloat(),
                                 boxGeometry.MarginBorderAndPaddingEnd().ToFloat()});
        maximumWidth = std::max(maximumWidth, SimplifiedMinimumWidth(Downcast<ElementBox>(*child)));
        continue;
      }
    }
    return maximumWidth;
  }

  InlineLayoutUnit
    IntrinsicWidthHandler::SimplifiedMaximumWidth(MayCacheLayoutResult mayCacheLayoutResult) noexcept
  {
    krys_debug_assert(FormattingContextRoot().FirstChild()
                      && FormattingContextRoot().FirstChild() == FormattingContextRoot().LastChild());
    auto &inlineTextItem = Downcast<InlineTextItem>(GetInlineItemList()[0]);
    auto &style = inlineTextItem.FirstLineStyle();

    auto contentLogicalWidth = [&]
    {
      if (auto width = inlineTextItem.Width())
      {
        return *width;
      }
      return TextUtil::Width(inlineTextItem, style.GetFontCascade(), {});
    }();
    if (mayCacheLayoutResult == MayCacheLayoutResult::No)
    {
      return contentLogicalWidth;
    }

    auto line = Line {GetFormattingContext()};
    line.Initialize({}, true);
    line.AppendTextFast(inlineTextItem, style, contentLogicalWidth);
    auto lineContent = line.Close();

    krys_debug_assert(contentLogicalWidth == lineContent.ContentLogicalWidth);

    LineLayoutResult lineLayoutResult;
    lineLayoutResult.ItemRange = {0, 1};
    lineLayoutResult.Runs = krys::move(lineContent.Runs);
    lineLayoutResult.Content = {{}, lineContent.ContentLogicalWidth, lineContent.ContentLogicalRight, {}};
    lineLayoutResult.FirstLast = {IsFirstFormattedLine::Yes, true};
    lineLayoutResult.ContentEnding = LineLayoutResult::InlineContentEnding::Generic;
    _maximumIntrinsicWidthResultForSingleLine = krys::move(lineLayoutResult);
    return contentLogicalWidth;
  }

  const ElementBox &IntrinsicWidthHandler::FormattingContextRoot() const noexcept
  {
    return _inlineFormattingContext.Root();
  }

  const ElementBox &IntrinsicWidthHandler::LineBuilerRoot() const noexcept
  {
    if (!_inlineItemRange.StartIndex())
    {
      return FormattingContextRoot();
    }

    auto rootBoxIndex = _inlineItemRange.StartIndex() - 1;
    auto &inlineItems = GetInlineItemList();
    if (rootBoxIndex >= inlineItems.size())
    {
      krys_debug_assert(false);
      return FormattingContextRoot();
    }

    if (auto *inlineBox = DynamicDowncast<ElementBox>(inlineItems[rootBoxIndex].LayoutBox());
        inlineBox && inlineBox->IsInlineBox())
    {
      // We are running a range based line building where we only need to layout the inner text content (e.g.
      // <span>inner text content</span>)
      return *inlineBox;
    }

    krys_debug_assert(false);
    return FormattingContextRoot();
  }
}
