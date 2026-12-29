#include "Krystal.Web/Painting/Placement/ElementMetrics.hpp"
#include "Krystal.Web/BoxLayout/FormControls/ListBoxLayout.hpp"
#include "Krystal.Web/BoxLayout/Fragments/SVGFragment.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutElementBox.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutInitialContainingBlock.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/HTML/Elements/HTMLBodyElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLInputElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLSelectElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLTableCellElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLTableElement.hpp"
#include "Krystal.Web/HTML/Forms/ShadowControlParts/TextControlInnerElements.hpp"
#include "Krystal.Web/Painting/FragmentQueries.hpp"
#include "Krystal.Web/Painting/Placement/FragmentPlacement.hpp"
#include <algorithm>

namespace krys::web::painting
{
  namespace
  {
    /// @brief Whether @p element is its document's body.
    KRYS_NODISCARD bool IsBodyElement(const Element &element) noexcept
    {
      return element.NodeDocument().Body().get() == &element;
    }

    /// @brief The borders of @p fragment, without what a fieldset's legend adds.
    KRYS_NODISCARD RectEdges<LayoutUnit> BordersOf(const layout::BoxFragment &fragment) noexcept
    {
      return fragment.RareData().CollapsedBorder.value_or(
        FragmentBorderWidths(fragment.GeneratingBox->Style()));
    }

    /// @brief Whether boxes in @p placed are positioned from it: absolutely, or if @p isFixed, fixed ones.
    KRYS_NODISCARD bool IsContainingBlock(const PlacedFragment &placed, bool isFixed) noexcept
    {
      if (placed.SVG)
      {
        return placed.SVG->Type == layout::SVGFragmentType::ForeignObject;
      }
      const auto &box = placed.GeneratingBox();
      return isFixed ? box.IsContainingBlockForFixedPosition() : box.IsContainingBlockForOutOfFlowPosition();
    }

    KRYS_NODISCARD LayoutSize BorderBoxSizeOf(const layout::BoxFragment &fragment) noexcept
    {
      return fragment.RareData().Unbroken ? fragment.RareData().Unbroken->BorderBox.Size()
                                          : fragment.BorderBoxRect.Size();
    }
  }

  const layout::BoxFragment *BoxFragmentOf(const FragmentPlacement &placement,
                                           const Element &element) noexcept
  {
    auto fragments = placement.FragmentsOf(element);
    if (fragments.empty())
    {
      return nullptr;
    }
    const auto &first = fragments.front();
    if (first.SVG)
    {
      return first.SVG->ForeignContent ? &first.SVG->ForeignContent->Children.front() : nullptr;
    }
    return first.IsBox() ? first.Fragment : nullptr;
  }

  Element *OffsetParentOf(const FragmentPlacement &placement, const Element &element) noexcept
  {
    auto fragments = placement.FragmentsOf(element);
    const auto &document = element.NodeDocument();
    if (fragments.empty() || document.DocumentElement() == &element || IsBodyElement(element))
    {
      return nullptr;
    }
    const auto &box = fragments.front().GeneratingBox();
    auto isFixed = box.IsFixedPositioned();
    if (isFixed && Is<layout::InitialContainingBlock>(box.OutOfFlowContainingBlock()))
    {
      return nullptr;
    }
    auto skipsTables = box.IsPositioned();
    auto zoom = box.Style().UsedZoom();
    const layout::Box *skipTo = box.SpannedColumnContainer();
    for (auto *ancestor = element.ParentElementInComposedTree(); ancestor;
         ancestor = ancestor->ParentElementInComposedTree())
    {
      auto around = placement.FragmentsOf(*ancestor);
      if (around.empty())
      {
        continue;
      }
      const auto &aroundBox = around.front().GeneratingBox();
      if (skipTo && skipTo != &aroundBox)
      {
        continue;
      }
      skipTo = nullptr;
      if (IsBodyElement(*ancestor) || IsContainingBlock(around.front(), isFixed)
          || (!skipsTables && (Is<HTMLTableElement>(*ancestor) || Is<HTMLTableCellElement>(*ancestor)))
          || aroundBox.Style().UsedZoom() != zoom)
      {
        return ancestor;
      }
      if (document.DocumentElement() == ancestor)
      {
        return nullptr;
      }
      // What's between a spanner and the columns it spans isn't around it.
      if (const auto *container = aroundBox.SpannedColumnContainer())
      {
        skipTo = container;
      }
    }
    return nullptr;
  }

  /// @brief Whether @p fragment is somewhere in @p around.
  static bool IsInFragment(const layout::BoxFragment &fragment, const layout::BoxFragment &around) noexcept
  {
    return std::ranges::any_of(around.Children, [&](const auto &child)
                               { return &child == &fragment || IsInFragment(fragment, child); });
  }

  LayoutPoint OffsetPositionOf(const FragmentPlacement &placement, const Element &element) noexcept
  {
    auto fragments = placement.FragmentsOf(element);
    if (fragments.empty() || fragments.front().SVG || IsBodyElement(element))
    {
      return {};
    }
    auto location = fragments.front().LayoutLocation;
    const auto *parent = OffsetParentOf(placement, element);
    if (!parent)
    {
      return location;
    }
    const auto &around = placement.FragmentsOf(*parent).front();
    // From a body that isn't positioned, it's as if there were none.
    if (IsBodyElement(*parent))
    {
      return around.GeneratingBox().IsPositioned() ? location - ToLayoutSize(around.LayoutLocation)
                                                   : location;
    }
    // In one that columns break, it's from the start of the whole, as if they didn't.
    const auto *inside = &around;
    for (const auto &piece : placement.FragmentsOf(*parent))
    {
      if (piece.IsBox() && piece.Fragment->RareData().Unbroken
          && IsInFragment(*fragments.front().Fragment, *piece.Fragment))
      {
        location.MoveBy(-piece.Fragment->RareData().Unbroken->BorderBox.Location());
        inside = &piece;
        break;
      }
    }
    location.MoveBy(-inside->LayoutLocation);
    if (const auto *box = BoxFragmentOf(placement, *parent); box && !Is<HTMLTableElement>(*parent))
    {
      auto border = BordersOf(*box);
      location.Move(-border.Left(), -border.Top());
    }
    return location;
  }

  LayoutSize OffsetSizeOf(const FragmentPlacement &placement, const Element &element) noexcept
  {
    if (auto fragments = placement.FragmentsOf(element); fragments.empty() || fragments.front().SVG)
    {
      return {};
    }
    if (const auto *box = BoxFragmentOf(placement, element))
    {
      return BorderBoxSizeOf(*box);
    }
    auto bounds = Maybe<RectF> {};
    for (const auto &placed : placement.FragmentsOf(element))
    {
      if (bounds)
      {
        bounds->UniteEvenIfEmpty(placed.Rect);
      }
      else
      {
        bounds = placed.Rect;
      }
    }
    return bounds ? LayoutSize(bounds->Size()) : LayoutSize {};
  }

  Maybe<LayoutRect> ClientBoxOf(const FragmentPlacement &placement, const Element &element) noexcept
  {
    const auto *box = BoxFragmentOf(placement, element);
    if (!box)
    {
      return null;
    }
    const auto &fragment = *box;
    auto size = BorderBoxSizeOf(fragment);
    // A table's is its wrapper box's, which holds the table's border and padding inside it.
    // https://www.w3.org/TR/CSS2/tables.html#model
    auto display = fragment.GeneratingBox->Style().Display();
    if (display == css::computed::Display::Table || display == css::computed::Display::InlineTable)
    {
      auto border = BordersOf(fragment);
      return LayoutRect(LayoutPoint(border.Left(), border.Top()), size);
    }
    auto border = BordersOf(fragment);
    const auto &scrollbars = fragment.ScrollbarSpace;
    auto left = border.Left() + scrollbars.Left();
    auto top = border.Top() + scrollbars.Top();
    return LayoutRect(left, top, std::max(0_lu, size.Width() - left - scrollbars.Right() - border.Right()),
                      std::max(0_lu, size.Height() - top - scrollbars.Bottom() - border.Bottom()));
  }

  Maybe<LayoutSize> ContentSizeOf(const FragmentPlacement &placement, const Element &element) noexcept
  {
    const auto *box = BoxFragmentOf(placement, element);
    return box ? Maybe<LayoutSize>(UnbrokenBoxOf(*box).ContentBox.Size()) : null;
  }

  Maybe<LayoutSize> ScrollSizeOf(const FragmentPlacement &placement, const Element &element) noexcept
  {
    auto client = ClientBoxOf(placement, element);
    if (!client)
    {
      return null;
    }
    const auto &fragment = *BoxFragmentOf(placement, element);
    // A text field scrolls the text in it.
    if (const auto *input = DynamicDowncast<HTMLInputElement>(element))
    {
      const auto *inner = input->InnerTextElement().get();
      auto innerClient = inner ? ClientBoxOf(placement, *inner) : null;
      auto innerScroll = inner ? ScrollSizeOf(placement, *inner) : null;
      return innerClient && innerScroll ? client->Size() + (*innerScroll - innerClient->Size())
                                        : client->Size();
    }
    if (Is<HTMLSelectElement>(element))
    {
      const auto *listBox = layout::ListBoxOf(&element);
      auto rows = listBox ? layout::ListBoxContentHeight(*listBox, fragment.GeneratingBox->Style()) : 0_lu;
      return LayoutSize(client->Width(), std::max(client->Height(), rows));
    }
    auto area = *ScrollAreaOf(placement, element);
    // A fieldset's legend is outside what it scrolls.
    const auto &legend = fragment.RareData().LegendSpace;
    area.Contract({legend.Left() + legend.Right(), legend.Top() + legend.Bottom()});
    return area.Size();
  }

  Maybe<LayoutRect> ScrollAreaOf(const FragmentPlacement &placement, const Element &element) noexcept
  {
    auto client = ClientBoxOf(placement, element);
    if (!client)
    {
      return null;
    }
    const auto &fragment = *BoxFragmentOf(placement, element);
    auto area = *client;
    auto writingMode = fragment.GeneratingBox->GetWritingMode();
    auto partOffset = LayoutSize {};
    auto partEnd = LayoutSize {};
    for (const auto &placed : placement.FragmentsOf(element))
    {
      const auto &part = *placed.Fragment;
      if (!placed.IsBox() || part.ScrollableOverflow.IsEmpty())
      {
        continue;
      }
      // Where it would be if columns didn't break the box.
      auto overflow = part.ScrollableOverflow;
      if (part.RareData().Unbroken)
      {
        // What's past its end goes on from what's in the column before.
        partOffset =
          placed.IsPastBoxEnd() ? partEnd : -ToLayoutSize(part.RareData().Unbroken->BorderBox.Location());
      }
      overflow.Move(partOffset);
      partEnd =
        writingMode.IsHorizontal()
          ? LayoutSize(partOffset.Width(), overflow.MaxY())
          : LayoutSize(writingMode.IsBlockFlipped() ? overflow.X() : overflow.MaxX(), partOffset.Height());
      // What overflows its start can't be scrolled to.
      auto left = writingMode.IsAnyLeftToRight() ? area.X() : std::min(area.X(), overflow.X());
      auto right = writingMode.IsAnyLeftToRight() ? std::max(area.MaxX(), overflow.MaxX()) : area.MaxX();
      auto top = writingMode.IsAnyTopToBottom() ? area.Y() : std::min(area.Y(), overflow.Y());
      auto bottom = writingMode.IsAnyTopToBottom() ? std::max(area.MaxY(), overflow.MaxY()) : area.MaxY();
      area = LayoutRect(left, top, right - left, bottom - top);
    }
    return area;
  }
}
