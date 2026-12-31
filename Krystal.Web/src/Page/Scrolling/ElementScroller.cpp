#include "Krystal.Web/Page/Scrolling/ElementScroller.hpp"
#include "Krystal.Maths/Geometry/Quad.hpp"
#include "Krystal.Web/BoxLayout/FormControls/ListBoxLayout.hpp"
#include "Krystal.Web/BoxLayout/Fragments/BoxFragment.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutBox.hpp"
#include "Krystal.Web/CSS/AnchorPosition/RememberedAnchorScroll.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Scrollbars/Computed/ScrollbarsQueries.hpp"
#include "Krystal.Web/CSS/Scrollbars/Computed/ScrollbarWidth.hpp"
#include "Krystal.Web/CSS/Scrollbars/Used/ScrollbarColor.hpp"
#include "Krystal.Web/CSS/ScrollSnap/Computed/ScrollPadding.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/Graphics/Geometry/BoxExtents.hpp"
#include "Krystal.Web/HTML/Elements/HTMLSelectElement.hpp"
#include "Krystal.Web/Input/Internals/EventHandler.hpp"
#include "Krystal.Web/Page/Frame.hpp"
#include "Krystal.Web/Page/FrameView.hpp"
#include "Krystal.Web/Page/Scrolling/ScrollAnchoringController.hpp"
#include "Krystal.Web/Page/Scrolling/ScrollBehavior.hpp"
#include "Krystal.Web/Page/Scrolling/ScrollSnapOffsetsInfo.hpp"
#include "Krystal.Web/Page/Settings.hpp"
#include "Krystal.Web/Painting/Placement/ElementMetrics.hpp"
#include "Krystal.Web/Painting/Placement/FragmentPlacement.hpp"
#include "Krystal.Web/Painting/Placement/ListBoxRows.hpp"
#include "Krystal.Web/Platform/Scrolling/ScrollAlignment.hpp"
#include "Krystal.Web/Platform/Scrolling/Scrollbar.hpp"
#include "Krystal.Web/Rendering/FormControls/RenderListBox.hpp"
#include "Krystal.Web/Rendering/Layers/RenderLayer.hpp"
#include "Krystal.Web/Rendering/Layers/RenderLayerScrollableArea.hpp"
#include "Krystal.Web/Rendering/RenderBox.hpp"
#include <algorithm>
#include <utility>

namespace krys::web
{
  namespace
  {
    /// @brief Takes @p rect, in the view, to the space of @p scroller's border box, from its top left.
    KRYS_NODISCARD LayoutRect RectInScroller(const painting::FragmentPlacement &placement,
                                             const painting::PlacedFragment &scroller,
                                             const RectF &rect) noexcept
    {
      auto corner = [&](float x, float y)
      {
        return placement.FromView(scroller, PointF(x, y)).value_or(PointF(x, y));
      };
      auto local = QuadF(corner(rect.X(), rect.Y()), corner(rect.MaxX(), rect.Y()),
                         corner(rect.MaxX(), rect.MaxY()), corner(rect.X(), rect.MaxY()))
                     .BoundingBox();
      local.MoveBy(-scroller.Rect.Location());
      return LayoutRect(local);
    }
  }

  ElementScroller::ElementScroller(Element &element) noexcept
      : _element(element), _scrollAnchoringController(CreateUnique<ScrollAnchoringController>(*this))
  {
  }

  ElementScroller::~ElementScroller() noexcept
  {
    UpdateScrollbar(_horizontalScrollbar, ScrollbarOrientation::Horizontal, {}, 0, 0, 0);
    UpdateScrollbar(_verticalScrollbar, ScrollbarOrientation::Vertical, {}, 0, 0, 0);
    if (auto *view = _element.NodeDocument().View())
    {
      view->DequeueScrollableAreaForScrollAnchoringUpdate(*this);
    }
  }

  void ElementScroller::TakeLayout(const ScrollNode &node, const ScrollTree &tree) noexcept
  {
    if (_treeId == tree.Id())
    {
      return;
    }
    _treeId = tree.Id();
    _node = node;
    SetScrollOrigin(node.Origin);
    ResetScrollOriginChanged();
    // As its zoom changes, it stays as far scrolled in CSS pixels.
    const auto *style = _element.ExistingComputedStyle();
    auto zoom = style ? style->UsedZoom() : 1.f;
    // (Scrolling can bring it another layout, which has to find the new zoom.)
    if (auto oldZoom = std::exchange(_zoom, zoom); oldZoom && *oldZoom != zoom)
    {
      auto position = PointF(GetScrollPosition());
      position.Scale(zoom / *oldZoom);
      (void)ScrollToPositionWithoutAnimation(ConstrainedScrollPosition(RoundedPointI(position)));
    }
    UpdateSnapPositions();
    UpdateScrollbars();
    if (auto position = ConstrainedScrollPosition(GetScrollPosition()); position != GetScrollPosition())
    {
      (void)ScrollToPositionWithoutAnimation(position);
    }
    ResnapAfterLayout();
  }

  void ElementScroller::UpdateScrollbars() noexcept
  {
    auto *view = _element.NodeDocument().View();
    const auto *placement = view ? view->Placement() : nullptr;
    auto client = placement ? painting::ClientBoxOf(*placement, _element) : null;
    if (!client)
    {
      return;
    }
    const auto &fragment = *placement->FragmentsOf(_element).front().Fragment;
    const auto *listBox = layout::ListBoxOf(&_element);
    _scrollbarRects = painting::FragmentScrollbarRectsOf(
      fragment, LayoutRect({}, fragment.BorderBoxRect.Size()), listBox != nullptr);
    // A page is what shows inside the scroll padding.
    const auto &style = *_element.ExistingComputedStyle();
    auto page = LayoutRect({}, client->Size());
    Contract(page, css::ExtentForRect(style.GetScrollPaddingBox(), page, style.UsedZoomForLength()));
    UpdateScrollbar(_horizontalScrollbar, ScrollbarOrientation::Horizontal,
                    fragment.HasHorizontalScrollbar ? _scrollbarRects.Horizontal : RectI(),
                    _node.VisibleSize.Width(), _node.ContentsSize.Width(), RoundToInt(page.Width()));
    UpdateScrollbar(_verticalScrollbar, ScrollbarOrientation::Vertical,
                    fragment.HasVerticalScrollbar ? _scrollbarRects.Vertical : RectI(),
                    _node.VisibleSize.Height(), _node.ContentsSize.Height(), RoundToInt(page.Height()));
    if (listBox && _verticalScrollbar)
    {
      // A line is a row, and a page those in view less one.
      auto rows = *painting::ListBoxRows::Of(*placement, *listBox);
      auto rowHeight = rows.RowHeight().ToInt();
      _verticalScrollbar->SetSteps(rowHeight, std::max(1, rows.CountInView() - 1) * rowHeight);
    }
  }

  void ElementScroller::UpdateScrollbar(RefPtr<Scrollbar> &scrollbar, ScrollbarOrientation orientation,
                                        const RectI &rect, int32 visibleSize, int32 contentsSize,
                                        int32 pageSize) noexcept
  {
    if (rect.IsEmpty())
    {
      if (scrollbar)
      {
        WillRemoveScrollbar(*scrollbar, orientation);
        scrollbar = nullptr;
      }
      return;
    }
    if (!scrollbar)
    {
      scrollbar = Scrollbar::CreateNativeScrollbar(*this, orientation, ScrollbarWidthStyle());
      DidAddScrollbar(scrollbar.get(), orientation);
    }
    if (scrollbar->WidthStyle() != ScrollbarWidthStyle())
    {
      scrollbar->UpdateScrollbarThickness();
    }
    if (scrollbar->FrameRect() != rect)
    {
      scrollbar->SetFrameRect(rect);
    }
    scrollbar->SetEnabled(contentsSize > visibleSize);
    scrollbar->SetSteps(Scrollbar::PixelsPerLineStep(pageSize), Scrollbar::PageStep(pageSize));
    scrollbar->SetProportion(visibleSize, contentsSize);
    scrollbar->OffsetDidChange();
  }

  void ElementScroller::UpdateSnapPositions() noexcept
  {
    auto *view = _element.NodeDocument().View();
    const auto *placement = view ? view->Placement() : nullptr;
    const auto &style = *_element.ExistingComputedStyle();
    if (!placement || style.ScrollSnapType().IsNone())
    {
      ClearSnapOffsets();
      return;
    }
    const auto &scroller = placement->FragmentsOf(_element).front();
    List<SnapBox> boxes;
    for (auto *element : _node.SnapElements)
    {
      auto bounds = Maybe<LayoutRect> {};
      for (const auto &placed : placement->FragmentsOf(*element))
      {
        auto rect =
          RectInScroller(*placement, scroller, placement->ToView(placed, placed.Rect).BoundingBox());
        rect.MoveBy(LayoutPoint(GetScrollPosition()));
        // Where it is before it sticks in the scroller.
        rect.Move(scroller.StickyOffset - placed.StickyOffset);
        if (bounds)
        {
          bounds->UniteEvenIfEmpty(rect);
        }
        else
        {
          bounds = rect;
        }
      }
      if (bounds)
      {
        boxes.push_back({element, element->ExistingComputedStyle(), *bounds});
      }
    }
    UpdateSnapOffsets(*this, style, *painting::ClientBoxOf(*placement, _element), boxes);
  }

  ScrollPosition ElementScroller::ScrollToPosition(const ScrollPosition &position,
                                                   const ScrollPositionChangeOptions &options) noexcept
  {
    auto target =
      options.Clamping == ScrollClamping::Clamped ? ConstrainedScrollPosition(position) : position;
    target = ScrollPositionFromOffset(
      ScrollOffsetAdjustedForSnapping(ScrollOffsetFromPosition(target), options.SnapPointSelectionMethod));
    auto previousType = CurrentScrollType();
    SetCurrentScrollType(options.Type);
    if (options.Animated == ScrollIsAnimated::Yes)
    {
      ScrollToPositionWithAnimation(target, options);
    }
    else
    {
      (void)ScrollToPositionWithoutAnimation(target, options.Clamping);
    }
    SetCurrentScrollType(previousType);
    return target;
  }

  LayoutRect ElementScroller::ScrollRectToVisible(const LayoutRect &rect,
                                                  const ScrollRectToVisibleOptions &options) noexcept
  {
    auto *view = _element.NodeDocument().View();
    const auto *placement = view ? view->Placement() : nullptr;
    auto client = placement ? painting::ClientBoxOf(*placement, _element) : null;
    if (!client)
    {
      return rect;
    }

    auto scrollportLocation = [&](const painting::PlacedFragment &placed)
    {
      return placed.Rect.Location() + ToSizeF(PointF(client->Location()));
    };
    auto fromDocument = [&](const LayoutRect &inDocument)
    {
      auto inView = RectF(inDocument);
      inView.MoveBy(-PointF(view->GetScrollPosition()));
      auto local = RectInScroller(*placement, placement->FragmentsOf(_element).front(), inView);
      local.MoveBy(-client->Location());
      return local;
    };

    // The scroll padding narrows the scrollport; growing what's revealed by it has the same effect.
    auto scrollport = LayoutRect({}, client->Size());
    const auto &style = *_element.ExistingComputedStyle();
    auto padding = css::ExtentForRect(style.GetScrollPaddingBox(), scrollport, style.UsedZoomForLength());
    auto target = fromDocument(rect);
    Expand(target, padding);
    auto mustBeVisible = Maybe<LayoutRect> {};
    if (options.VisibilityCheckRect)
    {
      mustBeVisible = fromDocument(*options.VisibilityCheckRect);
      Expand(*mustBeVisible, padding);
    }
    auto revealed =
      GetRectToExposeForScrollIntoView(scrollport, target, options.AlignX, options.AlignY, mustBeVisible);

    auto positionOptions = ScrollPositionChangeOptions::CreateProgrammatic();
    if (view->Frame().GetEventHandler().IsAutoscrolling())
    {
      // An autoscroll moves bit by bit: it snaps when it ends.
      positionOptions.SnapPointSelectionMethod = ScrollSnapPointSelectionMethod::None;
    }
    else if (UseSmoothScrolling(options.Behavior, &_element))
    {
      positionOptions.Animated = ScrollIsAnimated::Yes;
    }
    auto from = GetScrollPosition();
    auto wanted = ConstrainedScrollPosition(from + ToSizeI(RoundedPointI(revealed.Location())));
    if (wanted == from && GetScrollAnimationStatus() == ScrollAnimationStatus::NotAnimating)
    {
      return rect;
    }
    target.Move(-LayoutSize(ScrollToPosition(wanted, positionOptions) - from));

    // Scrolling moved what's in it, but not the box itself.
    placement = view->Placement();
    if (!placement)
    {
      return rect;
    }
    const auto &placed = placement->FragmentsOf(_element).front();
    auto inSpace = RectF(target);
    inSpace.MoveBy(scrollportLocation(placed));
    auto inDocument = placement->ToView(placed, inSpace).BoundingBox();
    inDocument.MoveBy(PointF(view->GetScrollPosition()));
    return LayoutRect(inDocument);
  }

  SizeI ElementScroller::PanBy(const SizeI &delta) noexcept
  {
    auto wanted = GetScrollPosition() + delta;
    auto options = ScrollPositionChangeOptions::CreateProgrammatic();
    options.SnapPointSelectionMethod = ScrollSnapPointSelectionMethod::None;
    (void)ScrollToPosition(wanted, options);
    return wanted - GetScrollPosition();
  }

  bool ElementScroller::CanAutoscroll() const noexcept
  {
    return IsScrollableOrRubberbandable()
           || (_element.HasEditableStyle()
               && (_node.ContentsSize.Width() > _node.VisibleSize.Width()
                   || _node.ContentsSize.Height() > _node.VisibleSize.Height()));
  }

  ScrollPosition ElementScroller::GetScrollPosition() const noexcept
  {
    return _element.BoxScrollPosition();
  }

  void ElementScroller::SetScrollOffset(const ScrollOffset &offset) noexcept
  {
    auto position = ScrollPositionFromOffset(offset);
    if (position == GetScrollPosition())
    {
      return;
    }
    SetIsAwaitingScrollend(true);
    if (auto *listBox = DynamicDowncast<RenderListBox>(_element.Renderer()))
    {
      listBox->ScrollTo(position);
      return;
    }
    // It tells the element, and queues the scroll event.
    if (auto *layerScroller = LayerScroller())
    {
      layerScroller->NotifyScrollPositionChanged(position);
    }
  }

  void ElementScroller::UpdateAnchorPositionedAfterScroll() noexcept
  {
    css::InvalidateAnchoredAfterScroll(_element.NodeDocument());
  }

  void ElementScroller::ScrollDidEnd() noexcept
  {
    if (IsAwaitingScrollend())
    {
      SetIsAwaitingScrollend(false);
      _element.NodeDocument().AddPendingScrollEventTarget(_element, dom::ScrollEventType::Scrollend);
    }
  }

  void ElementScroller::RegisterForAnimatedScroll() noexcept
  {
    if (auto *view = _element.NodeDocument().View())
    {
      view->AddScrollableAreaForAnimatedScroll(*this);
    }
  }

  SizeI ElementScroller::VisibleSize() const noexcept
  {
    return _node.VisibleSize;
  }

  SizeI ElementScroller::ContentsSize() const noexcept
  {
    return _node.ContentsSize;
  }

  SizeI ElementScroller::ReachableTotalContentsSize() const noexcept
  {
    return SizeI(UserScrollsHorizontally() ? _node.ContentsSize.Width() : _node.VisibleSize.Width(),
                 UserScrollsVertically() ? _node.ContentsSize.Height() : _node.VisibleSize.Height());
  }

  bool ElementScroller::UserScrollsHorizontally() const noexcept
  {
    const auto *style = _element.ExistingComputedStyle();
    if (!style)
    {
      return false;
    }
    auto overflow = style->OverflowX();
    return !layout::ListBoxOf(&_element) && _node.ContentsSize.Width() > _node.VisibleSize.Width()
           && (overflow == css::computed::Overflow::Scroll || overflow == css::computed::Overflow::Auto);
  }

  bool ElementScroller::UserScrollsVertically() const noexcept
  {
    const auto *style = _element.ExistingComputedStyle();
    if (!style)
    {
      return false;
    }
    auto overflow = style->OverflowY();
    return _node.ContentsSize.Height() > _node.VisibleSize.Height()
           && (overflow == css::computed::Overflow::Scroll || overflow == css::computed::Overflow::Auto
               || layout::ListBoxOf(&_element));
  }

  bool ElementScroller::IsScrollableOrRubberbandable() const noexcept
  {
    return UserScrollsHorizontally() || UserScrollsVertically();
  }

  bool ElementScroller::ScrollAnimatorEnabled() const noexcept
  {
    // The wheel scrolls list boxes at once.
    return _element.NodeDocument().GetSettings().ScrollAnimatorEnabled && !layout::ListBoxOf(&_element);
  }

  Scrollbar *ElementScroller::HorizontalScrollbar() const noexcept
  {
    return _horizontalScrollbar.get();
  }

  Scrollbar *ElementScroller::VerticalScrollbar() const noexcept
  {
    return _verticalScrollbar.get();
  }

  ScrollbarWidth ElementScroller::ScrollbarWidthStyle() const noexcept
  {
    return css::ToPlatform<css::computed::ScrollbarWidth> {}(
      _element.ExistingComputedStyle()->ScrollbarWidth());
  }

  Maybe<ScrollbarColor> ElementScroller::ScrollbarColorStyle() const noexcept
  {
    return css::used::ScrollbarColor(*_element.ExistingComputedStyle());
  }

  bool ElementScroller::UseDarkAppearanceForScrollbars() const noexcept
  {
    return _element.NodeDocument().UseDarkAppearance(_element.ExistingComputedStyle());
  }

  void ElementScroller::InvalidateScrollbar(Scrollbar &scrollbar, const RectI &rect) noexcept
  {
    // The render tree's may have a layer of its own, which is all there is to repaint.
    auto *layerScroller = layout::ListBoxOf(&_element) ? nullptr : LayerScroller();
    if (auto *layerScrollbar = !layerScroller ? nullptr
                               : scrollbar.Orientation() == ScrollbarOrientation::Vertical
                                 ? layerScroller->VerticalScrollbar()
                                 : layerScroller->HorizontalScrollbar())
    {
      layerScroller->InvalidateScrollbar(*layerScrollbar, rect);
      return;
    }
    // FIXME: Only the scrollbar.
    _element.MarkForLayout(dom::LayoutMark::NeedsRepaint);
    if (auto *box = DynamicDowncast<RenderBox>(_element.Renderer()); box && box->Parent())
    {
      auto repainted = rect;
      repainted.MoveBy(scrollbar.FrameRect().Location());
      auto inBox = LayoutRect(repainted);
      box->FlipForWritingMode(inBox);
      box->RepaintRectangle(inBox);
    }
  }

  PointI ElementScroller::ConvertFromContainingViewToScrollbar(const Scrollbar &scrollbar,
                                                               const PointI &parentPoint) const noexcept
  {
    auto *view = _element.NodeDocument().View();
    const auto *placement = view ? view->Placement() : nullptr;
    auto fragments = placement ? placement->FragmentsOf(_element) : Span<const painting::PlacedFragment> {};
    auto local = fragments.empty() ? null : placement->FromView(fragments.front(), PointF(parentPoint));
    if (!local)
    {
      return parentPoint;
    }
    return RoundedPointI(*local - ToSizeF(fragments.front().Rect.Location()))
           - ToSizeI(scrollbar.FrameRect().Location());
  }

  bool ElementScroller::IsScrollCornerVisible() const noexcept
  {
    return !_scrollbarRects.Corner.IsEmpty();
  }

  RectI ElementScroller::ScrollCornerRect() const noexcept
  {
    return _scrollbarRects.Corner;
  }

  ScrollableArea *ElementScroller::EnclosingScrollableArea() const noexcept
  {
    auto *view = _element.NodeDocument().View();
    const auto *tree = view ? view->ScrollContainers() : nullptr;
    const auto *node = tree ? tree->NodeOf(_element) : nullptr;
    return node && node->Parent ? view->ScrollerOf(*tree->Nodes()[*node->Parent].ScrolledElement) : nullptr;
  }

  bool ElementScroller::ShouldPlaceVerticalScrollbarOnLeft() const noexcept
  {
    return css::computed::ShouldPlaceVerticalScrollbarOnLeft(*_element.ExistingComputedStyle());
  }

  OverscrollBehavior ElementScroller::HorizontalOverscrollBehavior() const noexcept
  {
    return css::ConvertToPlatform(_element.ExistingComputedStyle()->OverscrollBehaviorX());
  }

  OverscrollBehavior ElementScroller::VerticalOverscrollBehavior() const noexcept
  {
    return css::ConvertToPlatform(_element.ExistingComputedStyle()->OverscrollBehaviorY());
  }

  RenderLayerScrollableArea *ElementScroller::LayerScroller() const noexcept
  {
    const auto *box = DynamicDowncast<RenderBox>(_element.Renderer());
    return box && box->HasLayer() ? box->Layer()->GetScrollableArea() : nullptr;
  }
}
