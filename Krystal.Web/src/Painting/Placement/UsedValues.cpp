#include "Krystal.Web/Painting/Placement/UsedValues.hpp"
#include "Krystal.Web/BoxLayout/Block/FlowCoordinates.hpp"
#include "Krystal.Web/BoxLayout/Fragments/BoxFragment.hpp"
#include "Krystal.Web/BoxLayout/LayoutBoxTree.hpp"
#include "Krystal.Web/BoxLayout/Positioned/RelativePosition.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutElementBox.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Values/Used/Numbers/Number.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/Page/FrameView.hpp"
#include "Krystal.Web/Painting/FragmentQueries.hpp"
#include "Krystal.Web/Painting/Placement/ElementMetrics.hpp"
#include "Krystal.Web/Painting/Placement/FragmentPlacement.hpp"
#include <algorithm>

namespace krys::web::painting
{
  const layout::BoxFragment *PlacedBoxOf(const Element &element) noexcept
  {
    const auto *placement = PlacementOf(element);
    return placement ? BoxFragmentOf(*placement, element) : nullptr;
  }

  RectEdges<LayoutUnit> UsedPaddingOf(const layout::BoxFragment &fragment) noexcept
  {
    auto border =
      fragment.RareData().CollapsedBorder.value_or(FragmentBorderWidths(fragment.GeneratingBox->Style()));
    const auto &scrollbars = fragment.ScrollbarSpace;
    const auto &legend = fragment.RareData().LegendSpace;
    auto unbroken = UnbrokenBoxOf(fragment);
    auto size = unbroken.BorderBox.Size();
    auto content = unbroken.ContentBox;
    // What `vertical-align` puts around a cell's content isn't its padding.
    const auto &style = fragment.GeneratingBox->Style();
    if (fragment.GeneratingBox->IsTableCell() && style.PaddingTop().IsFixed()
        && style.PaddingBottom().IsFixed())
    {
      auto zoom = style.UsedZoomForLength();
      auto top = border.Top() + css::ToUsed<LayoutUnit>(style.PaddingTop(), 0_lu, zoom);
      auto bottom = border.Bottom() + css::ToUsed<LayoutUnit>(style.PaddingBottom(), 0_lu, zoom);
      content = LayoutRect(content.X(), top, content.Width(), size.Height() - top - bottom);
    }
    return {
      std::max(0_lu, content.Y() - border.Top() - scrollbars.Top() - legend.Top()),
      std::max(0_lu, size.Width() - content.MaxX() - border.Right() - scrollbars.Right() - legend.Right()),
      std::max(0_lu,
               size.Height() - content.MaxY() - border.Bottom() - scrollbars.Bottom() - legend.Bottom()),
      std::max(0_lu, content.X() - border.Left() - scrollbars.Left() - legend.Left())};
  }

  LayoutSize UsedSizeOf(const layout::BoxFragment &fragment, bool isContentBox) noexcept
  {
    auto unbroken = UnbrokenBoxOf(fragment);
    const auto &box = *fragment.GeneratingBox;
    auto size = unbroken.BorderBox.Size();
    // A table's rows and row groups have no borders or padding.
    if (!isContentBox || (box.IsInternalTableBox() && !box.IsTableCell()))
    {
      return size;
    }
    if (box.IsTableCell())
    {
      auto border = fragment.RareData().CollapsedBorder.value_or(FragmentBorderWidths(box.Style()));
      auto padding = UsedPaddingOf(fragment);
      size.Expand(-(border.Left() + border.Right() + padding.Left() + padding.Right()),
                  -(border.Top() + border.Bottom() + padding.Top() + padding.Bottom()));
      return size;
    }
    return unbroken.ContentBox.Size();
  }

  namespace
  {
    /// @brief The size of the content box of the box around @p element's that @p isAround is true of, or
    /// the viewport's.
    template <typename TIsAround>
    KRYS_NODISCARD LayoutSize ContentSizeAround(const Element &element, const TIsAround &isAround) noexcept
    {
      for (auto *ancestor = element.ParentElementInComposedTree(); ancestor;
           ancestor = ancestor->ParentElementInComposedTree())
      {
        const auto *fragment = PlacedBoxOf(*ancestor);
        if (fragment && isAround(*fragment->GeneratingBox))
        {
          return UsedSizeOf(*fragment, true);
        }
      }
      return LayoutSize(element.NodeDocument().View()->LayoutViewportRect().Size());
    }
  }

  LayoutUnit UsedMarginOf(const Element &element, const layout::BoxFragment &fragment,
                          const css::computed::MarginEdge &value, BoxSide side) noexcept
  {
    using enum css::computed::MarginTrimSide;
    const auto &box = *fragment.GeneratingBox;
    const auto &trim = box.Parent().Style().MarginTrim();
    auto isHorizontal = side == BoxSide::Left || side == BoxSide::Right;
    auto isAlongLines = isHorizontal != layout::BlockLayoutFlowWritingMode(box).IsVertical();
    if (value.IsAuto() || !isAlongLines || !box.IsBlockLevelBox() || !box.IsInFlow() || box.IsFlexItem()
        || box.IsGridItem() || trim.Contains(InlineStart) || trim.Contains(InlineEnd))
    {
      return fragment.Margin[side];
    }
    // One that layout changed for its width not to be over-constrained is still what it was given.
    auto basis = ContentSizeAround(element, [](const layout::Box &) { return true; });
    return css::ToUsedKeywordsAsZero<LayoutUnit>(value, isHorizontal ? basis.Width() : basis.Height(),
                                                 box.Style().UsedZoomForLength());
  }

  Maybe<LayoutUnit> UsedInsetOf(const Element &element, const css::computed::InsetEdge &value,
                                BoxSide side) noexcept
  {
    const auto *fragment = PlacedBoxOf(element);
    if (!fragment || !(value.IsAuto() || value.IsPercentOrCalculated())
        || !fragment->GeneratingBox->IsPositioned())
    {
      return null;
    }
    const auto &box = *fragment->GeneratingBox;
    auto isVertical = side == BoxSide::Top || side == BoxSide::Bottom;
    auto resolved = [&](LayoutSize basis)
    {
      return css::ToUsed<LayoutUnit>(value, isVertical ? basis.Height() : basis.Width(),
                                     box.Style().UsedZoomForLength());
    };
    if (box.IsOutOfFlowPositioned())
    {
      if (!fragment->RareData().OutOfFlow)
      {
        return null;
      }
      return value.IsAuto() ? fragment->RareData().OutOfFlow->Distances[side] - fragment->Margin[side]
                            : resolved(fragment->RareData().OutOfFlow->AreaSize);
    }
    if (box.IsStickyPositioned())
    {
      if (value.IsAuto())
      {
        return null;
      }
      return resolved(ContentSizeAround(element, layout::IsStickyScrollContainer));
    }
    auto isDefinite = true;
    auto basis = ContentSizeAround(element,
                                   [&](const layout::Box &container)
                                   {
                                     // Percentages of a height that comes from its content are auto.
                                     isDefinite = container.IsOutOfFlowPositioned()
                                                  || !container.Style().LogicalHeight().IsAuto();
                                     return true;
                                   });
    if (!value.IsAuto())
    {
      return resolved(basis);
    }
    // It moves by the other side's, the other way.
    auto flow = layout::BlockLayoutFlowWritingMode(box);
    auto logicalBasis = flow.IsVertical() ? basis.TransposedSize() : basis;
    auto logicalOffset = layout::BoxRelativePositionOffset(
      box, logicalBasis.Width(), isDefinite ? Maybe<LayoutUnit>(logicalBasis.Height()) : null);
    auto offset = ToLayoutSize(layout::BlockLayoutPhysicalRect(
                                 LayoutRect(LayoutPoint(logicalOffset), LayoutSize {}), flow, LayoutSize {})
                                 .Location());
    switch (side)
    {
      case BoxSide::Top:    return offset.Height();
      case BoxSide::Right:  return -offset.Width();
      case BoxSide::Bottom: return -offset.Height();
      case BoxSide::Left:   return offset.Width();
    }
    krys_unreachable();
  }

  Maybe<RectF> TransformReferenceBoxOf(const Element &element,
                                       css::computed::TransformBox transformBox) noexcept
  {
    const auto *placement = PlacementOf(element);
    auto fragments = placement ? placement->FragmentsOf(element) : Span<const PlacedFragment> {};
    if (fragments.empty())
    {
      return null;
    }
    const auto &first = fragments.front();
    if (first.SVG)
    {
      return layout::SVGReferenceBoxOf(*first.SVG, css::computed::ToGeometryBox(transformBox));
    }
    if (!first.IsBox())
    {
      return null;
    }
    // Columns don't change what it's given relative to.
    auto box = TransformReferenceBoxOf(*first.Fragment, transformBox);
    if (first.Fragment->RareData().Unbroken)
    {
      box.SetSize(UsedSizeOf(*first.Fragment, box.Size() == first.Fragment->ContentBoxRect.Size()));
    }
    return RectF(box);
  }
}
