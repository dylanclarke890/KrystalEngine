#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Core/Utils/ScopeExit.hpp"
#include "Krystal.Web/BoxLayout/Block/BoxQueries.hpp"
#include "Krystal.Web/BoxLayout/BoxLayout-Inlines.hpp"
#include "Krystal.Web/BoxLayout/BoxLayout.hpp"
#include "Krystal.Web/BoxLayout/Floats/FloatQueries.hpp"
#include "Krystal.Web/BoxLayout/FormControls/ListBoxLayout.hpp"
#include "Krystal.Web/BoxLayout/FormControls/MenuListLayout.hpp"
#include "Krystal.Web/BoxLayout/FormControls/SliderLayout.hpp"
#include "Krystal.Web/BoxLayout/FormControls/TextControlLayout.hpp"
#include "Krystal.Web/BoxLayout/Positioned/RelativePosition.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutBoxInlines.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutInitialContainingBlock.hpp"
#include "Krystal.Web/CSS/Contain/Used/Containment.hpp"
#include "Krystal.Web/DOM/Traversal/TreeTraversal.hpp"
#include "Krystal.Web/Graphics/Geometry/BoxSides.hpp"
#include "Krystal.Web/HTML/Elements/HTMLButtonElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLSelectElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLTextAreaElement.hpp"
#include "Krystal.Web/HTML/Forms/ShadowControlParts/TextControlInnerElements.hpp"
#include "Krystal.Web/Painting/FormControls/RenderTheme.hpp"

#include <algorithm>
#include <utility>

namespace krys::web::layout
{
  LayoutUnit BoxLayout::AvailableOrthogonalSize(const ElementBox &box) const noexcept
  {
    auto writingMode = BlockLayoutFlowWritingMode(box);
    auto available = ViewportBlockExtent(writingMode);
    auto isContainingBlock = true;
    for (const auto *ancestor = &FormattingContext::ContainingBlock(box);
         !ancestor->IsInitialContainingBlock(); ancestor = &FormattingContext::ContainingBlock(*ancestor))
    {
      auto isScrollContainer = ancestor->IsScrollContainer();
      // A cell's height is only the least that it has.
      if ((std::exchange(isContainingBlock, false) || isScrollContainer) && !ancestor->IsTableCell())
      {
        const auto &style = ancestor->Style();
        auto edges = ResolveBlockLayoutBoxEdges(*ancestor, 0_lu);
        auto isParallel = style.GetWritingMode().IsVertical() == writingMode.IsVertical();
        auto fixed = [&](const auto &size) -> Maybe<LayoutUnit>
        {
          return isParallel ? ContentHeightFromStyle(*ancestor, size, null, edges)
                            : BlockLayoutContentSize(size, null, edges.HorizontalBorderAndPadding(), style);
        };
        auto size = isParallel ? fixed(style.LogicalHeight()) : fixed(style.LogicalWidth());
        auto minimum = isParallel ? fixed(style.LogicalMinHeight()) : fixed(style.LogicalMinWidth());
        auto maximum = isParallel ? fixed(style.LogicalMaxHeight()) : fixed(style.LogicalMaxWidth());
        if (size || maximum)
        {
          available =
            std::min(available, BlockLayoutClamp(size.value_or(LayoutUnit::Max()), minimum, maximum));
        }
      }
      if (isScrollContainer)
      {
        break;
      }
    }
    return available;
  }

  LaidOutBlockBox BoxLayout::LayoutOrthogonalBlockBox(
    const ElementBox &box, Maybe<LayoutUnit> definiteContainingBlockWidth,
    Maybe<LayoutUnit> containingBlockHeight, LayoutUnit contentLeft, LayoutUnit top,
    PlacedFloats &placedFloats, Maybe<LayoutUnit> insetContentWidth, Maybe<LayoutUnit> insetContentHeight,
    Maybe<BlockLayoutEdges> borders) noexcept
  {
    auto containingBlockWidth = definiteContainingBlockWidth.value_or(0_lu);
    auto flowWritingMode = BlockLayoutFlowWritingMode(box);
    auto ownWritingMode = box.Style().GetWritingMode();
    auto flowEdges = ResolveBlockLayoutBoxEdges(box, containingBlockWidth);
    auto availableInlineSize = containingBlockHeight ? *containingBlockHeight : AvailableOrthogonalSize(box);
    // Borders it's given (a cell's collapsed ones) are on its flow's sides.
    auto ownEdges = ResolveBlockLayoutBoxEdges(box.Style(), containingBlockWidth, ownWritingMode);
    if (borders)
    {
      ownEdges.Border = BlockLayoutEdgesInFlow(*borders, flowWritingMode, ownWritingMode);
    }
    _orthogonalEdges.insert_or_assign(&box, ownEdges);
    // The sizes a flex or grid container gives it are along its flow's axes.
    auto laidOut = LayoutBlockBox(box,
                                  {.ContainingBlockWidth = availableInlineSize,
                                   .ContainingBlockHeight = definiteContainingBlockWidth,
                                   .ContentWidth = insetContentHeight,
                                   .ContentHeight = insetContentWidth},
                                  placedFloats);
    _orthogonalEdges.erase(&box);

    // Its margins are on its flow's sides there, and its border box turned.
    auto margin = flowEdges.Margin;
    auto ownSize = laidOut.Fragment.BorderBoxRect.Size();
    if (!box.IsFloatingPositioned() && box.IsBlockLevelBox() && !box.IsFlexItem() && !box.IsGridItem())
    {
      SolveBlockLayoutInlineMargins(box, margin, containingBlockWidth, ownSize.Height());
    }
    laidOut.Fragment.BorderBoxRect =
      LayoutRect(LayoutPoint(contentLeft + margin.Left, top), ownSize.TransposedSize());
    // Its geometry, which the inline formatting context places floats and atomic inline-level boxes by,
    // is on the flow's sides too.
    ownEdges.Scrollbar = ScrollbarSpace(box);
    auto inFlow = [&](const BlockLayoutEdges &edges)
    {
      return BlockLayoutEdgesInFlow(edges, ownWritingMode, flowWritingMode);
    };
    auto edges = BlockLayoutBoxEdges {margin, inFlow(ownEdges.Border), inFlow(ownEdges.Padding),
                                      inFlow(ownEdges.Scrollbar)};
    auto flowSize = ownSize.TransposedSize();
    auto &geometry = _layoutState->EnsureGeometryForBox(box);
    SetBlockLayoutGeometryEdges(geometry, edges);
    geometry.SetSpaceForScrollbar(
      LayoutSize(edges.Scrollbar.Left + edges.Scrollbar.Right, edges.Scrollbar.Top + edges.Scrollbar.Bottom));
    geometry.SetContentBoxWidth(std::max(0_lu, flowSize.Width() - edges.HorizontalBorderAndPadding()));
    geometry.SetContentBoxHeight(std::max(0_lu, flowSize.Height() - edges.VerticalBorderAndPadding()));
    geometry.SetTopLeft(laidOut.Fragment.BorderBoxRect.Location());
    laidOut.Margin = margin;
    laidOut.TopMargins = AdjoiningMargins {};
    laidOut.TopMargins.Add(margin.Top);
    laidOut.BottomMargins = AdjoiningMargins {};
    laidOut.BottomMargins.Add(margin.Bottom);
    laidOut.CollapsesThrough = false;
    auto across = [&](const Maybe<LayoutUnit> &baseline) -> Maybe<LayoutUnit>
    {
      if (!baseline)
      {
        return null;
      }
      return BlockLayoutRectInFlow(LayoutRect(0_lu, *baseline, 0_lu, 0_lu), ownWritingMode, flowWritingMode,
                                   ownSize)
        .X();
    };
    laidOut.FirstBaselineAcross = across(laidOut.FirstBaseline);
    laidOut.LastBaselineAcross = across(laidOut.LastBaseline);
    laidOut.Baseline = null;
    laidOut.FirstBaseline = null;
    laidOut.LastBaseline = null;
    laidOut.ContentHeight = laidOut.Fragment.ContentBoxRect.Width();
    return laidOut;
  }

  LaidOutBlockBox BoxLayout::LayOutBlockBoxAfresh(const ElementBox &box, const LayoutConstraints &constraints,
                                                  PlacedFloats &placedFloats) noexcept
  {
    auto insetContentWidth = constraints.ContentWidth;
    auto insetContentHeight = constraints.ContentHeight;
    // A box in an orthogonal flow is laid out in its own writing mode, its inline size from its flow's
    // block size.
    if (BlockLayoutIsOrthogonal(box) && !_orthogonalEdges.contains(&box))
    {
      return LayoutOrthogonalBlockBox(
        box, constraints.ContainingBlockWidth, constraints.ContainingBlockHeight, constraints.Left,
        constraints.Top, placedFloats, insetContentWidth, insetContentHeight, constraints.Borders);
    }
    const auto &style = box.Style();
    if (box.IsScrollContainer() || css::computed::SpecifiesColumns(style)
        || TextControlOf(_tree.GeneratingElement(box)))
    {
      ++_laidOutWithState;
    }
    auto placedFloatCount = placedFloats.GetList().size();
    auto columnFlowPosition = _columns ? _columns->Flow.CurrentPosition() : ColumnFlow::Position {};
    auto layOutAgain = [&, columns = _columns, lineClamp = _lineClamp, textBoxTrim = _textBoxTrim]
    {
      if (columns)
      {
        columns->Flow.GoBackTo(columnFlowPosition);
      }
      _lineClamp = lineClamp;
      _textBoxTrim = textBoxTrim;
      return LayoutBlockBox(box, constraints, placedFloats);
    };
    if (box.IsTableBox())
    {
      // A flex or grid item's sizes are its border box's, less its borders and padding.
      auto itemEdges = ItemBoxEdges(box, constraints.ContainingBlockWidth);
      auto givenWidth = (box.IsFlexItem() || box.IsGridItem()) && insetContentWidth
                          ? Maybe<LayoutUnit>(*insetContentWidth + itemEdges.HorizontalBorderAndPadding())
                          : null;
      auto givenHeight = (box.IsFlexItem() || box.IsGridItem()) && insetContentHeight
                           ? Maybe<LayoutUnit>(*insetContentHeight + itemEdges.VerticalBorderAndPadding())
                           : null;
      auto laidOut = LayoutTableBox(box, constraints.ContainingBlockWidth, constraints.ContainingBlockHeight,
                                    constraints.Left, constraints.Top, constraints.BorderBoxWidthBesideFloats,
                                    givenWidth, givenHeight);
      if (IsMathTable(box))
      {
        // An `<mtable>` is centred on the math axis.
        // @see https://w3c.github.io/mathml-core/#table-or-matrix-mtable
        laidOut.FirstBaseline =
          LayoutUnit((laidOut.Fragment.BorderBoxRect.Height() / 2 + MathAxisHeight(style)).ToInt());
      }
      return laidOut;
    }
    auto edges = ResolveBlockLayoutBoxEdges(box, constraints.ContainingBlockWidth);
    if (auto orthogonal = _orthogonalEdges.find(&box); orthogonal != _orthogonalEdges.end())
    {
      edges = orthogonal->second;
    }
    else if (auto outOfFlow = _outOfFlowEdges.find(&box); outOfFlow != _outOfFlowEdges.end())
    {
      edges = outOfFlow->second;
    }
    if (constraints.Borders)
    {
      edges.Border = *constraints.Borders;
    }
    // Its scrollbars take room from its content: from a width or height its caller gives too.
    edges.Scrollbar = ScrollbarSpace(box);
    auto &[margin, border, padding, scrollbar] = edges;
    // Its container's `margin-trim` may trim its top margin.
    auto topIsTrimmed = _trimmedTopMargins.contains(&box);
    if (topIsTrimmed)
    {
      margin.Top = 0_lu;
    }
    auto horizontalScrollbars = scrollbar.Left + scrollbar.Right;
    auto verticalScrollbars = scrollbar.Top + scrollbar.Bottom;
    if (insetContentWidth)
    {
      insetContentWidth = std::max(0_lu, *insetContentWidth) - horizontalScrollbars;
    }
    if (insetContentHeight)
    {
      insetContentHeight = std::max(0_lu, *insetContentHeight) - verticalScrollbars;
    }
    auto horizontalBorderAndPadding = edges.HorizontalBorderAndPadding();
    auto verticalBorderAndPadding = edges.VerticalBorderAndPadding();
    auto legendSpace = 0_lu;
    auto contentWidthFromStyle = [&](const auto &length, Maybe<LayoutUnit> basis)
    {
      return BlockLayoutSizeLessScrollbars(length, basis, horizontalBorderAndPadding, horizontalScrollbars,
                                           style);
    };
    auto contentHeightFromStyle = [&](const auto &length, Maybe<LayoutUnit> basis)
    {
      // What a rendered legend adds to the border takes room from the content, and doesn't add to a
      // height that leaves the border out.
      auto height = ContentHeightFromStyle(box, length, basis, edges);
      return height && style.BoxSizing() == css::computed::BoxSizing::ContentBox && !length.IsFillAvailable()
               ? Maybe<LayoutUnit>(*height - legendSpace)
               : height;
    };
    auto isFloat = box.IsFloatingPositioned();
    // Floats, inline-blocks, ruby annotations and boxes in orthogonal flows shrink to fit, and their auto
    // margins are 0. A form control does too, a block-level one with its auto margins solved.
    // @see https://drafts.csswg.org/css-writing-modes-4/#orthogonal-auto
    // @see https://www.w3.org/TR/CSS2/visudet.html#float-width
    // @see https://www.w3.org/TR/CSS2/visudet.html#inlineblock-width
    auto shrinksToFit =
      (isFloat || box.IsInlineBlockBox() || box.IsRubyAnnotationBox()
       || style.Display() == css::computed::Display::InlineFlex
       || style.Display() == css::computed::Display::InlineGrid
       || style.Display() == css::computed::Display::InlineGridLanes || _orthogonalEdges.contains(&box)
       || ShrinksToFitAsControl(box) || ShrinksToFitAsMath(box))
      && !box.IsReplacedBox();
    // A replaced box's size comes from its content. A flex or grid item given only one of them takes the
    // other from it.
    auto replacedSizer = [&]
    {
      auto basis =
        ReplacedSizeBasisOf(box, constraints.ContainingBlockWidth, constraints.ContainingBlockHeight, edges);
      if (constraints.BorderBoxWidthBesideFloats)
      {
        basis.StretchedWidth = constraints.BorderBoxWidthBesideFloats;
      }
      return ReplacedBoxSizer(box, basis, edges, _tree.MissingImage(box));
    };
    auto replacedSize =
      box.IsReplacedBox()
          && (!insetContentWidth || ((box.IsFlexItem() || box.IsGridItem()) && !insetContentHeight))
        ? Maybe<LayoutSize>(replacedSizer().UsedSize(insetContentWidth, insetContentHeight))
        : null;
    if (replacedSize && ImageCollapsesToEmpty(box))
    {
      replacedSize = LayoutSize {};
    }
    if (replacedSize)
    {
      insetContentWidth = replacedSize->Width();
      insetContentHeight = replacedSize->Height();
    }

    // Its height if it's definite before its content is laid out, which what's in it may take its width
    // from.
    auto heightBeforeContent = [&]
    {
      if (insetContentHeight)
      {
        return insetContentHeight;
      }
      auto height = contentHeightFromStyle(style.LogicalHeight(), constraints.ContainingBlockHeight);
      return height && !box.IsTableCell()
               ? Maybe<LayoutUnit>(BlockLayoutClamp(
                   *height,
                   contentHeightFromStyle(style.LogicalMinHeight(), constraints.ContainingBlockHeight),
                   contentHeightFromStyle(style.LogicalMaxHeight(), constraints.ContainingBlockHeight)))
               : null;
    };
    auto withKnownHeights = [&](const auto &measure)
    {
      return WithKnownHeights(
        box, {constraints.ContainingBlockHeight, BlockLayoutNonNegative(heightBeforeContent())}, measure);
    };

    // Width: the specified one, or else what's left of the containing block (or for a float, as much as
    // its content needs of that), then clamped by min and max.
    auto available = std::max(-horizontalScrollbars, constraints.ContainingBlockWidth - margin.Left
                                                       - margin.Right - horizontalBorderAndPadding);
    // A percentage of an orthogonal cell's shares its table's height once its rows are sized; until then
    // it's auto.
    auto widthBasis =
      box.IsTableCell() ? Maybe<LayoutUnit> {} : Maybe<LayoutUnit>(constraints.ContainingBlockWidth);
    auto width =
      insetContentWidth ? insetContentWidth : contentWidthFromStyle(style.LogicalWidth(), widthBasis);
    // A float avoider has what's beside the floats available.
    auto outerSizedByContent =
      std::exchange(_sizedByContent, Pair<const Box *, LayoutUnit> {&box, constraints.ContainingBlockWidth});
    auto restoreSizedByContent = MakeScopeExit([&] { _sizedByContent = outerSizedByContent; });
    auto keywordWidth = [&](const auto &size)
    {
      if (box.IsReplacedBox())
      {
        return Maybe<LayoutUnit> {};
      }
      auto fillsWidth = size.IsFillAvailable();
      auto keywordAvailable = constraints.BorderBoxWidthBesideFloats
                                ? *constraints.BorderBoxWidthBesideFloats - horizontalBorderAndPadding
                              : fillsWidth ? StretchedWidth(box, constraints.ContainingBlockWidth, margin)
                                               - horizontalBorderAndPadding
                                           : available;
      return withKnownHeights([&] { return IntrinsicKeywordWidth(box, size, keywordAvailable); });
    };
    // With a ratio, an auto width comes from a definite height, before the containing block or the
    // content sizes it; and an auto height from the width.
    // @see https://drafts.csswg.org/css-sizing-4/#aspect-ratio
    auto aspectRatio = BlockLayoutAspectRatioOf(box, edges);
    auto widthIsSpecified = !insetContentWidth && width.has_value();
    // Math is as wide as it comes to, unless its style or what it's in says otherwise.
    auto mathType = MathTypeOf(box);
    auto fitsMath = mathType != MathLayoutType::None && mathType != MathLayoutType::Token && !width
                    && style.LogicalWidth().IsAuto() && !aspectRatio && ShrinksToFitAsMath(box)
                    && !SizeContainment(box).first && !SizeContainment(box).second;
    auto widthFromRatio = false;
    if (!width && !insetContentWidth)
    {
      width = keywordWidth(style.LogicalWidth());
      widthFromRatio = BlockLayoutIsContentSize(style.LogicalWidth()) && aspectRatio && heightBeforeContent();
    }
    if (!width && aspectRatio)
    {
      if (auto height = heightBeforeContent())
      {
        width = std::max(-horizontalScrollbars, aspectRatio->WidthFor(*height + verticalBorderAndPadding)
                                                  - horizontalBorderAndPadding);
        widthFromRatio = true;
      }
    }
    if (!width && shrinksToFit)
    {
      auto intrinsic = withKnownHeights([&] { return ContentIntrinsicWidths(box); });
      width = std::min(std::max(intrinsic.Minimum, available), intrinsic.Maximum);
    }
    if (!width && constraints.BorderBoxWidthBesideFloats)
    {
      // A float avoider narrowed to fit beside floats.
      width =
        std::max(-horizontalScrollbars, *constraints.BorderBoxWidthBesideFloats - horizontalBorderAndPadding);
    }
    auto minWidth = contentWidthFromStyle(style.LogicalMinWidth(), widthBasis);
    auto maxWidth = contentWidthFromStyle(style.LogicalMaxWidth(), widthBasis);
    if (!minWidth)
    {
      minWidth = keywordWidth(style.LogicalMinWidth());
    }
    if (!maxWidth)
    {
      maxWidth = keywordWidth(style.LogicalMaxWidth());
    }
    if (aspectRatio && !insetContentWidth)
    {
      // The automatic minimum width of a width from the ratio is its minimum content width: the width
      // from the ratio, or the content's if wider. Unspecified limits come from the height's.
      auto isAutomatic = widthFromRatio && style.LogicalMinWidth().IsAuto()
                         && BlockLayoutInlineOverflow(style) == css::computed::Overflow::Visible;
      auto limits =
        BlockLayoutSizeLimits {minWidth ? *minWidth + horizontalBorderAndPadding : 0_lu,
                               maxWidth ? *maxWidth + horizontalBorderAndPadding : LayoutUnit::Max()};
      if (isAutomatic)
      {
        auto content = box.FirstChild() ? withKnownHeights([&] { return ContentIntrinsicWidths(box); })
                                        : IntrinsicWidths {};
        limits.Minimum = std::max(*width, content.Minimum) + horizontalBorderAndPadding;
      }
      limits = ConstrainLimitsByAspectRatio(
        limits,
        TransferredAspectRatioLimits(
          *aspectRatio, contentHeightFromStyle(style.LogicalMinHeight(), constraints.ContainingBlockHeight),
          contentHeightFromStyle(style.LogicalMaxHeight(), constraints.ContainingBlockHeight),
          verticalBorderAndPadding, true),
        width.value_or(available) + horizontalBorderAndPadding, isAutomatic, widthIsSpecified,
        minWidth.has_value(), maxWidth.has_value());
      minWidth = std::max(-horizontalScrollbars, limits.Minimum - horizontalBorderAndPadding);
      maxWidth =
        limits.Maximum == LayoutUnit::Max()
          ? null
          : Maybe<LayoutUnit>(std::max(-horizontalScrollbars, limits.Maximum - horizontalBorderAndPadding));
    }
    auto usedWidth = insetContentWidth ? *insetContentWidth
                                       : BlockLayoutClamp(width.value_or(available), minWidth, maxWidth);
    if (usedWidth < 0)
    {
      // Its scrollbars don't fit in it: they take what room there is, and its content none.
      horizontalBorderAndPadding += usedWidth;
      horizontalScrollbars += usedWidth;
      usedWidth = 0_lu;
    }

    // Auto margins of a block-level box in normal flow take what's left: shared if both are auto.
    // Over-constrained, the end margin gives way: the right one, which doesn't move the box, or in a
    // right-to-left containing block the left one, which does. A float's and an inline-level box's are 0.
    // @see https://www.w3.org/TR/CSS2/visudet.html#blockwidth
    auto solvesMargins = !isFloat && !box.IsFlexItem() && !box.IsGridItem() && !IsMathItem(box)
                         && (box.IsBlockLevelBox() || box.IsTableCaption())
                         && (!insetContentWidth || replacedSize);
    if (solvesMargins)
    {
      SolveBlockLayoutInlineMargins(box, margin, constraints.ContainingBlockWidth,
                                    horizontalBorderAndPadding + usedWidth);
    }

    // A box whose content is skipped (`content-visibility: hidden`, or `auto` while it's not relevant to
    // the user) lays out none of it, its size containment sizing it.
    // @see https://drafts.csswg.org/css-contain-2/#skips-its-contents
    const auto *skippingElement = _tree.GeneratingElement(box);
    auto skipsContent = skippingElement && !_tree.LaysOutSkippedContent()
                        && css::used::IsSkippedContentRoot(style, *skippingElement);

    // A fieldset's rendered legend is laid out before its content, which starts after it: what's left of
    // it past the border is added to that.
    auto legend = Maybe<RenderedLegendLayout> {};
    if (const auto *legendBox = skipsContent ? nullptr : RenderedLegendOf(box))
    {
      legend = LayoutRenderedLegend(box, *legendBox, edges, usedWidth,
                                    BlockLayoutNonNegative(heightBeforeContent()), placedFloats);
      legendSpace = legend->Space;
      border.Top += legendSpace;
      verticalBorderAndPadding += legendSpace;
      if (insetContentHeight)
      {
        *insetContentHeight -= legendSpace;
      }
    }

    // Height: the specified one if it resolves, which children's percentages resolve against too; or
    // else the children's.
    // In an orthogonal flow, its containing block's height along its axes is only unknown while it's
    // measured, when percentages in its minimum height are of zero.
    auto minHeightBasis = _orthogonalEdges.contains(&box) ? constraints.ContainingBlockHeight.value_or(0_lu)
                                                          : constraints.ContainingBlockHeight;
    auto minHeight = contentHeightFromStyle(style.LogicalMinHeight(), minHeightBasis);
    auto maxHeight = contentHeightFromStyle(style.LogicalMaxHeight(), constraints.ContainingBlockHeight);
    auto definiteHeight = contentHeightFromStyle(style.LogicalHeight(), constraints.ContainingBlockHeight);
    if (box.IsTableCell())
    {
      // A cell's height is its content's: its row sizes it, from its specified height too.
      minHeight = maxHeight = definiteHeight = null;
    }
    if (auto partHeight = _textControlPartHeights.find(&box); partHeight != _textControlPartHeights.end())
    {
      insetContentHeight = partHeight->second;
    }
    auto measuresContentHeight = _autoHeightBoxes.contains(&box);
    if (measuresContentHeight)
    {
      minHeight = maxHeight = definiteHeight = null;
    }
    // A minimum or maximum height that's its content's is its ratio's from its width, if it has one; or
    // what a flex or grid container's items come to in an auto height, before they're laid out in its
    // own; or else its content's once that's laid out.
    // @see https://drafts.csswg.org/css-sizing-3/#sizing-values
    auto minIsContentHeight = BlockLayoutIsContentSize(style.LogicalMinHeight())
                              && !(style.LogicalMinHeight().IsMinContent() && IsCompressedInHeight(box));
    auto maxIsContentHeight = BlockLayoutIsContentSize(style.LogicalMaxHeight());
    auto isLimitedByContent = (minIsContentHeight || maxIsContentHeight) && !insetContentHeight
                              && !measuresContentHeight && !box.IsTableCell();
    auto limitByContent = [&](LayoutUnit height)
    {
      minHeight = minIsContentHeight ? Maybe<LayoutUnit>(height) : minHeight;
      maxHeight = maxIsContentHeight ? Maybe<LayoutUnit>(height) : maxHeight;
    };
    if (isLimitedByContent && aspectRatio)
    {
      limitByContent(aspectRatio->HeightFor(usedWidth + horizontalBorderAndPadding)
                     - verticalBorderAndPadding);
      isLimitedByContent = false;
    }
    // The height what's in it comes to in an auto height that nothing limits.
    auto measureContentHeight = [&]
    {
      _autoHeightBoxes.insert(&box);
      auto measured = LayoutBlockBox(box,
                                     {.ContainingBlockWidth = constraints.ContainingBlockWidth,
                                      .ContainingBlockHeight = constraints.ContainingBlockHeight,
                                      .Left = constraints.Left,
                                      .Top = constraints.Top,
                                      .ContentWidth = usedWidth + horizontalScrollbars,
                                      .Borders = constraints.Borders},
                                     placedFloats);
      _autoHeightBoxes.erase(&box);
      return measured.ContentHeight;
    };
    if (isLimitedByContent && !skipsContent && (box.IsFlexBox() || box.IsGridFormattingContext()))
    {
      limitByContent(measureContentHeight());
      isLimitedByContent = false;
    }
    if (insetContentHeight)
    {
      definiteHeight = insetContentHeight;
    }
    else if (definiteHeight)
    {
      definiteHeight = BlockLayoutClamp(*definiteHeight, minHeight, maxHeight);
    }
    else if (!constraints.ContainingBlockHeight && !measuresContentHeight && LeavesTableRowUnsized(box))
    {
      definiteHeight = minHeight.value_or(0_lu);
    }
    // As with its width, scrollbars that don't fit in its height take what room there is.
    auto heightLimit = isLimitedByContent && minIsContentHeight ? null
                       : definiteHeight                         ? definiteHeight
                       : maxHeight ? Maybe<LayoutUnit>(BlockLayoutClamp(*maxHeight, minHeight, null))
                                   : null;
    auto minBorderBoxHeight = minHeight ? *minHeight + verticalBorderAndPadding : 0_lu;
    auto maxBorderBoxHeight = maxHeight ? *maxHeight + verticalBorderAndPadding : LayoutUnit::Max();
    if (heightLimit && *heightLimit < 0)
    {
      verticalBorderAndPadding += *heightLimit;
      verticalScrollbars = std::max(0_lu, verticalScrollbars + *heightLimit);
    }
    definiteHeight = BlockLayoutNonNegative(definiteHeight);
    maxHeight = BlockLayoutNonNegative(maxHeight);
    // The height its children's percentage heights resolve against: its own if definite, or in quirks
    // mode, past an auto height, its containing block's, less the body's and the root's margins, borders
    // and padding; but not past a table cell, an absolutely positioned box or the initial containing
    // block.
    auto percentageBasis = _indefiniteFlexedHeights.contains(&box) ? null : definiteHeight;
    // With a ratio, an auto height comes from the width, which children's percentages resolve against
    // (by the ratio rounded to a 64th, as the render tree has it).
    auto heightFromRatio = Maybe<LayoutUnit> {};
    if (aspectRatio && !definiteHeight && !insetContentHeight && !measuresContentHeight)
    {
      heightFromRatio = aspectRatio->HeightFor(usedWidth + horizontalBorderAndPadding);
      percentageBasis = std::max(0_lu, aspectRatio->HeightFor(usedWidth + horizontalBorderAndPadding,
                                                              LayoutUnit(aspectRatio->Ratio).ToDouble())
                                         - verticalBorderAndPadding);
    }
    // The automatic minimum height lets the content make it taller; unspecified limits come from the
    // width's.
    auto growsPastRatio = style.LogicalMinHeight().IsAuto()
                          && BlockLayoutBlockOverflow(style) == css::computed::Overflow::Visible;
    auto heightByRatio = [&](LayoutUnit content)
    {
      auto limits = BlockLayoutSizeLimits {minBorderBoxHeight, maxBorderBoxHeight};
      if (growsPastRatio)
      {
        limits.Minimum = box.FirstChild() ? std::max(*heightFromRatio, content + verticalBorderAndPadding)
                                          : *heightFromRatio;
      }
      limits = ConstrainLimitsByAspectRatio(
        limits,
        TransferredAspectRatioLimits(
          *aspectRatio, contentWidthFromStyle(style.LogicalMinWidth(), constraints.ContainingBlockWidth),
          contentWidthFromStyle(style.LogicalMaxWidth(), constraints.ContainingBlockWidth),
          horizontalBorderAndPadding, false),
        *heightFromRatio, growsPastRatio, false, minHeight.has_value(), maxHeight.has_value());
      return std::max(std::min(*heightFromRatio, limits.Maximum), limits.Minimum) - verticalBorderAndPadding;
    };
    if (!percentageBasis && constraints.ContainingBlockHeight && PassesPercentageBasisThrough(box))
    {
      percentageBasis = *constraints.ContainingBlockHeight;
      if (box.IsBodyBox() || box.IsDocumentBox())
      {
        *percentageBasis =
          std::max(0_lu, *percentageBasis - margin.Top - margin.Bottom - verticalBorderAndPadding);
      }
    }

    // A multi-column container lays its flow out in columns: once per column height balancing tries.
    auto inColumnPass = _columns && _columns->Container == &box;
    if (!inColumnPass && IsBlockLayoutMulticol(box))
    {
      auto relayouts = _scrollbarRelayouts.contains(&box) ? _scrollbarRelayouts.at(&box) : 0;
      auto scrollbarsChanged = false;
      auto laidOut =
        LayoutMulticolBox(box, usedWidth, definiteHeight, maxHeight, edges, layOutAgain, scrollbarsChanged);
      // Its auto scrollbars changed its room: it's laid out afresh with them.
      if (scrollbarsChanged)
      {
        laidOut = layOutAgain();
        if (!relayouts)
        {
          _scrollbarRelayouts.erase(&box);
        }
      }
      return laidOut;
    }
    // The boxes in its flow are laid out in one column.
    auto flowWidth = inColumnPass ? _columns->ColumnWidth : usedWidth;
    // An operator's text has space on both sides.
    auto mathOperator = mathType == MathLayoutType::Operator ? Maybe<MathOperatorLayout>(MathOperatorOf(box))
                                                             : Maybe<MathOperatorLayout> {};
    if (mathOperator)
    {
      flowWidth = std::max(0_lu, flowWidth - mathOperator->LeadingSpace - mathOperator->TrailingSpace);
    }

    // The float placement and the inline formatting context read the geometry of the boxes containing
    // what they lay out, from the top left of each in its containing block up.
    auto &geometry = _layoutState->EnsureGeometryForBox(box);
    SetBlockLayoutGeometryEdges(geometry, edges);
    geometry.SetSpaceForScrollbar(LayoutSize(horizontalScrollbars, verticalScrollbars));
    geometry.SetContentBoxWidth(flowWidth);
    geometry.SetContentBoxHeight(definiteHeight.value_or(0_lu));
    geometry.SetTopLeft({constraints.Left + margin.Left, constraints.Top});
    _definiteContentHeights.insert_or_assign(&box, percentageBasis);

    // A block formatting context root contains its floats, and its children's margins don't collapse with
    // its own. Otherwise margins collapse with the children's unless border or padding separates them.
    auto establishesBlockFormattingContext = IsBlockFormattingContextRoot(box);
    Maybe<PlacedFloats> ownFloats;
    // A flex container's items hold their own floats.
    if (establishesBlockFormattingContext && !box.IsFlexBox() && !box.IsGridFormattingContext())
    {
      ownFloats.emplace(CreateBlockLayoutFloats(box));
    }
    auto &childFloats = ownFloats ? *ownFloats : placedFloats;
    auto topAdjoinsChildren = !establishesBlockFormattingContext && border.Top == 0 && padding.Top == 0;
    auto bottomAdjoinsChildren =
      !establishesBlockFormattingContext && border.Bottom == 0 && padding.Bottom == 0;
    // The column flow its content is in, if it's in one: a multi-column container's own once it's laid
    // out in columns.
    auto *columns = PaginatingColumns(box);
    auto *columnFlow = columns ? &columns->Flow : nullptr;
    auto columnFlowTop = columns ? FlowTopOf(box) : 0_lu;
    auto flow = BlockFlow {};
    flow.TopMargins.Add(margin.Top);
    flow.TopAdjoins = topAdjoinsChildren;
    if (bottomAdjoinsChildren && !definiteHeight)
    {
      flow.BottomAdjoinsFrom = minHeight.value_or(0_lu);
    }
    // `margin-trim: block-start` trims the top margins of the children at the top, and of those in them
    // that collapse with theirs, as the render tree has it.
    flow.TrimsTop = style.MarginTrim().Contains(css::computed::MarginTrimSide::BlockStart)
                    || (topIsTrimmed && topAdjoinsChildren);
    auto bottomMargins = AdjoiningMargins {};
    bottomMargins.Add(margin.Bottom);

    BoxFragment fragment;
    fragment.GeneratingBox = ShareCheckedPtr<const Box>(&box);
    if (const auto *first = box.FirstChild(); first && !first->IsInlineLevelBox())
    {
      auto childCount = size_t {0};
      for (const auto *child = first; child; child = child->NextSibling())
      {
        ++childCount;
      }
      fragment.Children.reserve(childCount);
    }
    if (const auto *image = _tree.GeneratedImage(box))
    {
      fragment.EnsureRareData().GeneratedImage = image;
    }
    if (const auto *missingImage = _tree.MissingImage(box))
    {
      fragment.EnsureRareData().MissingImage = *missingImage;
    }
    auto contentBoxLeft = border.Left + scrollbar.Left + padding.Left;
    // A multi-column container's flow is laid out in its first column, at its inline start.
    auto childContentLeft = contentBoxLeft;
    if (inColumnPass && !style.GetWritingMode().IsLogicalLeftInlineStart())
    {
      childContentLeft += usedWidth - flowWidth;
    }
    auto operatorSpaceLeft = !mathOperator                        ? 0_lu
                             : style.GetWritingMode().IsBidiLTR() ? mathOperator->LeadingSpace
                                                                  : mathOperator->TrailingSpace;
    childContentLeft += operatorSpaceLeft;
    auto contentTop = border.Top + scrollbar.Top + padding.Top;
    // Where its top border and padding overflow their column, its content starts in the next, which is
    // higher in the flow than they reach.
    auto overflowAbove = columnFlow && !inColumnPass
                           ? columnFlowTop + contentTop - columnFlow->Continue(columnFlowTop + contentTop)
                           : 0_lu;
    // In a column flow its content is laid out where `align-content` has it, once that's known.
    auto alignedContent = _alignedContentOffsets.find(&box);
    auto alignmentOffset = alignedContent == _alignedContentOffsets.end() ? 0_lu : alignedContent->second;
    flow.Height = alignmentOffset - overflowAbove;
    auto contentHeight = flow.Height;
    // A text control's placeholder is laid out over its text, once that is.
    const auto *textControl = box.IsReplacedBox() ? nullptr : TextControlOf(_tree.GeneratingElement(box));
    const auto *placeholderBox = textControl ? BoxOfPart(box, textControl->PlaceholderElement()) : nullptr;
    auto placeholderIndex = size_t {0};
    // The baseline of the last line box in normal flow: the last line with content's, or else that of the
    // last in-flow child that has one.
    auto baseline = Maybe<LayoutUnit> {};
    auto firstBaseline = Maybe<LayoutUnit> {};
    auto lastBaseline = Maybe<LayoutUnit> {};
    auto flexItemsBottom = Maybe<LayoutUnit> {};
    if (skipsContent)
    {
    }
    else if (box.IsFlexBox())
    {
      // With size containment, its items are laid out in its contained height, which the render tree
      // gives it before it aligns them.
      auto flexHeight = definiteHeight;
      if (!flexHeight && SizeContainment(box).first)
      {
        flexHeight =
          std::max(0_lu, BlockLayoutClamp(ExplicitIntrinsicInnerSize(box, false).value_or(0_lu) - legendSpace,
                                          minHeight, maxHeight));
      }
      // A slider's container has room for its ticks, whatever it holds.
      auto ticksHeight = flexHeight ? null : SliderContainerTicksHeight(box);
      if (ticksHeight)
      {
        flexHeight = BlockLayoutClamp(*ticksHeight, minHeight, maxHeight);
      }
      // Its ratio gives its items a definite height, unless what they come to in that makes it taller.
      auto layOutItemsIn = [&](Maybe<LayoutUnit> height, BoxFragment &itemsFragment)
      {
        return LayoutFlexItems(box, usedWidth, height, minHeight, maxHeight,
                               LayoutPoint(childContentLeft, contentTop), childFloats, itemsFragment);
      };
      if (heightFromRatio)
      {
        auto setHeight = [&](LayoutUnit height)
        {
          flexHeight = std::max(0_lu, height);
          geometry.SetContentBoxHeight(*flexHeight);
          _definiteContentHeights.insert_or_assign(&box, flexHeight);
        };
        setHeight(heightByRatio(0_lu));
        if (growsPastRatio)
        {
          BoxFragment trial;
          setHeight(heightByRatio(layOutItemsIn(flexHeight, trial).Height));
        }
        definiteHeight = flexHeight;
        heightFromRatio = null;
      }
      auto flex = layOutItemsIn(flexHeight, fragment);
      contentHeight = ticksHeight ? *flexHeight : flex.Height;
      MoveSliderThumb(box, fragment);
      baseline = lastBaseline = flex.LastBaseline;
      firstBaseline = flex.FirstBaseline;
      flexItemsBottom = flex.ItemsBottom;
    }
    else if (box.IsGridFormattingContext())
    {
      // Its height from its ratio is at least as high as its rows stretch, the content making it taller.
      auto gridMinHeight = minHeight;
      if (!definiteHeight && heightFromRatio)
      {
        gridMinHeight =
          std::max(minHeight.value_or(0_lu), std::max(0_lu, *heightFromRatio - verticalBorderAndPadding));
      }
      auto grid = LayoutGridItems(box, usedWidth, definiteHeight, gridMinHeight, maxHeight,
                                  LayoutPoint(childContentLeft, contentTop), childFloats, fragment);
      contentHeight = grid.Height;
      baseline = lastBaseline = grid.LastBaseline;
      firstBaseline = grid.FirstBaseline;
      flexItemsBottom = grid.ItemsBottom;
    }
    else if (LaysOutMathContent(mathType))
    {
      auto math =
        LayoutMathChildren(box, usedWidth, fitsMath, minWidth, maxWidth, percentageBasis, definiteHeight,
                           LayoutPoint(childContentLeft, contentTop), childFloats, fragment);
      usedWidth = math.Width;
      contentHeight = math.Height;
      flow.IsAtTop = false;
      baseline = firstBaseline = lastBaseline = math.Baseline;
    }
    else if (HasInlineContent(box))
    {
      flow.Height -= alignmentOffset;
      auto textBoxTrim = EnterTextBoxTrim(box, edges.Border.Top + edges.Padding.Top);
      auto lineClamp = EnterLineClamp(box);
      auto inlineContent = LayoutInlineContent(box, flowWidth, percentageBasis,
                                               LayoutPoint(childContentLeft, contentTop + alignmentOffset),
                                               childFloats, flow, fragment);
      flow.Height += alignmentOffset;
      LeaveLineClamp(lineClamp, inlineContent.LineCount);
      LeaveTextBoxTrim(textBoxTrim, fragment);
      contentHeight = flow.Height;
      baseline = lastBaseline = inlineContent.Baseline;
      firstBaseline = inlineContent.FirstBaseline;
    }
    else
    {
      auto textBoxTrim = EnterTextBoxTrim(box, edges.Border.Top + edges.Padding.Top);
      auto lineClamp = EnterLineClamp(box);
      for (auto *child = box.FirstChild(); child; child = child->NextSibling())
      {
        const auto &childBox = Downcast<ElementBox>(*child);
        if (_textBoxTrim && EndsFormattedLines(childBox) && !SpannedMulticol(childBox))
        {
          _textBoxTrim->TrimsFirstFormattedLine = false;
        }
        if (&childBox == placeholderBox)
        {
          placeholderIndex = fragment.Children.size();
          continue;
        }
        if (childBox.IsRenderedLegend())
        {
          legend->Index = fragment.Children.size();
          continue;
        }
        if (childBox.IsOutOfFlowPositioned())
        {
          // An absolutely positioned box's static position is where its top margin edge would be in flow,
          // after the content so far and the margins below it (its own don't collapse with them). It's
          // placed once its containing block is laid out.
          BoxFragment placeholder;
          placeholder.GeneratingBox = ShareCheckedPtr<const Box>(&childBox);
          // It spans the content box, as a block would in flow, for its static position's line-right end.
          placeholder.BorderBoxRect =
            LayoutRect(childContentLeft, contentTop + flow.NextTop(), flowWidth, 0_lu);
          if (css::computed::IsInlineType(childBox.Style().OriginalDisplay()))
          {
            placeholder.BorderBoxRect =
              EmptyLineContentRect(box, childBox, placeholder.BorderBoxRect, childFloats);
          }
          fragment.Children.push_back(krys::move(placeholder));
          continue;
        }
        if (columns && childBox.Style().ColumnSpan() == css::computed::ColumnSpan::All
            && SpannedMulticol(childBox) == columns->Container)
        {
          // The spanner is laid out with the column sets.
          PassColumnSpanner(childBox, box, contentTop, childFloats, *columns, flow);
          continue;
        }
        if (childBox.IsFloatingPositioned())
        {
          // A float's static position is where the content so far ends.
          auto staticTop = contentTop + flow.NextTop();
          if (columnFlow && !flow.CollapsesWithTop())
          {
            staticTop =
              columnFlow->EndOfMargin(columnFlowTop + contentTop + flow.Height, columnFlowTop + staticTop)
              - columnFlowTop;
          }
          PlaceFloat(childBox, box, flowWidth, percentageBasis, childContentLeft, staticTop, childFloats,
                     fragment);
          if (columnFlow && columnFlow->IsRestarting())
          {
            break;
          }
          continue;
        }

        auto laidOut = LayoutBlockInFlow(childBox, box, flowWidth, percentageBasis,
                                         LayoutPoint(childContentLeft, contentTop), childFloats, flow);
        auto rect = laidOut.Fragment.BorderBoxRect;
        auto finalTop = rect.Y();
        _layoutState->EnsureGeometryForBox(childBox).SetTopLeft(rect.Location());
        // Relative positioning moves the box where it's painted, and not the boxes around it.
        auto relativeOffset = RelativePositionOffset(childBox, flowWidth, definiteHeight);
        laidOut.Fragment.BorderBoxRect.Move(relativeOffset);
        auto childBaselines = ColumnPlacements::Baselines {};
        // A child that holds lines but has none with content gives no baseline; otherwise a block scroll
        // container has its bottom margin edge as its baseline.
        // @see https://drafts.csswg.org/css-align-3/#baseline-export
        if (!HoldsLines(childBox) || laidOut.Baseline)
        {
          const auto *childControl = TextControlOf(_tree.GeneratingElement(childBox));
          if (childControl && !IsSingleLineTextControl(*childControl))
          {
            // A `textarea` gives no baseline.
          }
          else if (!childControl && !childBox.IsFieldset() && childBox.IsScrollContainer()
                   && !childBox.IsFlexBox() && !childBox.IsGridFormattingContext())
          {
            childBaselines.Inline = finalTop + rect.Height() + laidOut.Margin.Bottom;
          }
          else if (laidOut.Baseline)
          {
            childBaselines.Inline = LayoutUnit(InlineFormattingUtils::SnapToInt(
              (finalTop + *laidOut.Baseline).ToFloat(), box, InlineFormattingUtils::SnapDirection::Floor));
          }
        }
        if (laidOut.FirstBaseline)
        {
          childBaselines.First = LayoutUnit(finalTop.ToInt()) + *laidOut.FirstBaseline;
        }
        if (laidOut.LastBaseline)
        {
          childBaselines.Last = LayoutUnit(finalTop.ToInt()) + *laidOut.LastBaseline;
        }
        baseline = childBaselines.Inline ? childBaselines.Inline : baseline;
        firstBaseline = firstBaseline ? firstBaseline : childBaselines.First;
        lastBaseline = childBaselines.Last ? childBaselines.Last : lastBaseline;
        if (columns)
        {
          columns->Placements.Blocks[&childBox].RelativeOffset = relativeOffset;
          PlaceBaselinesInColumns(childBox, childBaselines, columnFlowTop);
        }
        fragment.Children.push_back(krys::move(laidOut.Fragment));
        // Once the column flow restarts from before something, what's after that doesn't count.
        if (columnFlow && columnFlow->IsRestarting())
        {
          break;
        }
      }
      LeaveLineClamp(lineClamp, 0);
      LeaveTextBoxTrim(textBoxTrim, fragment);
      contentHeight = flow.Height;
    }

    // What can be edited is at least a line high, for its caret.
    if (!skipsContent && (flow.IsAtTop || box.IsFlexBox() || box.IsGridFormattingContext())
        && HasLineIfEmpty(box))
    {
      auto lineHeight = LayoutUnit::FromFloatCeil(box.FirstLineStyle().ComputedLineHeight());
      if (box.IsFlexBox() || box.IsGridFormattingContext())
      {
        contentHeight = std::max(contentHeight, lineHeight);
      }
      else if (flow.IsAtTop && HoldsLines(box))
      {
        auto lineTop = contentTop;
        if (columnFlow)
        {
          lineTop = columnFlow->Place(columnFlowTop + contentTop, lineHeight, BreakAppeal::LastResort)
                    - columnFlowTop;
        }
        flow.Height = contentHeight = lineTop - contentTop + lineHeight;
        flow.IsAtTop = false;
        baseline = firstBaseline = lastBaseline = EmptyLineBaseline(box, lineTop);
      }
    }

    // `margin-trim: block-end` trims the margins at the end of its content.
    if (style.MarginTrim().Contains(css::computed::MarginTrimSide::BlockEnd) && !box.IsFlexBox()
        && !box.IsGridFormattingContext())
    {
      flow.PendingMargins = {};
      if (!columnFlow)
      {
        MoveToTrimmedEnd(fragment, contentTop + contentHeight);
      }
    }
    // Margins of children that collapse through join the top margin if nothing comes after them, and the
    // last margins may join the bottom margin, or else end the content.
    if (flow.CollapsesWithTop())
    {
      flow.TopMargins.Add(flow.PendingMargins);
      flow.PendingMargins = {};
    }
    if (!bottomAdjoinsChildren)
    {
      auto marginTop = contentTop + contentHeight;
      auto bottom = marginTop + flow.PendingMargins.Collapsed();
      if (columnFlow)
      {
        bottom = columnFlow->EndOfMargin(columnFlowTop + marginTop, columnFlowTop + bottom) - columnFlowTop;
      }
      contentHeight = std::max(-overflowAbove, bottom - contentTop);
      flow.PendingMargins = {};
    }
    auto contentBottom = contentTop + contentHeight;
    // A block formatting context root's auto height reaches the bottom of its floats.
    // @see https://www.w3.org/TR/CSS2/visudet.html#root-height
    if (ownFloats)
    {
      if (auto lowest = ownFloats->LowestPositionOnBlockAxis())
      {
        contentHeight = std::max(contentHeight, *lowest - contentTop);
      }
    }

    if (mathOperator && !skipsContent && (mathOperator->Glyphs || mathOperator->IsInvisible))
    {
      auto drawing = MathDrawing {.HidesContent = true};
      drawing.HidesContent = true;
      if (const auto &glyphs = mathOperator->Glyphs)
      {
        // Its own glyphs, rather than its text, are its content.
        if (fitsMath)
        {
          usedWidth = BlockLayoutClamp(
            mathOperator->LeadingSpace + glyphs->Width() + mathOperator->TrailingSpace, minWidth, maxWidth);
        }
        contentHeight = glyphs->Ascent() + glyphs->Descent();
        baseline = firstBaseline = lastBaseline = contentTop + mathOperator->Baseline;
        drawing.Operator = *glyphs;
        drawing.OperatorOffset = LayoutPoint(contentBoxLeft + operatorSpaceLeft, contentTop);
      }
      fragment.EnsureRareData().Math = CreateRefPtr<const MathFragment>(krys::move(drawing));
    }

    // A multi-column container is as high as its columns, whatever its flow's height, once that's been
    // laid out in columns that are high enough.
    if (inColumnPass)
    {
      auto columnSets = columnFlow->IsRestarting()
                          ? Maybe<ColumnSetsLayout> {}
                          : LayoutColumnSets(box, usedWidth, percentageBasis, contentBoxLeft, contentTop,
                                             contentHeight, fragment);
      if (!columnSets)
      {
        return {};
      }
      contentHeight = columnSets->Height;
      baseline = columnSets->Baselines.Inline;
      firstBaseline = columnSets->Baselines.First;
      lastBaseline = columnSets->Baselines.Last;
      if (legend)
      {
        legend->Index = 0;
      }
    }
    else if (columnFlow)
    {
      // What overflows its column counts all of its height, though the flow goes on in the next column.
      contentHeight += columnFlow->OverflowSince(columnFlowPosition) + overflowAbove;
    }

    const auto *listBox = ListBoxOf(_tree.GeneratingElement(box));
    if (listBox)
    {
      contentHeight = ListBoxVisibleHeight(*listBox, style);
    }

    // Its content's height for scrolling, if that's not what its height comes from.
    auto scrolledContentHeight = Maybe<LayoutUnit> {};
    // With size containment, its content's height is its explicit intrinsic height, or none, whatever
    // it holds (a grid sizing its tracks for it). A menu without one stays a line high, and a list box or
    // text control as many as it shows.
    auto explicitHeight = Maybe<LayoutUnit> {};
    if (auto [sizeContained, inlineSizeContained] = SizeContainment(box);
        sizeContained && !box.IsGridFormattingContext() && !box.IsReplacedBox())
    {
      scrolledContentHeight = contentHeight;
      explicitHeight = ExplicitIntrinsicInnerSize(box, false);
      contentHeight =
        explicitHeight.value_or(listBox || MenuListOf(_tree.GeneratingElement(box)) ? contentHeight : 0_lu)
        - legendSpace;
    }

    auto placeholder = Maybe<LaidOutBlockBox> {};
    if (textControl)
    {
      const auto *innerText = BoxOfPart(box, textControl->InnerTextElement().get());
      if (placeholderBox)
      {
        // As wide as the text it stands in for.
        auto placeholderWidth = usedWidth;
        if (auto text = innerText ? FragmentUnder(fragment, *innerText) : null;
            text && IsSingleLineTextControl(*textControl))
        {
          placeholderWidth = text->Fragment->BorderBoxRect.Width();
        }
        auto placeholderEdges = ResolveBlockLayoutBoxEdges(*placeholderBox, placeholderWidth);
        placeholder = LayoutBlockBox(
          *placeholderBox,
          {.ContainingBlockWidth = placeholderWidth,
           .ContainingBlockHeight = percentageBasis,
           .Left = childContentLeft,
           .Top = contentTop,
           .ContentWidth = std::max(0_lu, placeholderWidth - placeholderEdges.HorizontalBorderAndPadding())},
          childFloats);
      }
      if (style.FieldSizing() == css::computed::FieldSizing::Content)
      {
        if (placeholder)
        {
          contentHeight = std::max(contentHeight, placeholder->Fragment.BorderBoxRect.Height());
        }
      }
      else if (innerText && !explicitHeight)
      {
        // As high as its lines, with room for a horizontal scrollbar only if it always has one.
        auto innerEdges = ResolveBlockLayoutBoxEdges(*innerText, usedWidth);
        scrolledContentHeight = scrolledContentHeight.value_or(contentHeight);
        contentHeight = LayoutUnit::FromFloatCeil(innerText->FirstLineStyle().ComputedLineHeight())
                          * TextControlLineCount(*textControl)
                        + innerEdges.VerticalBorderAndPadding() + innerEdges.Margin.Top
                        + innerEdges.Margin.Bottom;
        if (AutoScrollbars(box).Horizontal && style.GetWritingMode().IsHorizontal())
        {
          contentHeight = std::max(0_lu, contentHeight - verticalScrollbars);
        }
      }
    }

    // Its content reaches its padding below it, for scrolling: the client box's bottom edge, with an
    // auto height; a flex container's, below its items' margin boxes, as the render tree has it.
    auto clientBottom = flexItemsBottom
                          ? *flexItemsBottom + padding.Bottom
                          : contentTop + scrolledContentHeight.value_or(contentHeight) + padding.Bottom;
    // A table cell given its row's height for its children's percentages is still as high as its
    // content, which its row aligns in it.
    auto height = definiteHeight && !box.IsTableCell() ? *definiteHeight : contentHeight;
    if (columns && definiteHeight && box.IsTableCell())
    {
      // In a column flow it takes up its row's height there, so that it breaks where its row does; and no
      // more than that for what's as high as it says.
      height = HoldsHeightsOfContainingBlock(box) ? *definiteHeight : std::max(height, *definiteHeight);
    }
    if (isLimitedByContent)
    {
      limitByContent(contentHeight);
    }
    if (!definiteHeight || box.IsTableCell() || isLimitedByContent)
    {
      height = BlockLayoutClamp(height, minHeight, maxHeight);
    }
    if (heightFromRatio)
    {
      height = heightByRatio(contentHeight);
    }
    if (height < 0)
    {
      // Scrollbars that don't fit in it take what room there is, and a rendered legend overflows it.
      verticalBorderAndPadding += height;
      geometry.SetBorder({{border.Left, border.Right},
                          {border.Top + std::min(0_lu, verticalScrollbars + height), border.Bottom}});
      verticalScrollbars = std::max(0_lu, verticalScrollbars + height);
      height = 0_lu;
    }
    if (ThemedProgressBarOf(_tree.GeneratingElement(box), style))
    {
      // As high as the bar the theme draws, whatever its style says.
      LayoutUnit barHeight(RenderTheme::Singleton().ProgressBarRectForBounds({}).Height());
      verticalScrollbars =
        std::clamp(barHeight - (verticalBorderAndPadding - verticalScrollbars), 0_lu, verticalScrollbars);
      verticalBorderAndPadding = std::min(verticalBorderAndPadding, barHeight);
      contentHeight = height = barHeight - verticalBorderAndPadding;
    }
    // The last children's bottom margins collapse with its own if its height is its content's: it's auto,
    // or acts as that, and no limit changes it. Otherwise they go, as in Chrome.
    // @see https://www.w3.org/TR/CSS2/box.html#collapsing-margins
    // @see https://drafts.csswg.org/css-sizing-4/#aspect-ratio-margin-collapse
    if (!definiteHeight && !heightFromRatio && height == contentHeight)
    {
      bottomMargins.Add(flow.PendingMargins);
      if (bottomAdjoinsChildren)
      {
        _endsWithChildrensMargins.insert(&box);
      }
    }
    else
    {
      _endsWithChildrensMargins.erase(&box);
    }
    // In quirks mode, the root and the body fill the viewport, less their margins, and the body's less
    // the root's margins, borders and padding.
    if (StretchesToViewport(box))
    {
      auto stretched = _viewportHeight - flow.TopMargins.Collapsed() - bottomMargins.Collapsed();
      if (box.IsBodyBox())
      {
        auto rootEdges = ResolveBlockLayoutBoxEdges(box.Parent(), _viewportWidth);
        stretched -= rootEdges.Margin.Top + rootEdges.Margin.Bottom + rootEdges.Border.Top
                     + rootEdges.Border.Bottom + rootEdges.Padding.Top + rootEdges.Padding.Bottom;
      }
      height = std::max(height, stretched - verticalBorderAndPadding);
    }
    if (columnFlow && !inColumnPass && !measuresContentHeight && !columnFlow->IsRestarting()
        && !_alignedContentOffsets.contains(&box))
    {
      // Content that isn't broken is aligned in the column that it starts in.
      auto contentStart = columnFlowTop + contentTop;
      auto room = std::min(height, columnFlow->EndOfColumnAt(contentStart) - contentStart);
      if (auto offset = BlockContentAlignmentOffset(box, room - contentHeight);
          offset != 0 && contentStart + contentHeight <= columnFlow->EndOfColumnAt(contentStart)
          && columnFlow->EndOfColumnAt(contentStart + offset) == columnFlow->EndOfColumnAt(contentStart)
          && columnFlow->LowestBottom() <= columnFlow->EndOfColumnAt(contentStart))
      {
        _alignedContentOffsets.insert_or_assign(&box, offset);
        auto aligned = layOutAgain();
        _alignedContentOffsets.erase(&box);
        return aligned;
      }
    }
    if (columnFlow && !inColumnPass)
    {
      // What's below its content comes to the flow after that: the rest of its height, where that can
      // break, and its bottom border and padding, which don't come apart from what's right above them.
      auto endOfContent = columnFlowTop + contentBottom;
      // A flex container's or grid's rows can reach further than its content does.
      if (auto rows = _endsOfRows.find(&box);
          rows != _endsOfRows.end() && (columnFlow->CloneCount() || box.IsGridFormattingContext()))
      {
        endOfContent = std::max(endOfContent, columnFlowTop + rows->second);
      }
      auto spaceBelow = border.Bottom + padding.Bottom;
      auto contentStart = columnFlowTop + contentTop - overflowAbove;
      // The height its content takes has what's cloned at the ends of columns in it; its own hasn't.
      auto clonedEnd =
        ClonesDecorations(box) && definiteHeight ? columnFlow->EndOfLastClone() : Maybe<LayoutUnit> {};
      auto unbrokenEnd = clonedEnd                 ? *clonedEnd
                         : height == contentHeight ? contentStart + height
                                                   : columnFlow->EndOfHeight(contentStart, height);
      auto end = columnFlow->OffsetLessOverflowSince(columnFlowPosition, unbrokenEnd);
      auto endWithSpaceBelow =
        columnFlow->OffsetLessOverflowSince(columnFlowPosition, unbrokenEnd + spaceBelow);
      auto overflowBelow = columnFlow->OverflowBelow(columnFlowPosition, unbrokenEnd);
      auto &placement = columns->Placements.Blocks[&box];
      placement.Overflow = unbrokenEnd - end + overflowAbove;
      if (!definiteHeight)
      {
        placement.Overflow -= columnFlow->RoomAfterOverflow(end);
      }
      placement.EndBeforeSpanner = null;
      auto hasGap = end > endOfContent;
      auto bottom = end;
      if (hasGap)
      {
        bottom = columnFlow->Fill(endOfContent, endOfContent + columnFlow->HeightBetween(endOfContent, end),
                                  endOfContent == columnFlowTop + contentTop, spaceBelow);
      }
      else if (end < endOfContent)
      {
        bottom = columnFlow->ReturnTo(end);
      }
      // The last time, its decorations are just its own.
      if (ClonesDecorations(box) && columnFlow->CloneCount())
      {
        columnFlow->EndClones(columnFlow->CloneCount() - 1);
      }
      if (bottom > end && !hasGap)
      {
        // It ends before a spanner that its content reaches, and nothing of it but that comes after it.
        placement.EndBeforeSpanner = end + spaceBelow;
        bottom -= spaceBelow;
      }
      else if (spaceBelow > 0 && spaceBelow <= overflowBelow && endWithSpaceBelow < end + spaceBelow)
      {
        // They're beside what overflows its column, which they overflow no further.
        placement.Overflow += end + spaceBelow - endWithSpaceBelow;
        bottom = endWithSpaceBelow - spaceBelow;
      }
      else if (spaceBelow > 0 && ClonesDecorations(box)
               && columnFlow->OverflowWithClonedSpace(bottom, spaceBelow))
      {
        // They'd be in its last column wherever that ends, so they're below what overflows it there.
        placement.Overflow += spaceBelow;
        bottom -= spaceBelow;
      }
      else if (spaceBelow > 0)
      {
        bottom =
          columnFlow->Place(bottom, spaceBelow, hasGap ? BreakAppeal::Allowed : BreakAppeal::LastResort);
      }
      if (BlockLayoutBlockOverflow(style) != css::computed::Overflow::Visible)
      {
        columnFlow->ClipSince(columnFlowPosition, bottom + spaceBelow);
      }
      height = bottom - columnFlowTop - contentTop;
    }
    if (textControl)
    {
      auto contentBox = LayoutRect(childContentLeft, contentTop, usedWidth, height);
      if (IsSingleLineTextControl(*textControl))
      {
        PlaceTextFieldContent(box, Downcast<HTMLInputElement>(*textControl), contentBox,
                              height + verticalBorderAndPadding, percentageBasis, childFloats, fragment,
                              baseline, firstBaseline, lastBaseline);
      }
      if (placeholder)
      {
        PlacePlaceholder(box, *textControl, contentBox, *placeholder, fragment);
        fragment.Children.insert(fragment.Children.begin() + static_cast<ptrdiff_t>(placeholderIndex),
                                 krys::move(placeholder->Fragment));
      }
    }
    if (auto offset = BlockContentAlignmentOffset(box, height - contentHeight);
        offset && !measuresContentHeight
        && (inColumnPass ? !IsBrokenByOuterColumns(box, height + verticalBorderAndPadding) : !columnFlow))
    {
      MoveTableCellContent(fragment, offset);
      for (auto *own : {&baseline, &firstBaseline, &lastBaseline})
      {
        if (*own)
        {
          **own += offset;
        }
      }
      clientBottom += offset;
      _alignmentStartOverflows.insert_or_assign(&box, LayoutSize(0_lu, std::max(0_lu, -offset)));
    }
    geometry.SetSpaceForScrollbar(LayoutSize(horizontalScrollbars, verticalScrollbars));
    geometry.SetContentBoxWidth(usedWidth);
    geometry.SetContentBoxHeight(std::max(height, 0_lu));
    fragment.BorderBoxRect =
      LayoutRect(constraints.Left + margin.Left, constraints.Top, usedWidth + horizontalBorderAndPadding,
                 height + verticalBorderAndPadding);
    fragment.ContentBoxRect = LayoutRect(contentBoxLeft, contentTop, usedWidth, height);
    if (legend)
    {
      PlaceRenderedLegend(krys::move(*legend), definiteHeight, fragment);
    }
    // The absolutely positioned boxes it contains are placed in its padding box, now that it's sized.
    if (box.IsContainingBlockForOutOfFlowPosition())
    {
      PlaceOutOfFlowBoxes(box, fragment,
                          LayoutRect(border.Left + scrollbar.Left, border.Top + scrollbar.Top,
                                     usedWidth + padding.Left + padding.Right,
                                     height + padding.Top + padding.Bottom));
    }
    // A text field, list box, menu or `input` button clips what's in it as a control, so nothing around
    // it scrolls to that.
    auto isMenuOrInputButton =
      box.IsImplicitFlexBox() && !Is<HTMLButtonElement>(Downcast<HTMLElement>(*_tree.GeneratingElement(box)));
    fragment.ScrollableOverflow =
      listBox
          || ((isMenuOrInputButton || (textControl && IsSingleLineTextControl(*textControl)))
              && !box.ClipsOverflow())
        ? LayoutRect(LayoutPoint {}, fragment.BorderBoxRect.Size())
        : ScrollableOverflowRect(box, fragment, edges, clientBottom);
    fragment.ScrollbarSpace = {scrollbar.Top, scrollbar.Right, scrollbar.Bottom, scrollbar.Left};
    fragment.HasVerticalScrollbar = listBox;
    if (box.IsScrollContainer() && !measuresContentHeight)
    {
      // An auto scrollbar shows if the content overflows: laid out again if that changes its room, once.
      auto overflows = ContentOverflows(box, fragment, edges);
      auto shown = BlockLayoutScrollbarAxes {
        style.OverflowY() == css::computed::Overflow::Scroll
          || (style.OverflowY() == css::computed::Overflow::Auto && overflows.Vertical),
        style.OverflowX() == css::computed::Overflow::Scroll
          || (style.OverflowX() == css::computed::Overflow::Auto && overflows.Horizontal)};
      auto autoShown =
        BlockLayoutScrollbarAxes {shown.Vertical && style.OverflowY() == css::computed::Overflow::Auto,
                                  shown.Horizontal && style.OverflowX() == css::computed::Overflow::Auto};
      if (AutoScrollbars(box) != autoShown)
      {
        _autoScrollbars.insert_or_assign(&box, autoShown);
        _measuredContentWidths.clear();
        for (const Box *around = &box; !_hasOutdatedWidths && !Is<InitialContainingBlock>(*around);
             around = &around->Parent())
        {
          _hasOutdatedWidths = _measuredBoxes.contains(around);
        }
        // Up to three times, as a scrollbar's room can make the content overflow the other way.
        auto relayouts = _scrollbarRelayouts.contains(&box) ? _scrollbarRelayouts.at(&box) : 0;
        if (relayouts < 3)
        {
          _scrollbarRelayouts.insert_or_assign(&box, relayouts + 1);
          // A multi-column container's columns are laid out afresh.
          if (inColumnPass)
          {
            columns->ScrollbarsChanged = true;
            return LaidOutBlockBox {krys::move(fragment)};
          }
          auto relaidOut = layOutAgain();
          if (!relayouts)
          {
            _scrollbarRelayouts.erase(&box);
          }
          return relaidOut;
        }
      }
      fragment.HasVerticalScrollbar = shown.Vertical;
      fragment.HasHorizontalScrollbar = shown.Horizontal;
    }
    // Trimming the end of its last formatted line, in a block inside it, takes laying it out again once
    // that's found, as the render tree does, its floats placed afresh (and all of it, where the render
    // tree lays out only the way to that block).
    if (auto trim = style.TextBoxTrim();
        (trim == css::computed::TextBoxTrim::TrimEnd || trim == css::computed::TextBoxTrim::TrimBoth)
        && !_textBoxTrimEndRoots.contains(&box) && !EndsWithAnySpanner(box))
    {
      const auto *lastRoot = LastFormattedLineRoot(fragment);
      if (lastRoot && lastRoot->GeneratingBox.get() != &box
          && lastRoot->BorderBoxRect.Height() == lastRoot->ContentBoxRect.MaxY())
      {
        const auto *rootBox = lastRoot->GeneratingBox.get();
        auto floats = List<const Box *> {};
        for (auto index = placedFloatCount; index < placedFloats.GetList().size(); ++index)
        {
          floats.push_back(placedFloats.GetList()[index].LayoutBox());
        }
        for (const auto *floatBox : floats)
        {
          (void)placedFloats.Remove(*floatBox);
        }
        _textBoxTrimEndRoots.insert_or_assign(&box, rootBox);
        auto relaidOut = layOutAgain();
        _textBoxTrimEndRoots.erase(&box);
        return relaidOut;
      }
    }
    if (IsTextControlInnerText(box))
    {
      _innerTextBaselines.insert_or_assign(&box, baseline);
    }
    // With layout containment, it has no baselines to align with.
    // @see https://drafts.csswg.org/css-contain-2/#containment-layout
    if (box.IsLayoutContainmentBox())
    {
      baseline = firstBaseline = lastBaseline = null;
    }
    // They're from its top in the flow it's in, which is its bottom if their lines stack opposite ways.
    if (auto writingMode = style.GetWritingMode(), flowWritingMode = BlockLayoutFlowWritingMode(box);
        writingMode.IsHorizontal() == flowWritingMode.IsHorizontal()
        && writingMode.IsBlockFlipped() != flowWritingMode.IsBlockFlipped())
    {
      for (auto *own : {&baseline, &firstBaseline, &lastBaseline})
      {
        if (*own)
        {
          *own = fragment.BorderBoxRect.Height() - **own;
        }
      }
    }
    auto collapsesThrough = flow.CollapsesWithTop() && verticalBorderAndPadding == 0 && height == 0;
    return LaidOutBlockBox {krys::move(fragment),      margin,
                            flow.TopMargins,           bottomMargins,
                            collapsesThrough,          krys::move(baseline),
                            krys::move(firstBaseline), contentHeight,
                            krys::move(lastBaseline)};
  }

  LaidOutBlockBox BoxLayout::LayoutBlockInFlow(const ElementBox &child, const ElementBox &container,
                                               LayoutUnit width, Maybe<LayoutUnit> height,
                                               LayoutPoint contentTopLeft, PlacedFloats &floats,
                                               BlockFlow &flow) noexcept
  {
    auto *columns = PaginatingColumns(container);
    auto *columnFlow = columns ? &columns->Flow : nullptr;
    auto columnFlowTop = columns ? FlowTopOf(container) : 0_lu;
    if (columnFlow && flow.HasContentBefore
        && std::max(flow.BreakAfter, BreakBefore(child)) == ColumnBreak::Force)
    {
      // The margins above a forced break go, and those below it stay.
      // @see https://drafts.csswg.org/css-break-3/#break-margins
      auto bottom = columnFlowTop + contentTopLeft.Y() + flow.Height;
      if (!flow.BottomAdjoins() && !flow.CollapsesWithTop())
      {
        // Balancing makes room for them if they can't be the container's own too, as Chrome's does.
        bottom = columnFlow->EndOfMargin(bottom, bottom + flow.PendingMargins.Collapsed());
      }
      if (auto next = columnFlow->ForceBreak(bottom))
      {
        flow.MoveTo(*next - columnFlowTop - contentTopLeft.Y());
      }
    }
    auto trimsTop = flow.IsAtTop && flow.TrimsTop;
    if (trimsTop)
    {
      _trimmedTopMargins.insert(&child);
    }
    else
    {
      _trimmedTopMargins.erase(&child);
    }

    // Where its border box goes: at the top of the content box if its margins collapse with the
    // container's top margin, and otherwise after the content so far and the margins between. Clearance
    // moves it below the floats it clears, and its margins no longer collapse with those above.
    auto collapsesWithTop = flow.CollapsesWithTop();
    auto contentBottom = contentTopLeft.Y() + flow.Height;
    auto topBelow = [&](const AdjoiningMargins &margins)
    {
      return collapsesWithTop ? contentTopLeft.Y() : contentBottom + margins.Collapsed();
    };
    auto estimatedMargins = flow.PendingMargins;
    estimatedMargins.Add(trimsTop ? 0_lu : ResolveBlockLayoutBoxEdges(child, width).Margin.Top);
    auto estimatedTop = topBelow(estimatedMargins);
    auto hasClearance = false;
    if (auto cleared = ClearedFloats(child); cleared && !floats.IsEmpty())
    {
      if (auto lowest = floats.LowestPositionOnBlockAxis(*cleared))
      {
        auto floatBottom = *lowest - OffsetInBlockFormattingContext(container, floats).Y();
        if (floatBottom > estimatedTop)
        {
          hasClearance = true;
          estimatedTop = floatBottom;
        }
      }
    }

    // A float avoider's border box mustn't overlap the floats beside it: it's laid out as wide as the
    // line at its top allows, and then placed beside the floats over its height, or below them where it
    // doesn't fit.
    // @see https://www.w3.org/TR/CSS2/visuren.html#bfc-next-to-float
    auto avoidsFloats = AvoidsFloats(child) && !floats.IsEmpty();
    auto besideFloats = Maybe<FloatAvoidance> {};
    if (avoidsFloats)
    {
      besideFloats =
        AvoidFloats(container, child, null, width, contentTopLeft.X(), estimatedTop, 0_lu, floats);
    }
    auto widthBesideFloats = besideFloats ? besideFloats->BorderBoxWidth : null;
    // Laying it out again undoes what laying it out did.
    auto undo =
      [&, floatsBefore = floats.GetList().size(), lineClamp = _lineClamp, textBoxTrim = _textBoxTrim]
    {
      floats.RemoveAfter(floatsBefore);
      _lineClamp = lineClamp;
      _textBoxTrim = textBoxTrim;
    };
    auto position = columnFlow ? columnFlow->CurrentPosition() : ColumnFlow::Position {};
    auto breaks = columnFlow ? columnFlow->Breaks() : List<ColumnFlow::Break> {};
    auto isLaidOut = false;
    // Lays it out at @p childTop, or in a column flow, where that puts it from there on, which is where
    // its fragment is.
    auto layOutAt = [&](LayoutUnit childTop, Maybe<LayoutUnit> borderBoxWidth = null,
                        bool isBelowFloats = false, const List<ColumnFlow::Skip> &skips = {})
    {
      if (std::exchange(isLaidOut, true))
      {
        undo();
        if (columnFlow)
        {
          columnFlow->GoBackTo(position);
          columnFlow->RestoreBreaks(breaks);
        }
      }
      auto layOut = [&](LayoutUnit boxTop)
      {
        auto laidOutThere = LayoutBlockBox(child,
                                           {.ContainingBlockWidth = width,
                                            .ContainingBlockHeight = height,
                                            .Left = contentTopLeft.X(),
                                            .Top = boxTop,
                                            .BorderBoxWidthBesideFloats = borderBoxWidth},
                                           floats);
        AddBlockStep(child, laidOutThere);
        return laidOutThere;
      };
      if (!columnFlow)
      {
        return layOut(childTop);
      }
      if (hasClearance && childTop > contentBottom)
      {
        // Clearance takes up the flow, across breaks too.
        childTop =
          columnFlow->Fill(columnFlowTop + contentBottom, columnFlowTop + childTop, true) - columnFlowTop;
      }
      // Columns can break between it and what comes before, if that doesn't avoid it, or above it where
      // clearance leaves a gap.
      // @see https://drafts.csswg.org/css-break-3/#possible-breaks
      auto appeal = !flow.HasContentBefore
                      ? hasClearance || isBelowFloats ? BreakAppeal::Allowed : BreakAppeal::LastResort
                    : std::max(flow.BreakAfter, BreakBefore(child)) == ColumnBreak::Avoid
                      ? BreakAppeal::Avoided
                      : BreakAppeal::Allowed;
      return LayoutInColumns(*columnFlow, child, width, columnFlowTop, childTop, appeal, layOut, undo, 0_lu,
                             skips);
    };
    // In a column flow, the margins above it end with their column.
    auto endOfMargin = [&](LayoutUnit childTop)
    {
      return columnFlow && !hasClearance && !collapsesWithTop
               ? columnFlow->EndOfMargin(columnFlowTop + contentBottom, columnFlowTop + childTop)
                   - columnFlowTop
               : childTop;
    };
    const auto floatCount = floats.GetList().size();
    auto laidOut = layOutAt(endOfMargin(estimatedTop), widthBesideFloats);
    auto marginsAbove = flow.PendingMargins;
    marginsAbove.Add(laidOut.TopMargins);
    auto top = hasClearance ? estimatedTop : topBelow(marginsAbove);
    if (top != estimatedTop
        && (columnFlow || floats.GetList().size() != floatCount
            || HasFloatsBelow(container, std::min(top, estimatedTop), floats)))
    {
      // Margins collapsing through it moved it, and floats (or columns) may sit differently there: lay it
      // out again where it is.
      if (columnFlow)
      {
        columnFlow->GoBackTo(position);
      }
      laidOut = layOutAt(endOfMargin(top));
      widthBesideFloats = null;
    }
    if (columnFlow)
    {
      top = laidOut.Fragment.BorderBoxRect.Y();
    }
    auto left = besideFloats ? besideFloats->Left : contentTopLeft.X() + laidOut.Margin.Left;
    auto goesAroundFloats = false;
    if (avoidsFloats && columnFlow)
    {
      // Those in later columns are in the way of it there, but not of where it starts.
      if (auto place =
            PlaceBeforeFloatsInLaterColumns(*columnFlow, container, child, width, contentTopLeft.X(),
                                            columnFlowTop, laidOut.Fragment.BorderBoxRect, top, floats))
      {
        auto around = layOutAt(top, place->BorderBoxWidth, false, place->Skips);
        goesAroundFloats = around.Fragment.BorderBoxRect.Y() == top;
        laidOut = goesAroundFloats ? krys::move(around) : layOutAt(top, widthBesideFloats);
        left = goesAroundFloats ? place->Left : left;
      }
    }
    if (avoidsFloats && !goesAroundFloats && NarrowsBesideFloats(child, width))
    {
      auto placed = LayoutBesideFloats(container, child, width, contentTopLeft.X(), top, krys::move(laidOut),
                                       widthBesideFloats, floats,
                                       [&](LayoutUnit childTop, Maybe<LayoutUnit> borderBoxWidth)
                                       { return layOutAt(childTop, borderBoxWidth, childTop != top); });
      laidOut = krys::move(placed.LaidOut);
      left = placed.TopLeft.X();
      if (placed.TopLeft.Y() != top)
      {
        // Moving below floats is clearance.
        hasClearance = true;
        top = placed.TopLeft.Y();
      }
    }
    else if (avoidsFloats && !goesAroundFloats)
    {
      for (;;)
      {
        auto placement =
          AvoidFloats(container, child, laidOut.Fragment.BorderBoxRect.Width(), width, contentTopLeft.X(),
                      top, laidOut.Fragment.BorderBoxRect.Height(), floats);
        left = placement.Left;
        if (placement.Top == top)
        {
          break;
        }
        // Moving below floats is clearance. Columns may put it beside others.
        hasClearance = true;
        laidOut = layOutAt(placement.Top);
        top = laidOut.Fragment.BorderBoxRect.Y();
      }
    }
    laidOut.Fragment.BorderBoxRect.SetLocation({left, top});
    if (hasClearance || !laidOut.CollapsesThrough)
    {
      _collapsedThrough.erase(&child);
      // Clearance separates it from the margins above it.
      if (!hasClearance)
      {
        flow.PendingMargins = marginsAbove;
      }
      auto bottom = laidOut.Fragment.BorderBoxRect.MaxY();
      if (columnFlow)
      {
        bottom = columnFlow->Continue(columnFlowTop + bottom) - columnFlowTop;
      }
      flow.MoveTo(bottom - contentTopLeft.Y(), laidOut.BottomMargins);
    }
    else
    {
      _collapsedThrough.insert(&child);
      if (!trimsTop)
      {
        flow.PendingMargins = marginsAbove;
        flow.PendingMargins.Add(laidOut.BottomMargins);
      }
    }
    flow.HasContentBefore = true;
    flow.BreakAfter = columnFlow ? BreakAfter(child) : ColumnBreak::Auto;
    return laidOut;
  }

  void BoxLayout::AddBlockStep(const ElementBox &child, LaidOutBlockBox &laidOut) noexcept
  {
    // FIXME: Other values of `block-step-insert`, `block-step-align` and `block-step-round`.
    const auto &style = child.Style();
    auto length = style.BlockStepSize().TryLength();
    if (!length || style.BlockStepInsert() != css::computed::BlockStepInsert::MarginBox
        || style.BlockStepAlign() != css::computed::BlockStepAlign::Auto
        || style.BlockStepRound() != css::computed::BlockStepRound::Up)
    {
      return;
    }
    auto step = LayoutUnit(length->ResolveZoom(style.UsedZoomForLength()));
    auto &margin = laidOut.Margin;
    auto outerHeight = laidOut.Fragment.BorderBoxRect.Height() + margin.Top + margin.Bottom;
    auto beyond = step ? IntMod(outerHeight, step) : 0_lu;
    auto extra = !outerHeight ? step : beyond ? step - beyond : 0_lu;
    if (!extra)
    {
      return;
    }
    margin.Top += extra / 2;
    margin.Bottom += extra / 2;
    laidOut.TopMargins = {};
    laidOut.TopMargins.Add(margin.Top);
    laidOut.BottomMargins = {};
    laidOut.BottomMargins.Add(margin.Bottom);
    laidOut.CollapsesThrough = false;
  }

  void BoxLayout::MoveToTrimmedEnd(BoxFragment &container, LayoutUnit contentBottom) noexcept
  {
    const auto *containerBox = DynamicDowncast<ElementBox>(container.GeneratingBox.get());
    auto holdsLines = containerBox && HoldsLines(*containerBox);
    for (auto index = container.Children.size(); index-- > 0u;)
    {
      auto &child = container.Children[index];
      const auto &box = *child.GeneratingBox;
      if (!box.IsInFlow())
      {
        continue;
      }
      if (!_collapsedThrough.contains(&box))
      {
        if (holdsLines && child.BorderBoxRect.MaxY() < contentBottom)
        {
          break;
        }
        auto &geometry = _layoutState->EnsureGeometryForBox(box);
        geometry.SetVerticalMargin({geometry.MarginBefore(), 0_lu});
        if (_endsWithChildrensMargins.contains(&box))
        {
          MoveToTrimmedEnd(child, child.BorderBoxRect.Height());
        }
        break;
      }
      auto &geometry = _layoutState->EnsureGeometryForBox(box);
      auto topLeft = BoxGeometry::BorderBoxTopLeft(geometry);
      if (holdsLines && topLeft.Y() < contentBottom)
      {
        // There are lines after it.
        break;
      }
      child.BorderBoxRect.Move({0_lu, contentBottom - topLeft.Y()});
      geometry.SetTopLeft({topLeft.X(), contentBottom});
      geometry.SetVerticalMargin({});
    }
  }
}
