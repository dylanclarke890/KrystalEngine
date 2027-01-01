#include "Krystal.Core/Containers/SmallHashMap.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Core/Utils/ScopeExit.hpp"
#include "Krystal.Web/BoxLayout/Block/BoxQueries.hpp"
#include "Krystal.Web/BoxLayout/BoxLayout.hpp"
#include "Krystal.Web/BoxLayout/Floats/FloatQueries.hpp"
#include "Krystal.Web/BoxLayout/FormControls/FileInputLayout.hpp"
#include "Krystal.Web/BoxLayout/FormControls/ListBoxLayout.hpp"
#include "Krystal.Web/BoxLayout/FormControls/MenuListLayout.hpp"
#include "Krystal.Web/BoxLayout/FormControls/SliderLayout.hpp"
#include "Krystal.Web/BoxLayout/FormControls/TextControlLayout.hpp"
#include "Krystal.Web/BoxLayout/Inline/CaretWidth.hpp"
#include "Krystal.Web/BoxLayout/Inline/EditedLines.hpp"
#include "Krystal.Web/BoxLayout/Inline/InlineFormattingConstraints.hpp"
#include "Krystal.Web/BoxLayout/Inline/InlineFormattingContext.hpp"
#include "Krystal.Web/BoxLayout/Inline/InlineItemCopy.hpp"
#include "Krystal.Web/BoxLayout/Inline/ListMarkerBounds.hpp"
#include "Krystal.Web/BoxLayout/Positioned/RelativePosition.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutBoxInlines.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutInitialContainingBlock.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutInlineTextBox.hpp"
#include "Krystal.Web/CSS/Lists/Computed/ListStyleType.hpp"
#include "Krystal.Web/DOM/Nodes/PseudoElement.hpp"
#include "Krystal.Web/Graphics/Geometry/BoxSides.hpp"
#include "Krystal.Web/Graphics/TextRuns/TextRun.hpp"
#include "Krystal.Web/HTML/Elements/HTMLSelectElement.hpp"

#include <algorithm>
#include <cmath>
#include <ranges>
#include <utility>

namespace krys::web::layout
{
  void BoxLayout::UseInlineContentOfBoxes() noexcept
  {
    _layoutState->UseInlineContentOfBoxes();
  }

  void BoxLayout::LayoutBoxInInlineContent(const ElementBox &box, Maybe<LayoutUnit> borderBoxWidth) noexcept
  {
    // A list marker's geometry is set with the inline boxes'.
    if (box.IsListMarkerBox())
    {
      return;
    }
    auto width = _layoutState->GeometryForBox(FormattingContext::ContainingBlock(box)).ContentBoxWidth();
    // It establishes its own block formatting context, or is replaced, so these floats are never placed
    // in.
    auto unusedFloats = CreateBlockLayoutFloats(BlockFormattingContextRootOf(box));
    auto insetContentWidth = Maybe<LayoutUnit> {};
    if (borderBoxWidth)
    {
      insetContentWidth =
        std::max(0_lu, *borderBoxWidth - ResolveBlockLayoutBoxEdges(box, width).HorizontalBorderAndPadding());
    }
    auto laidOut = LayoutBlockBox(box,
                                  {.ContainingBlockWidth = width,
                                   .ContainingBlockHeight = ContainingBlockHeight(box),
                                   .ContentWidth = insetContentWidth},
                                  unusedFloats);
    SetFloatShape(box, laidOut, width);
    if (ListBoxOf(_tree.GeneratingElement(box)))
    {
      // A list box's is a little above its bottom margin edge, as the render tree gives it, or at it with
      // layout containment, which leaves it none.
      auto aboveBottom = box.IsLayoutContainmentBox() ? 0_lu : 7_lu;
      auto marginBoxHeight =
        laidOut.Margin.Top + laidOut.Fragment.BorderBoxRect.Height() + laidOut.Margin.Bottom;
      const_cast<ElementBox &>(box).SetBaselineForIntegration(
        LayoutUnit(std::round(marginBoxHeight.ToFloat())) - aboveBottom);
      _inlineContentLayouts.insert_or_assign(&box, krys::move(laidOut));
      return;
    }
    if (SliderOf(_tree.GeneratingElement(box)))
    {
      // A slider stands on the line, its bottom margin below it, unless its writing mode isn't the line's
      // or layout containment leaves it no baseline.
      if (!box.IsLayoutContainmentBox()
          && box.Style().GetWritingMode().ComputedWritingMode()
               == box.Parent().Style().GetWritingMode().ComputedWritingMode())
      {
        const_cast<ElementBox &>(box).SetBaselineForIntegration(laidOut.Margin.Top
                                                                + laidOut.Fragment.BorderBoxRect.Height());
      }
      _inlineContentLayouts.insert_or_assign(&box, krys::move(laidOut));
      return;
    }
    const auto *control = TextControlOf(_tree.GeneratingElement(box));
    // An inline-block's baseline is its last line box's, unless it has none or it's a scroll container
    // (a file input or fieldset doesn't count, as in Chrome), when it's the bottom margin edge (which the
    // line takes when the box gives none).
    // @see https://www.w3.org/TR/CSS2/visudet.html#propdef-vertical-align
    // An inline table's is its first row's, an inline flex container's its first line's, and an inline
    // grid container's its first row's.
    auto baseline = box.IsInlineTableBox() || box.Style().Display() == css::computed::Display::InlineFlex
                        || box.Style().Display() == css::computed::Display::InlineGrid
                        || box.Style().Display() == css::computed::Display::InlineGridLanes || box.IsMathBox()
                      ? laidOut.FirstBaseline
                    : (control && IsSingleLineTextControl(*control)) || box.IsImplicitFlexBox()
                        || FileInputOf(_tree.GeneratingElement(box)) || box.IsFieldset()
                        || (!control && !box.IsScrollContainer())
                      ? laidOut.Baseline
                      : null;
    if (!box.IsFloatingPositioned() && baseline)
    {
      // The line takes it from its over edge, which is the box's bottom in inverted lines.
      const_cast<ElementBox &>(box).SetBaselineForIntegration(
        BlockLayoutParentWritingMode(box).IsLineInverted()
          ? laidOut.Margin.Bottom + laidOut.Fragment.BorderBoxRect.Height() - *baseline
          : laidOut.Margin.Top + *baseline);
    }
    else if (!box.IsFloatingPositioned() && IsThemedCheckable(box))
    {
      // A checkbox or radio button the theme draws stands on the line, its bottom margin below it.
      const_cast<ElementBox &>(box).SetBaselineForIntegration(
        laidOut.Margin.Top + LayoutUnit(laidOut.Fragment.BorderBoxRect.Height().ToInt()));
    }
    else if (!box.IsFloatingPositioned() && box.IsImplicitFlexBox()
             && !MenuListOf(_tree.GeneratingElement(box)))
    {
      // A button with no baseline has its content's bottom edge as one, rounded to a whole pixel, as the
      // render tree gives it.
      auto edges = ResolveBlockLayoutBoxEdges(box, width);
      auto contentBottom =
        laidOut.Fragment.BorderBoxRect.Height() - edges.Border.Bottom - edges.Padding.Bottom;
      const_cast<ElementBox &>(box).SetBaselineForIntegration(
        laidOut.Margin.Top + LayoutUnit(std::round(contentBottom.ToFloat())));
    }
    else if (!box.IsFloatingPositioned()
             && (control || MenuListOf(_tree.GeneratingElement(box))
                 || (box.IsReplacedBox() && box.Style().Display() == css::computed::Display::Inline)))
    {
      // An inline replaced box's or a `textarea`'s baseline is its bottom margin edge, rounded to a whole
      // pixel, as the render tree gives it.
      auto marginBoxHeight =
        laidOut.Margin.Top + laidOut.Fragment.BorderBoxRect.Height() + laidOut.Margin.Bottom;
      const_cast<ElementBox &>(box).SetBaselineForIntegration(
        LayoutUnit(std::round(marginBoxHeight.ToFloat())));
    }
    else if (!box.IsFloatingPositioned() && !box.IsReplacedBox() && !box.IsInlineTableBox()
             && box.Style().Display() == css::computed::Display::InlineBlock
             && box.Style().GetWritingMode().ComputedWritingMode()
                  != BlockLayoutParentWritingMode(box).ComputedWritingMode()
             && (HasInlineContent(box) ? !laidOut.Fragment.Lines.empty() : box.FirstChild() != nullptr))
    {
      // An inline-block with content in a writing mode other than its line's sits on its bottom margin
      // edge, rounded to a whole pixel, as the render tree gives it.
      auto marginBoxHeight =
        laidOut.Margin.Top + laidOut.Fragment.BorderBoxRect.Height() + laidOut.Margin.Bottom;
      const_cast<ElementBox &>(box).SetBaselineForIntegration(
        LayoutUnit(std::round(marginBoxHeight.ToFloat())));
    }
    _inlineContentLayouts.insert_or_assign(&box, krys::move(laidOut));
  }

  void BoxLayout::SetInlineBoxGeometries(const ElementBox &container, LayoutUnit containingBlockWidth,
                                         bool isInPlace) noexcept
  {
    for (auto *child = container.FirstChild(); child; child = child->NextSibling())
    {
      auto *inlineBox = DynamicDowncast<ElementBox>(*child);
      if (!inlineBox)
      {
        continue;
      }
      if (inlineBox->IsListMarkerBox())
      {
        SetListMarkerGeometry(*inlineBox, isInPlace);
        continue;
      }
      auto setEdges = [&](BoxGeometry &geometry, const css::ComputedStyle &style)
      {
        auto edges =
          ResolveBlockLayoutBoxEdges(style, containingBlockWidth, BlockLayoutFlowWritingMode(*inlineBox));
        edges.Border = BlockLayoutEdgesOnFlowSides(*inlineBox, edges.Border);
        edges.Padding = BlockLayoutEdgesOnFlowSides(*inlineBox, edges.Padding);
        SetBlockLayoutGeometryEdges(geometry, edges);
        SetInlineContentEdgeOrder(geometry, *inlineBox);
      };
      setEdges(_layoutState->EnsureGeometryForBox(*inlineBox), inlineBox->Style());
      if (inlineBox->IsInlineBox())
      {
        auto onFirstLine = UniquePtr<BoxGeometry> {};
        if (&inlineBox->FirstLineStyle() != &inlineBox->Style())
        {
          onFirstLine = CreateUnique<BoxGeometry>();
          setEdges(*onFirstLine, inlineBox->FirstLineStyle());
        }
        _layoutState->SetFirstLineGeometryForBox(*inlineBox, krys::move(onFirstLine));
        SetInlineBoxGeometries(*inlineBox, containingBlockWidth, isInPlace);
      }
    }
  }

  void BoxLayout::SetListMarkerGeometry(const ElementBox &marker, bool fromListItem) noexcept
  {
    const auto &style = marker.Style();
    const auto &metrics = style.MetricsOfPrimaryFont();
    auto roundedAscent = metrics.RoundedAscent();
    auto text = _tree.MarkerText(marker);
    auto isBullet = IsBulletMarker(style);
    auto width = isBullet ? LayoutUnit((roundedAscent * 2 / 3 + 1) / 2 + 2)
                          : LayoutUnit(style.GetFontCascade().Width(TextRun {.Text = text}));

    // The gap between an outside marker and the line is 7px, and for a bullet, a third of the ascent
    // more on each side.
    constexpr auto markerGap = 7;
    auto offset = roundedAscent * 2 / 3;
    auto marginStart = 0_lu;
    auto marginEnd = 0_lu;
    auto height = LayoutUnit(metrics.RoundedHeight());
    auto isImage = marker.IsListMarkerImage();
    if (isImage)
    {
      // An image is as large as it is, 7px from the line.
      auto naturalSize = ReplacedNaturalSize(marker, marker.Style().GetWritingMode());
      width = naturalSize.Width();
      height = naturalSize.Height();
      marginStart = marker.IsListMarkerOutside() ? -width - markerGap : 0_lu;
      marginEnd = LayoutUnit(markerGap);
    }
    else if (!marker.IsListMarkerOutside())
    {
      if (isBullet)
      {
        marginStart = LayoutUnit(-1);
        marginEnd = LayoutUnit(roundedAscent) - width + 1;
      }
    }
    else if (isBullet)
    {
      marginStart = LayoutUnit(-offset - markerGap - 1);
      marginEnd = LayoutUnit(offset + markerGap + 1) - width;
    }
    else if (!text.empty())
    {
      auto isString = style.ListStyleType().IsString();
      marginStart = -width - (isString ? 0_lu : LayoutUnit(offset / 2));
      marginEnd = isString ? 0_lu : LayoutUnit(offset / 2);
    }
    if (marker.IsListMarkerOutside() && fromListItem)
    {
      // Its margins are from the list item's content edge, not its line's.
      auto fromLine = 0_lu;
      const auto *listItem = &marker.Parent();
      for (;; listItem = &listItem->Parent())
      {
        const auto &geometry = _layoutState->GeometryForBox(*listItem);
        fromLine -= geometry.BorderStart() + geometry.PaddingStart();
        if (listItem->Style().Display() == css::computed::Display::ListItem
            || Is<InitialContainingBlock>(*listItem))
        {
          break;
        }
        fromLine -= geometry.MarginStart();
      }
      marginStart += fromLine;
      marginEnd -= fromLine;
      // On a nested list's first line, a marker of an item further up goes as if on a line of its own,
      // from that item's content edge: the line's inline formatting context moves it, keeping it clear of
      // the floats beside the line.
      const auto *ownListItem = _tree.GeneratingElement(marker);
      if (ownListItem && _tree.GeneratingElement(*listItem) != ownListItem)
      {
        auto nestedOffset = -_layoutState->GeometryForBox(*listItem).MarginStart();
        for (const auto *ancestor = &listItem->Parent(); !Is<InitialContainingBlock>(*ancestor);
             ancestor = &ancestor->Parent())
        {
          const auto &geometry = _layoutState->GeometryForBox(*ancestor);
          nestedOffset -= geometry.BorderStart() + geometry.PaddingStart();
          if (_tree.GeneratingElement(*ancestor) == ownListItem)
          {
            break;
          }
          nestedOffset -= geometry.MarginStart();
        }
        _nestedListMarkerOffsets.insert_or_assign(&marker, nestedOffset);
      }
    }

    auto &geometry = _layoutState->EnsureGeometryForBox(marker);
    geometry.SetBorder({});
    geometry.SetPadding({});
    geometry.SetHorizontalMargin({marginStart, marginEnd});
    geometry.SetVerticalMargin({});
    geometry.SetContentBoxWidth(width);
    geometry.SetContentBoxHeight(height);

    // An image's baseline is its bottom.
    auto &mutableMarker = const_cast<ElementBox &>(marker);
    if (isImage)
    {
      mutableMarker.SetListMarkerLayoutBounds({height.ToFloat(), 0.f});
      return;
    }
    // Its baseline is its font's, centred in its line height.
    auto fontHeight =
      std::round(LayoutUnit(metrics.Ascent).ToFloat()) + std::round(LayoutUnit(metrics.Descent).ToFloat());
    auto lineHeight = LayoutUnit::FromFloatCeil(style.ComputedLineHeight()).ToFloat();
    mutableMarker.SetBaselineForIntegration(
      LayoutUnit(std::floor(LayoutUnit(roundedAscent + (lineHeight - fontHeight) / 2).ToFloat())));
    mutableMarker.SetListMarkerLayoutBounds(ListMarkerLayoutBounds(style, text));
  }

  LayoutRect BoxLayout::LineScrollableOverflow(const ElementBox &container, const auto &line) const noexcept
  {
    auto rect = LayoutRect(line.ContentOverflow());
    const auto &style = container.Style();
    auto leftToRight = style.GetWritingMode().IsBidiLTR();
    auto horizontal = style.GetWritingMode().IsHorizontal();
    auto logicalWidth = horizontal ? rect.Width() : rect.Height();
    // Hanging right-to-left content is left out of the overflow on purpose.
    if (!leftToRight && line.ContentLogicalWidth() > logicalWidth.ToFloat())
    {
      return rect;
    }
    auto clips = container.ClipsOverflow();
    const auto &geometry = _layoutState->GeometryForBox(container);
    auto endPadding = !clips ? 0_lu : leftToRight ? geometry.PaddingEnd() : geometry.PaddingStart();
    auto *element = _tree.GeneratingElement(container);
    if (!endPadding && clips && element && element->IsRootEditableElement() && leftToRight)
    {
      endPadding = LayoutUnit(CaretWidth());
    }
    auto overflow = LayoutUnit(line.ContentLogicalWidth()) + endPadding - logicalWidth;
    if (overflow > 0)
    {
      if (horizontal)
      {
        rect.SetX(leftToRight ? rect.X() : rect.X() - overflow);
        rect.SetWidth(rect.Width() + overflow);
      }
      else
      {
        rect.SetY(leftToRight ? rect.Y() : rect.Y() - overflow);
        rect.SetHeight(rect.Height() + overflow);
      }
    }
    return rect;
  }

  bool BoxLayout::HasOnlyTextInFlow(const ElementBox &container) noexcept
  {
    for (const auto *child = container.FirstChild(); child; child = child->NextSibling())
    {
      const auto *element = DynamicDowncast<ElementBox>(*child);
      if (Is<InlineTextBox>(*child) || (child->IsLineBreakBox() && !child->HasFloatClear()))
      {
        continue;
      }
      if (!element || !child->IsInlineBox() || child->IsPositioned() || child->IsRuby()
          || !HasOnlyTextInFlow(*element))
      {
        return false;
      }
    }
    return true;
  }

  void BoxLayout::PlaceLinesAgain(inline_display::Content &content, const List<LinesInColumns::Line> &lines,
                                  BlockLayoutColumnLines &columnLines, LayoutUnit top) noexcept
  {
    auto lineTop = top.ToFloat();
    auto box = content.BoxList.begin();
    for (size_t index = 0; index < content.LineList.size(); ++index)
    {
      auto &line = content.LineList[index];
      for (;;)
      {
        const auto here = LayoutUnit(lineTop);
        const auto placed = columnLines.Place({here, lines[index].Height, 0_lu, lines[index].HasContent});
        if (placed.value_or(here) == here)
        {
          break;
        }
        lineTop = placed->ToFloat();
      }
      const auto offset = lineTop - line.LineBoxLogicalRect().Y();
      line.MoveInBlockDirection(offset);
      for (; box != content.BoxList.end() && box->LineIndex() == index; ++box)
      {
        box->MoveVertically(offset);
      }
      lineTop = line.LineBoxLogicalRect().MaxY();
    }
  }

  InlineContentLayout BoxLayout::LayoutInlineContent(const ElementBox &container, LayoutUnit width,
                                                     Maybe<LayoutUnit> height, LayoutPoint contentTopLeft,
                                                     PlacedFloats &placedFloats, BlockFlow &flow,
                                                     BoxFragment &fragment) noexcept
  {
    SetInlineBoxGeometries(container, width, true);
    auto floatsBefore = placedFloats.GetList().size();
    auto previousInlineContentTopLeft = std::exchange(_inlineContentTopLeft, contentTopLeft);
    auto *previousFlow = std::exchange(_inlineContentFlow, &flow);
    // Its first and last formatted lines are trimmed at their start and end (the other way round in
    // inverted lines), if `text-box-trim` asks for them.
    auto trimSides = BlockLayoutState::TextBoxTrim {};
    if (_textBoxTrim)
    {
      auto inverted = container.GetWritingMode().IsLineInverted();
      if (_textBoxTrim->TrimsFirstFormattedLine)
      {
        trimSides.Add(inverted ? BlockLayoutState::TextBoxTrimSide::End
                               : BlockLayoutState::TextBoxTrimSide::Start);
      }
      if (_textBoxTrim->LastFormattedLineRoot == &container)
      {
        trimSides.Add(inverted ? BlockLayoutState::TextBoxTrimSide::Start
                               : BlockLayoutState::TextBoxTrimSide::End);
      }
    }
    // Where lines run up (`sideways-lr`), the inline formatting context flips its rects in the root's
    // border box, which it takes as tall as the content box is from its top and bottom alike, so they're
    // flipped back here.
    auto rootBorderBoxSize = LayoutSize {width, 0_lu};
    auto flipped = false;
    if (auto writingMode = container.Style().GetWritingMode();
        writingMode.IsVertical() && !writingMode.IsLogicalLeftLineLeft())
    {
      rootBorderBoxSize = LayoutSize {0_lu, contentTopLeft.X() * 2 + width};
      flipped = true;
    }
    auto constraints = ConstraintsForInlineContent {
      ConstraintsForInFlowContent {HorizontalConstraints {contentTopLeft.X(), width}, contentTopLeft.Y()},
      contentTopLeft.X(), rootBorderBoxSize};
    auto nestedListMarkerOffsets = std::exchange(_nestedListMarkerOffsets, {});
    // In a column flow, each line goes where that puts it once it's laid out.
    auto *columns = PaginatingColumns(container);
    auto *columnFlow = columns ? &columns->Flow : nullptr;
    auto columnFlowTop = columns ? FlowTopOf(container) : 0_lu;
    auto columnLines = Maybe<BlockLayoutColumnLines> {};
    // How far a `<br>` ending the last line goes past it to clear floats.
    auto clearanceBelow = 0_lu;
    auto *previousColumnLines = std::exchange(_inlineContentColumnLines, nullptr);
    auto lists = InlineLayoutLists {};
    if (!_spareInlineLists.empty())
    {
      lists = krys::move(_spareInlineLists.back());
      _spareInlineLists.pop_back();
    }
    const auto keepsLines = columnFlow && !_textBoxTrim && !_lineClamp && placedFloats.IsEmpty()
                            && container.Style().GetWritingMode().IsHorizontal()
                            && !container.Style().GetWritingMode().IsBlockFlipped()
                            && HasOnlyTextInFlow(container);
    List<LinesInColumns::Line> cachedLines;
    auto areLinesKept = false;
    auto layOutLines = [&]
    {
      if (auto cached = keepsLines ? _linesInColumns.find(&container) : _linesInColumns.end();
          cached != _linesInColumns.end() && cached->second.Left == contentTopLeft.X()
          && cached->second.Width == width)
      {
        // They go through the columns again as they came out.
        columnLines.emplace(*columnFlow, placedFloats, columnFlowTop, container.Style());
        auto content = krys::move(cached->second.Content);
        cachedLines = krys::move(cached->second.Lines);
        _linesInColumns.erase(cached);
        PlaceLinesAgain(content, cachedLines, *columnLines, contentTopLeft.Y());
        areLinesKept = true;
        return InlineLayoutResult {.DisplayContent = krys::move(content)};
      }
      cachedLines.clear();
      areLinesKept = keepsLines;
      auto marginState = BlockLayoutState::MarginState {};
      marginState.CanCollapseMarginBeforeWithChildren = flow.TopAdjoins;
      auto parentBlockLayoutState =
        BlockLayoutState {placedFloats, marginState, _lineClamp, trimSides, container.Style().TextBoxEdge()};
      if (columnFlow)
      {
        _inlineContentColumnLines =
          &columnLines.emplace(*columnFlow, placedFloats, columnFlowTop, container.Style());
        parentBlockLayoutState.SetLinePlacement(
          [&](const BlockLayoutState::LineExtent &line)
          {
            auto placed = columnLines->Place(line);
            if (keepsLines && placed == line.Top)
            {
              cachedLines.push_back({line.Height, line.HasContent});
              areLinesKept = areLinesKept && !line.MarginBefore;
            }
            return placed;
          });
        if (_textBoxTrim)
        {
          // A multi-column container's own trims the lines of each column before its first spanner at
          // their start, and of any at their end, as in Chrome.
          auto starts = _textBoxTrim->StartsOfColumns == columns->Container && !columnFlow->CurrentSetIndex();
          auto ends = _textBoxTrim->EndsOfColumns == columns->Container;
          columnLines->TrimColumns(starts, ends);
          if (starts || ends)
          {
            parentBlockLayoutState.SetLineTrim(
              [&, inverted = container.GetWritingMode().IsLineInverted()](LayoutUnit top)
              {
                auto sides = BlockLayoutState::TextBoxTrim {};
                if (columnLines->TrimsStartAt(top))
                {
                  sides.Add(inverted ? BlockLayoutState::TextBoxTrimSide::End
                                     : BlockLayoutState::TextBoxTrimSide::Start);
                }
                if (columnLines->TrimsEndAt(top))
                {
                  sides.Add(inverted ? BlockLayoutState::TextBoxTrimSide::Start
                                     : BlockLayoutState::TextBoxTrimSide::End);
                }
                return sides;
              });
          }
        }
        parentBlockLayoutState.SetFloatPlacement(
          [&](const Box &box, const FloatingContext &floatingContext,
              const HorizontalConstraints &floatConstraints)
          {
            // An initial letter stays with its line.
            if (columnFlow->IsRestarting()
                || (box.Style().GetPseudoElementType() == css::PseudoElementType::FirstLetter
                    && box.Style().InitialLetter().Drop()))
            {
              return;
            }
            const auto &floatBox = Downcast<ElementBox>(box);
            // Its own layout may add to those of the inline content, which moves them.
            auto laidOut = LaidOutBlockBox {};
            auto extent =
              PlaceFloatInColumns(*columns, floatBox, container, width, ContainingBlockHeight(floatBox),
                                  floatingContext, floatConstraints, placedFloats, laidOut);
            _inlineContentLayouts.insert_or_assign(&floatBox, krys::move(laidOut));
            columnLines->AddFloat(floatBox, extent);
          });
      }
      auto inlineFormattingContext =
        InlineFormattingContext {container, *_layoutState, parentBlockLayoutState};
      inlineFormattingContext.GetLayoutState().SetNestedListMarkerOffsets(nestedListMarkerOffsets);
      inlineFormattingContext.UseLists(std::exchange(lists, {}));
      auto content = inlineFormattingContext.Layout(constraints);
      lists.LineBoxes = inlineFormattingContext.TakeLineBoxes();
      clearanceBelow = LayoutUnit(inlineFormattingContext.GetLayoutState().ClearGapAfterLastLine());
      return content;
    };
    const auto keepLines = [&](InlineLayoutResult &laidOutLines)
    {
      if (areLinesKept && !laidOutLines.DidDiscardContent
          && laidOutLines.DisplayContent.LineList.size() == cachedLines.size())
      {
        _linesInColumns.insert_or_assign(&container, LinesInColumns {contentTopLeft.X(), width,
                                                                     krys::move(laidOutLines.DisplayContent),
                                                                     krys::move(cachedLines)});
      }
    };
    auto flowBefore = flow;
    auto lineClampBefore = _lineClamp;
    auto columnFlowPosition = columnFlow ? columnFlow->CurrentPosition() : ColumnFlow::Position {};
    auto editedLines = columnFlow || _lineClamp || _textBoxTrim || !placedFloats.IsEmpty() || !_editedText
                           || _editedText->Box != &container
                         ? null
                         : EditedLines::Find(*_editedText->OldBox, *_editedText->OldFragment, container,
                                             width, contentTopLeft);
    auto editedResult = Maybe<InlineLayoutResult> {};
    if (editedLines)
    {
      auto marginState = BlockLayoutState::MarginState {};
      marginState.CanCollapseMarginBeforeWithChildren = flow.TopAdjoins;
      auto blockLayoutState =
        BlockLayoutState {placedFloats, marginState, _lineClamp, trimSides, container.Style().TextBoxEdge()};
      editedResult = editedLines->LayOut(
        [&](const InlineLinesToLayOut &lines, bool &hasReachedKnownLines)
        {
          auto context = InlineFormattingContext {container, *_layoutState, blockLayoutState};
          auto content = context.LayoutLines(constraints, lines);
          hasReachedKnownLines = context.HasReachedKnownLines();
          return content;
        });
    }
    if (!editedResult)
    {
      editedLines = null;
    }
    else
    {
      editedLines->AddLinesBefore(fragment);
    }
    if (!editedResult && _editedText && _editedText->Box == &container)
    {
      CopyInlineItems(*_editedText->OldBox, container, _layoutState->GetInlineContentCache(container));
    }
    const auto linesBefore = editedLines ? editedLines->LinesBefore() : 0;
    auto result = editedResult ? krys::move(*editedResult) : layOutLines();
    if (columnFlow)
    {
      columnLines->End();
      while (columnFlow->RestartsAfter(columnFlowPosition))
      {
        // The flow breaks before one of them.
        columnFlow->GoBackTo(columnFlowPosition);
        placedFloats.RemoveAfter(floatsBefore);
        flow = flowBefore;
        _lineClamp = lineClampBefore;
        keepLines(result);
        result = layOutLines();
        columnLines->End();
      }
    }
    const auto &displayContent = result.DisplayContent;
    auto keepLists = MakeScopeExit(
      [&]
      {
        keepLines(result);
        result.DisplayContent.Clear();
        lists.DisplayContent = krys::move(result.DisplayContent);
        _spareInlineLists.push_back(krys::move(lists));
      });

    // The inline formatting context's rects are visual but for the block direction: in vertical writing
    // modes, transposed from the logical coordinates block layout works in.
    auto vertical = container.Style().GetWritingMode().IsVertical();
    auto unflipped = [&](auto rect)
    {
      if (flipped)
      {
        rect.SetX(decltype(rect.X())(rootBorderBoxSize.Height()) - rect.MaxX());
      }
      return rect;
    };
    auto logicalRect = [&](const auto &visual)
    {
      auto rect = LayoutRect(visual);
      return vertical ? unflipped(rect.TransposedRect()) : rect;
    };

    auto laidOut = InlineContentLayout {};
    // The first and last baselines of each line with content.
    SmallList<std::pair<Maybe<LayoutUnit>, Maybe<LayoutUnit>>, 4> lineBaselines;
    List<ColumnPlacements::Line> linePlacements;
    auto placedLineCount = size_t {0};
    fragment.Lines.reserve(fragment.Lines.size() + displayContent.LineList.size());
    for (const auto &line : displayContent.LineList)
    {
      LineFragment lineFragment;
      lineFragment.LineBoxRect = logicalRect(line.LineBoxRect());
      lineFragment.LogicalBottom = line.LineBoxLogicalRect().MaxY();
      lineFragment.IsFirst = fragment.Lines.empty();
      if (columnFlow)
      {
        // The column flow had those with content come to it in order.
        auto &placement = linePlacements.emplace_back();
        if (line.HasContentfulInFlowBox() && !line.HasBlockLevelBox())
        {
          placement.Column = columnLines->Columns()[placedLineCount++];
        }
      }
      lineFragment.ContentTop = LayoutUnit(line.EnclosingContentLogicalTop());
      lineFragment.ContentBottom = LayoutUnit(line.EnclosingContentLogicalBottom());
      lineFragment.ScrollableOverflow = logicalRect(LineScrollableOverflow(container, line));
      if (auto ellipsis = line.GetEllipsis())
      {
        lineFragment.EllipsisRect = logicalRect(ellipsis->VisualRect);
        lineFragment.EllipsisText = utf8_string(ellipsis->Text.View());
      }
      lineFragment.Items.reserve(line.BoxCount());
      fragment.Lines.push_back(krys::move(lineFragment));
      auto &baselines = lineBaselines.emplace_back();
      if (line.HasContentfulInFlowBox())
      {
        // It's from the line's over edge, which is its far one in inverted lines, and rounded towards
        // that.
        auto snapped = [&](float baseline)
        {
          return LayoutUnit(InlineFormattingUtils::SnapToInt(baseline, container,
                                                             InlineFormattingUtils::SnapDirection::Floor));
        };
        baselines.first = baselines.second =
          container.GetWritingMode().IsLineInverted()
            ? LayoutUnit(line.LineBoxLeft() + line.LineBoxWidth()) - snapped(line.Baseline())
            : snapped((vertical ? line.LineBoxLeft() : line.LineBoxTop()) + line.Baseline());
        fragment.Lines.back().Baseline = baselines.first;
      }
    }
    laidOut.LineCount = displayContent.LineList.size();
    auto firstLine = fragment.Lines.size() - displayContent.LineList.size();
    // Relatively positioned inline boxes move with what's in them.
    SmallHashMap<const Box *, LayoutSize> relativeOffsets;
    SmallHashMap<const Box *, LayoutSize> firstLineRelativeOffsets;
    auto relativeOffset = [&](const Box &box, bool isOnFirstLine = false)
    {
      auto offset = LayoutSize {};
      auto &offsets = isOnFirstLine ? firstLineRelativeOffsets : relativeOffsets;
      for (const auto *ancestor = &box; ancestor != &container; ancestor = &ancestor->Parent())
      {
        if (!isOnFirstLine && !ancestor->IsRelativelyPositioned())
        {
          continue;
        }
        auto it = offsets.find(ancestor);
        if (it == offsets.end())
        {
          it = offsets
                 .insert_or_assign(ancestor, RelativePositionOffset(*ancestor, width, height, isOnFirstLine))
                 .first;
        }
        offset += it->second;
      }
      return offset;
    };

    // Each box's first and last display boxes, which the inline formatting context leaves unmarked on
    // lines with bidi content, as the render tree's integration marks them.
    struct DisplayBoxRange
    {
      size_t First;
      size_t Last;
    };

    SmallHashMap<const Box *, DisplayBoxRange> displayBoxRanges;
    for (size_t index = 0; index < displayContent.BoxList.size(); ++index)
    {
      const auto &displayBox = displayContent.BoxList[index];
      if (displayBox.IsRootInlineBox())
      {
        continue;
      }
      displayBoxRanges
        .try_emplace(&BoxInTree(displayBox.LayoutBox()), DisplayBoxRange {.First = index, .Last = index})
        .first->second.Last = index;
    }
    // The text fragments of the line that are shaped as one, from line-left, with where each starts.
    List<std::pair<size_t, float>> shapedItems;
    for (size_t index = 0; index < displayContent.BoxList.size(); ++index)
    {
      const auto &displayBox = displayContent.BoxList[index];
      auto &lineFragment = fragment.Lines[firstLine + (displayBox.LineIndex() - linesBefore)];
      if (displayBox.IsRootInlineBox())
      {
        lineFragment.RootInlineBoxRect = logicalRect(displayBox.VisualRectIgnoringBlockDirection());
        continue;
      }
      // A block inside an inline box has a fragment of its own, which its line doesn't hold.
      if (displayBox.LayoutBox().IsBlockLevelBox() && displayBox.LayoutBox().IsInFlow())
      {
        lineFragment.HeldBlock = ShareCheckedPtr<const Box>(&displayBox.LayoutBox());
        if (columnFlow)
        {
          linePlacements[(displayBox.LineIndex() - linesBefore)].HeldBlock = &displayBox.LayoutBox();
        }
        // Its baselines are the line's, if it has any.
        auto &baselines = lineBaselines[(displayBox.LineIndex() - linesBefore)];
        baselines = {};
        if (auto block = _inlineContentLayouts.find(&displayBox.LayoutBox());
            block != _inlineContentLayouts.end())
        {
          auto fromContainer = [&](Maybe<LayoutUnit> baseline) -> Maybe<LayoutUnit>
          {
            if (!baseline)
            {
              return null;
            }
            auto top = block->second.Fragment.BorderBoxRect.Y();
            return LayoutUnit(InlineFormattingUtils::SnapToInt((top + *baseline).ToFloat(), container,
                                                               InlineFormattingUtils::SnapDirection::Floor));
          };
          baselines = {fromContainer(block->second.FirstBaseline), fromContainer(block->second.Baseline)};
          if (columnFlow)
          {
            PlaceBaselinesInColumns(Downcast<ElementBox>(displayBox.LayoutBox()),
                                    {baselines.first, baselines.second, baselines.second}, columnFlowTop);
          }
        }
        continue;
      }
      InlineFragment item;
      item.IsOnFirstLine = displayBox.IsFirstFormattedLine();
      item.BidiLevel = static_cast<uint8>(displayBox.BidiLevel());
      item.GeneratingBox = ShareCheckedPtr<const Box>(&BoxInTree(displayBox.LayoutBox()));
      auto visualRect = displayBox.VisualRectIgnoringBlockDirection();
      if (vertical)
      {
        visualRect = unflipped(visualRect.TransposedRect());
      }
      item.Rect = LayoutRect(visualRect);
      auto itemOffset = relativeOffset(displayBox.LayoutBox(), item.IsOnFirstLine);
      item.Rect.Move(itemOffset);
      item.TextLeft = visualRect.X() + itemOffset.Width().ToFloat();
      item.TextTop = visualRect.Y() + itemOffset.Height().ToFloat();
      item.LineLeft = item.TextLeft;
      item.LineRight = item.TextLeft + visualRect.Width();
      const auto &range = displayBoxRanges.find(item.GeneratingBox.get())->second;
      item.IsFirstForBox = index == range.First;
      item.IsLastForBox = index == range.Last;
      item.IsFullyTruncated = displayBox.IsFullyTruncated();
      if (displayBox.IsText())
      {
        auto inkOverflow = displayBox.InkOverflow();
        item.InkOverflow =
          EnclosingLayoutRect(vertical ? unflipped(inkOverflow.TransposedRect()) : inkOverflow);
        item.InkOverflow.Move(itemOffset);
        const auto &line = displayContent.LineList[(displayBox.LineIndex() - linesBefore)];
        const auto &text = displayBox.GetText();
        auto expansion = displayBox.GetExpansion();
        const auto &textBox = Downcast<InlineTextBox>(displayBox.LayoutBox());
        item.TextStart = textBox.OffsetInTree(text.Start());
        item.TextEnd = textBox.OffsetInTree(text.End());
        // What it shows is part of the content of its own box, unless that's another's on the first line.
        if (const auto shown = text.RenderedContent();
            &textBox == item.GeneratingBox.get() && !text.HasAdjustedContent())
        {
          item.ShowContent(static_cast<uint32>(text.Start()), static_cast<uint32>(shown.size()));
        }
        else
        {
          item.ShowText(shown);
        }
        item.LeadingWordSpacing =
          displayBox.IsWordSeparator() ? displayBox.Style().GetFontCascade().WordSpacing() : 0.f;
        item.VisibleTextLength = text.PartiallyVisibleContentLength();
        item.VisibleTextIsAtEnd =
          container.Style().GetWritingMode().IsBidiLTR() == (displayBox.BidiLevel() % 2 == 1);
        item.TextLogicalLeft =
          visualRect.X() - ((vertical ? line.LineBoxTop() : line.LineBoxLeft()) + line.ContentLogicalLeft());
        item.Expansion = expansion.HorizontalExpansion;
        item.ExpansionBehavior = expansion.Behavior;
        item.Direction = displayBox.BidiLevel() % 2 ? text::TextDirection::RTL : text::TextDirection::LTR;
      }
      else if (displayBox.IsSoftLineBreak())
      {
        // It shows none of the text, but says where in it it is.
        item.TextStart =
          Downcast<InlineTextBox>(displayBox.LayoutBox()).OffsetInTree(displayBox.GetText().Start());
        item.TextEnd = item.TextStart;
      }
      else if (const auto &box = displayBox.LayoutBox(); box.IsListMarkerBox())
      {
        // A list marker's fragment goes where the line put it.
        const auto &geometry = _layoutState->GeometryForBox(box);
        BoxFragment markerFragment;
        markerFragment.GeneratingBox = ShareCheckedPtr<const Box>(&box);
        markerFragment.BorderBoxRect = LayoutRect(item.Rect.Location(), geometry.ContentBoxSize());
        markerFragment.ContentBoxRect = LayoutRect(LayoutPoint {}, geometry.ContentBoxSize());
        markerFragment.EnsureRareData().MarkerText = utf8_string(_tree.MarkerText(box));
        markerFragment.EnsureRareData().GeneratedImage = _tree.GeneratedImage(box);
        fragment.Children.push_back(krys::move(markerFragment));
      }
      else if (displayBox.IsAtomicInlineBox())
      {
        // An atomic inline-level box's own fragment goes where the line put it, with its content.
        if (auto it = _inlineContentLayouts.find(&displayBox.LayoutBox()); it != _inlineContentLayouts.end())
        {
          auto atomicFragment = krys::move(it->second.Fragment);
          _inlineContentLayouts.erase(it);
          atomicFragment.BorderBoxRect =
            LayoutRect(item.Rect.Location(), atomicFragment.BorderBoxRect.Size());
          fragment.Children.push_back(krys::move(atomicFragment));
        }
      }
      auto &items = fragment.Lines[firstLine + (displayBox.LineIndex() - linesBefore)].Items;
      items.push_back(krys::move(item));
      if (displayBox.IsText())
      {
        // Text shaped as one runs from right to left, so its end comes first.
        const auto &text = displayBox.GetText();
        if (text.IsAtShapingBoundaryEnd())
        {
          shapedItems.clear();
        }
        if (text.IsAtShapingBoundaryEnd() || !shapedItems.empty())
        {
          shapedItems.emplace_back(items.size() - 1, visualRect.X());
        }
        if (text.IsAtShapingBoundaryStart() && !shapedItems.empty())
        {
          StringBuilder shapedText;
          for (const auto &[itemIndex, left] : shapedItems | std::views::reverse)
          {
            items[itemIndex].Shaped =
              ShapedText {{}, static_cast<uint32>(shapedText.Length()), shapedItems.front().second - left};
            shapedText.Append(items[itemIndex].RenderedText());
          }
          for (const auto &[itemIndex, left] : shapedItems)
          {
            items[itemIndex].Shaped->Text = shapedText.ToString();
          }
          shapedItems.clear();
        }
      }
    }

    if (editedLines)
    {
      editedLines->AddLinesAfter(fragment);
      laidOut.LineCount = fragment.Lines.size();
      for (const auto &line : fragment.Lines)
      {
        laidOut.FirstBaseline = laidOut.FirstBaseline ? laidOut.FirstBaseline : line.Baseline;
        laidOut.Baseline = line.Baseline ? line.Baseline : laidOut.Baseline;
        if (line.Baseline)
        {
          flow.MoveTo(line.LineBoxRect.MaxY() - contentTopLeft.Y());
        }
      }
      _inlineContentTopLeft = previousInlineContentTopLeft;
      _inlineContentFlow = previousFlow;
      _inlineContentColumnLines = previousColumnLines;
      return laidOut;
    }

    // The blocks moved the flow as they were laid out; the lines after them do if any has content, rather
    // than only collapsed white space.
    for (auto index = displayContent.LineList.size(); index-- > 0;)
    {
      const auto &lineFragment = fragment.Lines[firstLine + index];
      if (lineFragment.HeldBlock)
      {
        break;
      }
      if (displayContent.LineList[index].HasContentfulInFlowBox())
      {
        auto bottom = lineFragment.LineBoxRect.MaxY();
        if (columnFlow)
        {
          auto end = columnFlow->Continue(columnFlowTop + bottom);
          bottom = columnFlow->Fill(end, end + clearanceBelow, true) - columnFlowTop;
        }
        else
        {
          bottom += clearanceBelow;
        }
        flow.MoveTo(bottom - contentTopLeft.Y());
        break;
      }
    }

    for (size_t index = 0; index < lineBaselines.size(); ++index)
    {
      const auto &[firstBaseline, lastBaseline] = lineBaselines[index];
      laidOut.FirstBaseline = laidOut.FirstBaseline ? laidOut.FirstBaseline : firstBaseline;
      laidOut.Baseline = lastBaseline ? lastBaseline : laidOut.Baseline;
      if (columnFlow && columns->ParallelBoxes.empty() && linePlacements[index].Column && firstBaseline
          && lastBaseline)
      {
        linePlacements[index].ContentBaselines = {
          columnFlowTop + *firstBaseline, columnFlowTop + *lastBaseline, columnFlowTop + *lastBaseline};
      }
    }
    if (columnFlow)
    {
      krys_debug_assert(columnFlow->IsRestarting() || placedLineCount == columnLines->Columns().size());
      columns->Placements.Lines.insert_or_assign(&container, krys::move(linePlacements));
    }

    // The floats the lines placed, where they put them in the container.
    const auto &floats = placedFloats.GetList();
    for (auto index = floatsBefore; index < floats.size(); ++index)
    {
      const auto *floatBox = floats[index].LayoutBox();
      auto it = floatBox ? _inlineContentLayouts.find(floatBox) : _inlineContentLayouts.end();
      if (it == _inlineContentLayouts.end())
      {
        continue;
      }
      auto floatFragment = krys::move(it->second.Fragment);
      _inlineContentLayouts.erase(it);
      const auto &rect = floatFragment.BorderBoxRect;
      auto position = BoxGeometry::BorderBoxTopLeft(_layoutState->GeometryForBox(*floatBox));
      auto offset = relativeOffset(*floatBox);
      position.Move(offset);
      if (columns && columns->Placements.Blocks.contains(floatBox))
      {
        columns->Placements.Blocks[floatBox].RelativeOffset = offset;
      }
      floatFragment.BorderBoxRect = LayoutRect(position, rect.Size());
      fragment.Children.push_back(krys::move(floatFragment));
    }

    // The blocks inside inline boxes, where their lines put them.
    AddBlocksInInlineContent(container, fragment, relativeOffset);
    _inlineContentTopLeft = previousInlineContentTopLeft;
    _inlineContentFlow = previousFlow;
    _inlineContentColumnLines = previousColumnLines;

    // The absolutely positioned boxes in the lines, at the static positions the lines gave them, and
    // placed now if a positioned inline box on them contains them.
    AddOutOfFlowPlaceholders(container, fragment, relativeOffset, contentTopLeft.X() + width,
                             container.Style().GetWritingMode().IsBidiLTR()
                               ? null
                               : Maybe<LayoutUnit>(contentTopLeft.X() * 2 + width));
    PlaceOutOfFlowBoxesInInlineBoxes(container, fragment);
    return laidOut;
  }

  void BoxLayout::PlaceOutOfFlowBoxesInInlineBoxes(const ElementBox &container,
                                                   BoxFragment &fragment) noexcept
  {
    for (auto *child = container.FirstChild(); child; child = child->NextSibling())
    {
      auto *inlineBox = DynamicDowncast<ElementBox>(*child);
      if (!inlineBox || !inlineBox->IsInlineBox())
      {
        continue;
      }
      if (inlineBox->IsContainingBlockForOutOfFlowPosition())
      {
        if (auto paddingBox = InlineBoxContainingBlockRect(*inlineBox, fragment))
        {
          PlaceOutOfFlowBoxes(*inlineBox, fragment, *paddingBox);
        }
      }
      PlaceOutOfFlowBoxesInInlineBoxes(*inlineBox, fragment);
    }
  }

  Maybe<LayoutRect> BoxLayout::InlineBoxContainingBlockRect(const ElementBox &inlineBox,
                                                            const BoxFragment &fragment) noexcept
  {
    auto first = Maybe<LayoutRect> {};
    auto last = LayoutRect {};
    auto top = LayoutUnit {};
    auto bottom = LayoutUnit {};
    for (const auto &line : fragment.Lines)
    {
      for (const auto &item : line.Items)
      {
        if (item.GeneratingBox.get() != &inlineBox)
        {
          continue;
        }
        auto border =
          ResolveBlockLayoutBoxEdges(item.Style(), 0_lu, BlockLayoutFlowWritingMode(inlineBox)).Border;
        last = LayoutRect(item.Rect.X() + border.Left, item.Rect.Y() + border.Top,
                          item.Rect.Width() - border.Left - border.Right,
                          item.Rect.Height() - border.Top - border.Bottom);
        top = first ? std::min(top, last.Y()) : last.Y();
        bottom = first ? std::max(bottom, last.MaxY()) : last.MaxY();
        first = first ? *first : last;
      }
    }
    if (!first)
    {
      return {};
    }
    auto isLeftToRight = inlineBox.Style().GetWritingMode().IsBidiLTR();
    auto left = (isLeftToRight ? *first : last).X();
    auto right = (isLeftToRight ? last : *first).MaxX();
    return LayoutRect(left, top, std::max(0_lu, right - left), std::max(0_lu, bottom - top));
  }

  void BoxLayout::LayoutBlockInInlineContent(const ElementBox &block, LayoutPoint lineTopLeft,
                                             InlineLayoutState &inlineLayoutState) noexcept
  {
    const auto *container = &block.Parent();
    while (container->IsInlineBox())
    {
      container = &container->Parent();
    }
    auto width = _layoutState->GeometryForBox(*container).ContentBoxWidth();
    auto contentTopLeft = _inlineContentTopLeft;
    auto &flow = *_inlineContentFlow;
    auto &blockLayoutState = inlineLayoutState.ParentBlockLayoutState();
    auto &marginState = blockLayoutState.GetMarginState();
    auto *columns = PaginatingColumns(*container);
    // The lines since the last block may have taken up the margins below it.
    if (!marginState.AtBeforeSideOfBlock)
    {
      auto bottom = lineTopLeft.Y();
      if (columns)
      {
        auto columnFlowTop = FlowTopOf(*container);
        bottom = columns->Flow.Continue(columnFlowTop + bottom) - columnFlowTop;
      }
      flow.MoveTo(bottom - contentTopLeft.Y(), {marginState.PositiveMargin, -marginState.NegativeMargin});
    }
    auto *columnLines = columns ? _inlineContentColumnLines : nullptr;
    if (columnLines && columnLines->End())
    {
      flow.HasContentBefore = true;
      flow.BreakAfter = ColumnBreak::Auto;
    }

    auto rect = LayoutRect(contentTopLeft, LayoutSize {width, 0_lu});
    if (columns && block.Style().ColumnSpan() == css::computed::ColumnSpan::All
        && SpannedMulticol(block) == columns->Container)
    {
      PassColumnSpanner(block, *container, contentTopLeft.Y(), blockLayoutState.GetPlacedFloats(), *columns,
                        flow);
      // The line holds an empty block in its place; the spanner's laid out with the column sets.
      auto &geometry = _layoutState->EnsureGeometryForBox(block);
      SetBlockLayoutGeometryEdges(geometry, {});
      geometry.SetContentBoxWidth(width);
      geometry.SetContentBoxHeight(0_lu);
    }
    else
    {
      auto percentageBasis = Maybe<LayoutUnit> {};
      if (auto it = _definiteContentHeights.find(container); it != _definiteContentHeights.end())
      {
        percentageBasis = it->second;
      }
      // Past the first line, the first formatted line is behind it.
      auto textBoxTrim = _textBoxTrim;
      if (_textBoxTrim && inlineLayoutState.LineCount())
      {
        _textBoxTrim->TrimsFirstFormattedLine = false;
      }
      auto laidOut = LayoutBlockInFlow(block, *container, width, percentageBasis, contentTopLeft,
                                       blockLayoutState.GetPlacedFloats(), flow);
      _textBoxTrim = textBoxTrim;
      rect = laidOut.Fragment.BorderBoxRect;
      _inlineContentLayouts.insert_or_assign(&block, krys::move(laidOut));
    }

    marginState.ResetMarginValues();
    if (marginState.AtBeforeSideOfBlock && !flow.IsAtTop)
    {
      marginState.ResetBeforeSideOfBlock();
    }
    marginState.PositiveMargin = flow.PendingMargins.Positive;
    marginState.NegativeMargin = -flow.PendingMargins.Negative;
    // The line reaches as far as the flow has got.
    auto marginBefore = contentTopLeft.Y() + flow.Height - rect.Height() - lineTopLeft.Y();
    auto &geometry = _layoutState->EnsureGeometryForBox(block);
    geometry.SetTopLeft({rect.X() - contentTopLeft.X(), marginBefore});
    geometry.SetVerticalMargin({marginBefore, 0_lu});
    if (columnLines)
    {
      columnLines->Begin(true);
    }
  }

  template <typename TOffset>
  void BoxLayout::AddBlocksInInlineContent(const ElementBox &container, BoxFragment &fragment,
                                           TOffset &relativeOffset) noexcept
  {
    for (auto *child = container.FirstChild(); child; child = child->NextSibling())
    {
      auto *childBox = DynamicDowncast<ElementBox>(*child);
      if (childBox && childBox->IsInlineBox())
      {
        AddBlocksInInlineContent(*childBox, fragment, relativeOffset);
      }
      else if (childBox && childBox->IsBlockLevelBox() && childBox->IsInFlow())
      {
        if (auto it = _inlineContentLayouts.find(childBox); it != _inlineContentLayouts.end())
        {
          auto &blockFragment = fragment.Children.emplace_back(krys::move(it->second.Fragment));
          auto offset = relativeOffset(*childBox);
          blockFragment.BorderBoxRect.Move(offset);
          if (auto *columns = PaginatingColumns(container))
          {
            columns->Placements.Blocks[childBox].RelativeOffset = offset;
          }
          _inlineContentLayouts.erase(it);
        }
      }
    }
  }

  template <typename TOffset>
  void BoxLayout::AddOutOfFlowPlaceholders(const ElementBox &container, BoxFragment &fragment,
                                           TOffset &relativeOffset, LayoutUnit contentRight,
                                           Maybe<LayoutUnit> contentLeftAndRight) noexcept
  {
    for (auto *child = container.FirstChild(); child; child = child->NextSibling())
    {
      auto *childBox = DynamicDowncast<ElementBox>(*child);
      if (!childBox || childBox->IsFloatingPositioned())
      {
        continue;
      }
      if (!childBox->IsOutOfFlowPositioned())
      {
        if (childBox->IsInlineBox())
        {
          AddOutOfFlowPlaceholders(*childBox, fragment, relativeOffset, contentRight, contentLeftAndRight);
        }
        continue;
      }
      BoxFragment placeholder;
      placeholder.GeneratingBox = ShareCheckedPtr<const Box>(childBox);
      auto staticPosition = BoxGeometry::BorderBoxTopLeft(_layoutState->GeometryForBox(*childBox));
      auto isInline = css::computed::IsInlineType(childBox->Style().OriginalDisplay());
      auto staticWidth = isInline ? 0_lu : std::max(0_lu, contentRight - staticPosition.X());
      if (isInline && contentLeftAndRight)
      {
        staticPosition.SetX(*contentLeftAndRight - staticPosition.X());
      }
      staticPosition.Move(relativeOffset(*childBox));
      placeholder.BorderBoxRect = LayoutRect(staticPosition, LayoutSize {staticWidth, 0_lu});
      fragment.Children.push_back(krys::move(placeholder));
    }
  }
}
