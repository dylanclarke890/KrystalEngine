#include "Krystal.Web/BoxLayout/Positioned/AnchorScroll.hpp"
#include "Krystal.Core/Containers/HashMap.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/TypeCast.hpp"
#include "Krystal.Web/BoxLayout/Tree/BoxTree.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutBox.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutElementBox.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutInitialContainingBlock.hpp"
#include "Krystal.Web/CSS/AnchorPosition/AnchorResolution.hpp"
#include "Krystal.Web/CSS/AnchorPosition/DefaultAnchor.hpp"
#include "Krystal.Web/CSS/AnchorPosition/RememberedAnchorScroll.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"

namespace krys::web::layout
{
  namespace
  {
    /// @brief Works out how far boxes that follow their anchors are moved, each once.
    struct AnchoredShifts
    {
      const BoxTree &Tree;
      const BoxScrollOffset &ScrollOffset;

      /// @brief How far the sticky boxes are moved.
      HashMap<const Box *, LayoutSize> Stuck {};

      HashMap<const Box *, LayoutSize> Known {};

      KRYS_NODISCARD LayoutSize ShiftOf(const Box &box) noexcept
      {
        // One that's reached again while it's worked out is anchored to itself, by way of others.
        const auto [it, isNew] = Known.try_emplace(&box, LayoutSize {});
        if (!isNew)
        {
          return it->second;
        }
        const auto shift = FindShiftOf(box);
        Known.insert_or_assign(&box, shift);
        return shift;
      }

    private:
      KRYS_NODISCARD LayoutSize FindShiftOf(const Box &box) noexcept
      {
        const auto *element = Tree.GeneratingElement(box);
        const auto *anchorElement = element ? css::DefaultAnchorElementFor(*element, box.Style()) : nullptr;
        const auto *anchor = anchorElement ? Tree.BoxOf(*anchorElement) : nullptr;
        if (!anchor)
        {
          return {};
        }
        const auto axes =
          css::ScrollCompensatedAxes(box.Style(), box.OutOfFlowContainingBlock().Style().GetWritingMode());
        if (axes.empty())
        {
          return {};
        }
        auto shift =
          css::RememberedAnchorScrollOf(*element) - ScrollBetweenAnchorAnd(box, *anchor, ScrollOffset);
        // It's measured where it's laid out, not where it, or what it's in, has stuck.
        const auto &containing = ContainingFragmentBoxOf(box);
        for (const auto *around = anchor; around != &containing && !Is<InitialContainingBlock>(*around);
             around = around->IsOutOfFlowPositioned() ? &ContainingFragmentBoxOf(*around) : &around->Parent())
        {
          if (const auto stuck = Stuck.find(around); stuck != Stuck.end())
          {
            shift += stuck->second;
          }
        }
        if (FollowsItsAnchor(*anchor))
        {
          shift += ShiftOf(*anchor);
        }
        return {axes.contains(BoxAxis::Horizontal) ? shift.Width() : 0_lu,
                axes.contains(BoxAxis::Vertical) ? shift.Height() : 0_lu};
      }
    };

    /// @brief Calls @p visit with each fragment under @p fragment that scrolling may move.
    template <typename TFragment, typename TVisit>
    void VisitMovedFragments(TFragment &fragment, const TVisit &visit) noexcept
    {
      if (fragment.HoldsOnlyFlow)
      {
        return;
      }
      for (auto &child : fragment.Children)
      {
        if (IsMovedByScrolling(*child.GeneratingBox))
        {
          visit(child);
        }
        VisitMovedFragments(child, visit);
      }
    }
  }

  bool FollowsItsAnchor(const Box &box) noexcept
  {
    return !box.IsInlineBox() && box.IsOutOfFlowPositioned() && !box.IsAnonymous()
           && css::IsAnchorPositioned(box.Style());
  }

  bool IsMovedByScrolling(const Box &box) noexcept
  {
    return box.IsStickyPositioned() || FollowsItsAnchor(box);
  }

  LayoutSize ScrollBetweenAnchorAnd(const Box &anchored, const Box &anchor,
                                    const BoxScrollOffset &scrollOffset) noexcept
  {
    const auto &containing = ContainingFragmentBoxOf(anchored);
    const auto isFixedToViewport = [](const Box &box)
    {
      return box.IsFixedPositioned() && Is<InitialContainingBlock>(box.OutOfFlowContainingBlock());
    };
    LayoutSize scrolled;
    auto isAnchorFixed = false;
    for (const auto *box = &anchor; box != &containing && !Is<InitialContainingBlock>(*box);)
    {
      isAnchorFixed = isAnchorFixed || isFixedToViewport(*box);
      box = box->IsOutOfFlowPositioned() ? &ContainingFragmentBoxOf(*box) : &box->Parent();
      if (box != &containing)
      {
        scrolled += Is<InitialContainingBlock>(*box) ? LayoutSize {} : scrollOffset(*box);
      }
    }
    if (isFixedToViewport(anchored) && !isAnchorFixed)
    {
      scrolled += scrollOffset(containing);
    }
    return scrolled;
  }

  void AddAnchoredOffsets(const BoxTree &tree, const BoxFragment &root, const BoxScrollOffset &scrollOffset,
                          StickyOffsets &offsets) noexcept
  {
    auto shifts = AnchoredShifts {.Tree = tree, .ScrollOffset = scrollOffset};
    for (const auto &[fragment, offset] : offsets)
    {
      shifts.Stuck.insert_or_assign(fragment->GeneratingBox.get(), offset);
    }
    VisitMovedFragments(root,
                        [&](const BoxFragment &fragment)
                        {
                          if (FollowsItsAnchor(*fragment.GeneratingBox))
                          {
                            offsets.insert_or_assign(&fragment, shifts.ShiftOf(*fragment.GeneratingBox));
                          }
                        });
  }

  void ApplyAnchoredOffsets(const BoxTree &tree, BoxFragment &root,
                            const BoxScrollOffset &scrollOffset) noexcept
  {
    auto shifts = AnchoredShifts {.Tree = tree, .ScrollOffset = scrollOffset};
    SmallList<BoxFragment *, 4> anchored;
    VisitMovedFragments(root,
                        [&](BoxFragment &fragment)
                        {
                          if (FollowsItsAnchor(*fragment.GeneratingBox))
                          {
                            anchored.push_back(&fragment);
                          }
                          else
                          {
                            shifts.Stuck.insert_or_assign(fragment.GeneratingBox.get(),
                                                          fragment.StickyOffset);
                          }
                        });
    for (auto *fragment : anchored)
    {
      const auto shift = shifts.ShiftOf(*fragment->GeneratingBox);
      fragment->BorderBoxRect.Move(shift);
      fragment->StickyOffset += shift;
    }
  }
}
