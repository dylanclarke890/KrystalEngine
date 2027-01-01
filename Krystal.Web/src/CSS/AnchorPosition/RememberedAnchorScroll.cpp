#include "Krystal.Web/CSS/AnchorPosition/RememberedAnchorScroll.hpp"
#include "Krystal.Web/BoxLayout/Positioned/AnchorScroll.hpp"
#include "Krystal.Web/BoxLayout/Tree/BoxTree.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutBox.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutElementBox.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutInitialContainingBlock.hpp"
#include "Krystal.Web/CSS/AnchorPosition/AnchorGeometry.hpp"
#include "Krystal.Web/CSS/AnchorPosition/AnchorPositioningTracker.hpp"
#include "Krystal.Web/CSS/AnchorPosition/DefaultAnchor.hpp"
#include "Krystal.Web/CSS/AnchorPosition/Used/PositionArea.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Resolution/TreeScopeStyle.hpp"
#include "Krystal.Web/CSS/Values/Traits/ToUsed.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/Page/FrameView.hpp"
#include "Krystal.Web/Painting/Placement/FragmentPlacement.hpp"

namespace krys::web::css
{
  EnumSet<BoxAxis> ScrollCompensatedAxes(const ComputedStyle &style,
                                         WritingMode containingWritingMode) noexcept
  {
    auto axes = style.AnchorFunctionScrollCompensatedAxes();
    const auto positionArea = style.PositionArea().TryValue();
    for (const auto axis : {BoxAxis::Horizontal, BoxAxis::Vertical})
    {
      const auto isInline = (axis == BoxAxis::Horizontal) == containingWritingMode.IsHorizontal();
      const auto isAnchorCentre =
        isInline ? style.JustifySelf().IsAnchorCenter() : style.AlignSelf().IsAnchorCenter();
      const auto isNormal = isInline ? style.JustifySelf().IsAuto() || style.JustifySelf().IsNormal()
                                     : style.AlignSelf().IsAuto() || style.AlignSelf().IsNormal();
      // An area that spans everything is centred on the anchor, unless it's aligned otherwise.
      const auto isInArea =
        positionArea
        && (isNormal
            || ToUsed<used::PositionArea>(
                 *positionArea, used::PositionAreaContext {containingWritingMode, style.GetWritingMode()})
                   .Track(axis)
                 != computed::PositionAreaTrack::SpanAll);
      if (isAnchorCentre || isInArea)
      {
        axes.Add(axis);
      }
    }
    return axes;
  }

  LayoutSize RememberedAnchorScrollOf(const Element &anchored) noexcept
  {
    const auto &anchors =
      anchored.NodeDocument().TreeScopeStyle().AnchorPositioning().AnchorPositionedToAnchorMap();
    const auto it = anchors.find(&anchored);
    return it != anchors.end() && it->second.Element.get() == &anchored ? it->second.RememberedScroll
                                                                        : LayoutSize {};
  }

  void RememberAnchorScroll(const Element &anchored) noexcept
  {
    const auto &document = anchored.NodeDocument();
    auto &anchors = document.TreeScopeStyle().AnchorPositioning().AnchorPositionedToAnchorMap();
    const auto it = anchors.find(&anchored);
    const auto *style = anchored.BoxStyle();
    auto *view = document.View();
    const auto *placement = view ? view->LastPlacement() : nullptr;
    if (it == anchors.end() || !style || !placement)
    {
      return;
    }
    const auto *anchorElement = DefaultAnchorElementFor(anchored, *style);
    const auto *box = placement->Tree().BoxOf(anchored);
    const auto *anchor = anchorElement ? placement->Tree().BoxOf(*anchorElement) : nullptr;
    it->second.RememberedScroll =
      box && anchor && box->IsOutOfFlowPositioned()
        ? layout::ScrollBetweenAnchorAnd(*box, *anchor, [&](const layout::Box &scroller)
                                         { return placement->ScrollOffsetOf(scroller); })
        : LayoutSize {};
  }

  void InvalidateAnchoredAfterScroll(const Document &document) noexcept
  {
    if (!UsesBoxLayoutForAnchors(document))
    {
      return;
    }
    for (const auto &[address, entry] :
         document.TreeScopeStyle().AnchorPositioning().AnchorPositionedToAnchorMap())
    {
      auto *anchored = entry.Element.get();
      const auto *style = anchored ? anchored->BoxStyle() : nullptr;
      if (!style)
      {
        continue;
      }
      const auto visibility = style->PositionVisibility();
      const auto hidesOverflow = visibility.Contains(computed::PositionVisibilityValue::NoOverflow);
      const auto hasFallbacks = !style->PositionTryFallbacks().IsNone();
      const auto isOut = (hasFallbacks || hidesOverflow) && HasFollowedOutOfContainingBlock(*anchored);
      const auto isHidden = (hidesOverflow && (isOut || OverflowsItsArea(*anchored)))
                            || (visibility.Contains(computed::PositionVisibilityValue::AnchorsVisible)
                                && IsDefaultAnchorHidden(*anchored));
      if ((isOut && hasFallbacks) || isHidden != style->IsForceHidden())
      {
        if (isOut && hasFallbacks)
        {
          anchored->MarkForLayout(dom::LayoutMark::NeedsLayout);
        }
        anchored->InvalidateForAnchorRectChange();
      }
    }
  }
}
