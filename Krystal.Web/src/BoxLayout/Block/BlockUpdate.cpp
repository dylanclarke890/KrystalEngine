#include "Krystal.Web/BoxLayout/Block/BlockUpdate.hpp"
#include "Krystal.Web/BoxLayout/Block/BoxQueries.hpp"
#include "Krystal.Web/BoxLayout/Block/KeptLayout.hpp"
#include "Krystal.Web/BoxLayout/BoxLayout.hpp"
#include "Krystal.Web/BoxLayout/FormControls/FileInputLayout.hpp"
#include "Krystal.Web/BoxLayout/FormControls/ListBoxLayout.hpp"
#include "Krystal.Web/BoxLayout/FormControls/MenuListLayout.hpp"
#include "Krystal.Web/BoxLayout/FormControls/TextControlLayout.hpp"
#include "Krystal.Web/BoxLayout/Fragments/GridFragment.hpp"
#include "Krystal.Web/BoxLayout/Tree/BoxTree.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutBoxInlines.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutElementBox.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutInitialContainingBlock.hpp"
#include "Krystal.Web/CSS/Multicol/Computed/MulticolQueries.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/Painting/Boxes/FragmentBounds.hpp"
#include "Krystal.Web/Painting/Layers/LayerQueries.hpp"

#include <algorithm>
#include <cstddef>
#include <ranges>

namespace krys::web::layout
{
  namespace
  {
    /// @brief How many boxes there may be in one that's made again, before it's better to take those that
    /// haven't changed.
    constexpr size_t MaxRemadeBoxes = 200;

    KRYS_NODISCARD size_t CountBoxes(const Box &box, size_t count = 0) noexcept
    {
      ++count;
      const auto *element = DynamicDowncast<ElementBox>(box);
      for (const auto *child = element ? element->FirstChild() : nullptr; child && count <= MaxRemadeBoxes;
           child = child->NextSibling())
      {
        count = CountBoxes(*child, count);
      }
      return count;
    }

    /// @brief Whether @p box is a block that only stacks the blocks in it, and is as high as they come to.
    KRYS_NODISCARD bool IsAsHighAsItsBlocks(const BoxTree &tree, const ElementBox &box) noexcept
    {
      const auto &style = box.Style();
      const auto display = style.Display();
      const auto writingMode = style.GetWritingMode();
      const auto *element = tree.GeneratingElement(box);
      return element
             && (display == css::computed::Display::Block || display == css::computed::Display::FlowRoot)
             && box.IsBlockLevelBox() && box.IsInFlow() && !box.IsReplacedBox() && !box.IsMathBox()
             && !box.IsFieldset() && !box.IsImplicitFlexBox() && !box.IsScrollContainer()
             && writingMode.IsHorizontal() && !writingMode.IsBlockFlipped() && style.LogicalHeight().IsAuto()
             && style.LogicalMinHeight().IsAuto() && style.LogicalMaxHeight().IsNone()
             && !style.AspectRatio().HasRatio() && style.AlignContent().IsNormal()
             && style.MarginTrim().IsNone() && style.BlockStepSize().IsNone()
             && style.TextBoxTrim() == css::computed::TextBoxTrim::None && !box.IsSizeContainmentBox()
             && !css::computed::SpecifiesColumns(style) && !TextControlOf(element) && !ListBoxOf(element)
             && !MenuListOf(element) && !FileInputOf(element);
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

    /// @brief Whether @p box is a grid or flex container that's as high as its rows or lines come to.
    KRYS_NODISCARD bool IsAsHighAsItsLines(const BoxTree &tree, const ElementBox &box) noexcept
    {
      const auto &style = box.Style();
      const auto *element = tree.GeneratingElement(box);
      return element
             && (style.Display() == css::computed::Display::Grid
                 || style.Display() == css::computed::Display::Flex)
             && box.IsInFlow() && !box.IsImplicitFlexBox() && !TextControlOf(element) && !ListBoxOf(element)
             && !MenuListOf(element) && !FileInputOf(element) && !box.IsReplacedBox() && !box.IsMathBox()
             && !box.IsFieldset() && !box.IsScrollContainer() && style.LogicalHeight().IsAuto()
             && style.LogicalMinHeight().IsAuto() && style.LogicalMaxHeight().IsNone()
             && !style.AspectRatio().HasRatio() && style.BlockStepSize().IsNone()
             && !box.IsSizeContainmentBox();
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
        auto &place = Downcast<ElementBox>(*child.GeneratingBox).EnsureKeptLayout().PlaceInRow;
        if (place && place->Row > row)
        {
          child.BorderBoxRect.Move(0_lu, growth);
          place->Area.Move(0_lu, growth);
        }
      }
      if (!container.Grid)
      {
        return;
      }
      auto tracks = AdoptRef(*new GridFragment);
      tracks->Columns = container.Grid->Columns;
      tracks->Rows = container.Grid->Rows;
      tracks->Rows.TrackSizes[row] += growth;
      container.Grid = krys::move(tracks);
    }

    /// @brief The fragments from @p root to that of the box around @p box, each in the last, if all of them
    /// but @p root are blocks as high as what's in them, and nothing is placed in them by their height.
    KRYS_NODISCARD List<BoxFragment *> FragmentsAround(const BoxTree &tree, BoxFragment &root,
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
        if (!IsAsHighAsItsLines(tree, *ancestor))
        {
          return {};
        }
        boxes.push_back(ancestor);
        ancestor = &ancestor->Parent();
      }
      for (; !Is<InitialContainingBlock>(*ancestor); ancestor = &ancestor->Parent())
      {
        if (!IsAsHighAsItsBlocks(tree, *ancestor))
        {
          return {};
        }
        boxes.push_back(ancestor);
      }
      // What's in a `<foreignObject>` has an initial containing block of its own, and the boxes of the top
      // layer are the root element's siblings.
      if (ancestor != &tree.Root() || root.Children.size() != 1 || root.ContainsOutOfFlow)
      {
        return {};
      }
      List<BoxFragment *> fragments {&root};
      for (const auto *around : boxes | std::views::reverse)
      {
        auto &children = fragments.back()->Children;
        auto found = std::ranges::find(children, around,
                                       [](const BoxFragment &child) { return child.GeneratingBox.get(); });
        if (found == children.end() || !found->Lines.empty() || found->ContainsOutOfFlow
            || !found->IsFirstForBox || !found->IsLastForBox)
        {
          return {};
        }
        fragments.push_back(&*found);
      }
      return fragments;
    }

    /// @brief Whether the viewport, @p viewportSize in size, has the same scrollbars for a document that
    /// overflows it by @p after as for @p before, which @p root has.
    KRYS_NODISCARD bool KeepsScrollbars(const BoxFragment &root, LayoutRect before, LayoutRect after,
                                        LayoutSize viewportSize, float pageScale) noexcept
    {
      before.Scale(pageScale);
      after.Scale(pageScale);
      const auto visible = SnappedRectI(LayoutRect({}, root.BorderBoxRect.Size())).Size();
      const auto full = SnappedRectI(LayoutRect({}, viewportSize)).Size();
      const auto sizeBefore = SnappedRectI(before).Size();
      const auto sizeAfter = SnappedRectI(after).Size();
      return !root.HasHorizontalScrollbar && sizeBefore.Width() <= visible.Width()
             && sizeAfter.Width() <= visible.Width()
             && (sizeBefore.Height() > full.Height()) == (sizeAfter.Height() > full.Height());
    }

    KRYS_NODISCARD bool AreSame(const AdjoiningMargins &margins, const AdjoiningMargins &others) noexcept
    {
      return margins.Positive == others.Positive && margins.Negative == others.Negative;
    }
  }

  InPlaceUpdate UpdateBlockInPlace(BoxTree &tree, BoxFragment &root, Element &element,
                                   LayoutSize viewportSize, float pageScale) noexcept
  {
    const auto *box = DynamicDowncast<ElementBox>(tree.BoxOf(element));
    const auto *kept = box ? tree.KeptBlockOf(*box) : nullptr;
    if (!kept || tree.GetDocument().InQuirksMode() || kept->LastBlock->CollapsesThrough
        || CountBoxes(*box) > MaxRemadeBoxes)
    {
      return InPlaceUpdate::NotDone;
    }
    auto &fragment = *kept->LastBlock->Fragment;
    auto around = FragmentsAround(tree, root, *box);
    // What SVG's effects are drawn on is listed apart, and layers may be anywhere.
    if (around.empty() || !fragment.HoldsOnlyFlow || fragment.SVG || painting::IsLayerFragment(fragment))
    {
      return InPlaceUpdate::NotDone;
    }
    auto &siblings = around.back()->Children;
    if (&fragment < siblings.data() || &fragment >= siblings.data() + siblings.size())
    {
      return InPlaceUpdate::NotDone;
    }
    const auto isItem = box->IsGridItem() || box->IsFlexItem();
    const auto place = isItem ? kept->PlaceInRow : null;
    if (isItem && !place)
    {
      return InPlaceUpdate::NotDone;
    }
    auto replacement = tree.CreateReplacement(element);
    auto *newBox = replacement ? DynamicDowncast<ElementBox>(replacement->NewBox.get()) : nullptr;
    const auto isRow = kept->LastBlock->Row.has_value();
    if (!newBox
        || (isRow ? newBox->Style().Display() != css::computed::Display::TableRow
                  : !newBox->IsBlockLevelBox() || !newBox->IsInFlow()))
    {
      return InPlaceUpdate::NotDone;
    }

    if (place
        && (!IsPlacedAlike(newBox->Style(), box->Style())
            || (box->IsFlexItem()
                && !IsAcrossAlikeInFlex(box->Parent().Style(), newBox->Style(), box->Style()))))
    {
      return InPlaceUpdate::NotDone;
    }

    auto layout = CreateUnique<BoxLayout>(tree, tree.Root(), LayoutState::Type::Secondary);
    const auto asked =
      place ? Maybe<BoxLayout::ItemAsks>(layout->AskedOfColumns(*box, place->Area.Width(), viewportSize))
            : null;
    auto old = tree.Replace(*box, *replacement);
    const auto &last = *kept->LastBlock;
    auto newFragment = Maybe<BoxFragment> {};
    auto itemRow = Maybe<BoxLayout::RowLayout> {};
    if (isRow)
    {
      newFragment = layout->LayOutTableRowAlone(*newBox, *box, fragment, viewportSize);
    }
    else if (place)
    {
      if (*asked == layout->AskedOfColumns(*newBox, place->Area.Width(), viewportSize))
      {
        itemRow = layout->LayOutRowAlone(*newBox, *place, *around.back(), fragment, viewportSize);
      }
      if (itemRow)
      {
        newFragment = krys::move(itemRow->Items.front().second);
      }
    }
    else if (auto laidOut = layout->LayOutAlone(*newBox, last.ContainingBlockWidth, viewportSize);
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
    if (!newFragment || !newFragment->HoldsOnlyFlow || newFragment->SVG
        || painting::IsLayerFragment(*newFragment))
    {
      // It decides more than its height. The new one goes with the layout that has it.
      layout = nullptr;
      newFragment = null;
      tree.UndoReplace(*newBox, krys::move(old));
      return InPlaceUpdate::NotDone;
    }

    const auto growth = itemRow ? itemRow->Height - place->Area.Height()
                                : newFragment->BorderBoxRect.Height() - fragment.BorderBoxRect.Height();
    if (!itemRow)
    {
      newFragment->BorderBoxRect.SetLocation(fragment.BorderBoxRect.Location());
    }
    fragment = krys::move(*newFragment);
    tree.ListReplacement(*old, *newBox, fragment, *replacement);
    old = nullptr;
    if (itemRow)
    {
      for (auto &[changedFragment, laidOut] : itemRow->Items | std::views::drop(1))
      {
        *changedFragment = krys::move(laidOut);
        tree.KeepUpdatedFragment(*changedFragment);
      }
      if (growth)
      {
        MoveRowsAfter(*around.back(), place->Row, growth);
      }
    }

    const auto overflowBefore = root.ScrollableOverflow;
    const auto *changed = &fragment;
    for (size_t index = around.size(); index--;)
    {
      auto &grown = *around[index];
      const auto &grownBox = Downcast<ElementBox>(*grown.GeneratingBox);
      if (growth)
      {
        // Those of a grid or flex container are in no such order, and have been moved.
        const auto isMoved = itemRow && index + 1 == around.size();
        auto *end = grown.Children.data() + grown.Children.size();
        for (auto *after = isMoved ? end : const_cast<BoxFragment *>(changed) + 1; after != end; ++after)
        {
          after->BorderBoxRect.Move(0_lu, growth);
        }
        if (index)
        {
          grown.BorderBoxRect.SetHeight(grown.BorderBoxRect.Height() + growth);
          // A row group's fragment has no content box.
          if (!grownBox.IsInternalTableBox())
          {
            grown.ContentBoxRect.SetHeight(grown.ContentBoxRect.Height() + growth);
          }
          // A table with captions, and a row group.
          for (auto *rect : {&grown.DecorationRect, &grown.CellsBackgroundRect})
          {
            if (*rect)
            {
              (*rect)->SetHeight((*rect)->Height() + growth);
            }
          }
        }
      }
      const auto containingBlockWidth = index ? around[index - 1]->ContentBoxRect.Width() : 0_lu;
      grown.ScrollableOverflow = layout->ScrollableOverflowAfterMove(grownBox, grown, containingBlockWidth);
      grown.HasPaintedBounds = false;
      if (auto *keptAround = grownBox.ExistingKeptLayout())
      {
        // It's as it was but for what's in it, which the next layout finds how it comes out with.
        keptAround->LastBlock = null;
      }
      changed = &grown;
    }
    return KeepsScrollbars(root, overflowBefore, root.ScrollableOverflow, viewportSize, pageScale)
             ? InPlaceUpdate::Done
             : InPlaceUpdate::NeedsLayout;
  }
}
