#include "Krystal.Web/Input/Internals/BoxResizing.hpp"
#include "Krystal.Web/BoxLayout/Fragments/BoxFragment.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutBox.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/CSSOM/StyleAttributeMutationScope.hpp"
#include "Krystal.Web/CSS/Scrollbars/Computed/ScrollbarsQueries.hpp"
#include "Krystal.Web/CSS/Values/Traits/ToUsed.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/StyledElement.hpp"
#include "Krystal.Web/Editing/RenderedContent.hpp"
#include "Krystal.Web/HTML/Elements/HTMLFormControlElement.hpp"
#include "Krystal.Web/Page/FrameView.hpp"
#include "Krystal.Web/Painting/Layers/ScrollbarGeometry.hpp"
#include "Krystal.Web/Painting/Placement/FragmentPlacement.hpp"
#include "Krystal.Web/Painting/Placement/UsedValues.hpp"
#include <algorithm>

namespace krys::web
{
  namespace
  {
    /// @brief An element's resizer and a point, both from the top left of its border box.
    struct ResizerAndPoint
    {
      RectI Resizer;
      PointI Point;
      bool IsOnLeft;

      /// @brief How far the point is from the corner the resizer is in.
      KRYS_NODISCARD SizeI OffsetFromCorner() const noexcept
      {
        return Point - (IsOnLeft ? Resizer.MinXMaxYCorner() : Resizer.MaxXMaxYCorner());
      }
    };

    /// @brief @p element's, or null if it can't be resized.
    KRYS_NODISCARD Maybe<ResizerAndPoint> ResizerOf(const Element &element, PointF pointInDocument) noexcept
    {
      const auto *placement = painting::PlacementOf(element);
      if (!placement)
      {
        return null;
      }
      auto fragments = placement->FragmentsOf(element);
      auto placed = std::ranges::find_if(fragments, &painting::PlacedFragment::IsBox);
      if (placed == fragments.end() || !placed->GeneratingBox().ClipsOverflow())
      {
        return null;
      }
      auto scrollPosition = PointF(element.NodeDocument().View()->GetScrollPosition());
      auto inSpace = placement->FromView(*placed, pointInDocument - ToSizeF(scrollPosition));
      if (!inSpace)
      {
        return null;
      }
      auto rects = painting::FragmentScrollbarRectsOf(*placed->Fragment,
                                                      LayoutRect({}, placed->Fragment->BorderBoxRect.Size()));
      if (rects.Resizer.IsEmpty())
      {
        return null;
      }
      return ResizerAndPoint {
        rects.Resizer, RoundedPointI(*inSpace - ToSizeF(placed->Rect.Location())),
        css::computed::ShouldPlaceVerticalScrollbarOnLeft(placed->GeneratingBox().Style())};
    }

    /// @brief The size of what percentages of @p element's are of.
    KRYS_NODISCARD LayoutSize SizeAround(const Element &element) noexcept
    {
      const auto *around = RenderedContainingBlockOf(element);
      const auto *fragment = around ? painting::PlacedBoxOf(*around) : nullptr;
      return fragment ? painting::UsedSizeOf(*fragment, true)
                      : LayoutSize(element.NodeDocument().View()->LayoutViewportRect().Size());
    }
  }

  bool IsOverResizer(const Element &element, PointF pointInDocument) noexcept
  {
    auto resizer = ResizerOf(element, pointInDocument);
    return resizer && resizer->Resizer.Contains(resizer->Point);
  }

  LayoutSize OffsetFromResizeCorner(const Element &element, PointF pointInDocument) noexcept
  {
    auto resizer = ResizerOf(element, pointInDocument);
    return resizer ? LayoutSize(resizer->OffsetFromCorner()) : LayoutSize {};
  }

  // FIXME: Scrolling to keep the corner in view as it's dragged.
  void ResizeBoxTo(Element &element, PointF pointInDocument, const LayoutSize &offset) noexcept
  {
    auto *styledElement = DynamicDowncast<StyledElement>(element);
    auto resizer = ResizerOf(element, pointInDocument);
    if (!styledElement || !resizer)
    {
      return;
    }
    Ref<StyledElement> protectedElement = ShareRef(*styledElement);
    Ref<Document> document = ShareRef(element.NodeDocument());
    const auto &fragment = *painting::PlacedBoxOf(element);
    const auto &style = fragment.GeneratingBox->Style();
    auto zoom = style.UsedZoom();
    auto unzoomed = [&](LayoutUnit length)
    {
      return LayoutUnit(length / zoom);
    };

    // Everything's read before the style changes, which drops the layout.
    auto moved = LayoutSize(resizer->OffsetFromCorner()) - offset;
    auto borderBox = painting::UsedSizeOf(fragment, false);
    auto around = SizeAround(element);
    auto least = [&](const auto &minimum, LayoutUnit basis, int32 resizerSize)
    {
      return std::max(
        unzoomed(css::ToUsedKeywordsAsZero<LayoutUnit>(minimum, basis, style.UsedZoomForLength())),
        LayoutUnit(resizerSize));
    };
    auto current = LayoutSize(unzoomed(borderBox.Width()), unzoomed(borderBox.Height()));
    auto wanted = LayoutSize(current.Width() + unzoomed(resizer->IsOnLeft ? -moved.Width() : moved.Width()),
                             current.Height() + unzoomed(moved.Height()))
                    .ExpandedTo({least(style.MinWidth(), around.Width(), resizer->Resizer.Width()),
                                 least(style.MinHeight(), around.Height(), resizer->Resizer.Height())});
    auto change = wanted - current;
    auto sized = painting::UsedSizeOf(fragment, style.BoxSizing() != css::computed::BoxSizing::BorderBox);
    const auto margin = fragment.Margin;
    auto resize = style.Resize();
    auto isHorizontal = style.GetWritingMode().IsHorizontal();
    using css::computed::Resize;
    auto resizesWidth = resize == Resize::Both || resize == Resize::Horizontal
                        || resize == (isHorizontal ? Resize::Inline : Resize::Block);
    auto resizesHeight = resize == Resize::Both || resize == Resize::Vertical
                         || resize == (isHorizontal ? Resize::Block : Resize::Inline);

    {
      // One mutation record for the style attribute, however many of its properties change.
      StyleAttributeMutationScope mutationScope {styledElement};
      auto set = [&](css::PropertyId property, double value)
      {
        (void)styledElement->SetInlineStyleProperty(property, value, css::UnitType::px);
      };
      // A form control's margins from the theme go once it has a size of its own, so they're set too.
      auto isControl = Is<HTMLFormControlElement>(*styledElement);
      if (resizesWidth && change.Width())
      {
        if (isControl)
        {
          set(css::PropertyId::MarginLeft, margin.Left().ToFloat() / zoom);
          set(css::PropertyId::MarginRight, margin.Right().ToFloat() / zoom);
        }
        set(css::PropertyId::Width, RoundToInt(unzoomed(sized.Width()) + change.Width()));
        mutationScope.EnqueueMutationRecord();
      }
      if (resizesHeight && change.Height())
      {
        if (isControl)
        {
          set(css::PropertyId::MarginTop, margin.Top().ToFloat() / zoom);
          set(css::PropertyId::MarginBottom, margin.Bottom().ToFloat() / zoom);
        }
        set(css::PropertyId::Height, RoundToInt(unzoomed(sized.Height()) + change.Height()));
        mutationScope.EnqueueMutationRecord();
      }
    }
    (void)document->UpdateLayout();
  }
}
