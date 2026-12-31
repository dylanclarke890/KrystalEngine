#include "Krystal.Web/BoxLayout/Block/BoxQueries.hpp"
#include "Krystal.Web/BoxLayout/Block/CachedLayout.hpp"
#include "Krystal.Web/BoxLayout/BoxLayout-Inlines.hpp"
#include "Krystal.Web/BoxLayout/BoxLayout.hpp"
#include "Krystal.Web/BoxLayout/FormControls/TextControlLayout.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutBoxInlines.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutInitialContainingBlock.hpp"
#include "Krystal.Web/CSS/AnchorPosition/Computed/PositionArea.hpp"
#include "Krystal.Web/CSS/Values/Traits/ToUsed.hpp"
#include "Krystal.Web/Graphics/Geometry/BoxSides.hpp"
#include "Krystal.Web/HTML/Elements/HTMLFormControlElement.hpp"

namespace krys::web::layout
{
  void BoxLayout::RecordMargins(BoxFragment &fragment) const noexcept
  {
    if (!Is<InitialContainingBlock>(*fragment.GeneratingBox)
        && _layoutState->HasBoxGeometry(*fragment.GeneratingBox))
    {
      const auto &geometry = _layoutState->GeometryForBox(*fragment.GeneratingBox);
      auto fromRight = HasEdgesFromLineRight(*fragment.GeneratingBox);
      auto fromBottom = HasMarginsFromBottom(*fragment.GeneratingBox);
      fragment.Margin = {fromBottom ? geometry.MarginAfter() : geometry.MarginBefore(),
                         fromRight ? geometry.MarginStart() : geometry.MarginEnd(),
                         fromBottom ? geometry.MarginBefore() : geometry.MarginAfter(),
                         fromRight ? geometry.MarginEnd() : geometry.MarginStart()};
    }
    // What's in one that was kept has its margins, and hasn't the geometry it was laid out with.
    const auto *element = DynamicDowncast<ElementBox>(*fragment.GeneratingBox);
    if (const auto *cached = element ? element->ExistingCachedLayout() : nullptr;
        cached
        && (cached->IsTaken
            || (IsCachedAsItem(*element) && (cached->IsItemTaken || cached->AreMarginsRecorded))))
    {
      return;
    }
    for (auto &child : fragment.Children)
    {
      RecordMargins(child);
    }
  }

  bool BoxLayout::PassesPercentageBasisThrough(const ElementBox &box) const noexcept
  {
    auto isAnonymousBlock = box.IsAnonymous() && box.Style().Display() == css::computed::Display::Block;
    return (isAnonymousBlock || _tree.GetDocument().InQuirksMode()) && box.Style().LogicalHeight().IsAuto()
           && !box.IsTableCell() && !box.IsFlexBox() && !box.IsGridFormattingContext()
           && !box.IsOutOfFlowPositioned() && !box.IsInitialContainingBlock() && !box.Parent().IsTableCell();
  }

  Maybe<LayoutUnit> BoxLayout::ContainingBlockHeight(const ElementBox &box) const noexcept
  {
    if (auto known = _knownHeights.find(&box); known != _knownHeights.end() && known->second.ContainingBlock)
    {
      return known->second.ContainingBlock;
    }
    // A grid item's is its grid area's; and along its own axes, a box in an orthogonal flow has its
    // containing block's width.
    if (box.IsInitialContainingBlock() || box.IsGridItem() || _orthogonalEdges.contains(&box))
    {
      return null;
    }
    const auto *container = &FormattingContext::ContainingBlock(box);
    while (container->IsAnonymous() && container->IsBlockBox() && !container->IsInitialContainingBlock())
    {
      container = &container->Parent();
    }
    auto height = _definiteContentHeights.find(container);
    return height == _definiteContentHeights.end() ? null : height->second;
  }

  bool BoxLayout::IsCompressedInHeight(const ElementBox &box) const noexcept
  {
    const auto *element = _tree.GeneratingElement(box);
    const auto *htmlElement = element ? DynamicDowncast<HTMLElement>(*element) : nullptr;
    const auto &style = box.Style();
    return htmlElement && Is<HTMLFormControlElement>(*htmlElement)
           && (style.LogicalHeight().IsPercentOrCalculated()
               || style.LogicalMaxHeight().IsPercentOrCalculated());
  }

  LayoutUnit BoxLayout::BlockContentAlignmentOffset(const ElementBox &box, LayoutUnit space) const noexcept
  {
    const auto &style = box.Style();
    if (style.AlignContent().IsNormal() || !box.IsBlockContainer() || box.IsFlexBox()
        || box.IsGridFormattingContext() || box.IsTableCell() || box.IsMathBox() || box.IsReplacedBox()
        || TextControlOf(_tree.GeneratingElement(box)))
    {
      return 0_lu;
    }
    auto alignment = css::ToUsed<css::used::ContentAlignment>(
      style.AlignContent(), css::used::ContentPosition::Normal,
      css::used::ContentAlignmentContext {LogicalBoxAxis::Block, style.GetWritingMode()});
    if (alignment.IsNormal() || alignment.IsStartward())
    {
      return 0_lu;
    }
    // By default it's safe, but in a scroll container, which can reach what overflows its start.
    if (space <= 0
        && (alignment.Overflow() == css::used::OverflowAlignment::Safe
            || (alignment.Overflow() == css::used::OverflowAlignment::Default && !box.IsScrollContainer())
            || alignment.Position() == css::used::ContentPosition::Normal))
    {
      return 0_lu;
    }
    return alignment.IsCentered() ? space / 2 : space;
  }

  Maybe<LayoutUnit> BoxLayout::GivenContentHeight(const ElementBox &box) const noexcept
  {
    auto known = _knownHeights.find(&box);
    return known == _knownHeights.end() ? null : known->second.Content;
  }

  const ElementBox &BoxLayout::PercentageHeightContainer(const ElementBox &box) noexcept
  {
    const auto *container = &box.Parent();
    while (!container->IsInitialContainingBlock()
           && (container->IsInlineBox() || (container->IsAnonymous() && container->IsBlockBox())))
    {
      container = &container->Parent();
    }
    return *container;
  }

  LayoutUnit BoxLayout::StretchMargins(const ElementBox &box, const BlockLayoutEdges &margin) const noexcept
  {
    const auto &container = PercentageHeightContainer(box);
    if (!box.IsBlockLevelBox() || !box.IsInFlow() || box.IsFlexItem() || box.IsGridItem()
        || IsBlockFormattingContextRoot(container))
    {
      return margin.Top + margin.Bottom;
    }
    auto edges = ResolveBlockLayoutBoxEdges(container, _viewportWidth);
    auto top = edges.Border.Top > 0 || edges.Padding.Top > 0 ? margin.Top : 0_lu;
    auto bottom = edges.Border.Bottom > 0 || edges.Padding.Bottom > 0 ? margin.Bottom : 0_lu;
    return top + bottom;
  }

  Maybe<LayoutUnit> BoxLayout::StretchedHeight(const ElementBox &box, Maybe<LayoutUnit> containingBlockHeight,
                                               const BlockLayoutEdges &margin) const noexcept
  {
    if (auto space = _outOfFlowSpace.find(&box); space != _outOfFlowSpace.end())
    {
      return space->second.Height();
    }
    auto alongOwnAxes = _orthogonalEdges.contains(&box);
    if (!containingBlockHeight
        || (!alongOwnAxes && PassesPercentageBasisThrough(PercentageHeightContainer(box))))
    {
      return null;
    }
    return *containingBlockHeight - (alongOwnAxes ? margin.Top + margin.Bottom : StretchMargins(box, margin));
  }

  LayoutUnit BoxLayout::StretchedWidth(const ElementBox &box, LayoutUnit containingBlockWidth,
                                       const BlockLayoutEdges &margin) const noexcept
  {
    if (auto space = _outOfFlowSpace.find(&box); space != _outOfFlowSpace.end())
    {
      return space->second.Width();
    }
    return containingBlockWidth
           - (_orthogonalEdges.contains(&box) ? StretchMargins(box, BlockLayoutEdgesOnFlowSides(box, margin))
                                              : margin.Left + margin.Right);
  }

  Maybe<LayoutUnit> BoxLayout::DefiniteContentHeight(const ElementBox &box) const noexcept
  {
    // A cell's is up to its row.
    if (box.IsTableCell() || _indefiniteFlexedHeights.contains(&box))
    {
      return null;
    }
    if (auto given = GivenContentHeight(box))
    {
      return given;
    }
    auto basis = ContainingBlockHeight(box);
    auto orthogonal = _orthogonalEdges.find(&box);
    auto edges =
      orthogonal == _orthogonalEdges.end() ? ResolveBlockLayoutBoxEdges(box, 0_lu) : orthogonal->second;
    edges.Scrollbar = ScrollbarSpace(box);
    const auto &style = box.Style();
    auto contentHeight = [&](const auto &size)
    {
      return BlockLayoutNonNegative(ContentHeightFromStyle(box, size, basis, edges));
    };
    if (auto height = contentHeight(style.LogicalHeight()))
    {
      return BlockLayoutClamp(*height, contentHeight(style.LogicalMinHeight()),
                              contentHeight(style.LogicalMaxHeight()));
    }
    return PassesPercentageBasisThrough(box) ? basis : null;
  }

  bool BoxLayout::HasHeightOfContainingBlock(const css::ComputedStyle &style) noexcept
  {
    auto isOfContainingBlock = [](const auto &size)
    {
      return size.IsPercentOrCalculated() || size.IsFillAvailable();
    };
    return isOfContainingBlock(style.LogicalHeight()) || isOfContainingBlock(style.LogicalMinHeight())
           || isOfContainingBlock(style.LogicalMaxHeight());
  }

  bool BoxLayout::HoldsHeightsOfContainingBlock(const ElementBox &box) noexcept
  {
    for (auto *child = box.FirstChild(); child; child = child->NextSibling())
    {
      const auto *childBox = DynamicDowncast<ElementBox>(*child);
      if (childBox && !childBox->IsOutOfFlowPositioned()
          && (HasHeightOfContainingBlock(childBox->Style())
              || (childBox->IsAnonymous() && HoldsHeightsOfContainingBlock(*childBox))))
      {
        return true;
      }
    }
    return false;
  }

  bool BoxLayout::WidthsMayDependOnHeight(const ElementBox &box) noexcept
  {
    const auto &style = box.Style();
    auto hasRatio = box.IsReplacedBox() || style.AspectRatio().HasRatio();
    if (BlockLayoutIsOrthogonal(box) || HasHeightOfContainingBlock(style) || (hasRatio && box.IsFlexItem())
        || (hasRatio && box.IsGridItem()
            && GridItemAlignment(box.Parent(), box, false).Position() == css::used::SelfPosition::Stretch))
    {
      return true;
    }
    auto *cached = IsCachedAsItem(box) ? &box.EnsureCachedLayout() : nullptr;
    if (cached && cached->ContentWidthsMayDependOnHeight)
    {
      return *cached->ContentWidthsMayDependOnHeight;
    }
    auto depends = false;
    for (auto *child = box.FirstChild(); child && !depends; child = child->NextSibling())
    {
      const auto *childBox = DynamicDowncast<ElementBox>(*child);
      depends = childBox && !childBox->IsOutOfFlowPositioned() && WidthsMayDependOnHeight(*childBox);
    }
    if (cached)
    {
      cached->ContentWidthsMayDependOnHeight = depends;
    }
    return depends;
  }

  Maybe<LayoutUnit> BoxLayout::FixedTableCellHeight(const ElementBox &cell) const noexcept
  {
    const auto &style = cell.Style();
    // In quirks mode, it's all for what's in it, as the render tree has it.
    auto borderAndPadding = _tree.GetDocument().InQuirksMode()
                              ? 0_lu
                              : ResolveBlockLayoutBoxEdges(cell, 0_lu).VerticalBorderAndPadding();
    auto contentHeight = [&](const auto &size)
    {
      return BlockLayoutContentSize(size, null, borderAndPadding, style);
    };
    return style.LogicalHeight().TryFixed()
             ? Maybe<LayoutUnit>(BlockLayoutClamp(*contentHeight(style.LogicalHeight()),
                                                  contentHeight(style.LogicalMinHeight()),
                                                  contentHeight(style.LogicalMaxHeight())))
             : null;
  }

  ReplacedSizeBasis BoxLayout::ReplacedSizeBasisOf(const ElementBox &box,
                                                   Maybe<LayoutUnit> containingBlockWidth,
                                                   Maybe<LayoutUnit> containingBlockHeight,
                                                   const BlockLayoutBoxEdges &edges) const noexcept
  {
    auto heightLimits = containingBlockHeight;
    if (const auto &container = PercentageHeightContainer(box); !box.IsOutOfFlowPositioned())
    {
      auto cellHeight = container.IsTableCell() ? FixedTableCellHeight(container) : null;
      containingBlockHeight = cellHeight ? cellHeight : containingBlockHeight;
      heightLimits = PassesPercentageBasisThrough(container) ? null : containingBlockHeight;
    }
    return {containingBlockWidth, containingBlockHeight, heightLimits,
            containingBlockWidth ? Maybe<LayoutUnit>(StretchedWidth(box, *containingBlockWidth, edges.Margin))
                                 : null,
            StretchedHeight(box, containingBlockHeight, edges.Margin)};
  }

  bool BoxLayout::StretchesToViewport(const ElementBox &box) const noexcept
  {
    return _tree.GetDocument().InQuirksMode() && (box.IsDocumentBox() || box.IsBodyBox())
           && box.Style().LogicalHeight().IsAuto() && !box.IsFloatingPositioned()
           && !box.IsOutOfFlowPositioned() && box.IsBlockLevelBox();
  }

  LayoutUnit BoxLayout::ViewportBlockExtent(WritingMode writingMode) const noexcept
  {
    // The viewport sizes are along the root element's axes.
    auto rootIsVertical = _rootWritingMode.IsVertical();
    auto physicalWidth = rootIsVertical ? _viewportHeight : _viewportWidth;
    auto physicalHeight = rootIsVertical ? _viewportWidth : _viewportHeight;
    return writingMode.IsVertical() ? physicalWidth : physicalHeight;
  }

  BlockLayoutBoxEdges BoxLayout::ItemBoxEdges(const ElementBox &item, LayoutUnit width) const noexcept
  {
    if (item.Style().Display() != css::computed::Display::Table)
    {
      return ResolveBlockLayoutBoxEdges(item, width);
    }
    auto grid = BuildTableGrid(_tree, item);
    return UsedTableBoxEdges(item, grid, width, ResolveTableCollapsedBorders(item, grid));
  }
}
