#include "Krystal.Web/BoxLayout/Block/CachedLayout.hpp"
#include "Krystal.Web/BoxLayout/Block/FlowCoordinates.hpp"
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

    /// @brief Whether @p box is a grid whose rows are each as high as what's in them, apart from what's left
    /// of its height: then it's no different for being given the height it has.
    KRYS_NODISCARD bool HasRowsOfContent(const ElementBox &box) noexcept
    {
      const auto &style = box.Style();
      return box.IsGridFormattingContext() && !IsGridMasonry(box, css::GridTrackSizingDirection::Rows)
             && !IsGridMasonry(box, css::GridTrackSizingDirection::Columns)
             && style.GridTemplateRows().IsNone()
             && style.GridAutoRows() == css::computed::InitialGridAutoRows()
             && FlexGap(style.RowGap(), 0_lu, style) == FlexGap(style.RowGap(), 1'000_lu, style);
    }

    /// @brief Whether @p box is laid out along a column by a flex container.
    KRYS_NODISCARD bool IsColumnFlexItem(const ElementBox &box) noexcept
    {
      return box.IsFlexItem() && css::computed::IsColumnDirection(box.Parent().Style().FlexDirection());
    }

    /// @brief Whether @p style gives a box a height, or limits it.
    KRYS_NODISCARD bool HasOwnHeight(const css::ComputedStyle &style) noexcept
    {
      return !style.LogicalHeight().IsAuto() || !style.LogicalMinHeight().IsAuto()
             || !style.LogicalMaxHeight().IsNone();
    }

    /// @brief Forgets how @p box came out in the last layout, and in this one so far.
    void ForgetLastLayout(const ElementBox &box) noexcept
    {
      if (auto *cached = box.ExistingCachedLayout())
      {
        if (cached->IsTaken)
        {
          box.ForgetLastBlocks();
        }
        cached->LastBlock = null;
        cached->ThisBlock = null;
        cached->IsTaken = false;
      }
    }

    /// @brief Whether how wide @p box's content is is up to its style alone.
    KRYS_NODISCARD bool HasSettledWidth(const ElementBox &box) noexcept
    {
      const auto &minimum = BlockLayoutFlowMinWidth(box);
      const auto &maximum = BlockLayoutFlowMaxWidth(box);
      return BlockLayoutFlowWidth(box).TryFixed() && (minimum.IsAuto() || minimum.TryFixed())
             && (maximum.IsNone() || maximum.TryFixed());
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
    void ReleaseContentIn(const BoxFragment &fragment, CachedLayout::Item *item) noexcept
    {
      if (!item || !item->LaidOut.HasContent)
      {
        return;
      }
      auto &cached = item->LaidOut.Fragment;
      if (cached.Children.Items().data() == fragment.Children.data()
          && cached.Lines.Items().data() == fragment.Lines.data())
      {
        cached.Children.clear();
        cached.Lines.clear();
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

  void BoxLayout::ReleaseCachedContent(const BoxFragment &fragment) noexcept
  {
    const auto *box = DynamicDowncast<ElementBox>(*fragment.GeneratingBox);
    // It's only found again where its fragment is if that's noted.
    if (const auto *cached =
          box && box->HasParent() && IsCachedAsItem(*box) ? box->ExistingCachedLayout() : nullptr;
        cached && cached->ThisBlock)
    {
      ReleaseContentIn(fragment, cached->ThisBlock->IsStretchedItem ? cached->StretchedItem.get()
                                                                    : cached->LaidOutItem.get());
    }
    for (const auto &child : fragment.Children)
    {
      ReleaseCachedContent(child);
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
    for (const auto &cached : _cachedSubgrids[&subgrid])
    {
      if (cached.AreaWidth == areaWidth && cached.ContentWidth == contentWidth
          && (cached.ContentHeight == contentHeight
              || (!cached.ContentHeight && contentHeight == cached.LaidOut.ContentHeight
                  && HasRowsOfContent(subgrid)))
          && cached.Parent == parent && std::ranges::equal(cached.OuterPlacements, outerPlacements))
      {
        for (const auto &[box, taken] : cached.Nested)
        {
          _gridSubgridParents[box] = taken;
        }
        return cached.LaidOut;
      }
    }
    auto &flags = subgrid.EnsureCachedLayout();
    flags.IsItemTaken = false;
    flags.AreMarginsRecorded = false;
    auto cached = CachedSubgrid {areaWidth, contentWidth, contentHeight, parent, krys::move(outerPlacements)};
    cached.LaidOut = layOut();
    // As for other items, what's in it may not have the geometry it had here once it's taken.
    RecordMargins(cached.LaidOut.Fragment);
    flags.AreMarginsRecorded = true;
    CollectNestedSubgridParents(subgrid, cached.Nested);
    auto laidOut = cached.LaidOut;
    auto &all = _cachedSubgrids[&subgrid];
    if (all.size() == MostKept)
    {
      all.erase(all.begin());
    }
    all.push_back(krys::move(cached));
    return laidOut;
  }

  template <typename TLayOut>
  LaidOutBlockBox BoxLayout::LayoutItemByHeight(const ElementBox &item, const LayoutConstraints &constraints,
                                                const TLayOut &layOut) noexcept
  {
    // It's measured and then laid out, by a container that is itself.
    constexpr size_t MostKept = 4;
    auto cached = CachedByHeight {.Constraints = constraints};
    cached.Constraints.OnlyMeasures = false;
    for (const auto &last : _cachedByHeight[&item])
    {
      if (last.Constraints == cached.Constraints)
      {
        item.EnsureCachedLayout().AreMarginsRecorded = true;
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
    item.EnsureCachedLayout().AreMarginsRecorded = true;
    cached.LaidOut = laidOut;
    auto &all = _cachedByHeight[&item];
    if (all.size() == MostKept)
    {
      all.erase(all.begin());
    }
    all.push_back(krys::move(cached));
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

  bool BoxLayout::CachesBlockLayout(const ElementBox &box, const LayoutConstraints &constraints,
                                    const PlacedFloats &placedFloats) const noexcept
  {
    const auto writingMode = box.Style().GetWritingMode();
    if (!box.IsBlockLevelBox() || !box.IsInFlow() || box.IsPositioned() || box.IsTableBox()
        || box.IsFlexItem() || box.IsGridItem() || _columns || _measuredMulticol || _lineClamp || _textBoxTrim
        || box.IsReplacedBox() || box.IsMathBox() || !box.Parent().IsBlockContainer()
        || !writingMode.IsHorizontal() || writingMode.IsBlockFlipped()
        || !box.Style().BlockStepSize().IsNone() || constraints.TrimsTopMargin
        || _textControlPartHeights.contains(&box) || constraints.AlignedContentOffset
        || MayDependOnHeight(box) || HasFloatsBelow(box.Parent(), constraints.Top, placedFloats))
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
    if (!CachesBlockLayout(box, {.ContainingBlockWidth = containingBlockWidth}, placedFloats))
    {
      return null;
    }
    auto laidOut = LayoutBlockBox(box, {.ContainingBlockWidth = containingBlockWidth}, placedFloats);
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
    auto &cached = box.EnsureCachedLayout();
    if (_sharesLastFragments)
    {
      _sharedLastBlocks.emplace_back(&box, *cached.LastBlock);
      cached.ThisBlock = std::exchange(cached.LastBlock, null);
      cached.IsTaken = true;
      return *std::exchange(cached.ThisBlock->Fragment, nullptr);
    }
    cached.ThisBlock = std::exchange(cached.LastBlock, null);
    cached.IsTaken = true;
    // What it's in is laid out without its last fragment, which this leaves a hole in.
    for (const auto *ancestor = &box.Parent(); !Is<InitialContainingBlock>(*ancestor);
         ancestor = &ancestor->Parent())
    {
      if (auto *cachedAround = ancestor->ExistingCachedLayout())
      {
        cachedAround->LastBlock = null;
      }
    }
    return krys::move(*std::exchange(cached.ThisBlock->Fragment, nullptr));
  }

  bool BoxLayout::IsCachedAsItem(const ElementBox &box) noexcept
  {
    return box.IsFlexItem() || box.IsGridItem() || box.IsTableCell() || box.IsFloatingPositioned();
  }

  bool BoxLayout::IsCachedApartFromHeight(const ElementBox &box) const noexcept
  {
    if (box.IsFloatingPositioned()
        && (box.IsScrollContainer() || TextControlOf(_tree.GeneratingElement(box))))
    {
      // Its scrollbars are part of its geometry.
      return false;
    }
    // Columns that don't break it make no difference to it.
    return IsCachedAsItem(box) && !box.IsPositioned() && !PaginatingColumns(box) && !_measuredMulticol
           && !_lineClamp && !_textBoxTrim && !box.IsReplacedBox() && !box.IsMathBox()
           && !_textControlPartHeights.contains(&box);
  }

  void BoxLayout::SetCachedFloatGeometry(const ElementBox &box, LaidOutBlockBox &laidOut,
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

  bool BoxLayout::CachesLayout(const ElementBox &box) const noexcept
  {
    return IsCachedApartFromHeight(box) && !MayDependOnHeight(box);
  }

  bool BoxLayout::CachesLayoutByHeight(const ElementBox &box, bool measuresContentHeight,
                                       bool hasIndefiniteHeight) const noexcept
  {
    // Whether its height is one to take percentages of, or is only being measured, isn't kept with it.
    return IsCachedApartFromHeight(box) && !box.IsTableCell() && !measuresContentHeight
           && !hasIndefiniteHeight && HeightDependenceOf(box) == HeightDependence::OnOwnHeight;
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

  bool BoxLayout::CachesContentWidths(const ElementBox &box, const KnownHeights &heights) const noexcept
  {
    // The scrollbars that a control or scroll container has take room from its widths.
    return CachesLayout(box)
           || (CachesLayoutByHeight(box, heights.MeasuresContentHeight, heights.HasIndefiniteHeight)
               && _sizedByContent.first != &box)
           || ((box.IsAtomicInlineBox() || box.IsFloatingPositioned()
                || MathTypeOf(box) == MathLayoutType::Math)
               && !box.IsReplacedBox() && !box.IsScrollContainer()
               && !TextControlOf(_tree.GeneratingElement(box)) && !_measuredMulticol && !_lineClamp
               && !_textBoxTrim && !MayDependOnHeight(box));
  }

  LaidOutBlockBox BoxLayout::LayoutBlockBox(const ElementBox &box, const LayoutConstraints &constraints,
                                            PlacedFloats &placedFloats) noexcept
  {
    auto layOut = [&]
    {
      return LayOutBlockBoxAfresh(box, constraints, placedFloats);
    };
    if (!constraints.Borders && !constraints.BorderBoxWidthBesideFloats && !constraints.ContentWidth
        && !constraints.ContentHeight && CachesBlockLayout(box, constraints, placedFloats))
    {
      return LayoutCachedBlock(box, constraints, placedFloats);
    }
    // Items' floats are their own, and their containers place them.
    // With a height of its own, it's only kept as it comes out with that.
    const auto hasOwnHeight = HasOwnHeight(box.Style());
    const auto isItsOwnHeight =
      !constraints.ContentHeight && HasSettledHeight(box) && !constraints.MeasuresContentHeight;
    if (_columns && IsCachedAsItem(box) && PaginatingColumns(box))
    {
      // What's kept of it is how it is before it's broken, which it's measured by in each pass. This is where
      // the margins of what's in it are now.
      if (auto *cached = box.ExistingCachedLayout())
      {
        cached->IsItemTaken = false;
        cached->AreMarginsRecorded = false;
      }
      return layOut();
    }
    if (IsSubgrid(box) && SubgridParentOf(box) && !constraints.Borders
        && !constraints.BorderBoxWidthBesideFloats && !constraints.Left && !constraints.Top
        && (!hasOwnHeight || isItsOwnHeight) && !constraints.HasMarginsTrimmedByGrid
        && !constraints.TrimsTopMargin && !constraints.MeasuresContentHeight
        && !constraints.HasIndefiniteHeight && IsCachedApartFromHeight(box)
        && SubgridHeightDependence(box) <= HeightDependence::OnOwnHeight)
    {
      ForgetLastLayout(box);
      return LayoutSubgrid(box, constraints.ContainingBlockWidth, constraints.ContentWidth,
                           constraints.ContentHeight, layOut);
    }
    // How high it is, or what's around it is, matters to it, so it's only the same if it's given the same.
    const auto isAnyItem = (box.IsFlexItem() || box.IsGridItem()) && !IsSubgrid(box);
    const auto dependence = HeightDependenceOf(box);
    const auto isOfOwnHeight =
      CachesLayoutByHeight(box, constraints.MeasuresContentHeight, constraints.HasIndefiniteHeight);
    const auto goesByHeights =
      isAnyItem && Is<ElementBox>(box.FirstChild()) && IsCachedApartFromHeight(box)
      && dependence <= HeightDependence::OnHeight
      && ((dependence != HeightDependence::None && !isOfOwnHeight) || (hasOwnHeight && !isItsOwnHeight));
    const auto isCachedByHeight = goesByHeights || isOfOwnHeight;
    if ((constraints.Borders && !box.IsTableCell()) || constraints.BorderBoxWidthBesideFloats
        || (!box.IsFloatingPositioned() && (constraints.Left || constraints.Top))
        || (hasOwnHeight && !isItsOwnHeight && !goesByHeights) || constraints.TrimsTopMargin
        || constraints.HasMarginsTrimmedByGrid || (!isCachedByHeight && !CachesLayout(box)))
    {
      ForgetLastLayout(box);
      if (IsCachedAsItem(box))
      {
        box.EnsureCachedLayout().IsItemTaken = false;
        box.EnsureCachedLayout().AreMarginsRecorded = false;
        box.EnsureCachedLayout().LaidOutItem = nullptr;
        box.EnsureCachedLayout().StretchedItem = nullptr;
      }
      return layOut();
    }
    if (constraints.ContentHeight && !goesByHeights && HasContentApartFromHeight(box))
    {
      // As it is without that, but for how high it is.
      auto withoutHeight = constraints;
      withoutHeight.ContentHeight = null;
      auto laidOut = LayoutBlockBox(box, withoutHeight, placedFloats);
      GiveItemHeight(box, laidOut, *constraints.ContentHeight, constraints.ContainingBlockWidth);
      if (auto &placed = box.EnsureCachedLayout().ThisBlock; placed && !constraints.OnlyMeasures)
      {
        placed->Size = laidOut.Fragment.BorderBoxRect.Size();
      }
      return laidOut;
    }
    return LayoutCachedItem(box, constraints, placedFloats,
                            goesByHeights      ? ItemReuse::AsGiven
                            : isCachedByHeight ? ItemReuse::AtSameHeight
                                               : ItemReuse::AtAnyHeight);
  }

  LaidOutBlockBox BoxLayout::LayoutCachedBlock(const ElementBox &box, const LayoutConstraints &constraints,
                                               PlacedFloats &placedFloats) noexcept
  {
    auto &cached = box.EnsureCachedLayout();
    if (cached.IsTaken)
    {
      // It's laid out again, and where the last layout's fragment went may be gone, with those in it.
      box.ForgetLastBlocks();
      cached.IsTaken = false;
    }
    if (!_leavesLastFragments && cached.LastBlock && cached.LastBlock->Fragment
        && cached.LastBlock->ContainingBlockWidth == constraints.ContainingBlockWidth
        && (cached.LastBlock->HasFloatsAbove || placedFloats.IsEmpty()))
    {
      auto fragment = TakeLastFragment(box);
      const auto &block = *cached.ThisBlock;
      // Its fragment's margins are recorded from there again, unlike those of what's in it.
      auto &geometry = _layoutState->EnsureGeometryForBox(box);
      geometry.SetHorizontalMargin({block.Margin.Left, block.Margin.Right});
      geometry.SetVerticalMargin({block.Margin.Top, block.Margin.Bottom});
      return LaidOutBlockBox {krys::move(fragment), block.Margin,           block.TopMargins,
                              block.BottomMargins,  block.CollapsesThrough, block.Baseline,
                              block.FirstBaseline,  block.ContentHeight,    block.LastBaseline};
    }
    const auto floatCount = placedFloats.GetList().size();
    auto laidOut = LayOutBlockBoxAfresh(box, constraints, placedFloats);
    cached.ThisBlock = null;
    const auto hasFloatsAbove = floatCount || _hasFloatsAbove;
    if (placedFloats.GetList().size() == floatCount
        && (!hasFloatsAbove || laidOut.Fragment.ScrollableOverflow.Y() >= 0))
    {
      cached.ThisBlock.emplace(CachedLayout::Block {
        constraints.ContainingBlockWidth, laidOut.Fragment.BorderBoxRect.Size(), laidOut.Margin,
        laidOut.TopMargins, laidOut.BottomMargins, laidOut.CollapsesThrough, laidOut.Baseline,
        laidOut.FirstBaseline, laidOut.ContentHeight, laidOut.LastBaseline});
      cached.ThisBlock->HasFloatsAbove = hasFloatsAbove;
    }
    return laidOut;
  }

  LaidOutBlockBox BoxLayout::LayoutCachedItem(const ElementBox &box, const LayoutConstraints &constraints,
                                              PlacedFloats &placedFloats, ItemReuse reuse) noexcept
  {
    const auto layOut = [&]
    {
      return LayOutBlockBoxAfresh(box, constraints, placedFloats);
    };
    const auto goesByHeights = reuse == ItemReuse::AsGiven;
    const auto isCachedByHeight = reuse != ItemReuse::AtAnyHeight;
    const auto &style = box.Style();
    const auto containerDisplay = box.Parent().Style().Display();
    // Given its width, or with one of its own, an item only goes by its container's for the percentages of
    // its margins and padding.
    const auto isInAnyWidth =
      !goesByHeights && !box.IsTableCell() && !BlockLayoutEdgesDependOnWidth(style)
      && (constraints.ContentWidth
          || ((box.IsFlexItem() || box.IsGridItem()) && !IsSubgrid(box) && HasSettledWidth(box)));
    const auto isFor = [&](const UniquePtr<CachedLayout::Item> &item)
    {
      if (!item || item->ContainerDisplay != containerDisplay)
      {
        return false;
      }
      const auto &given = item->Constraints;
      if (goesByHeights)
      {
        auto measured = given;
        measured.OnlyMeasures = constraints.OnlyMeasures;
        return measured == constraints;
      }
      return (isInAnyWidth || given.ContainingBlockWidth == constraints.ContainingBlockWidth)
             && given.ContentWidth == constraints.ContentWidth && given.Borders == constraints.Borders;
    };
    auto &cached = box.EnsureCachedLayout();
    // Its container only sizes and places it, and the lines of vertical text are turned after that.
    const auto writingMode = style.GetWritingMode();
    // What's in it is only updated in place where its height makes no difference to that.
    const auto isMoved = !_columns && !isCachedByHeight && !box.IsTableCell() && !box.IsFloatingPositioned()
                         && writingMode.IsHorizontal() && !writingMode.IsBlockFlipped();
    const auto setPlaced = [&](const LaidOutBlockBox &laidOut, bool isStretched)
    {
      if (isMoved && !constraints.OnlyMeasures)
      {
        auto &block = cached.ThisBlock.emplace();
        block.ContainingBlockWidth = constraints.ContainingBlockWidth;
        block.Size = laidOut.Fragment.BorderBoxRect.Size();
        block.IsStretchedItem = isStretched;
      }
    };
    const auto isInLast = [&](bool isStretched)
    {
      return isMoved && !_leavesLastFragments && cached.LastBlock && cached.LastBlock->Fragment
             && cached.LastBlock->IsStretchedItem == isStretched;
    };
    const auto take = [&](LaidOutBlockBox &laidOut, bool isStretched)
    {
      if (box.IsFloatingPositioned())
      {
        SetCachedFloatGeometry(box, laidOut, constraints.ContainingBlockWidth,
                               {constraints.Left, constraints.Top});
      }
      if (box.IsTableCell())
      {
        // Tables don't set these, as flex and grid containers do.
        auto &geometry = _layoutState->EnsureGeometryForBox(box);
        geometry.SetHorizontalMargin({laidOut.Margin.Left, laidOut.Margin.Right});
        geometry.SetVerticalMargin({laidOut.Margin.Top, laidOut.Margin.Bottom});
      }
      if (constraints.OnlyMeasures)
      {
        return WithoutContent(laidOut);
      }
      if (isInLast(isStretched))
      {
        // What's in the last layout's is the same. It's shared if it's asked for again.
        auto last = TakeLastFragment(box);
        const auto isNew = cached.ThisBlock->IsNew;
        TakeContentOf(last, laidOut);
        setPlaced(laidOut, isStretched);
        cached.ThisBlock->IsNew = isNew;
        return laidOut;
      }
      cached.LastBlock = null;
      setPlaced(laidOut, isStretched);
      return laidOut;
    };
    if (isFor(cached.LaidOutItem)
        && (constraints.OnlyMeasures || cached.LaidOutItem->LaidOut.HasContent || isInLast(false))
        && (!constraints.ContentHeight
            || ((!isCachedByHeight || (!goesByHeights && HasRowsOfContent(box)))
                && *constraints.ContentHeight == cached.LaidOutItem->LaidOut.ContentHeight)))
    {
      return take(cached.LaidOutItem->LaidOut, false);
    }
    if (constraints.ContentHeight && isFor(cached.StretchedItem)
        && constraints.ContentHeight == cached.StretchedItem->Constraints.ContentHeight
        && (constraints.OnlyMeasures || cached.StretchedItem->LaidOut.HasContent || isInLast(true)))
    {
      return take(cached.StretchedItem->LaidOut, true);
    }
    ForgetLastLayout(box);
    cached.IsItemTaken = false;
    cached.AreMarginsRecorded = false;
    const auto laidOutWithState = _laidOutWithState;
    auto laidOut = goesByHeights ? LayoutItemByHeight(box, constraints, layOut) : layOut();
    if (goesByHeights && laidOutWithState != _laidOutWithState)
    {
      // It leaves more behind than what's laid out.
      cached.LaidOutItem = nullptr;
      cached.StretchedItem = nullptr;
      return laidOut;
    }
    // What's in it has no geometry to record them from in the next layout.
    RecordMargins(laidOut.Fragment);
    cached.AreMarginsRecorded = true;
    // Nor does how far that paints change with where it's put, unless its lines are turned once the page is
    // laid out: what's in it has the same writing mode, or it wouldn't be kept.
    if (writingMode.IsHorizontal() && !writingMode.IsBlockFlipped())
    {
      painting::RecordPaintedBounds(laidOut.Fragment);
      // What it's in may still size it, and give it borders.
      laidOut.Fragment.HasPaintedBounds = false;
    }
    if (constraints.ContentHeight)
    {
      cached.StretchedItem =
        CreateUnique<CachedLayout::Item>(CachedLayout::Item {constraints, containerDisplay, laidOut});
      setPlaced(laidOut, true);
    }
    else if (goesByHeights || HasOwnHeight(style)
             || laidOut.ContentHeight == laidOut.Fragment.ContentBoxRect.Height())
    {
      // The next layout is likely to take the cell's row as it is, so its text isn't worth a copy; but boxes
      // in it are, as laying them out again for each layout of a table around it would add up.
      const auto keepsSizes =
        constraints.OnlyMeasures && box.IsTableCell() && laidOut.Fragment.Children.empty();
      cached.LaidOutItem = CreateUnique<CachedLayout::Item>(
        CachedLayout::Item {constraints, containerDisplay, keepsSizes ? WithoutContent(laidOut) : laidOut});
      setPlaced(laidOut, false);
    }
    else
    {
      cached.LaidOutItem = nullptr;
    }
    return laidOut;
  }
}
