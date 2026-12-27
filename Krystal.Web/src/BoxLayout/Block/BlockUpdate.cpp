#include "Krystal.Web/BoxLayout/Block/BlockUpdate.hpp"
#include "Krystal.Web/BoxLayout/Block/BoxQueries.hpp"
#include "Krystal.Web/BoxLayout/Block/KeptLayout.hpp"
#include "Krystal.Web/BoxLayout/BoxLayout.hpp"
#include "Krystal.Web/BoxLayout/FormControls/FileInputLayout.hpp"
#include "Krystal.Web/BoxLayout/FormControls/ListBoxLayout.hpp"
#include "Krystal.Web/BoxLayout/FormControls/MenuListLayout.hpp"
#include "Krystal.Web/BoxLayout/FormControls/TextControlLayout.hpp"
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

    /// @brief The fragments from @p root to that of the box around @p box, each in the last, if all of them
    /// but @p root are blocks as high as what's in them, and nothing is placed in them by their height.
    KRYS_NODISCARD List<BoxFragment *> FragmentsAround(const BoxTree &tree, BoxFragment &root,
                                                       const ElementBox &box) noexcept
    {
      List<const ElementBox *> boxes;
      const auto *ancestor = &box.Parent();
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

  bool UpdateBlockInPlace(BoxTree &tree, BoxFragment &root, Element &element, LayoutSize viewportSize,
                          float pageScale) noexcept
  {
    const auto *box = DynamicDowncast<ElementBox>(tree.BoxOf(element));
    const auto *kept = box ? tree.KeptBlockOf(*box) : nullptr;
    if (!kept || tree.GetDocument().InQuirksMode() || kept->LastBlock->CollapsesThrough
        || CountBoxes(*box) > MaxRemadeBoxes)
    {
      return false;
    }
    auto &fragment = *kept->LastBlock->Fragment;
    auto around = FragmentsAround(tree, root, *box);
    // What SVG's effects are drawn on is listed apart, and layers may be anywhere.
    if (around.empty() || !fragment.HoldsOnlyFlow || fragment.SVG || painting::IsLayerFragment(fragment))
    {
      return false;
    }
    auto &siblings = around.back()->Children;
    if (&fragment < siblings.data() || &fragment >= siblings.data() + siblings.size())
    {
      return false;
    }
    auto replacement = tree.CreateReplacement(element);
    auto *newBox = replacement ? DynamicDowncast<ElementBox>(replacement->NewBox.get()) : nullptr;
    if (!newBox || !newBox->IsBlockLevelBox() || !newBox->IsInFlow())
    {
      return false;
    }

    auto old = BoxTree::Replace(*box, krys::move(replacement->NewBox));
    const auto &last = *kept->LastBlock;
    auto layout = CreateUnique<BoxLayout>(tree, tree.Root(), LayoutState::Type::Secondary);
    auto laidOut = layout->LayOutAlone(*newBox, last.ContainingBlockWidth, viewportSize);
    if (laidOut)
    {
      painting::RecordPaintedBounds(laidOut->Fragment);
    }
    if (!laidOut || laidOut->CollapsesThrough || laidOut->Margin != last.Margin
        || !AreSame(laidOut->TopMargins, last.TopMargins)
        || !AreSame(laidOut->BottomMargins, last.BottomMargins) || !laidOut->Fragment.HoldsOnlyFlow
        || laidOut->Fragment.SVG || painting::IsLayerFragment(laidOut->Fragment))
    {
      // It decides more than its height. The new one goes with the layout that has it.
      layout = nullptr;
      laidOut = null;
      (void)BoxTree::Replace(*newBox, krys::move(old));
      return false;
    }

    const auto growth = laidOut->Fragment.BorderBoxRect.Height() - fragment.BorderBoxRect.Height();
    laidOut->Fragment.BorderBoxRect.SetLocation(fragment.BorderBoxRect.Location());
    fragment = krys::move(laidOut->Fragment);
    tree.ListReplacement(*old, *newBox, fragment, *replacement);
    old = nullptr;

    const auto overflowBefore = root.ScrollableOverflow;
    const auto *changed = &fragment;
    for (size_t index = around.size(); index--;)
    {
      auto &grown = *around[index];
      const auto &grownBox = Downcast<ElementBox>(*grown.GeneratingBox);
      if (growth)
      {
        for (auto *after = const_cast<BoxFragment *>(changed) + 1;
             after != grown.Children.data() + grown.Children.size(); ++after)
        {
          after->BorderBoxRect.Move(0_lu, growth);
        }
        if (index)
        {
          grown.BorderBoxRect.SetHeight(grown.BorderBoxRect.Height() + growth);
          grown.ContentBoxRect.SetHeight(grown.ContentBoxRect.Height() + growth);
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
    return KeepsScrollbars(root, overflowBefore, root.ScrollableOverflow, viewportSize, pageScale);
  }
}
