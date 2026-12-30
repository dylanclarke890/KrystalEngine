#include "Krystal.Web/BoxLayout/Block/FlowCoordinates.hpp"
#include "Krystal.Web/BoxLayout/Block/KeptLayout.hpp"
#include "Krystal.Web/BoxLayout/BoxLayout-Inlines.hpp"
#include "Krystal.Web/BoxLayout/BoxLayout.hpp"
#include "Krystal.Web/BoxLayout/Flex/FlexAlignment.hpp"
#include "Krystal.Web/BoxLayout/FormControls/SliderLayout.hpp"
#include "Krystal.Web/BoxLayout/FormControls/TextControlLayout.hpp"
#include "Krystal.Web/BoxLayout/Grid/GridTrackSizer.hpp"
#include "Krystal.Web/BoxLayout/Tree/BoxTree.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutBoxInlines.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutInitialContainingBlock.hpp"
#include "Krystal.Web/CSS/AnchorPosition/AnchorResolution.hpp"
#include "Krystal.Web/CSS/Multicol/Computed/MulticolQueries.hpp"
#include "Krystal.Web/DOM/Nodes/ShadowRoot.hpp"
#include "Krystal.Web/DOM/Traversal/TreeTraversal.hpp"
#include "Krystal.Web/HTML/Elements/HTMLFormControlElement.hpp"
#include "Krystal.Web/Painting/Boxes/FragmentBounds.hpp"

namespace krys::web::layout
{
  namespace
  {
    /// @brief Whether the height @p style gives a box is its content's, or a length.
    KRYS_NODISCARD bool HasPlainHeight(const css::ComputedStyle &style) noexcept
    {
      const auto &height = style.LogicalHeight();
      const auto &minimum = style.LogicalMinHeight();
      const auto &maximum = style.LogicalMaxHeight();
      return (height.IsAuto() || height.TryFixed()) && (minimum.IsAuto() || minimum.TryFixed())
             && (maximum.IsNone() || maximum.TryFixed());
    }

    /// @brief Whether @p box is a grid that shares tracks with the one it's in.
    KRYS_NODISCARD bool IsSubgrid(const ElementBox &box) noexcept
    {
      return box.IsGridFormattingContext()
             && (IsGridSubgrid(box, css::GridTrackSizingDirection::Columns)
                 || IsGridSubgrid(box, css::GridTrackSizingDirection::Rows));
    }

    /// @brief What decides how @p box itself is laid out, whatever's in it and, if it's a subgrid, apart from
    /// the grid that it's in.
    KRYS_NODISCARD HeightDependence OwnHeightDependence(const ElementBox &box) noexcept
    {
      const auto &style = box.Style();
      // Where it sticks is found once the page is laid out.
      const auto isMovedByHeight = box.IsRelativelyPositioned()
                                   && (!(style.Top().IsAuto() || style.Top().TryFixed())
                                       || !(style.Bottom().IsAuto() || style.Bottom().TryFixed()));
      if (BlockLayoutIsOrthogonal(box) || box.IsFieldset() || isMovedByHeight || box.IsSizeContainmentBox()
          || !style.MarginTrim().IsNone())
      {
        return HeightDependence::OnSurroundings;
      }
      // Columns and rows of tables share their sizes, in the table. Those of a multi-column container are
      // balanced within its height; where it's in columns itself, it isn't kept.
      if (!HasPlainHeight(style) || css::computed::SpecifiesColumns(style) || box.IsTableBox()
          || (box.IsInternalTableBox() && !box.IsTableCell()) || box.IsScrollContainer()
          || style.AspectRatio().HasRatio())
      {
        return HeightDependence::OnHeight;
      }
      if (box.IsGridFormattingContext())
      {
        return HeightDependence::OnOwnHeight;
      }
      const auto isUpToHeight =
        box.IsFlexBox()
        && (style.FlexWrap() != css::computed::FlexWrap::NoWrap
            || FlexGap(style.RowGap(), 0_lu, style) != FlexGap(style.RowGap(), 1'000_lu, style));
      return isUpToHeight ? HeightDependence::OnOwnHeight : HeightDependence::None;
    }

    /// @brief Whether @p box is laid out along a column by a flex container.
    KRYS_NODISCARD bool IsColumnFlexItem(const ElementBox &box) noexcept
    {
      return box.IsFlexItem() && css::computed::IsColumnDirection(box.Parent().Style().FlexDirection());
    }

    /// @brief @p laidOut's sizes and baselines, without copying what's in its fragment.
    KRYS_NODISCARD LaidOutBlockBox WithoutContent(const LaidOutBlockBox &laidOut) noexcept
    {
      auto sizes = LaidOutBlockBox {.Fragment = {},
                                    .Margin = laidOut.Margin,
                                    .TopMargins = laidOut.TopMargins,
                                    .BottomMargins = laidOut.BottomMargins,
                                    .CollapsesThrough = laidOut.CollapsesThrough,
                                    .Baseline = laidOut.Baseline,
                                    .FirstBaseline = laidOut.FirstBaseline,
                                    .ContentHeight = laidOut.ContentHeight,
                                    .LastBaseline = laidOut.LastBaseline,
                                    .FirstBaselineAcross = laidOut.FirstBaselineAcross,
                                    .LastBaselineAcross = laidOut.LastBaselineAcross,
                                    .HasContent = false};
      sizes.Fragment.GeneratingBox = laidOut.Fragment.GeneratingBox;
      sizes.Fragment.BorderBoxRect = laidOut.Fragment.BorderBoxRect;
      sizes.Fragment.ContentBoxRect = laidOut.Fragment.ContentBoxRect;
      return sizes;
    }

    /// @brief Gives @p laidOut what's in @p fragment, which has it no more.
    void TakeContentOf(BoxFragment &fragment, LaidOutBlockBox &laidOut) noexcept
    {
      laidOut.Fragment.Children = krys::move(fragment.Children);
      laidOut.Fragment.Lines = krys::move(fragment.Lines);
      laidOut.HasContent = true;
    }

    /// @brief Has @p item let go of what's in it if @p fragment has the same.
    void ReleaseContentIn(const BoxFragment &fragment, KeptLayout::Item *item) noexcept
    {
      if (!item || !item->LaidOut.HasContent)
      {
        return;
      }
      auto &kept = item->LaidOut.Fragment;
      if (kept.Children.Items().data() == fragment.Children.data()
          && kept.Lines.Items().data() == fragment.Lines.data())
      {
        kept.Children.clear();
        kept.Lines.clear();
        item->LaidOut.HasContent = false;
      }
    }

    /// @brief Whether anything in @p box is positioned.
    KRYS_NODISCARD bool HasPositionedBox(const ElementBox &box) noexcept
    {
      for (const auto *child = box.FirstChild(); child; child = child->NextSibling())
      {
        const auto *element = DynamicDowncast<ElementBox>(*child);
        if (child->IsPositioned() || (element && HasPositionedBox(*element)))
        {
          return true;
        }
      }
      return false;
    }
  }

  void BoxLayout::ReleaseKeptContent(const BoxFragment &fragment) noexcept
  {
    const auto *box = DynamicDowncast<ElementBox>(*fragment.GeneratingBox);
    // It's only found again where its fragment is if that's noted.
    if (const auto *kept =
          box && box->HasParent() && IsKeptAsItem(*box) ? box->ExistingKeptLayout() : nullptr;
        kept && kept->ThisBlock)
    {
      ReleaseContentIn(fragment, kept->ThisBlock->IsStretchedItem ? kept->StretchedItem.get()
                                                                  : kept->LaidOutItem.get());
    }
    for (const auto &child : fragment.Children)
    {
      ReleaseKeptContent(child);
    }
  }

  bool BoxLayout::HasSettledHeight(const ElementBox &box) noexcept
  {
    const auto &style = box.Style();
    return style.LogicalHeight().TryFixed() && HasPlainHeight(style) && !box.IsTableCell()
           && !box.IsInternalTableBox() && !IsColumnFlexItem(box);
  }

  bool BoxLayout::HasHeightOfContent(const ElementBox &box) const noexcept
  {
    const auto &style = box.Style();
    const auto *element = _tree.GeneratingElement(box);
    const auto *shadowRoot = element ? dom::TreeTraversal::ContainingShadowRoot(*element) : nullptr;
    if (shadowRoot && TextControlOf(shadowRoot->Host()))
    {
      // It fits its parts in its own.
      return false;
    }
    return style.LogicalHeight().IsAuto() && HasPlainHeight(style) && !style.AspectRatio().HasRatio()
           && !box.IsAnonymous() && box.IsInFlow() && !box.IsFlexItem() && !box.IsGridItem()
           && !box.IsTableCell() && !box.IsInternalTableBox() && !_tree.GetDocument().InQuirksMode();
  }

  HeightDependence BoxLayout::ContentHeightDependence(const ElementBox &box) const noexcept
  {
    if (auto known = box.KnownHeightDependence())
    {
      return *known;
    }
    // A subgrid shares its tracks with the grid that it's in, and in quirks mode the root and the body are as
    // high as the viewport.
    auto dependence = IsSubgrid(box) || StretchesToViewport(box) ? HeightDependence::OnSurroundings
                                                                 : OwnHeightDependence(box);
    const auto *control = TextControlOf(_tree.GeneratingElement(box));
    if (control && IsSingleLineTextControl(*control))
    {
      // It lays its parts out by its own height, and they never have scrollbars.
      if (HasPositionedBox(box))
      {
        dependence = HeightDependence::OnSurroundings;
      }
      box.SetKnownHeightDependence(dependence);
      return dependence;
    }
    if (control)
    {
      dependence = std::max(dependence, HeightDependence::OnHeight);
    }
    auto inIt = HeightDependence::None;
    for (const auto *child = box.FirstChild(); child && inIt != HeightDependence::OnSurroundings;
         child = child->NextSibling())
    {
      if (const auto *element = DynamicDowncast<ElementBox>(*child))
      {
        inIt = std::max(inIt, IsSubgrid(*element) ? SubgridHeightDependence(*element)
                                                  : HeightDependenceOf(*element));
      }
    }
    if (inIt == HeightDependence::OnContainingBlock && !box.IsInlineBox()
        && box.IsContainingBlockForOutOfFlowPosition())
    {
      // What's positioned in it is placed once it has its height, and may be placed from its bottom.
      inIt = HeightDependence::OnHeight;
    }
    dependence = std::max(dependence, inIt);
    box.SetKnownHeightDependence(dependence);
    return dependence;
  }

  HeightDependence BoxLayout::SubgridHeightDependence(const ElementBox &subgrid) const noexcept
  {
    auto dependence = OwnHeightDependence(subgrid);
    for (const auto *child = subgrid.FirstChild(); child && dependence != HeightDependence::OnSurroundings;
         child = child->NextSibling())
    {
      if (const auto *element = DynamicDowncast<ElementBox>(*child))
      {
        dependence = std::max(dependence, IsSubgrid(*element) ? SubgridHeightDependence(*element)
                                                              : HeightDependenceOf(*element));
      }
    }
    return dependence;
  }

  void BoxLayout::CollectNestedSubgridParents(
    const ElementBox &subgrid, List<std::pair<const ElementBox *, GridSubgridParent>> &nested) const noexcept
  {
    for (const auto *child = subgrid.FirstChild(); child; child = child->NextSibling())
    {
      const auto *element = DynamicDowncast<ElementBox>(*child);
      if (const auto *parent = element && IsSubgrid(*element) ? SubgridParentOf(*element) : nullptr)
      {
        nested.emplace_back(element, *parent);
        CollectNestedSubgridParents(*element, nested);
      }
    }
  }

  template <typename TLayOut>
  LaidOutBlockBox BoxLayout::LayoutSubgrid(const ElementBox &subgrid, LayoutUnit areaWidth,
                                           Maybe<LayoutUnit> contentWidth, Maybe<LayoutUnit> contentHeight,
                                           const TLayOut &layOut) noexcept
  {
    // It's measured before its rows' sizes are known, and again with its columns' or its rows' settled.
    constexpr size_t MostKept = 4;
    const auto &parent = *SubgridParentOf(subgrid);
    SmallList<css::GridPlacementContainer, 2> outerPlacements;
    for (const auto *outer = parent.Placement.Parent; outer; outer = outer->Parent)
    {
      outerPlacements.push_back(*outer);
    }
    for (const auto &kept : _keptSubgrids[&subgrid])
    {
      if (kept.AreaWidth == areaWidth && kept.ContentWidth == contentWidth
          && kept.ContentHeight == contentHeight && kept.Parent == parent
          && std::ranges::equal(kept.OuterPlacements, outerPlacements))
      {
        for (const auto &[box, taken] : kept.Nested)
        {
          _gridSubgridParents[box] = taken;
        }
        return kept.LaidOut;
      }
    }
    auto &flags = subgrid.EnsureKeptLayout();
    flags.IsItemTaken = false;
    flags.AreMarginsRecorded = false;
    auto kept = KeptSubgrid {areaWidth, contentWidth, contentHeight, parent, krys::move(outerPlacements)};
    kept.LaidOut = layOut();
    // As for other items, what's in it may not have the geometry it had here once it's taken.
    RecordMargins(kept.LaidOut.Fragment);
    flags.AreMarginsRecorded = true;
    CollectNestedSubgridParents(subgrid, kept.Nested);
    auto laidOut = kept.LaidOut;
    auto &all = _keptSubgrids[&subgrid];
    if (all.size() == MostKept)
    {
      all.erase(all.begin());
    }
    all.push_back(krys::move(kept));
    return laidOut;
  }

  template <typename TLayOut>
  LaidOutBlockBox
    BoxLayout::LayoutItemByHeight(const ElementBox &item, LayoutUnit containingBlockWidth,
                                  Maybe<LayoutUnit> containingBlockHeight, Maybe<LayoutUnit> contentWidth,
                                  Maybe<LayoutUnit> contentHeight, const TLayOut &layOut) noexcept
  {
    // It's measured and then laid out, by a container that is itself.
    constexpr size_t MostKept = 4;
    const auto known = _knownHeights.find(&item);
    auto kept = KeptByHeight {.ContainingBlockWidth = containingBlockWidth,
                              .ContainingBlockHeight = containingBlockHeight,
                              .ContentWidth = contentWidth,
                              .ContentHeight = contentHeight,
                              .KnownHeights = known == _knownHeights.end() ? null : Maybe(known->second),
                              .IsAutoHeight = _autoHeightBoxes.contains(&item),
                              .IsIndefinite = _indefiniteFlexedHeights.contains(&item)};
    for (const auto &last : _keptByHeight[&item])
    {
      if (last.ContainingBlockWidth == kept.ContainingBlockWidth
          && last.ContainingBlockHeight == kept.ContainingBlockHeight
          && last.ContentWidth == kept.ContentWidth && last.ContentHeight == kept.ContentHeight
          && last.KnownHeights == kept.KnownHeights && last.IsAutoHeight == kept.IsAutoHeight
          && last.IsIndefinite == kept.IsIndefinite)
      {
        return last.LaidOut;
      }
    }
    const auto laidOutWithState = _laidOutWithState;
    auto laidOut = layOut();
    if (laidOutWithState != _laidOutWithState)
    {
      return laidOut;
    }
    // As for other items, what's in it may not have the geometry it had here once it's taken.
    RecordMargins(laidOut.Fragment);
    item.EnsureKeptLayout().AreMarginsRecorded = true;
    kept.LaidOut = laidOut;
    auto &all = _keptByHeight[&item];
    if (all.size() == MostKept)
    {
      all.erase(all.begin());
    }
    all.push_back(krys::move(kept));
    return laidOut;
  }

  HeightDependence BoxLayout::HeightDependenceOf(const ElementBox &box) const noexcept
  {
    auto dependence = ContentHeightDependence(box);
    if (box.IsOutOfFlowPositioned())
    {
      return box.IsFixedPositioned() || Is<InitialContainingBlock>(box.OutOfFlowContainingBlock())
                 || css::IsAnchorPositioned(box.Style())
               ? HeightDependence::OnSurroundings
               : std::max(dependence, HeightDependence::OnContainingBlock);
    }
    if (dependence <= HeightDependence::OnHeight && (HasSettledHeight(box) || HasHeightOfContent(box)))
    {
      dependence = HeightDependence::None;
    }
    if (dependence == HeightDependence::None && IsColumnFlexItem(box))
    {
      // Along a row, it's of a width.
      const auto &basis = box.Style().FlexBasis();
      const auto preferred = basis.TryPreferredSize();
      if (!basis.IsAuto() && !(preferred && preferred->TryFixed()))
      {
        return HeightDependence::OnHeight;
      }
    }
    return dependence;
  }

  bool BoxLayout::MayDependOnHeight(const ElementBox &box) const noexcept
  {
    return HeightDependenceOf(box) != HeightDependence::None;
  }

  bool BoxLayout::HasFloatsBelow(const ElementBox &container, LayoutUnit top,
                                 const PlacedFloats &placedFloats) const noexcept
  {
    // A fieldset isn't placed yet when its legend is laid out.
    return !placedFloats.IsEmpty()
           && (!_layoutState->HasBoxGeometry(container)
               || placedFloats.ReachBelow(OffsetInBlockFormattingContext(container, placedFloats).Y() + top));
  }

  bool BoxLayout::KeepsBlockLayout(const ElementBox &box, LayoutUnit top,
                                   const PlacedFloats &placedFloats) const noexcept
  {
    const auto writingMode = box.Style().GetWritingMode();
    if (!box.IsBlockLevelBox() || !box.IsInFlow() || box.IsPositioned() || box.IsTableBox()
        || box.IsFlexItem() || box.IsGridItem() || _columns || _measuredMulticol || _lineClamp || _textBoxTrim
        || box.IsReplacedBox() || box.IsMathBox() || !box.Parent().IsBlockContainer()
        || !writingMode.IsHorizontal() || writingMode.IsBlockFlipped()
        || !box.Style().BlockStepSize().IsNone() || _trimmedTopMargins.contains(&box)
        || _textControlPartHeights.contains(&box) || _alignedContentOffsets.contains(&box)
        || MayDependOnHeight(box) || HasFloatsBelow(box.Parent(), top, placedFloats))
    {
      return false;
    }
    // A container that trims its last margins asks where they are of what's in it.
    for (const auto *ancestor = &box.Parent(); !Is<InitialContainingBlock>(*ancestor);
         ancestor = &ancestor->Parent())
    {
      if (!ancestor->Style().MarginTrim().IsNone())
      {
        return false;
      }
    }
    return true;
  }

  void BoxLayout::EnterAlone(const ElementBox &box, LayoutUnit containingBlockWidth,
                             LayoutSize viewportSize) noexcept
  {
    _viewportWidth = viewportSize.Width();
    _viewportHeight = viewportSize.Height();
    // Only floats, which there are none of, go by where what it's in is.
    for (const ElementBox *ancestor = &box.Parent();; ancestor = &ancestor->Parent())
    {
      auto &geometry = _layoutState->EnsureGeometryForBox(*ancestor);
      geometry.SetTopLeft({});
      SetBlockLayoutGeometryEdges(geometry, {});
      geometry.SetContentBoxSize(LayoutSize(containingBlockWidth, 0_lu));
      if (Is<InitialContainingBlock>(*ancestor))
      {
        break;
      }
    }
  }

  Maybe<LaidOutBlockBox> BoxLayout::LayOutAlone(const ElementBox &box, LayoutUnit containingBlockWidth,
                                                LayoutSize viewportSize, bool hasFloatsAbove) noexcept
  {
    EnterAlone(box, containingBlockWidth, viewportSize);
    _hasFloatsAbove = hasFloatsAbove;
    auto placedFloats = CreateBlockLayoutFloats(BlockFormattingContextRootOf(box));
    if (!KeepsBlockLayout(box, 0_lu, placedFloats))
    {
      return null;
    }
    auto laidOut = LayoutBlockBox(box, containingBlockWidth, null, 0_lu, 0_lu, placedFloats);
    if (!placedFloats.IsEmpty() || (hasFloatsAbove && laidOut.Fragment.ScrollableOverflow.Y() < 0))
    {
      return null;
    }
    RecordMargins(laidOut.Fragment);
    ConvertBlockLayoutFragmentToPhysical(laidOut.Fragment, box.Style().GetWritingMode());
    return laidOut;
  }

  LayoutRect BoxLayout::ScrollableOverflowAfterMove(const ElementBox &box, const BoxFragment &fragment,
                                                    LayoutUnit containingBlockWidth) const noexcept
  {
    if (Is<InitialContainingBlock>(box))
    {
      return ScrollableOverflowRect(box, fragment, {}, 0_lu);
    }
    if (box.IsTableBox() || box.IsInternalTableBox())
    {
      return TablePartOverflow(fragment);
    }
    const auto edges = ResolveBlockLayoutBoxEdges(box, containingBlockWidth);
    return ScrollableOverflowRect(box, fragment, edges,
                                  fragment.BorderBoxRect.Height() - edges.Border.Bottom);
  }

  BoxFragment BoxLayout::TakeLastFragment(const ElementBox &box) noexcept
  {
    auto &kept = box.EnsureKeptLayout();
    kept.ThisBlock = std::exchange(kept.LastBlock, null);
    kept.IsTaken = true;
    // What it's in is laid out without its last fragment, which this leaves a hole in.
    for (const auto *ancestor = &box.Parent(); !Is<InitialContainingBlock>(*ancestor);
         ancestor = &ancestor->Parent())
    {
      if (auto *keptAround = ancestor->ExistingKeptLayout())
      {
        keptAround->LastBlock = null;
      }
    }
    return krys::move(*std::exchange(kept.ThisBlock->Fragment, nullptr));
  }

  bool BoxLayout::IsKeptAsItem(const ElementBox &box) noexcept
  {
    return box.IsFlexItem() || box.IsGridItem() || box.IsTableCell() || box.IsFloatingPositioned();
  }

  bool BoxLayout::IsKeptApartFromHeight(const ElementBox &box) const noexcept
  {
    if (box.IsFloatingPositioned()
        && (box.IsScrollContainer() || TextControlOf(_tree.GeneratingElement(box))))
    {
      // Its scrollbars are part of its geometry.
      return false;
    }
    // Columns that don't break it make no difference to it.
    return IsKeptAsItem(box) && !box.IsPositioned() && !PaginatingColumns(box) && !_measuredMulticol
           && !_lineClamp && !_textBoxTrim && !box.IsReplacedBox() && !box.IsMathBox()
           && !_textControlPartHeights.contains(&box);
  }

  void BoxLayout::SetKeptFloatGeometry(const ElementBox &box, LaidOutBlockBox &laidOut,
                                       LayoutUnit containingBlockWidth, LayoutPoint contentTopLeft) noexcept
  {
    auto edges = ResolveBlockLayoutBoxEdges(box, containingBlockWidth);
    edges.Margin = laidOut.Margin;
    const auto topLeft = LayoutPoint(contentTopLeft.X() + edges.Margin.Left, contentTopLeft.Y());
    auto &geometry = _layoutState->EnsureGeometryForBox(box);
    SetBlockLayoutGeometryEdges(geometry, edges);
    geometry.SetSpaceForScrollbar({});
    geometry.SetContentBoxSize(laidOut.Fragment.ContentBoxRect.Size());
    geometry.SetTopLeft(topLeft);
    laidOut.Fragment.BorderBoxRect.SetLocation(topLeft);
  }

  bool BoxLayout::KeepsItsLayout(const ElementBox &box) const noexcept
  {
    return IsKeptApartFromHeight(box) && !MayDependOnHeight(box);
  }

  bool BoxLayout::KeepsItsLayoutByHeight(const ElementBox &box) const noexcept
  {
    // Whether its height is one to take percentages of, or is only being measured, isn't kept with it.
    return IsKeptApartFromHeight(box) && !box.IsTableCell() && !_autoHeightBoxes.contains(&box)
           && !_indefiniteFlexedHeights.contains(&box)
           && HeightDependenceOf(box) == HeightDependence::OnOwnHeight;
  }

  bool BoxLayout::RemembersContentWidths(const ElementBox &box) const noexcept
  {
    return (_laysOutPage || box.IsMathBox()) && !box.IsReplacedBox() && !box.IsTableBox()
           && !box.IsScrollContainer() && !_measuredMulticol && !_lineClamp && !_textBoxTrim
           && !MayDependOnHeight(box);
  }

  bool BoxLayout::HasContentApartFromHeight(const ElementBox &box) const noexcept
  {
    const auto &style = box.Style();
    const auto writingMode = style.GetWritingMode();
    if (!box.IsBlockContainer() || box.IsFlexBox() || box.IsGridFormattingContext() || box.IsTableCell()
        || box.IsScrollContainer() || !style.AlignContent().IsNormal() || !writingMode.IsHorizontal()
        || writingMode.IsBlockFlipped() || BlockLayoutIsOrthogonal(box)
        || ContentHeightDependence(box) != HeightDependence::None)
    {
      return false;
    }
    // Controls, and what they're made of, have heights of their own.
    const auto *element = _tree.GeneratingElement(box);
    const auto *shadowRoot = element ? dom::TreeTraversal::ContainingShadowRoot(*element) : nullptr;
    return !Is<HTMLFormControlElement>(element) && !ThemedProgressBarOf(element, style)
           && !(shadowRoot && Is<HTMLFormControlElement>(shadowRoot->Host()));
  }

  void BoxLayout::GiveItemHeight(const ElementBox &box, LaidOutBlockBox &laidOut, LayoutUnit contentHeight,
                                 LayoutUnit containingBlockWidth) const noexcept
  {
    const auto edges = ResolveBlockLayoutBoxEdges(box, containingBlockWidth);
    const auto height = std::max(0_lu, contentHeight);
    auto &fragment = laidOut.Fragment;
    fragment.BorderBoxRect.SetHeight(height + edges.VerticalBorderAndPadding());
    fragment.ContentBoxRect.SetHeight(height);
    laidOut.CollapsesThrough = laidOut.CollapsesThrough && !fragment.BorderBoxRect.Height();
    if (laidOut.HasContent)
    {
      fragment.ScrollableOverflow = ScrollableOverflowRect(
        box, fragment, edges, fragment.ContentBoxRect.Y() + laidOut.ContentHeight + edges.Padding.Bottom);
    }
    fragment.HasPaintedBounds = false;
  }

  bool BoxLayout::KeepsContentWidths(const ElementBox &box) const noexcept
  {
    // The scrollbars that a control or scroll container has take room from its widths.
    return KeepsItsLayout(box) || (KeepsItsLayoutByHeight(box) && _sizedByContent.first != &box)
           || ((box.IsAtomicInlineBox() || box.IsFloatingPositioned()
                || MathTypeOf(box) == MathLayoutType::Math)
               && !box.IsReplacedBox() && !box.IsScrollContainer()
               && !TextControlOf(_tree.GeneratingElement(box)) && !_measuredMulticol && !_lineClamp
               && !_textBoxTrim && !MayDependOnHeight(box));
  }

  LaidOutBlockBox BoxLayout::LayoutBlockBox(const ElementBox &box, LayoutUnit containingBlockWidth,
                                            Maybe<LayoutUnit> containingBlockHeight, LayoutUnit contentLeft,
                                            LayoutUnit top, PlacedFloats &placedFloats,
                                            Maybe<LayoutUnit> borderBoxWidthBesideFloats,
                                            Maybe<LayoutUnit> insetContentWidth,
                                            Maybe<LayoutUnit> insetContentHeight,
                                            Maybe<BlockLayoutEdges> borders, bool measures) noexcept
  {
    auto layOut = [&]
    {
      return LayOutBlockBoxAfresh(box, containingBlockWidth, containingBlockHeight, contentLeft, top,
                                  placedFloats, borderBoxWidthBesideFloats, insetContentWidth,
                                  insetContentHeight, borders);
    };
    if (!borders && !borderBoxWidthBesideFloats && !insetContentWidth && !insetContentHeight
        && KeepsBlockLayout(box, top, placedFloats))
    {
      auto &kept = box.EnsureKeptLayout();
      if (kept.IsTaken)
      {
        // It's laid out again, and where the last layout's fragment went may be gone, with those in it.
        box.ForgetLastBlocks();
        kept.IsTaken = false;
      }
      if (!_leavesLastFragments && kept.LastBlock && kept.LastBlock->Fragment
          && kept.LastBlock->ContainingBlockWidth == containingBlockWidth
          && (kept.LastBlock->HasFloatsAbove || placedFloats.IsEmpty()))
      {
        auto fragment = TakeLastFragment(box);
        const auto &block = *kept.ThisBlock;
        // Its fragment's margins are recorded from there again, unlike those of what's in it.
        auto &geometry = _layoutState->EnsureGeometryForBox(box);
        geometry.SetHorizontalMargin({block.Margin.Left, block.Margin.Right});
        geometry.SetVerticalMargin({block.Margin.Top, block.Margin.Bottom});
        return LaidOutBlockBox {krys::move(fragment), block.Margin,           block.TopMargins,
                                block.BottomMargins,  block.CollapsesThrough, block.Baseline,
                                block.FirstBaseline,  block.ContentHeight,    block.LastBaseline};
      }
      const auto floatCount = placedFloats.GetList().size();
      auto laidOut = layOut();
      kept.ThisBlock = null;
      const auto hasFloatsAbove = floatCount || _hasFloatsAbove;
      if (placedFloats.GetList().size() == floatCount
          && (!hasFloatsAbove || laidOut.Fragment.ScrollableOverflow.Y() >= 0))
      {
        kept.ThisBlock.emplace(KeptLayout::Block {
          containingBlockWidth, laidOut.Fragment.BorderBoxRect.Size(), laidOut.Margin, laidOut.TopMargins,
          laidOut.BottomMargins, laidOut.CollapsesThrough, laidOut.Baseline, laidOut.FirstBaseline,
          laidOut.ContentHeight, laidOut.LastBaseline});
        kept.ThisBlock->HasFloatsAbove = hasFloatsAbove;
      }
      return laidOut;
    }
    const auto forgetLast = [&]
    {
      if (auto *kept = box.ExistingKeptLayout())
      {
        if (kept->IsTaken)
        {
          box.ForgetLastBlocks();
        }
        kept->LastBlock = null;
        kept->ThisBlock = null;
        kept->IsTaken = false;
      }
    };
    // Items' floats are their own, and their containers place them.
    const auto &style = box.Style();
    // With a height of its own, it's only kept as it comes out with that.
    const auto hasOwnHeight = !style.LogicalHeight().IsAuto() || !style.LogicalMinHeight().IsAuto()
                              || !style.LogicalMaxHeight().IsNone();
    const auto isItsOwnHeight =
      !insetContentHeight && HasSettledHeight(box) && !_autoHeightBoxes.contains(&box);
    if (_columns && IsKeptAsItem(box) && PaginatingColumns(box))
    {
      // What's kept of it is how it is before it's broken, which it's measured by in each pass. This is where
      // the margins of what's in it are now.
      if (auto *kept = box.ExistingKeptLayout())
      {
        kept->IsItemTaken = false;
        kept->AreMarginsRecorded = false;
      }
      return layOut();
    }
    if (IsSubgrid(box) && SubgridParentOf(box) && !borders && !borderBoxWidthBesideFloats && !contentLeft
        && !top && (!hasOwnHeight || isItsOwnHeight) && !_trimmedGridItemMargins.contains(&box)
        && !_trimmedTopMargins.contains(&box) && !_autoHeightBoxes.contains(&box)
        && !_indefiniteFlexedHeights.contains(&box) && IsKeptApartFromHeight(box)
        && SubgridHeightDependence(box) <= HeightDependence::OnOwnHeight)
    {
      forgetLast();
      return LayoutSubgrid(box, containingBlockWidth, insetContentWidth, insetContentHeight, layOut);
    }
    const auto isKeptByHeight = KeepsItsLayoutByHeight(box);
    if ((borders && !box.IsTableCell()) || borderBoxWidthBesideFloats
        || (!box.IsFloatingPositioned() && (contentLeft || top)) || (hasOwnHeight && !isItsOwnHeight)
        || _trimmedTopMargins.contains(&box) || _trimmedGridItemMargins.contains(&box)
        || (!isKeptByHeight && !KeepsItsLayout(box)))
    {
      forgetLast();
      if (IsKeptAsItem(box))
      {
        box.EnsureKeptLayout().IsItemTaken = false;
        box.EnsureKeptLayout().AreMarginsRecorded = false;
        box.EnsureKeptLayout().LaidOutItem = nullptr;
        box.EnsureKeptLayout().StretchedItem = nullptr;
      }
      const auto isAsGiven = !borders && !borderBoxWidthBesideFloats && !contentLeft && !top
                             && !_trimmedTopMargins.contains(&box) && !_trimmedGridItemMargins.contains(&box);
      if (isAsGiven && (box.IsFlexItem() || box.IsGridItem()) && Is<ElementBox>(box.FirstChild())
          && !IsSubgrid(box) && IsKeptApartFromHeight(box)
          && HeightDependenceOf(box) <= HeightDependence::OnHeight)
      {
        return LayoutItemByHeight(box, containingBlockWidth, containingBlockHeight, insetContentWidth,
                                  insetContentHeight, layOut);
      }
      return layOut();
    }
    if (insetContentHeight && HasContentApartFromHeight(box))
    {
      // As it is without that, but for how high it is.
      auto laidOut =
        LayoutBlockBox(box, containingBlockWidth, containingBlockHeight, contentLeft, top, placedFloats,
                       borderBoxWidthBesideFloats, insetContentWidth, null, borders, measures);
      GiveItemHeight(box, laidOut, *insetContentHeight, containingBlockWidth);
      if (auto &placed = box.EnsureKeptLayout().ThisBlock; placed && !measures)
      {
        placed->Size = laidOut.Fragment.BorderBoxRect.Size();
      }
      return laidOut;
    }
    const auto containerDisplay = box.Parent().Style().Display();
    // Given its width, an item only goes by its container's for the percentages of its margins and padding.
    const auto isInAnyWidth =
      insetContentWidth && !box.IsTableCell() && !BlockLayoutEdgesDependOnWidth(style);
    const auto isFor = [&](const UniquePtr<KeptLayout::Item> &item)
    {
      return item && (isInAnyWidth || item->ContainingBlockWidth == containingBlockWidth)
             && item->ContentWidth == insetContentWidth && item->ContainerDisplay == containerDisplay
             && item->Borders == borders;
    };
    auto &kept = box.EnsureKeptLayout();
    // Its container only sizes and places it, and the lines of vertical text are turned after that.
    const auto writingMode = style.GetWritingMode();
    // What's in it is only updated in place where its height makes no difference to that.
    const auto isMoved = !_columns && !isKeptByHeight && !box.IsTableCell() && !box.IsFloatingPositioned()
                         && writingMode.IsHorizontal() && !writingMode.IsBlockFlipped();
    const auto setPlaced = [&](const LaidOutBlockBox &laidOut, bool isStretched)
    {
      if (isMoved && !measures)
      {
        auto &block = kept.ThisBlock.emplace();
        block.ContainingBlockWidth = containingBlockWidth;
        block.Size = laidOut.Fragment.BorderBoxRect.Size();
        block.IsStretchedItem = isStretched;
      }
    };
    const auto isInLast = [&](bool isStretched)
    {
      return isMoved && !_leavesLastFragments && kept.LastBlock && kept.LastBlock->Fragment
             && kept.LastBlock->IsStretchedItem == isStretched;
    };
    const auto take = [&](LaidOutBlockBox &laidOut, bool isStretched)
    {
      if (box.IsFloatingPositioned())
      {
        SetKeptFloatGeometry(box, laidOut, containingBlockWidth, {contentLeft, top});
      }
      if (box.IsTableCell())
      {
        // Tables don't set these, as flex and grid containers do.
        auto &geometry = _layoutState->EnsureGeometryForBox(box);
        geometry.SetHorizontalMargin({laidOut.Margin.Left, laidOut.Margin.Right});
        geometry.SetVerticalMargin({laidOut.Margin.Top, laidOut.Margin.Bottom});
      }
      if (measures)
      {
        return WithoutContent(laidOut);
      }
      if (isInLast(isStretched))
      {
        // What's in the last layout's is the same. It's shared if it's asked for again.
        auto last = TakeLastFragment(box);
        const auto isNew = kept.ThisBlock->IsNew;
        TakeContentOf(last, laidOut);
        setPlaced(laidOut, isStretched);
        kept.ThisBlock->IsNew = isNew;
        return laidOut;
      }
      kept.LastBlock = null;
      setPlaced(laidOut, isStretched);
      return laidOut;
    };
    if (isFor(kept.LaidOutItem) && (measures || kept.LaidOutItem->LaidOut.HasContent || isInLast(false))
        && (!insetContentHeight
            || (!isKeptByHeight && *insetContentHeight == kept.LaidOutItem->LaidOut.ContentHeight)))
    {
      return take(kept.LaidOutItem->LaidOut, false);
    }
    if (insetContentHeight && isFor(kept.StretchedItem) && *insetContentHeight == kept.StretchedHeight
        && (measures || kept.StretchedItem->LaidOut.HasContent || isInLast(true)))
    {
      return take(kept.StretchedItem->LaidOut, true);
    }
    forgetLast();
    kept.IsItemTaken = false;
    kept.AreMarginsRecorded = false;
    auto laidOut = layOut();
    // What's in it has no geometry to record them from in the next layout.
    RecordMargins(laidOut.Fragment);
    kept.AreMarginsRecorded = true;
    // Nor does how far that paints change with where it's put, unless its lines are turned once the page is
    // laid out: what's in it has the same writing mode, or it wouldn't be kept.
    if (writingMode.IsHorizontal() && !writingMode.IsBlockFlipped())
    {
      painting::RecordPaintedBounds(laidOut.Fragment);
      // What it's in may still size it, and give it borders.
      laidOut.Fragment.HasPaintedBounds = false;
    }
    if (insetContentHeight)
    {
      kept.StretchedItem = CreateUnique<KeptLayout::Item>(
        KeptLayout::Item {containingBlockWidth, insetContentWidth, containerDisplay, borders, laidOut});
      kept.StretchedHeight = *insetContentHeight;
      setPlaced(laidOut, true);
    }
    else if (hasOwnHeight || laidOut.ContentHeight == laidOut.Fragment.ContentBoxRect.Height())
    {
      // The next layout is likely to take the cell's row as it is, so its text isn't worth a copy; but boxes
      // in it are, as laying them out again for each layout of a table around it would add up.
      const auto keepsSizes = measures && box.IsTableCell() && laidOut.Fragment.Children.empty();
      kept.LaidOutItem = CreateUnique<KeptLayout::Item>(
        KeptLayout::Item {containingBlockWidth, insetContentWidth, containerDisplay, borders,
                          keepsSizes ? WithoutContent(laidOut) : laidOut});
      setPlaced(laidOut, false);
    }
    else
    {
      kept.LaidOutItem = nullptr;
    }
    return laidOut;
  }
}
