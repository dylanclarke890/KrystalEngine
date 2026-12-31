#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Core/Utils/ScopeExit.hpp"
#include "Krystal.Web/BoxLayout/Block/BoxQueries.hpp"
#include "Krystal.Web/BoxLayout/Block/CachedLayout.hpp"
#include "Krystal.Web/BoxLayout/BoxLayout-Inlines.hpp"
#include "Krystal.Web/BoxLayout/BoxLayout.hpp"
#include "Krystal.Web/BoxLayout/Floats/FloatQueries.hpp"
#include "Krystal.Web/BoxLayout/FormControls/FileInputLayout.hpp"
#include "Krystal.Web/BoxLayout/FormControls/ListBoxLayout.hpp"
#include "Krystal.Web/BoxLayout/FormControls/MenuListLayout.hpp"
#include "Krystal.Web/BoxLayout/FormControls/SliderLayout.hpp"
#include "Krystal.Web/BoxLayout/FormControls/TextControlLayout.hpp"
#include "Krystal.Web/BoxLayout/Grid/GridMeasurer.hpp"
#include "Krystal.Web/BoxLayout/Inline/CaretWidth.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutBoxInlines.hpp"
#include "Krystal.Web/CSS/AnchorPosition/Computed/PositionArea.hpp"
#include "Krystal.Web/CSS/Contain/Used/Containment.hpp"
#include "Krystal.Web/CSS/Lists/Computed/ListStyleType.hpp"
#include "Krystal.Web/CSS/Multicol/Computed/MulticolQueries.hpp"
#include "Krystal.Web/CSS/Scrollbars/Computed/ScrollbarWidth.hpp"
#include "Krystal.Web/CSS/Values/Traits/ToUsed.hpp"
#include "Krystal.Web/Graphics/Geometry/BoxSides.hpp"
#include "Krystal.Web/HTML/Elements/HTMLButtonElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLOutputElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLSelectElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLTextAreaElement.hpp"
#include "Krystal.Web/HTML/Forms/ShadowControlParts/TextControlInnerElements.hpp"
#include "Krystal.Web/Platform/Scrolling/ScrollbarTheme.hpp"

#include <algorithm>
#include <utility>

namespace krys::web::layout
{
  void BoxLayout::SetAtomicInlineBoxIntrinsicWidths(const ElementBox &container,
                                                    LayoutUnit IntrinsicWidths::*width) noexcept
  {
    for (auto *child = container.FirstChild(); child; child = child->NextSibling())
    {
      auto *childBox = DynamicDowncast<ElementBox>(*child);
      if (!childBox)
      {
        continue;
      }
      if (childBox->IsInlineBox())
      {
        SetAtomicInlineBoxIntrinsicWidths(*childBox, width);
        continue;
      }
      // A block inside an inline box takes a line of its own, as wide as it is too.
      if ((!childBox->IsAtomicInlineBox() && !childBox->IsFloatingPositioned()
           && !(childBox->IsBlockLevelBox() && childBox->IsInFlow()))
          || childBox->IsListMarkerBox())
      {
        continue;
      }
      auto &geometry = _layoutState->EnsureGeometryForBox(*childBox);
      auto childEdges = ResolveBlockLayoutBoxEdges(*childBox, 0_lu);
      auto childBorder = BlockLayoutEdgesOnFlowSides(*childBox, childEdges.Border);
      auto childPadding = BlockLayoutEdgesOnFlowSides(*childBox, childEdges.Padding);
      auto borderAndPadding = childBorder.Left + childBorder.Right + childPadding.Left + childPadding.Right;
      if (childBox->IsInlineTableBox())
      {
        // A table's borders and padding can be collapsed ones.
        auto grid = BuildTableGrid(_tree, *childBox);
        auto edges = UsedTableBoxEdges(*childBox, grid, 0_lu, ResolveTableCollapsedBorders(*childBox, grid));
        SetBlockLayoutGeometryEdges(geometry, edges);
        borderAndPadding = edges.HorizontalBorderAndPadding();
      }
      geometry.SetContentBoxWidth(
        std::max(0_lu, BorderBoxIntrinsicWidths(*childBox).*width - borderAndPadding));
      // The floats need some height, to keep each other out of their places.
      geometry.SetContentBoxHeight(childBox->IsFloatingPositioned() ? 1_lu : 0_lu);
    }
  }

  std::pair<bool, bool> BoxLayout::SizeContainment(const ElementBox &box) const noexcept
  {
    const auto *element = _tree.GeneratingElement(box);
    if (!element)
    {
      return {false, false};
    }
    return {css::used::ShouldApplySizeContainment(box.Style(), *element),
            css::used::ShouldApplyInlineSizeContainment(box.Style(), *element)};
  }

  Maybe<LayoutUnit> BoxLayout::ExplicitIntrinsicInnerSize(const ElementBox &box,
                                                          bool inlineAxis) const noexcept
  {
    const auto &style = box.Style();
    const auto &size = inlineAxis == style.GetWritingMode().IsHorizontal() ? style.ContainIntrinsicWidth()
                                                                           : style.ContainIntrinsicHeight();
    if (size.IsNone())
    {
      return null;
    }
    const auto *element = _tree.GeneratingElement(box);
    if (size.HasAuto() && element && css::used::IsSkippedContentRoot(style, *element))
    {
      if (auto remembered =
            inlineAxis ? element->LastRememberedLogicalWidth() : element->LastRememberedLogicalHeight())
      {
        return remembered;
      }
    }
    if (auto length = size.TryLength())
    {
      return LayoutUnit {length->ResolveZoom(style.UsedZoomForLength())};
    }
    return null;
  }

  IntrinsicWidths
    BoxLayout::TextControlIntrinsicWidths(const ElementBox &box,
                                          const HTMLTextFormControlElement &control) const noexcept
  {
    const auto &style = box.Style();
    // The caret goes past the end of text that can be edited.
    auto caretWidth = 0_lu;
    if (const auto *innerText = BoxOfPart(box, control.InnerTextElement().get());
        innerText && _tree.GeneratingElement(*innerText)->IsRootEditableElement()
        && innerText->Style().GetWritingMode().IsBidiLTR()
        && !ResolveBlockLayoutBoxEdges(*innerText, 0_lu).Padding.Right)
    {
      caretWidth = LayoutUnit(CaretWidth());
    }
    // A scrollbar that shows takes its room from the width.
    auto scrollbars = ScrollbarSpace(box);
    auto maximum = std::max(0_lu, TextControlContentWidth(control, style, caretWidth) - scrollbars.Left
                                    - scrollbars.Right);
    return {MinimumFromControlWidth(style, maximum), maximum};
  }

  LayoutUnit BoxLayout::MinimumFromControlWidth(const css::ComputedStyle &style, LayoutUnit maximum) noexcept
  {
    const auto &width = style.LogicalWidth();
    return width.IsCalculated()
             ? std::max(0_lu, css::ToUsed<LayoutUnit>(width, 0_lu, style.UsedZoomForLength()))
           : width.IsPercent() ? 0_lu
                               : maximum;
  }

  IntrinsicWidths BoxLayout::ContentIntrinsicWidths(const ElementBox &box,
                                                    const KnownHeights &heights) noexcept
  {
    if (!CachesContentWidths(box, heights))
    {
      if (!RemembersContentWidths(box))
      {
        return MeasureContentIntrinsicWidths(box, heights);
      }
      if (const auto known = _measuredContentWidths.find(&box); known != _measuredContentWidths.end())
      {
        return known->second;
      }
      const auto widths = MeasureContentIntrinsicWidths(box, heights);
      _measuredContentWidths.insert_or_assign(&box, widths);
      return widths;
    }
    // A height of its own settles what's in it, but its container may give it another.
    const auto height =
      ContentHeightDependence(box) == HeightDependence::None ? null : DefiniteContentHeight(box, heights);
    if (const auto &cached = box.EnsureCachedLayout();
        !cached.ContentWidths || cached.ContentWidthsHeight != height)
    {
      const auto widths = MeasureContentIntrinsicWidths(box, heights);
      box.EnsureCachedLayout().ContentWidths = widths;
      box.EnsureCachedLayout().ContentWidthsHeight = height;
    }
    return *box.EnsureCachedLayout().ContentWidths;
  }

  IntrinsicWidths BoxLayout::MeasureContentIntrinsicWidths(const ElementBox &box,
                                                           const KnownHeights &heights) noexcept
  {
    if (_notesMeasuredBoxes)
    {
      _measuredBoxes.insert(&box);
    }
    // What's in it with a percentage height may take its width from it.
    auto height = DefiniteContentHeight(box, heights);
    auto laidOutHeight = std::exchange(_definiteContentHeights[&box], height);
    auto restoreHeight =
      MakeScopeExit([&] { _definiteContentHeights.insert_or_assign(&box, laidOutHeight); });
    auto widths = InFlowContentIntrinsicWidths(box, heights);
    const auto *legend = RenderedLegendOf(box);
    auto [sizeContained, inlineSizeContained] = SizeContainment(box);
    if (!legend || sizeContained || inlineSizeContained
        || (BlockLayoutIsOrthogonal(box) && !_orthogonalEdges.contains(&box)))
    {
      return widths;
    }
    // A rendered legend is as wide as a fieldset at least, beside the room its scrollbars take.
    auto legendWidths = BorderBoxIntrinsicWidths(*legend);
    auto margin = ResolveBlockLayoutBoxEdges(*legend, 0_lu).Margin;
    auto scrollbars = ScrollbarSpace(box);
    auto outside = margin.Left + margin.Right - scrollbars.Left - scrollbars.Right;
    return {std::max(widths.Minimum, legendWidths.Minimum + outside),
            std::max(widths.Maximum, legendWidths.Maximum + outside)};
  }

  IntrinsicWidths BoxLayout::InFlowContentIntrinsicWidths(const ElementBox &box,
                                                          const KnownHeights &heights) noexcept
  {
    // With size or inline-size containment, its content doesn't count: only its explicit intrinsic width,
    // or none, which multiple columns still widen. (A grid sizes its tracks for it, and controls keep the
    // widths they have whatever they hold.)
    // @see https://drafts.csswg.org/css-contain-2/#containment-size
    auto [sizeContained, inlineSizeContained] = SizeContainment(box);
    auto contained =
      (sizeContained || inlineSizeContained) && !box.IsReplacedBox() && !box.IsGridFormattingContext();
    auto explicitWidth = contained ? ExplicitIntrinsicInnerSize(box, true) : null;
    if (explicitWidth)
    {
      return {*explicitWidth, *explicitWidth};
    }
    const auto &style = box.Style();
    if (const auto *listBox = box.IsReplacedBox() ? nullptr : ListBoxOf(_tree.GeneratingElement(box)))
    {
      // Overlay scrollbars take no room from its rows, but make it wider.
      auto scrollbars = ScrollbarSpace(box);
      auto maximum = ListBoxRowsWidth(*listBox, style, contained)
                     + LayoutUnit(ScrollbarTheme::Theme().ScrollbarThickness(
                       css::ToPlatform<css::computed::ScrollbarWidth> {}(style.ScrollbarWidth())))
                     - scrollbars.Left - scrollbars.Right;
      // The room its scrollbar takes, which is added to these, is part of a percentage's or
      // calculation's.
      auto minimum = style.LogicalWidth().IsCalculated() || style.LogicalWidth().IsPercent()
                       ? MinimumFromControlWidth(style, maximum) - scrollbars.Left - scrollbars.Right
                       : maximum;
      return {minimum, maximum};
    }
    if (SliderOf(_tree.GeneratingElement(box)))
    {
      auto length = SliderTrackLength(style);
      return {MinimumFromControlWidth(style, length), length};
    }
    if (const auto *input = FileInputOf(_tree.GeneratingElement(box)))
    {
      const auto *button = BoxOfPart(box, FileInputButton(*input));
      auto maximum =
        FileInputContentWidth(*input, style, button ? FlexItemOuterIntrinsicWidths(*button).Maximum : 0_lu);
      return {MinimumFromControlWidth(style, maximum), maximum};
    }
    if (const auto *control = box.IsReplacedBox() ? nullptr : TextControlOf(_tree.GeneratingElement(box));
        control && style.FieldSizing() != css::computed::FieldSizing::Content)
    {
      return TextControlIntrinsicWidths(box, *control);
    }
    if (const auto *select = box.IsImplicitFlexBox() ? MenuListOf(_tree.GeneratingElement(box)) : nullptr;
        select && style.FieldSizing() != css::computed::FieldSizing::Content)
    {
      auto padding = ResolveBlockLayoutBoxEdges(Downcast<ElementBox>(*box.FirstChild()), 0_lu).Padding;
      auto maximum = MenuListOptionsWidth(*select, style, sizeContained) + padding.Left + padding.Right;
      return {MinimumFromControlWidth(style, maximum), maximum};
    }
    auto *outerMulticol =
      std::exchange(_measuredMulticol, IsBlockLayoutMulticol(box) ? &box : _measuredMulticol);
    auto widths = contained ? IntrinsicWidths {} : FlowContentIntrinsicWidths(box, heights);
    _measuredMulticol = outerMulticol;
    if (!box.IsBlockContainer() || box.IsFlexBox() || box.IsGridFormattingContext() || box.IsReplacedBox()
        || box.IsMathBox() || !css::computed::SpecifiesColumns(style)
        || (BlockLayoutIsOrthogonal(box) && !_orthogonalEdges.contains(&box)))
    {
      return widths;
    }
    const auto &gap = style.ColumnGap();
    auto columnGap = gap.IsNormal()
                       ? LayoutUnit(style.GetFontDescription().ComputedSize)
                       : css::ToUsedKeywordsAsZero<LayoutUnit>(gap, 0_lu, style.UsedZoomForLength());
    auto countValue = style.ColumnCount().TryValue();
    auto count = countValue ? static_cast<int32>(countValue->Value) : 1;
    auto gaps = columnGap * (count - 1);
    auto columnWidth = 0_lu;
    if (auto length = style.ColumnWidth().TryLength())
    {
      columnWidth = css::ToUsed<LayoutUnit>(*length, style.UsedZoomForLength());
      widths.Minimum = std::min(widths.Minimum, columnWidth);
    }
    else
    {
      widths.Minimum = widths.Minimum * count + gaps;
    }
    widths.Maximum = std::max(widths.Maximum, columnWidth) * count + gaps;
    if (!contained && IsBlockLayoutMulticol(box))
    {
      // Its spanners are as wide as all of its columns.
      List<const ElementBox *> spanners;
      CollectColumnSpanners(box, box, spanners);
      for (const auto *spanner : spanners)
      {
        auto spannerWidths = BorderBoxIntrinsicWidths(*spanner);
        const auto &margin = ResolveBlockLayoutBoxEdges(*spanner, 0_lu).Margin;
        widths.Minimum = std::max(widths.Minimum, spannerWidths.Minimum + margin.Left + margin.Right);
        widths.Maximum = std::max(widths.Maximum, spannerWidths.Maximum + margin.Left + margin.Right);
      }
    }
    return widths;
  }

  IntrinsicWidths BoxLayout::FlowContentIntrinsicWidths(const ElementBox &box,
                                                        const KnownHeights &heights) noexcept
  {
    // A box in an orthogonal flow's is its content height, less its borders and padding in its flow.
    if (BlockLayoutIsOrthogonal(box) && !_orthogonalEdges.contains(&box))
    {
      auto borderBox = BorderBoxIntrinsicWidths(box, heights).Maximum;
      auto edges = ResolveBlockLayoutBoxEdges(box, 0_lu);
      auto horizontal = BlockLayoutPhysicalEdges(
        {edges.Border.Top + edges.Padding.Top, edges.Border.Right + edges.Padding.Right,
         edges.Border.Bottom + edges.Padding.Bottom, edges.Border.Left + edges.Padding.Left},
        box.Style().GetWritingMode());
      auto flowSides = BlockLayoutLogicalEdges(
        {horizontal.Top(), horizontal.Right(), horizontal.Bottom(), horizontal.Left()},
        BlockLayoutFlowWritingMode(box));
      auto content = std::max(0_lu, borderBox - flowSides.Left - flowSides.Right);
      return {content, content};
    }
    auto widths = IntrinsicWidths {};
    if (box.IsMathBox() && MathTypeOf(box) != MathLayoutType::Token)
    {
      return MathIntrinsicWidths(box);
    }
    if (box.IsFlexBox())
    {
      return FlexIntrinsicWidths(box);
    }
    if (box.IsGridFormattingContext())
    {
      auto unusedFloats = CreateBlockLayoutFloats(BlockFormattingContextRootOf(box));
      GridMeasurer measurer(*this, unusedFloats);
      const auto &gridStyle = box.Style();
      // Percentages count where it's the grid itself that's sized by its content.
      auto containingWidth = _sizedByContent.first == &box ? Maybe<LayoutUnit>(_sizedByContent.second) : null;
      auto gridEdges = ResolveBlockLayoutBoxEdges(box, containingWidth.value_or(0_lu));
      gridEdges.Scrollbar = ScrollbarSpace(box);
      auto gridWidthFromStyle = [&](const auto &length)
      {
        return BlockLayoutNonNegative(
          BlockLayoutSizeLessScrollbars(length, containingWidth, gridEdges.HorizontalBorderAndPadding(),
                                        gridEdges.Scrollbar.Left + gridEdges.Scrollbar.Right, gridStyle));
      };
      // Rows repeat to fit a definite height, or else its min and max heights.
      auto gridHeightFromStyle = [&](const auto &length)
      {
        return BlockLayoutNonNegative(BlockLayoutSizeLessScrollbars(
          length, ContainingBlockHeight(box, heights), gridEdges.VerticalBorderAndPadding(),
          gridEdges.Scrollbar.Top + gridEdges.Scrollbar.Bottom, gridStyle));
      };
      // An automatic min width comes from the min height through the ratio.
      auto gridMinWidth = gridWidthFromStyle(gridStyle.LogicalMinWidth());
      if (auto ratio = BlockLayoutAspectRatioOf(box, gridEdges);
          ratio && gridStyle.LogicalMinWidth().IsAuto())
      {
        if (auto gridMinHeight = gridHeightFromStyle(gridStyle.LogicalMinHeight()))
        {
          auto transferred = TransferredAspectRatioLimits(*ratio, gridMinHeight, null,
                                                          gridEdges.VerticalBorderAndPadding(), true)
                               .Minimum;
          if (transferred > 0)
          {
            gridMinWidth = std::max(0_lu, transferred - gridEdges.HorizontalBorderAndPadding());
          }
        }
      }
      auto gridWidths = GridTrackSizer::IntrinsicWidths(
        box, measurer, SubgridParentOf(box), gridMinWidth, gridWidthFromStyle(gridStyle.LogicalMaxWidth()),
        DefiniteContentHeight(box, heights), gridHeightFromStyle(gridStyle.LogicalMinHeight()),
        gridHeightFromStyle(gridStyle.LogicalMaxHeight()));
      return {gridWidths.Minimum, gridWidths.Maximum};
    }
    if (box.IsReplacedBox())
    {
      auto edges = ResolveBlockLayoutBoxEdges(box, 0_lu);
      auto width =
        ImageCollapsesToEmpty(box)
          ? 0_lu
          : ReplacedBoxSizer(box, ReplacedSizeBasisOf(box, null, ContainingBlockHeight(box, heights), edges),
                             edges, _tree.MissingImage(box))
              .ContentWidth(heights.Content);
      return {width, width};
    }
    if (box.IsTableBox())
    {
      auto grid = BuildTableGrid(_tree, box);
      auto borderAndPadding = UsedTableBoxEdges(box, grid, 0_lu, ResolveTableCollapsedBorders(box, grid))
                                .HorizontalBorderAndPadding();
      auto table = TableIntrinsicWidths(box, grid).Widths;
      return {std::max(0_lu, table.Minimum - borderAndPadding),
              std::max(0_lu, table.Maximum - borderAndPadding)};
    }
    return BlockContentIntrinsicWidths(box);
  }

  IntrinsicWidths BoxLayout::BlockContentIntrinsicWidths(const ElementBox &box) noexcept
  {
    auto widths = IntrinsicWidths {};
    if (HasInlineContent(box))
    {
      // Percentages of the inline boxes' margins and padding don't count.
      auto height = _definiteContentHeights[&box];
      if (auto [measured, isFirst] = _measuredHeights.try_emplace(&box, height);
          !isFirst && measured->second != height)
      {
        measured->second = height;
        _layoutState->GetInlineContentCache(box).ResetMinimumMaximumContentSizes();
      }
      SetInlineBoxGeometries(box, 0_lu);
      // It's measured without its edges, which what it's in may need its geometry to have.
      auto &geometry = _layoutState->EnsureGeometryForBox(box);
      auto restoreGeometry = MakeScopeExit([&geometry, previous = geometry] { geometry = previous; });
      SetBlockLayoutGeometryEdges(geometry, {});
      // The atomic inline-level boxes and floats are as wide as their minimum widths for the minimum,
      // and their maximum widths for the maximum, where the floats have room for all of them side by
      // side. Each measurement places the floats afresh, from the box, as the boxes it's in aren't placed
      // yet.
      auto measure = [&](LayoutUnit IntrinsicWidths::*width, auto measurement)
      {
        SetAtomicInlineBoxIntrinsicWidths(box, width);
        geometry.SetContentBoxWidth(width == &IntrinsicWidths::Maximum ? LayoutUnit(MaxInlineLayoutUnit())
                                                                       : 0_lu);
        auto placedFloats = CreateBlockLayoutFloats(box);
        auto parentBlockLayoutState = BlockLayoutState {placedFloats, {}};
        auto inlineFormattingContext = InlineFormattingContext {box, *_layoutState, parentBlockLayoutState};
        return (inlineFormattingContext.*measurement)(nullptr);
      };
      auto minimum = measure(&IntrinsicWidths::Minimum, &InlineFormattingContext::MinimumContentSize);
      auto maximum = measure(&IntrinsicWidths::Maximum, &InlineFormattingContext::MaximumContentSize);
      return {std::min(minimum, maximum), maximum};
    }
    // Floats in a row sit side by side, so their widths add up, on each side, until a box that clears
    // them or a block box below them.
    auto leftFloatsWidth = 0_lu;
    auto rightFloatsWidth = 0_lu;
    for (auto *child = box.FirstChild(); child; child = child->NextSibling())
    {
      const auto &childBox = Downcast<ElementBox>(*child);
      if (childBox.IsOutOfFlowPositioned() || childBox.IsRenderedLegend()
          || (_measuredMulticol && SpannedMulticol(childBox) == _measuredMulticol))
      {
        continue;
      }
      auto isFloat = childBox.IsFloatingPositioned();
      // Text flows around the floats beside it, so an anonymous block's inline content avoids them as a
      // block formatting context root does.
      auto avoidsFloats =
        !isFloat && (AvoidsFloats(childBox) || (childBox.IsAnonymous() && HasInlineContent(childBox)));
      if (isFloat || avoidsFloats)
      {
        auto clear = ClearedFloats(childBox);
        if (clear == css::computed::Clear::InlineStart || clear == css::computed::Clear::Both)
        {
          widths.Maximum = std::max(widths.Maximum, leftFloatsWidth + rightFloatsWidth);
          leftFloatsWidth = 0_lu;
        }
        if (clear == css::computed::Clear::InlineEnd || clear == css::computed::Clear::Both)
        {
          widths.Maximum = std::max(widths.Maximum, leftFloatsWidth + rightFloatsWidth);
          rightFloatsWidth = 0_lu;
        }
      }

      auto childWidths = BorderBoxIntrinsicWidths(childBox);
      auto edges = ResolveBlockLayoutBoxEdges(childBox, 0_lu);
      widths.Minimum = std::max(widths.Minimum, childWidths.Minimum + edges.Margin.Left + edges.Margin.Right);
      auto maximum = childWidths.Maximum + edges.Margin.Left + edges.Margin.Right;
      if (isFloat)
      {
        (FloatsToLineLeft(childBox) ? leftFloatsWidth : rightFloatsWidth) += maximum;
        continue;
      }
      if (avoidsFloats)
      {
        // It sits beside the floats, whose widths take the place of the positive margins they reach past.
        auto left = edges.Margin.Left > 0_lu ? std::max(leftFloatsWidth, edges.Margin.Left)
                                             : leftFloatsWidth + edges.Margin.Left;
        auto right = edges.Margin.Right > 0_lu ? std::max(rightFloatsWidth, edges.Margin.Right)
                                               : rightFloatsWidth + edges.Margin.Right;
        maximum = std::max(childWidths.Maximum + left + right, leftFloatsWidth + rightFloatsWidth);
      }
      else
      {
        widths.Maximum = std::max(widths.Maximum, leftFloatsWidth + rightFloatsWidth);
      }
      leftFloatsWidth = 0_lu;
      rightFloatsWidth = 0_lu;
      widths.Maximum = std::max(widths.Maximum, maximum);
    }
    widths.Maximum = std::max(widths.Maximum, leftFloatsWidth + rightFloatsWidth);
    return {std::max(0_lu, widths.Minimum), std::max(0_lu, widths.Maximum)};
  }

  IntrinsicWidths BoxLayout::PreferredContentWidths(const ElementBox &box,
                                                    const KnownHeights &heights) noexcept
  {
    auto edges = ResolveBlockLayoutBoxEdges(box, 0_lu);
    edges.Scrollbar = ScrollbarSpace(box);
    auto aspectRatio = BlockLayoutAspectRatioOf(box, edges);
    const auto &style = box.Style();
    if (!aspectRatio || (BlockLayoutIsOrthogonal(box) && !_orthogonalEdges.contains(&box))
        || box.IsTableBox())
    {
      return ContentIntrinsicWidths(box, heights);
    }
    auto borderAndPadding = edges.HorizontalBorderAndPadding();
    auto verticalBorderAndPadding = edges.VerticalBorderAndPadding();
    auto containingBlockHeight = ContainingBlockHeight(box, heights);
    auto minHeight = ContentHeightFromStyle(box, style.LogicalMinHeight(), containingBlockHeight, edges);
    auto maxHeight = ContentHeightFromStyle(box, style.LogicalMaxHeight(), containingBlockHeight, edges);
    if (heights.IgnoresLimits)
    {
      minHeight = maxHeight = null;
    }
    if (auto height = HeightBeforeContent(box, containingBlockHeight, edges, heights))
    {
      auto width = std::max(0_lu, aspectRatio->WidthFor(BlockLayoutClamp(*height, minHeight, maxHeight)
                                                        + verticalBorderAndPadding)
                                    - borderAndPadding);
      return {width, width};
    }
    auto widths = ContentIntrinsicWidths(box, heights);
    auto transferred =
      TransferredAspectRatioLimits(*aspectRatio, minHeight, maxHeight, verticalBorderAndPadding, true);
    auto low = std::max(0_lu, transferred.Minimum - borderAndPadding);
    auto high = transferred.Maximum == LayoutUnit::Max()
                  ? LayoutUnit::Max()
                  : std::max(low, transferred.Maximum - borderAndPadding);
    return {std::clamp(widths.Minimum, low, high), std::clamp(widths.Maximum, low, high)};
  }

  Maybe<LayoutUnit> BoxLayout::HeightBeforeContent(const ElementBox &box,
                                                   Maybe<LayoutUnit> containingBlockHeight,
                                                   const BlockLayoutBoxEdges &edges,
                                                   const KnownHeights &heights) const noexcept
  {
    return heights.Content
             ? heights.Content
             : ContentHeightFromStyle(box, box.Style().LogicalHeight(), containingBlockHeight, edges);
  }

  IntrinsicWidths BoxLayout::BorderBoxIntrinsicWidths(const ElementBox &box,
                                                      const KnownHeights &heights) noexcept
  {
    // A box in an orthogonal flow is as wide, in its flow, as it's high once laid out in its containing
    // block's height, if that's definite.
    // @see https://drafts.csswg.org/css-writing-modes-4/#orthogonal-auto
    if (BlockLayoutIsOrthogonal(box) && !_orthogonalEdges.contains(&box))
    {
      auto innerHeight = heights.Content;
      if (innerHeight)
      {
        auto scrollbars = BlockLayoutEdgesOnFlowSides(box, ScrollbarSpace(box));
        *innerHeight += scrollbars.Top + scrollbars.Bottom;
      }
      auto unusedFloats = CreateBlockLayoutFloats(BlockFormattingContextRootOf(box));
      auto width = LayoutOrthogonalBlockBox(box,
                                            {.ContainingBlockHeight = ContainingBlockHeight(box, heights),
                                             .ContentHeight = innerHeight,
                                             .MeasuresContentHeight = heights.MeasuresContentHeight,
                                             .HasIndefiniteHeight = heights.HasIndefiniteHeight},
                                            unusedFloats, false)
                     .Fragment.BorderBoxRect.Width();
      return {width, width};
    }
    const auto &style = box.Style();
    if (box.IsTableBox())
    {
      return TableBorderBoxIntrinsicWidths(box);
    }
    // Its scrollbars add to its content's widths, and take room from a width it's given.
    auto edges = ResolveBlockLayoutBoxEdges(box, 0_lu);
    edges.Scrollbar = ScrollbarSpace(box);
    auto borderAndPadding = edges.HorizontalBorderAndPadding();
    auto scrollbars = edges.Scrollbar.Left + edges.Scrollbar.Right;
    auto contentWidthFromStyle = [&](const auto &length, Maybe<LayoutUnit> basis)
    {
      return BlockLayoutSizeLessScrollbars(length, basis, borderAndPadding, scrollbars, style);
    };
    auto widths = IntrinsicWidths {};
    if (auto width = contentWidthFromStyle(style.LogicalWidth(), null))
    {
      widths = {*width, *width};
    }
    else
    {
      widths = PreferredContentWidths(box, heights);
      if (style.LogicalWidth().IsMinContent())
      {
        widths.Maximum = widths.Minimum;
      }
      else if (style.LogicalWidth().IsMaxContent())
      {
        widths.Minimum = widths.Maximum;
      }
      // An automatic minimum width keeps one that a height gives through a ratio as wide as the content's
      // minimum.
      if (style.LogicalMinWidth().IsAuto()
          && BlockLayoutInlineOverflow(style) == css::computed::Overflow::Visible && box.FirstChild()
          && BlockLayoutAspectRatioOf(box, edges)
          && HeightBeforeContent(box, ContainingBlockHeight(box, heights), edges, heights))
      {
        auto minimum = ContentIntrinsicWidths(box, heights).Minimum;
        widths = {std::max(widths.Minimum, minimum), std::max(widths.Maximum, minimum)};
      }
    }
    // A replaced box may be as narrow as nothing with a percentage width or maximum width.
    // @see https://drafts.csswg.org/css-sizing-3/#min-content-zero
    if (box.IsReplacedBox()
        && (style.LogicalWidth().IsPercentOrCalculated() || style.LogicalMaxWidth().IsPercentOrCalculated()))
    {
      widths.Minimum = 0_lu;
    }
    widths = LimitIntrinsicWidths(box, widths, style.LogicalMinWidth(), style.LogicalMaxWidth(),
                                  contentWidthFromStyle, heights);
    return {widths.Minimum + borderAndPadding, widths.Maximum + borderAndPadding};
  }
}
