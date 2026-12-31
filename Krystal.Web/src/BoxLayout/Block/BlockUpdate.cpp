#include "Krystal.Web/BoxLayout/Block/BlockUpdate.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Web/BoxLayout/Block/BoxQueries.hpp"
#include "Krystal.Web/BoxLayout/Block/CachedLayout.hpp"
#include "Krystal.Web/BoxLayout/BoxLayout.hpp"
#include "Krystal.Web/BoxLayout/FormControls/FileInputLayout.hpp"
#include "Krystal.Web/BoxLayout/FormControls/ListBoxLayout.hpp"
#include "Krystal.Web/BoxLayout/FormControls/MenuListLayout.hpp"
#include "Krystal.Web/BoxLayout/FormControls/SliderLayout.hpp"
#include "Krystal.Web/BoxLayout/FormControls/TextControlLayout.hpp"
#include "Krystal.Web/BoxLayout/Fragments/GridFragment.hpp"
#include "Krystal.Web/BoxLayout/Grid/GridTrackSizer.hpp"
#include "Krystal.Web/BoxLayout/Tree/BoxTree.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutBoxInlines.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutElementBox.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutInitialContainingBlock.hpp"
#include "Krystal.Web/CSS/AnchorPosition/AnchorResolution.hpp"
#include "Krystal.Web/CSS/Backgrounds/Computed/BackgroundsQueries.hpp"
#include "Krystal.Web/CSS/Borders/Computed/BordersQueries.hpp"
#include "Krystal.Web/CSS/Borders/Used/BorderImageOutset.hpp"
#include "Krystal.Web/CSS/Multicol/Computed/MulticolQueries.hpp"
#include "Krystal.Web/CSS/Transforms/Computed/TransformsQueries.hpp"
#include "Krystal.Web/CSS/UI/Used/Outline.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/DOM/Nodes/PseudoElement.hpp"
#include "Krystal.Web/Painting/Boxes/FragmentBounds.hpp"
#include "Krystal.Web/Painting/Layers/FragmentPieces.hpp"
#include "Krystal.Web/Painting/Layers/LayerQueries.hpp"
#include "Krystal.Web/Painting/Placement/FragmentPlacement.hpp"

#include <algorithm>
#include <cstddef>
#include <ranges>

namespace krys::web::layout
{
  namespace
  {
    /// @brief Whether the height @p box's style gives it is what's in it comes to.
    KRYS_NODISCARD bool IsAsHighAsItsContent(const ElementBox &box) noexcept
    {
      const auto &style = box.Style();
      return style.LogicalHeight().IsAuto() && style.LogicalMinHeight().IsAuto()
             && style.LogicalMaxHeight().IsNone();
    }

    /// @brief Whether a box in @p style may be of another width if what's in it is.
    KRYS_NODISCARD bool HasWidthOfContent(const css::ComputedStyle &style) noexcept
    {
      return BlockLayoutIsContentSize(style.LogicalWidth())
             || BlockLayoutIsContentSize(style.LogicalMinWidth())
             || BlockLayoutIsContentSize(style.LogicalMaxWidth());
    }

    /// @brief Whether @p box is a block that only stacks the blocks in it, however high it is.
    KRYS_NODISCARD bool StacksItsBlocks(const BoxTree &tree, const ElementBox &box) noexcept
    {
      const auto &style = box.Style();
      const auto display = style.Display();
      const auto writingMode = style.GetWritingMode();
      const auto *element = tree.GeneratingElement(box);
      return element
             && (display == css::computed::Display::Block || display == css::computed::Display::FlowRoot)
             && box.IsBlockLevelBox() && box.IsInFlow() && !box.IsReplacedBox() && !box.IsMathBox()
             && !box.IsFieldset() && !box.IsImplicitFlexBox() && !box.IsScrollContainer()
             && !HasWidthOfContent(style) && writingMode.IsHorizontal() && !writingMode.IsBlockFlipped()
             && !style.AspectRatio().HasRatio() && style.AlignContent().IsNormal()
             && style.MarginTrim().IsNone() && style.BlockStepSize().IsNone()
             && style.TextBoxTrim() == css::computed::TextBoxTrim::None && !box.IsSizeContainmentBox()
             && !css::computed::SpecifiesColumns(style) && !TextControlOf(element) && !ListBoxOf(element)
             && !SliderOf(element) && !MenuListOf(element) && !FileInputOf(element);
    }

    /// @brief Whether @p box is a table that's as high as its rows come to.
    KRYS_NODISCARD bool IsAsHighAsItsRows(const ElementBox &box) noexcept
    {
      const auto &style = box.Style();
      const auto writingMode = style.GetWritingMode();
      return style.Display() == css::computed::Display::Table && box.IsBlockLevelBox() && box.IsInFlow()
             && !box.IsMathBox() && writingMode.IsHorizontal() && !writingMode.IsBlockFlipped()
             && style.LogicalHeight().IsAuto() && style.LogicalMinHeight().IsAuto()
             && style.LogicalMaxHeight().IsNone() && !style.AspectRatio().HasRatio();
    }

    /// @brief Whether @p box is a block-level grid or flex container, however high it is.
    KRYS_NODISCARD bool IsPlainItemContainer(const BoxTree &tree, const ElementBox &box) noexcept
    {
      const auto &style = box.Style();
      const auto *element = tree.GeneratingElement(box);
      return element
             && (style.Display() == css::computed::Display::Grid
                 || style.Display() == css::computed::Display::Flex)
             && box.IsInFlow() && !box.IsImplicitFlexBox() && !TextControlOf(element) && !ListBoxOf(element)
             && !SliderOf(element) && !MenuListOf(element) && !FileInputOf(element) && !box.IsReplacedBox()
             && !box.IsMathBox() && !box.IsFieldset() && !box.IsScrollContainer()
             && !style.AspectRatio().HasRatio() && style.BlockStepSize().IsNone()
             && !box.IsSizeContainmentBox() && !HasWidthOfContent(style);
    }

    /// @brief Whether an item with the style @p style goes where one with @p other did in its grid or flex
    /// container, and asks the same of its columns or line if what's in it does.
    KRYS_NODISCARD bool IsPlacedAlike(const css::ComputedStyle &style,
                                      const css::ComputedStyle &other) noexcept
    {
      return style.GridItemColumnStart() == other.GridItemColumnStart()
             && style.GridItemColumnEnd() == other.GridItemColumnEnd()
             && style.GridItemRowStart() == other.GridItemRowStart()
             && style.GridItemRowEnd() == other.GridItemRowEnd() && style.Order() == other.Order()
             && style.LogicalWidth() == other.LogicalWidth()
             && style.LogicalMinWidth() == other.LogicalMinWidth()
             && style.LogicalMaxWidth() == other.LogicalMaxWidth() && style.BoxSizing() == other.BoxSizing()
             && style.UsedZoom() == other.UsedZoom() && style.FlexBasis() == other.FlexBasis()
             && style.FlexGrow() == other.FlexGrow() && style.FlexShrink() == other.FlexShrink();
    }

    /// @brief Whether a flex item with the style @p style is where one with @p other was across its column,
    /// or along its line, if it's as wide.
    KRYS_NODISCARD bool IsAcrossAlikeInFlex(const css::ComputedStyle &container,
                                            const css::ComputedStyle &style,
                                            const css::ComputedStyle &other) noexcept
    {
      return style.MarginStart() == other.MarginStart() && style.MarginEnd() == other.MarginEnd()
             && (style.AlignSelf() == other.AlignSelf()
                 || !css::computed::IsColumnDirection(container.FlexDirection()));
    }

    /// @brief Moves the rows of @p container after @p row down by @p growth, which that grew by.
    void MoveRowsAfter(BoxFragment &container, uint32 row, LayoutUnit growth) noexcept
    {
      for (auto &child : container.Children)
      {
        auto &place = Downcast<ElementBox>(*child.GeneratingBox).EnsureCachedLayout().PlaceInRow;
        if (place && place->Row > row)
        {
          child.BorderBoxRect.Move(0_lu, growth);
          place->Area.Move(0_lu, growth);
        }
      }
      if (!container.RareData().Grid)
      {
        return;
      }
      auto tracks = AdoptRef(*new GridFragment);
      tracks->Columns = container.RareData().Grid->Columns;
      tracks->Rows = container.RareData().Grid->Rows;
      tracks->Rows.TrackSizes[row] += growth;
      container.EnsureRareData().Grid = krys::move(tracks);
    }

    /// @brief The fragments from the root's to that of the box around one, each in the last, or none if
    /// something else may be laid out by what's in them than what comes after it.
    struct SurroundingFragments
    {
      SmallList<BoxFragment *, 16> Fragments;

      /// @brief The first from which each is as high as what's in it.
      size_t FirstGrowing {0};

      /// @brief Whether the one before that has a height of its own, so that nothing around it changes.
      bool IsSettled {false};
    };

    KRYS_NODISCARD SurroundingFragments FragmentsAround(const BoxTree &tree, BoxFragment &root,
                                                        const ElementBox &box) noexcept
    {
      List<const ElementBox *> boxes;
      const auto *ancestor = &box.Parent();
      if (box.Style().Display() == css::computed::Display::TableRow)
      {
        // Its row group and its table grow with it as blocks do.
        const auto &rowGroup = *ancestor;
        if (!rowGroup.IsInternalTableBox() || !IsAsHighAsItsRows(rowGroup.Parent()))
        {
          return {};
        }
        boxes.push_back(&rowGroup);
        boxes.push_back(&rowGroup.Parent());
        ancestor = &rowGroup.Parent().Parent();
      }
      else if (box.IsGridItem() || box.IsFlexItem())
      {
        if (!IsPlainItemContainer(tree, *ancestor) || !IsAsHighAsItsContent(*ancestor))
        {
          return {};
        }
        boxes.push_back(ancestor);
        ancestor = &ancestor->Parent();
      }
      auto growing = Maybe<size_t> {};
      auto isSettled = false;
      for (; !Is<InitialContainingBlock>(*ancestor); ancestor = &ancestor->Parent())
      {
        const auto stacks = StacksItsBlocks(tree, *ancestor);
        if (!stacks && !IsPlainItemContainer(tree, *ancestor))
        {
          return {};
        }
        const auto isItem = ancestor->IsGridItem() || ancestor->IsFlexItem();
        if (isItem && BoxLayout::SharesBaseline(ancestor->Parent(), *ancestor))
        {
          return {};
        }
        if (!stacks
            && (IsGridSubgrid(*ancestor, css::GridTrackSizingDirection::Columns)
                || IsGridSubgrid(*ancestor, css::GridTrackSizingDirection::Rows)))
        {
          return {};
        }
        if (!growing && !(stacks && IsAsHighAsItsContent(*ancestor)))
        {
          growing = boxes.size();
          isSettled = stacks && BoxLayout::HasSettledHeight(*ancestor);
        }
        boxes.push_back(ancestor);
      }
      // What's in a `<foreignObject>` has an initial containing block of its own.
      if (ancestor != &tree.Root())
      {
        return {};
      }
      SmallList<BoxFragment *, 16> fragments {&root};
      for (const auto *around : boxes | std::views::reverse)
      {
        auto &children = fragments.back()->Children;
        auto found = std::ranges::find(children, around,
                                       [](const BoxFragment &child) { return child.GeneratingBox.get(); });
        if (found == children.end() || !found->Lines.empty() || !found->IsFirstForBox || !found->IsLastForBox)
        {
          return {};
        }
        fragments.push_back(&*found);
      }
      const auto firstGrowing = growing ? fragments.size() - *growing : 0;
      return {krys::move(fragments), firstGrowing, isSettled};
    }

    /// @brief Whether @p box, which is absolutely positioned in @p containingBlock, is as large and as far
    /// from the top of that however high it is, or if it's the viewport's, which doesn't change, wherever
    /// what
    /// @p box is in is.
    KRYS_NODISCARD bool IsPlacedFromTop(const Box &box, const Box &containingBlock) noexcept
    {
      const auto &style = box.Style();
      if (css::IsAnchorPositioned(style))
      {
        return false;
      }
      if (Is<InitialContainingBlock>(containingBlock))
      {
        return !style.Top().IsAuto() || !style.Bottom().IsAuto();
      }
      const auto isGivenOrAuto = [](const auto &size)
      {
        return size.IsAuto() || size.TryFixed();
      };
      return !containingBlock.IsGridFormattingContext() && style.Top().TryFixed() && style.Bottom().IsAuto()
             && isGivenOrAuto(style.Height()) && isGivenOrAuto(style.MinHeight())
             && (style.MaxHeight().IsNone() || style.MaxHeight().TryFixed());
    }

    /// @brief The absolutely positioned boxes that fragments that grow, or the viewport, contain, which stay
    /// where they are in those though what they're in moves.
    class PlacedBoxes
    {
    private:
      /// @brief Where each is in the root.
      HashMap<const BoxFragment *, LayoutPoint> _locations;
      SmallList<const Box *, 16> _containingBlocks;
      const BoxFragment *_rows {nullptr};

      KRYS_NODISCARD bool IsPlaced(const BoxFragment &fragment) const noexcept
      {
        const auto &box = *fragment.GeneratingBox;
        return box.IsOutOfFlowPositioned()
               && std::ranges::contains(_containingBlocks,
                                        &static_cast<const Box &>(box.OutOfFlowContainingBlock()));
      }

      KRYS_NODISCARD bool ListIn(const BoxFragment &fragment, LayoutPoint location, bool isInRows) noexcept
      {
        if (fragment.HoldsOnlyFlow)
        {
          return true;
        }
        isInRows = isInRows || &fragment == _rows;
        for (const auto &child : fragment.Children)
        {
          const auto childLocation = location + ToLayoutSize(child.BorderBoxRect.Location());
          if (IsPlaced(child))
          {
            const auto &box = *child.GeneratingBox;
            if (isInRows || !IsPlacedFromTop(box, box.OutOfFlowContainingBlock()))
            {
              return false;
            }
            _locations.insert_or_assign(&child, childLocation);
          }
          if (!ListIn(child, childLocation, isInRows))
          {
            return false;
          }
        }
        return true;
      }

      void RestoreIn(BoxFragment &fragment, LayoutPoint location, LayoutUnit growth) const noexcept
      {
        if (fragment.HoldsOnlyFlow)
        {
          return;
        }
        for (auto &child : fragment.Children)
        {
          auto childLocation = location + ToLayoutSize(child.BorderBoxRect.Location());
          if (const auto it = _locations.find(&child); it != _locations.end())
          {
            child.BorderBoxRect.Move(it->second - childLocation);
            childLocation = it->second;
            if (child.RareData().OutOfFlow
                && !Is<InitialContainingBlock>(child.GeneratingBox->OutOfFlowContainingBlock()))
            {
              child.EnsureRareData().OutOfFlow->AreaSize.Expand(0_lu, growth);
              child.EnsureRareData().OutOfFlow->Distances.Bottom() += growth;
            }
          }
          RestoreIn(child, childLocation, growth);
        }
      }

    public:
      /// @brief Finds those in @p around, the fragments that grow from the root in, the last of which may
      /// have
      /// @p hasRows of items.
      /// @return Whether all of them can stay where they are.
      KRYS_NODISCARD bool Find(Span<BoxFragment *const> around, bool hasRows) noexcept
      {
        for (const auto *fragment : around)
        {
          _containingBlocks.push_back(fragment->GeneratingBox.get());
        }
        _rows = hasRows ? around.back() : nullptr;
        return ListIn(*around.front(), {}, false);
      }

      /// @brief Whether there are none.
      KRYS_NODISCARD bool IsEmpty() const noexcept
      {
        return _locations.empty();
      }

      /// @brief Puts them back in @p root now that what they're in has moved, and what contains them, unless
      /// it's the viewport, has grown by @p growth.
      void Restore(BoxFragment &root, LayoutUnit growth) const noexcept
      {
        if (!_locations.empty())
        {
          RestoreIn(root, {}, growth);
        }
      }
    };

    /// @brief Whether @p node is @p around or is in it, in the composed tree.
    KRYS_NODISCARD bool IsNodeIn(const Node &node, const Node &around) noexcept
    {
      const auto *pseudoElement = DynamicDowncast<PseudoElement>(node);
      for (const Node *ancestor = pseudoElement && &node != &around ? pseudoElement->HostElement() : &node;
           ancestor; ancestor = ancestor->ParentInComposedTree())
      {
        if (ancestor == &around)
        {
          return true;
        }
      }
      return false;
    }

    /// @brief What's painted differently once fragments have changed or moved.
    class MovedArea
    {
    private:
      /// @brief A box with a layer of its own.
      struct OwnLayer
      {
        Node *Owner {nullptr};
        LayoutRect Rect;
        /// @brief Whether it's only there before or after.
        bool IsNew {true};
        bool HasMoved {false};
      };

      Maybe<LayoutRect> _area {LayoutRect {}};
      SmallList<OwnLayer, 4> _layers;

    public:
      /// @brief All of it, now that the boxes of @p changed have been made again.
      KRYS_NODISCARD InPlaceChange ChangeIn(const Element &changed) const noexcept
      {
        auto change = InPlaceChange {.Area = _area};
        for (const auto &layer : _layers)
        {
          // The rest show what they did where they did.
          if (layer.IsNew || layer.HasMoved || IsNodeIn(changed, *layer.Owner)
              || IsNodeIn(*layer.Owner, changed))
          {
            change.Layers.push_back(layer.Owner);
          }
        }
        return change;
      }

      /// @brief All of it, where nothing has but moved.
      KRYS_NODISCARD InPlaceChange Change() const noexcept
      {
        auto change = InPlaceChange {.Area = _area};
        for (const auto &layer : _layers)
        {
          if (layer.IsNew || layer.HasMoved)
          {
            change.Layers.push_back(layer.Owner);
          }
        }
        return change;
      }

      void Add(const LayoutRect &rect) noexcept
      {
        if (_area)
        {
          _area->Unite(rect);
        }
      }

      void AddLayer(Node &owner, const LayoutRect &rect, bool hasMoved = false) noexcept
      {
        const auto known = std::ranges::find(_layers, &owner, &OwnLayer::Owner);
        if (known == _layers.end())
        {
          _layers.push_back({.Owner = &owner, .Rect = rect, .HasMoved = hasMoved});
          return;
        }
        known->IsNew = false;
        known->HasMoved = known->HasMoved || hasMoved || known->Rect != rect;
      }

      void Add(const MovedArea &other) noexcept
      {
        for (const auto &layer : other._layers)
        {
          AddLayer(*layer.Owner, layer.Rect, layer.HasMoved);
        }
        if (!other._area)
        {
          _area = null;
          return;
        }
        Add(*other._area);
      }

      /// @brief Adds what @p fragment, in one that's at @p offset, paints, or painted if it was @p growth
      /// higher up, with the layers in it.
      void Add(const BoxFragment &fragment, LayoutPoint offset, LayoutUnit growth = 0_lu) noexcept
      {
        const auto &box = *fragment.GeneratingBox;
        const auto isLayer = painting::IsLayerFragment(fragment);
        if (isLayer && painting::IsFixedToViewport(box))
        {
          // It stays where it is, as does what's in it.
          return;
        }
        const auto location = offset + ToLayoutSize(fragment.BorderBoxRect.Location());
        if (isLayer && painting::IsOwnFragmentPiece(box))
        {
          AddOwnLayers(fragment, location, growth);
          return;
        }
        const auto &style = box.Style();
        const auto isTransformed = isLayer && css::computed::HasTransformRelatedProperty(style);
        if (!fragment.PaintedBounds || (isTransformed && fragment.HoldsLayers)
            || (fragment.HoldsLayers
                && (fragment.SVG || std::ranges::any_of(fragment.Lines, &LineFragment::HoldsLayers))))
        {
          _area = null;
          AddOwnLayers(fragment, location, growth);
          return;
        }
        if (isTransformed)
        {
          auto borderBox = LayoutRect(location, fragment.BorderBoxRect.Size());
          borderBox.Move(0_lu, -growth);
          const auto transform = painting::FragmentTransformOf(fragment, borderBox, nullptr, {}, nullptr);
          if (!style.OffsetPath().IsNone() || (transform && !transform->IsAffine()))
          {
            _area = null;
            return;
          }
          auto shown = RectF(*fragment.PaintedBounds);
          if (transform)
          {
            shown = transform->ToAffineTransform().MapRect(shown);
          }
          else
          {
            shown.MoveBy(PointF(borderBox.Location()));
          }
          Add(EnclosingLayoutRect(shown));
          return;
        }
        auto bounds = *fragment.PaintedBounds;
        bounds.MoveBy(location);
        bounds.Move(0_lu, -growth);
        Add(bounds);
        if (fragment.HoldsLayers)
        {
          AddLayersIn(fragment, location, growth);
        }
      }

      /// @brief Adds the layer of the box of @p fragment, which is at @p location, and those of boxes in it,
      /// which are painted from the same place. All else in it is in those.
      void AddOwnLayers(const BoxFragment &fragment, LayoutPoint location, LayoutUnit growth) noexcept
      {
        const auto &box = *fragment.GeneratingBox;
        if (painting::IsOwnFragmentPiece(box))
        {
          auto *owner = box.GeneratingNode();
          if (!owner)
          {
            _area = null;
            return;
          }
          auto rect = LayoutRect(location, fragment.BorderBoxRect.Size());
          rect.Move(0_lu, -growth);
          AddLayer(*owner, rect);
        }
        for (const auto &child : fragment.Children)
        {
          if (child.HoldsLayers || painting::IsLayerFragment(child))
          {
            AddOwnLayers(child, location + ToLayoutSize(child.BorderBoxRect.Location()), growth);
          }
        }
      }

      /// @brief Adds the layers in @p fragment, which is at @p location.
      void AddLayersIn(const BoxFragment &fragment, LayoutPoint location, LayoutUnit growth) noexcept
      {
        for (const auto &child : fragment.Children)
        {
          if (child.HoldsLayers || painting::IsLayerFragment(child))
          {
            Add(child, location, growth);
          }
        }
      }

      /// @brief Adds what's different of @p fragment, whose border box is at @p location, now that it has
      /// grown by @p growth from what's at @p top on.
      void AddGrown(const BoxFragment &fragment, LayoutPoint location, LayoutUnit top,
                    LayoutUnit growth) noexcept
      {
        // The root element's always is a layer, but is painted as one that isn't unless its style says so.
        const auto &box = *fragment.GeneratingBox;
        const auto &style = box.Style();
        if ((box.IsDocumentBox() ? box.IsPositioned() || painting::EstablishesStackingContextByStyle(box)
                                 : painting::IsLayerFragment(fragment))
            || css::computed::HasBackgroundImage(style) || !style.BoxShadow().IsNone()
            || css::computed::HasBorderImageOutsets(style) || css::used::HasOutlineInVisualOverflow(style))
        {
          _area = null;
          return;
        }
        auto rect = LayoutRect(location, fragment.BorderBoxRect.Size());
        rect.SetHeight(rect.Height() + std::max(0_lu, -growth));
        if (!css::computed::HasVisibleBorderDecoration(style) && !css::computed::HasBorderRadius(style))
        {
          rect.ShiftYEdgeTo(std::min(std::max(rect.Y(), top), rect.MaxY()));
        }
        Add(rect);
      }
    };

    KRYS_NODISCARD bool AreSame(const AdjoiningMargins &margins, const AdjoiningMargins &others) noexcept
    {
      return margins.Positive == others.Positive && margins.Negative == others.Negative;
    }
  }

  namespace
  {
    /// @brief An item around a block that's updated, in an area so wide, and what it asks of that.
    struct ItemAround
    {
      const ElementBox *Box;
      LayoutUnit AreaWidth;
      LayoutUnit Width;
      Maybe<CachedLayout::RowPlace> Place;
      BoxLayout::ItemAsks Asked;
    };

    /// @brief Whether @p item is as wide as it was in its row or grid now that it asks @p asked of it.
    KRYS_NODISCARD bool KeepsItsWidth(const ItemAround &item, const BoxLayout::ItemAsks &asked) noexcept
    {
      if (item.Asked == asked)
      {
        return true;
      }
      const auto &style = item.Box->Style();
      // FIXME: Nor does it matter to flexible or fixed columns of a grid.
      if (!item.Box->IsFlexItem()
          || css::computed::IsColumnDirection(item.Box->Parent().Style().FlexDirection())
          || item.Asked.Edges != asked.Edges || item.Asked.EdgesInArea != asked.EdgesInArea)
      {
        return false;
      }
      // Its content doesn't give it its basis, and it's wider than that would have it at least.
      const auto &basis = style.FlexBasis();
      const auto preferred = basis.TryPreferredSize();
      const auto isGiven = basis.IsAuto()
                             ? style.LogicalWidth().TryFixed().has_value()
                             : preferred && (preferred->TryFixed() || preferred->IsPercentOrCalculated());
      return isGiven && item.Width > item.Asked.Widths.Minimum && item.Width > asked.Widths.Minimum;
    }
  }

  namespace
  {
    KRYS_NODISCARD bool IsIn(const Box &box, const Box &container) noexcept
    {
      const auto *around = &box;
      while (around != &container && !Is<InitialContainingBlock>(*around))
      {
        around = &around->Parent();
      }
      return around == &container;
    }

    /// @brief Whether laying out @p container by itself places all that's in @p fragment, which is in it or
    /// is its own. What's placed by something around it, and what's in SVG, are only once the page is laid
    /// out.
    KRYS_NODISCARD bool IsPlacedWithin(const BoxFragment &fragment, const Box &container) noexcept
    {
      if (fragment.SVG)
      {
        return false;
      }
      return fragment.HoldsOnlyFlow
             || std::ranges::all_of(
               fragment.Children.Items(),
               [&](const BoxFragment &child)
               {
                 const auto &box = *child.GeneratingBox;
                 return !box.IsStickyPositioned() && !css::IsAnchorPositioned(box.Style())
                        && (!box.IsOutOfFlowPositioned() || IsIn(box.OutOfFlowContainingBlock(), container))
                        && IsPlacedWithin(child, container);
               });
    }
  }

  namespace
  {
    /// @brief Finds how far @p fragment, in a containing block so wide, reaches, if something in it has been
    /// updated in place since that was, as with those in it that have.
    void SettleUnder(const BoxLayout &layout, BoxFragment &fragment, LayoutUnit containingBlockWidth) noexcept
    {
      if (fragment.HasPaintedBounds)
      {
        return;
      }
      for (auto &child : fragment.Children)
      {
        const auto *item = child.HasPaintedBounds || !child.GeneratingBox->IsGridItem()
                             ? nullptr
                             : Downcast<ElementBox>(*child.GeneratingBox).ExistingCachedLayout();
        SettleUnder(layout, child,
                    item && item->PlaceInRow ? item->PlaceInRow->Area.Width()
                                             : fragment.ContentBoxRect.Width());
      }
      fragment.ScrollableOverflow = layout.ScrollableOverflowAfterMove(
        Downcast<ElementBox>(*fragment.GeneratingBox), fragment, containingBlockWidth);
    }

    /// @brief Containers, and where each is in the root.
    using PlacedContainers = SmallList<Pair<BoxFragment *, LayoutPoint>, 4>;

    /// @brief Lists those in and under @p fragment, which is at @p location, with children that have grown.
    void ListGrownContainers(BoxFragment &fragment, LayoutPoint location, const UpdatedBlocks &blocks,
                             PlacedContainers &containers) noexcept
    {
      if (fragment.HasPaintedBounds)
      {
        return;
      }
      if (blocks.Growths.contains(&fragment))
      {
        containers.emplace_back(&fragment, location);
      }
      for (auto &child : fragment.Children)
      {
        ListGrownContainers(child, location + ToLayoutSize(child.BorderBoxRect.Location()), blocks,
                            containers);
      }
    }

    /// @brief Moves each child of @p container by how much those before it have grown, of @p growths, which
    /// are in their order. What's positioned stays where it is.
    void MoveAfterGrowths(BoxFragment &container, Span<const UpdatedBlocks::Growth> growths) noexcept
    {
      auto growth = growths.begin();
      auto offset = 0_lu;
      for (size_t index = growth->Index; index < container.Children.size(); ++index)
      {
        auto &child = container.Children[index];
        if (offset && !child.GeneratingBox->IsOutOfFlowPositioned())
        {
          child.BorderBoxRect.Move(0_lu, offset);
        }
        for (; growth != growths.end() && growth->Index == index; ++growth)
        {
          offset += growth->Height;
        }
      }
    }

    /// @brief Whether what @p fragment, in @p around, or what may move with it paints isn't known, as
    /// something in it has been updated. What comes before it stays, but for the rest of a row of items.
    KRYS_NODISCARD bool NeedsSettled(const UpdatedBlocks &blocks, Span<BoxFragment *const> around,
                                     const BoxFragment &fragment, bool isItem) noexcept
    {
      if (blocks.LastUnsettled.empty())
      {
        return false;
      }
      if (!fragment.HasPaintedBounds)
      {
        return true;
      }
      const auto *changed = &fragment;
      for (const auto *container : around | std::views::reverse)
      {
        const auto last = blocks.LastUnsettled.find(container);
        if (last != blocks.LastUnsettled.end()
            && (isItem || last->second > static_cast<size_t>(changed - container->Children.data())))
        {
          return true;
        }
        changed = container;
        isItem = false;
      }
      return false;
    }
  }

  namespace
  {
    /// @brief The margins that collapse with those above @p box, or below it if @p isAfter, as far as the
    /// styles of it and what's first or last in it say: to compare, as what's in it may come to others.
    KRYS_NODISCARD AdjoiningMargins MarginsFromStyles(const ElementBox &box, LayoutUnit width,
                                                      bool isAfter) noexcept
    {
      auto margins = AdjoiningMargins {};
      for (const auto *block = &box; block;)
      {
        const auto edges = ResolveBlockLayoutBoxEdges(*block, width);
        margins.Add(isAfter ? edges.Margin.Bottom : edges.Margin.Top);
        if ((isAfter ? edges.Border.Bottom || edges.Padding.Bottom || !block->Style().LogicalHeight().IsAuto()
                     : edges.Border.Top || edges.Padding.Top)
            || IsBlockFormattingContextRoot(*block))
        {
          break;
        }
        const auto *child = isAfter ? block->LastChild() : block->FirstChild();
        while (child && (child->IsOutOfFlowPositioned() || child->IsFloatingPositioned()))
        {
          child = isAfter ? child->PreviousSibling() : child->NextSibling();
        }
        block = child && child->IsBlockLevelBox() ? DynamicDowncast<ElementBox>(*child) : nullptr;
      }
      return margins;
    }
  }

  bool UpdateBlockInPlace(BoxTree &tree, BoxFragment &root, Element &element, LayoutSize viewportSize,
                          UpdatedBlocks &blocks, InPlaceChange *change, Element **changedIn) noexcept
  {
    const auto *box = DynamicDowncast<ElementBox>(tree.BoxOf(element));
    const auto *lastBlock = box ? tree.LastBlockOf(*box) : nullptr;
    if (!lastBlock || tree.GetDocument().InQuirksMode() || lastBlock->CollapsesThrough)
    {
      return false;
    }
    // It may be forgotten with what's in it.
    const auto last = *lastBlock;
    auto &fragment = *last.Fragment;
    const auto [around, firstGrowing, isSettled] = FragmentsAround(tree, root, *box);
    if (around.empty() || !IsPlacedWithin(fragment, *box) || painting::IsLayerFragment(fragment))
    {
      return false;
    }
    auto placedBoxes = PlacedBoxes {};
    const auto mayChangeHeight = placedBoxes.Find(around, box->IsGridItem() || box->IsFlexItem())
                                 && (!firstGrowing || (isSettled && placedBoxes.IsEmpty()));
    auto &siblings = around.back()->Children;
    if (&fragment < siblings.data() || &fragment >= siblings.data() + siblings.size())
    {
      return false;
    }
    const auto isItem = box->IsGridItem() || box->IsFlexItem();
    const auto place = isItem ? box->ExistingCachedLayout()->PlaceInRow : null;
    if (isItem && !place)
    {
      return false;
    }
    // What stays where it is in what moves is put back there as it does.
    const auto movesLater = placedBoxes.IsEmpty();
    // This needs all the boxes where they are: some are taken out for the replacement.
    if ((!movesLater && !blocks.Growths.empty()) || NeedsSettled(blocks, around, fragment, isItem))
    {
      SettleUpdatedBlocks(tree, root, blocks);
      placedBoxes = {};
      (void)placedBoxes.Find(around, isItem);
    }
    const auto isRow = last.Row != nullptr;
    auto layout = CreateUnique<BoxLayout>(tree, tree.Root(), LayoutState::Type::Secondary);
    // This may not be done.
    layout->ShareLastFragments();
    layout->UseInlineContentOfBoxes();
    if (changedIn && isRow)
    {
      *changedIn = nullptr;
    }
    // What's asked of what it has now comes before anything is moved out of that.
    const auto askedByCells = isRow ? BoxLayout::AskedByCells(*box) : null;
    if (isRow && !askedByCells)
    {
      return false;
    }
    const auto asked =
      place ? Maybe<BoxLayout::ItemAsks>(layout->AskedOfColumns(*box, place->Area.Width(), viewportSize))
            : null;

    SmallList<ItemAround, 4> itemsAround;
    for (size_t index = 1; index < around.size(); ++index)
    {
      const auto &item = Downcast<ElementBox>(*around[index]->GeneratingBox);
      if (!item.IsGridItem() && !item.IsFlexItem())
      {
        continue;
      }
      const auto *cachedItem = item.ExistingCachedLayout();
      const auto itemPlace = cachedItem ? cachedItem->PlaceInRow : null;
      auto areaWidth = around[index - 1]->ContentBoxRect.Width();
      if (item.IsGridItem())
      {
        if (!itemPlace)
        {
          return false;
        }
        areaWidth = itemPlace->Area.Width();
      }
      itemsAround.push_back({&item, areaWidth, around[index]->BorderBoxRect.Width(), itemPlace,
                             layout->AskedOfColumns(item, areaWidth, viewportSize)});
    }
    const auto marginsOf = [&](const ElementBox &block)
    {
      return Pair {MarginsFromStyles(block, last.ContainingBlockWidth, false),
                   MarginsFromStyles(block, last.ContainingBlockWidth, true)};
    };
    const auto lastMargins = isRow || place ? null : Maybe(marginsOf(*box));
    // Only what's changed is made again. A table's row is laid out with all of its cells.
    auto *changedElement = changedIn && *changedIn && !isRow ? *changedIn : &element;
    const auto *changedBox =
      changedElement == &element ? box : DynamicDowncast<ElementBox>(tree.BoxOf(*changedElement));
    auto replacement = changedBox ? tree.CreateReplacement(*changedElement) : null;
    auto *madeBox = replacement ? DynamicDowncast<ElementBox>(replacement->NewBox.get()) : nullptr;
    const auto isMadeAlike =
      madeBox
      && (changedBox != box || !isRow ? madeBox->IsBlockLevelBox() && madeBox->IsInFlow()
                                      : madeBox->Style().Display() == css::computed::Display::TableRow)
      && (changedBox == box || (changedBox->IsBlockLevelBox() && changedBox->IsInFlow()));
    if (changedIn)
    {
      // What it's in may be, if it can't be by itself.
      *changedIn = isMadeAlike && !isRow ? changedElement : nullptr;
    }
    if (!isMadeAlike)
    {
      return false;
    }
    const auto isWithin = changedBox != box;
    auto *newBox = isWithin ? const_cast<ElementBox *>(box) : madeBox;

    if (place
        && (!IsPlacedAlike(newBox->Style(), box->Style())
            || (box->IsFlexItem()
                && !IsAcrossAlikeInFlex(box->Parent().Style(), newBox->Style(), box->Style()))))
    {
      return false;
    }

    // Where each of the fragments around it is in the root.
    SmallList<LayoutPoint, 16> locations;
    for (const auto *ancestor : around)
    {
      auto &location = locations.emplace_back();
      if (locations.size() > 1)
      {
        location = locations[locations.size() - 2];
        location.MoveBy(ancestor->BorderBoxRect.Location());
      }
    }
    auto keepsLayers = !fragment.HoldsLayers;
    auto moved = MovedArea {};
    moved.Add(fragment, locations.back());
    // The rest of its row, whose fragments are taken if it's laid out again.
    auto lastRow = MovedArea {};
    if (place)
    {
      for (const auto &sibling : siblings)
      {
        const auto *cachedSibling = Downcast<ElementBox>(*sibling.GeneratingBox).ExistingCachedLayout();
        if (&sibling != &fragment && cachedSibling && cachedSibling->PlaceInRow
            && cachedSibling->PlaceInRow->Row == place->Row)
        {
          lastRow.Add(sibling, locations.back());
        }
      }
    }
    // What's kept of what it's in came from it.
    SmallList<Pair<const ElementBox *, UniquePtr<CachedLayout>>, 4> cachedWithin;
    const auto *lastOfChanged = isWithin ? tree.LastBlockOf(*changedBox) : &last;
    const auto *lastFragment = lastOfChanged ? lastOfChanged->Fragment : nullptr;
    if (isWithin)
    {
      for (const auto *within = &changedBox->Parent();; within = &within->Parent())
      {
        cachedWithin.emplace_back(within, within->ReplaceCachedLayout(nullptr));
        if (within == box)
        {
          break;
        }
      }
    }
    auto old = tree.Replace(*changedBox, *replacement);
    tree.ForgetOtherBlocks(*newBox);
    if (const auto *oldBox = DynamicDowncast<ElementBox>(old.get()); oldBox && lastFragment && !isRow)
    {
      layout->KeepLinesOf(*oldBox, *lastFragment, *madeBox);
    }
    // What's kept on those around it came from it too.
    SmallList<UniquePtr<CachedLayout>, 16> cachedAround;
    for (const auto *ancestor : around)
    {
      cachedAround.push_back(Downcast<ElementBox>(*ancestor->GeneratingBox).ReplaceCachedLayout(nullptr));
    }
    auto asksTheSame = true;
    for (const auto &item : itemsAround)
    {
      item.Box->EnsureCachedLayout().PlaceInRow = item.Place;
      asksTheSame =
        asksTheSame && KeepsItsWidth(item, layout->AskedOfColumns(*item.Box, item.AreaWidth, viewportSize));
    }
    // With other margins it would only be found out once it's all laid out.
    const auto margins = lastMargins ? Maybe(marginsOf(*newBox)) : null;
    const auto hasSameMargins =
      !lastMargins
      || (AreSame(lastMargins->first, margins->first) && AreSame(lastMargins->second, margins->second));
    auto newFragment = Maybe<BoxFragment> {};
    auto itemRow = Maybe<BoxLayout::RowLayout> {};
    if (!asksTheSame || !hasSameMargins)
    {
      // What's around it may be of other widths now, or in other places.
    }
    else if (isRow)
    {
      newFragment = layout->LayOutTableRowAlone(*newBox, last, *askedByCells, fragment, viewportSize);
    }
    else if (place)
    {
      if (*asked == layout->AskedOfColumns(*newBox, place->Area.Width(), viewportSize))
      {
        itemRow =
          layout->LayOutRowAlone(*newBox, *place, *around.back(), fragment, viewportSize, mayChangeHeight);
      }
      if (itemRow)
      {
        newFragment = krys::move(itemRow->Items.front().second);
      }
    }
    else if (auto laidOut =
               layout->LayOutAlone(*newBox, last.ContainingBlockWidth, viewportSize, last.HasFloatsAbove);
             laidOut && !laidOut->CollapsesThrough && laidOut->Margin == last.Margin
             && AreSame(laidOut->TopMargins, last.TopMargins)
             && AreSame(laidOut->BottomMargins, last.BottomMargins))
    {
      newFragment = krys::move(laidOut->Fragment);
    }
    if (newFragment)
    {
      painting::RecordPaintedBounds(*newFragment);
    }
    if (!newFragment || !IsPlacedWithin(*newFragment, *newBox) || painting::IsLayerFragment(*newFragment)
        || (!mayChangeHeight && !itemRow
            && newFragment->BorderBoxRect.Height() != fragment.BorderBoxRect.Height()))
    {
      // It decides more than its height. The new one goes with the layout that has it.
      const auto sharedBlocks = layout->TakeSharedLastBlocks();
      layout = nullptr;
      newFragment = null;
      // What was kept as it was tried goes before the boxes that it has fragments of.
      for (auto &[within, cachedOfIt] : cachedWithin)
      {
        (void)within->ReplaceCachedLayout(krys::move(cachedOfIt));
      }
      for (size_t index = 0; index < around.size(); ++index)
      {
        (void)Downcast<ElementBox>(*around[index]->GeneratingBox)
          .ReplaceCachedLayout(krys::move(cachedAround[index]));
      }
      tree.UndoReplace(*madeBox, krys::move(old), *replacement);
      // What was taken is as it was again.
      for (const auto &[shared, block] : sharedBlocks)
      {
        if (auto *cached = shared->ExistingCachedLayout())
        {
          cached->LastBlock = block;
          cached->ThisBlock = null;
          cached->IsTaken = false;
        }
      }
      return false;
    }

    const auto growth = itemRow ? itemRow->Height - place->Area.Height()
                                : newFragment->BorderBoxRect.Height() - fragment.BorderBoxRect.Height();
    if (!itemRow)
    {
      newFragment->BorderBoxRect.SetLocation(fragment.BorderBoxRect.Location());
    }
    fragment = krys::move(*newFragment);
    keepsLayers = keepsLayers && !growth && !fragment.HoldsLayers;
    moved.Add(fragment, locations.back());
    const auto changedTop =
      locations.back().Y()
      + (place ? around.back()->ContentBoxRect.Y() + place->Area.Y() : fragment.BorderBoxRect.Y());
    // Only the page has what's in the items now, as after a layout of it all: the next update may take that.
    BoxLayout::ReleaseCachedContent(fragment);
    tree.ListReplacement(*old, *madeBox, fragment, *replacement);
    // Those have fragments of its boxes, but each is still a block that may be updated.
    for (size_t index = 1; index < around.size(); ++index)
    {
      const auto &updated = Downcast<ElementBox>(*around[index]->GeneratingBox);
      const auto *cachedOfIt = cachedAround[index].get();
      if (!cachedOfIt)
      {
        continue;
      }
      const auto *block = cachedOfIt->LastBlock ? &*cachedOfIt->LastBlock : cachedOfIt->UpdatedBlock.get();
      if (block && !block->Row)
      {
        updated.EnsureCachedLayout().UpdatedBlock = CreateUnique<CachedBlock>(*block);
      }
    }
    cachedAround.clear();
    cachedWithin.clear();
    old = nullptr;
    if (itemRow)
    {
      if (itemRow->Items.size() > 1)
      {
        moved.Add(lastRow);
      }
      for (auto &[changedFragment, laidOut] : itemRow->Items | std::views::drop(1))
      {
        keepsLayers = keepsLayers && !changedFragment->HoldsLayers;
        *changedFragment = krys::move(laidOut);
        painting::RecordPaintedBounds(*changedFragment);
        keepsLayers = keepsLayers && !changedFragment->HoldsLayers;
        moved.Add(*changedFragment, locations.back());
        BoxLayout::ReleaseCachedContent(*changedFragment);
        tree.KeepUpdatedFragment(*changedFragment);
      }
      if (growth)
      {
        MoveRowsAfter(*around.back(), place->Row, growth);
        for (const auto &child : around.back()->Children)
        {
          const auto *cachedChild = Downcast<ElementBox>(*child.GeneratingBox).ExistingCachedLayout();
          if (cachedChild && cachedChild->PlaceInRow && cachedChild->PlaceInRow->Row > place->Row)
          {
            moved.Add(child, locations.back());
            moved.Add(child, locations.back(), growth);
          }
        }
      }
    }

    const auto *changed = &fragment;
    for (size_t index = around.size(); index--;)
    {
      auto &grown = *around[index];
      const auto &grownBox = Downcast<ElementBox>(*grown.GeneratingBox);
      const auto grows = growth && index >= firstGrowing;
      if (grows || (growth && index + 1 == firstGrowing))
      {
        // Those of a grid or flex container are in no such order, and have been moved.
        const auto isMoved = itemRow && index + 1 == around.size();
        if (!isMoved && movesLater)
        {
          blocks.Growths[&grown].push_back({static_cast<size_t>(changed - grown.Children.data()), growth});
        }
        auto *end = grown.Children.data() + grown.Children.size();
        for (auto *after = isMoved || movesLater ? end : const_cast<BoxFragment *>(changed) + 1; after != end;
             ++after)
        {
          if (after->GeneratingBox->IsOutOfFlowPositioned())
          {
            // They stay where they are.
            continue;
          }
          after->BorderBoxRect.Move(0_lu, growth);
          moved.Add(*after, locations[index]);
          moved.Add(*after, locations[index], growth);
        }
        if (index && grows)
        {
          grown.BorderBoxRect.SetHeight(grown.BorderBoxRect.Height() + growth);
          // A row group's fragment has no content box.
          if (!grownBox.IsInternalTableBox())
          {
            grown.ContentBoxRect.SetHeight(grown.ContentBoxRect.Height() + growth);
          }
          // A table with captions, and a row group.
          if (grown.HasRareData())
          {
            auto &rare = grown.EnsureRareData();
            for (auto *rect : {&rare.DecorationRect, &rare.CellsBackgroundRect})
            {
              if (*rect)
              {
                (*rect)->SetHeight((*rect)->Height() + growth);
              }
            }
          }
        }
      }
      if (grows && index)
      {
        moved.AddGrown(grown, locations[index], changedTop, growth);
      }
      changed = &grown;
    }
    if (growth)
    {
      placedBoxes.Restore(root, growth);
    }
    // How far they reach, and paint, is up to SettleUpdatedBlocks.
    for (size_t index = 0; index < around.size(); ++index)
    {
      around[index]->HasPaintedBounds = false;
      if (index)
      {
        const auto childIndex = static_cast<size_t>(around[index] - around[index - 1]->Children.data());
        auto &lastUnsettled = blocks.LastUnsettled[around[index - 1]];
        lastUnsettled = std::max(lastUnsettled, childIndex);
      }
    }
    if (change)
    {
      *change = moved.ChangeIn(*changedElement);
      change->KeepsLayers = keepsLayers;
    }
    return true;
  }

  void SettleUpdatedBlocks(const BoxTree &tree, BoxFragment &root, UpdatedBlocks &blocks) noexcept
  {
    if (root.HasPaintedBounds)
    {
      return;
    }
    blocks.LastUnsettled.clear();
    auto moved = MovedArea {};
    const auto addMoved = [&](const PlacedContainers &containers)
    {
      for (const auto &[container, location] : containers)
      {
        for (size_t index = blocks.Growths.find(container)->second.front().Index + 1;
             index < container->Children.size(); ++index)
        {
          if (!container->Children[index].GeneratingBox->IsOutOfFlowPositioned())
          {
            moved.Add(container->Children[index], location);
          }
        }
      }
    };
    const auto findContainers = [&]
    {
      auto containers = PlacedContainers {};
      if (!blocks.Growths.empty())
      {
        ListGrownContainers(root, {}, blocks, containers);
      }
      return containers;
    };
    for (auto &[container, growths] : blocks.Growths)
    {
      std::ranges::sort(growths, {}, &UpdatedBlocks::Growth::Index);
    }
    addMoved(findContainers());
    for (const auto &[container, growths] : blocks.Growths)
    {
      MoveAfterGrowths(*container, growths);
    }
    const auto layout = CreateUnique<BoxLayout>(tree, tree.Root(), LayoutState::Type::Secondary);
    SettleUnder(*layout, root, 0_lu);
    // Those with something that has changed in them are only found until their bounds are.
    const auto containers = findContainers();
    painting::RecordPaintedBounds(root);
    if (containers.empty())
    {
      return;
    }
    addMoved(containers);
    blocks.Growths.clear();
    auto change = moved.Change();
    if (blocks.Moved)
    {
      change.Layers.insert(change.Layers.end(), blocks.Moved->Layers.begin(), blocks.Moved->Layers.end());
      if (change.Area && blocks.Moved->Area)
      {
        change.Area->Unite(*blocks.Moved->Area);
      }
      else
      {
        change.Area = null;
      }
    }
    blocks.Moved = krys::move(change);
  }

  bool KeepsScrollbars(const BoxFragment &root, LayoutRect before, LayoutSize viewportSize,
                       float pageScale) noexcept
  {
    auto after = root.ScrollableOverflow;
    if (before == after)
    {
      return true;
    }
    before.Scale(pageScale);
    after.Scale(pageScale);
    const auto visible = SnappedRectI(LayoutRect({}, root.BorderBoxRect.Size())).Size();
    const auto full = SnappedRectI(LayoutRect({}, viewportSize)).Size();
    const auto sizeBefore = SnappedRectI(before).Size();
    const auto sizeAfter = SnappedRectI(after).Size();
    if (root.HasHorizontalScrollbar && root.HasVerticalScrollbar)
    {
      return sizeAfter.Width() > visible.Width() && sizeAfter.Height() > full.Height();
    }
    return !root.HasHorizontalScrollbar && sizeBefore.Width() <= visible.Width()
           && sizeAfter.Width() <= visible.Width()
           && (sizeBefore.Height() > full.Height()) == (sizeAfter.Height() > full.Height());
  }
}
