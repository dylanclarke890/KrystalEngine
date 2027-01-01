#include "Krystal.Web/Page/FrameView.hpp"
#include "Krystal.Colour/ColourBlending.hpp"
#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Memory/NeverDestroyed.hpp"
#include "Krystal.Core/Strings/ASCII.hpp"
#include "Krystal.Core/Utils/SetForScope.hpp"
#include "Krystal.Net/UrlParser.hpp"
#include "Krystal.Web/Accessibility/AXObjectCache.hpp"
#include "Krystal.Web/Animation/KeyframeEffectStack.hpp"
#include "Krystal.Web/BoxLayout/Positioned/AnchorScroll.hpp"
#include "Krystal.Web/CSS/AnchorPosition/AnchorResolution.hpp"
#include "Krystal.Web/CSS/AnchorPosition/AnchorScrollAdjuster.hpp"
#include "Krystal.Web/CSS/AnchorPosition/DefaultAnchor.hpp"
#include "Krystal.Web/CSS/AnchorPosition/RememberedAnchorScroll.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/HighlightApi/HighlightRegistry.hpp"
#include "Krystal.Web/CSS/Images/ElementImages.hpp"
#include "Krystal.Web/CSS/MediaQueries/MediaQuery.hpp"
#include "Krystal.Web/CSS/Resolution/Styleable.hpp"
#include "Krystal.Web/CSS/Resolution/TreeScopeStyle.hpp"
#include "Krystal.Web/CSS/Scrollbars/Computed/ScrollbarsQueries.hpp"
#include "Krystal.Web/CSS/Scrollbars/Computed/ScrollbarWidth.hpp"
#include "Krystal.Web/CSS/Scrollbars/Used/ScrollbarColor.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/DOM/Traversal/TreeTraversal.hpp"
#include "Krystal.Web/DOM/Trees/TreeQueries.hpp"
#include "Krystal.Web/Editing/RenderedContent.hpp"
#include "Krystal.Web/Editing/Selection/FrameSelection.hpp"
#include "Krystal.Web/Editing/Selection/TemporarySelectionChange.hpp"
#include "Krystal.Web/Editing/Selection/VisiblePosition.hpp"
#include "Krystal.Web/Editing/TextIterator.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContext.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContextStateSaver.hpp"
#include "Krystal.Web/Graphics/Layers/GraphicsLayer.hpp"
#include "Krystal.Web/HTML/Elements/HTMLBodyElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLHtmlElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLSelectElement.hpp"
#include "Krystal.Web/HTML/EventLoop/EventLoop.hpp"
#include "Krystal.Web/HTML/Images/ImageDocument.hpp"
#include "Krystal.Web/HTML/Interaction/FindRevealAlgorithms.hpp"
#include "Krystal.Web/HTML/Interaction/Focus/FocusAlgorithms.hpp"
#include "Krystal.Web/HTML/Window.hpp"
#include "Krystal.Web/Input/Internals/EventHandler.hpp"
#include "Krystal.Web/Page/Clients/WebClient.hpp"
#include "Krystal.Web/Page/FragmentLayers.hpp"
#include "Krystal.Web/Page/Frame.hpp"
#include "Krystal.Web/Page/FrameFragments.hpp"
#include "Krystal.Web/Page/Scrolling/ElementScroller.hpp"
#include "Krystal.Web/Page/Scrolling/ScrollAnchoringController.hpp"
#include "Krystal.Web/Page/Scrolling/ScrollBehavior.hpp"
#include "Krystal.Web/Page/Scrolling/ScrollSnapOffsetsInfo.hpp"
#include "Krystal.Web/Page/Scrolling/ScrollTree.hpp"
#include "Krystal.Web/Page/Settings.hpp"
#include "Krystal.Web/Page/VisualViewport.hpp"
#include "Krystal.Web/Painting/Layers/LayerQueries.hpp"
#include "Krystal.Web/Painting/Placement/FragmentPlacement.hpp"
#include "Krystal.Web/Platform/Scrolling/ScrollAlignment.hpp"
#include "Krystal.Web/Platform/Scrolling/ScrollAnimator.hpp"
#include "Krystal.Web/Platform/Scrolling/ScrollbarTheme.hpp"
#include "Krystal.Web/Rendering/FormControls/RenderListBox.hpp"
#include "Krystal.Web/Rendering/Iterators/RenderDescendantIterator.hpp"
#include "Krystal.Web/Rendering/Layers/RenderLayer.hpp"
#include "Krystal.Web/Rendering/Layers/RenderLayerBacking.hpp"
#include "Krystal.Web/Rendering/Layers/RenderLayerCompositor.hpp"
#include "Krystal.Web/Rendering/Layers/RenderLayerScrollableArea.hpp"
#include "Krystal.Web/Rendering/Painting/BackgroundPainter.hpp"
#include "Krystal.Web/Rendering/Painting/PaintInfo.hpp"
#include "Krystal.Web/Rendering/RenderBox.hpp"
#include "Krystal.Web/Rendering/RenderElement.hpp"
#include "Krystal.Web/Rendering/RenderLayerModelObject.hpp"
#include "Krystal.Web/Rendering/RenderObject.hpp"
#include "Krystal.Web/Rendering/RenderView.hpp"
#include "Krystal.Web/SVG/Elements/SVGElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGSvgElement.hpp"
#include "Krystal.Web/SVG/SVGDocument.hpp"

namespace krys::web
{
  FrameView::FrameView(web::Frame &frame) noexcept
      : _frame(CreateWeakPtr(&frame)), _mediaType(css::mq::ScreenAtom()), _layoutContext(*this),
        _delayedScrollToFocusedElementTimer(*this, &FrameView::ScrollToFocusedElementTimerFired)
  {
    _scrollAnchoringController = CreateUnique<ScrollAnchoringController>(*this);
  }

  FrameView::~FrameView() noexcept = default;

  namespace
  {
    /// @brief Whether a new view for the frame starts shown: when the frame is visible.
    KRYS_NODISCARD bool NewViewStartsShown(const web::Frame &frame) noexcept
    {
      return frame.IsVisible();
    }
  }

  Ref<FrameView> FrameView::Create(web::Frame &frame) noexcept
  {
    Ref<FrameView> view = AdoptRef(*new FrameView(frame));
    if (NewViewStartsShown(frame))
    {
      view->Show();
    }
    return view;
  }

  Ref<FrameView> FrameView::Create(web::Frame &frame, const SizeI &initialSize) noexcept
  {
    Ref<FrameView> view = AdoptRef(*new FrameView(frame));
    view->_frameRect = RectI(view->_frameRect.Location(), initialSize);
    if (NewViewStartsShown(frame))
    {
      view->Show();
    }
    return view;
  }

  void FrameView::Show() noexcept
  {
    _selfVisible = true;
    // FIXME: Pausing speculative tiling for the main frame, once there's tiling.
  }

  void FrameView::Hide() noexcept
  {
    _selfVisible = false;
  }

  web::Frame &FrameView::Frame() const noexcept
  {
    krys_assert_msg(_frame, "a view doesn't outlive its frame");
    return *_frame;
  }

  const RenderView *FrameView::GetRenderView() const noexcept
  {
    auto *document = Frame().Document();
    return document ? document->GetRenderView() : nullptr;
  }

  void FrameView::SetFrameRect(const RectI &newRect) noexcept
  {
    Ref protectedThis = ShareRef(*this);
    RectI oldRect = FrameRect();
    if (newRect == oldRect)
    {
      return;
    }

    _frameRect = newRect;
    RepaintEntireView();

    if (!_useFixedLayout && oldRect.Size() != newRect.Size())
    {
      AvailableContentSizeChanged(AvailableSizeChangeReason::AreaSizeChanged);
    }

    if (auto *renderView = GetRenderViewForUpdate())
    {
      if (renderView->UsesCompositing())
      {
        renderView->Compositor().FrameViewDidChangeSize();
      }
    }

    ViewportContentsChanged();

    if (auto *imageDocument = DynamicDowncast<ImageDocument>(Frame().Document()))
    {
      imageDocument->DidChangeViewSize();
    }
  }

  void FrameView::Resize(const SizeI &size) noexcept
  {
    SetFrameRect(RectI(_frameRect.Location(), size));
  }

  void FrameView::RepaintContentRectangle(const RectI &rect) noexcept
  {
    // Damage is kept while the view is off screen, so the host paints it once the view is shown.
    InvalidateRect(ContentsToView(rect));
  }

  void FrameView::InvalidateRect(const RectI &rect) noexcept
  {
    auto damage = Intersection(rect, RectI(PointI(), _frameRect.Size()));
    if (damage.IsEmpty())
    {
      return;
    }
    _damage.Unite(Region(damage));
    // The host paints the damage in its next frame.
    if (auto *frame = _frame.get())
    {
      frame->GetWebClient().InvalidateContentsAndRootView(damage);
      if (auto *document = frame->Document())
      {
        document->ScheduleRenderingUpdate({});
      }
    }
  }

  void FrameView::RepaintEntireView() noexcept
  {
    _changedArea.AddAll();
    InvalidateRect(RectI(PointI(), _frameRect.Size()));
  }

  void FrameView::InvalidateScrollbar(Scrollbar &scrollbar, const RectI &rect) noexcept
  {
    _changedArea.AddScrollbar(scrollbar.FrameRect());
    if (&scrollbar == _horizontalScrollbar.get())
    {
      if (GraphicsLayer *graphicsLayer = LayerForHorizontalScrollbar())
      {
        graphicsLayer->SetNeedsDisplay();
        graphicsLayer->SetContentsNeedsDisplay();
        return;
      }
    }
    else if (&scrollbar == _verticalScrollbar.get())
    {
      if (GraphicsLayer *graphicsLayer = LayerForVerticalScrollbar())
      {
        graphicsLayer->SetNeedsDisplay();
        graphicsLayer->SetContentsNeedsDisplay();
        return;
      }
    }

    // The frame view's scrollbars are in its coordinates.
    auto damage = rect;
    damage.MoveBy(scrollbar.Location());
    InvalidateRect(damage);
  }

  Region FrameView::TakeDamage() noexcept
  {
    return std::exchange(_damage, Region {});
  }

  Maybe<ScrolledContents> FrameView::TakeScrolledContents() noexcept
  {
    return std::exchange(_scrolledContents, null);
  }

  void FrameView::ScrollHostContents(const SizeI &scrollDelta, const RectI &rectToScroll) noexcept
  {
    if (rectToScroll.IsEmpty())
    {
      return;
    }

    // The compositor moves a composited page's contents: the host has nothing to move.
    if (auto *renderView = GetRenderViewForUpdate(); renderView && renderView->UsesCompositing())
    {
      return;
    }

    // Moves that haven't been painted yet add up, while they move the same rect; otherwise all of it is
    // painted again.
    if (_scrolledContents && _scrolledContents->Rect != rectToScroll)
    {
      _scrolledContents = null;
      InvalidateRect(rectToScroll);
      return;
    }
    if (_scrolledContents)
    {
      _scrolledContents->Delta += scrollDelta;
    }
    else
    {
      _scrolledContents = ScrolledContents {.Delta = scrollDelta, .Rect = rectToScroll};
    }

    // The damage in the rect moves with the contents.
    Region moved = _damage;
    moved.Intersect(Region(rectToScroll));
    moved.Translate(scrollDelta);
    moved.Intersect(Region(rectToScroll));
    _damage.Subtract(Region(rectToScroll));
    _damage.Unite(moved);

    // What comes into view is painted.
    Region exposed(rectToScroll);
    exposed.Subtract(Region(RectI(rectToScroll.Location() + scrollDelta, rectToScroll.Size())));
    for (const auto &rect : exposed.Rects())
    {
      InvalidateRect(rect);
    }
    if (exposed.IsEmpty())
    {
      // Nothing came into view, but the contents still moved: the host has a frame to paint.
      if (auto *frame = _frame.get())
      {
        if (auto *document = frame->Document())
        {
          document->ScheduleRenderingUpdate({});
        }
      }
    }
  }

  RectI FrameView::RectToCopyOnScroll() const noexcept
  {
    RectI scrollViewRect(0, 0, VisibleWidth(), VisibleHeight());
    if (ShouldPlaceVerticalScrollbarOnLeft() && _verticalScrollbar)
    {
      scrollViewRect.Move(_verticalScrollbar->OccupiedWidth(), 0);
    }
    return scrollViewRect;
  }

  void FrameView::ScrollContents(const SizeI &scrollDelta) noexcept
  {
    RectI clipRect(PointI(), _frameRect.Size());
    RectI scrollViewRect = RectToCopyOnScroll();
    RectI updateRect = clipRect;
    updateRect.Intersect(scrollViewRect);

    if (!UseSlowRepaints())
    {
      if (!ScrollContentsFastPath(-scrollDelta, scrollViewRect))
      {
        ScrollContentsSlowPath(updateRect);
      }
    }
    else
    {
      // Nothing can be moved: all of it is painted again.
      ScrollContentsSlowPath(updateRect);
    }

    // The pan scroll icon stays where the pan started while the contents move under it, so what's around it
    // is painted again.
    if (_panScrollIconPosition)
    {
      int32 length =
        2 * (PanScrollIconSize + std::max(std::abs(scrollDelta.Width()), std::abs(scrollDelta.Height())));
      RectI panScrollIconDirtyRect(_panScrollIconPosition->X() - length / 2,
                                   _panScrollIconPosition->Y() - length / 2, length, length);
      panScrollIconDirtyRect.Intersect(clipRect);
      InvalidateRect(panScrollIconDirtyRect);
    }
  }

  bool FrameView::ScrollContentsFastPath(const SizeI &scrollDelta, const RectI &rectToScroll) noexcept
  {
    if (_viewportConstrainedObjects.empty())
    {
      ScrollHostContents(scrollDelta, rectToScroll);
      return true;
    }

    bool isCompositedContentLayer = UsesCompositedScrolling();

    // The rects of the fixed objects showing in rectToScroll, which stay put while the rest moves.
    Region regionToUpdate;
    for (const auto *renderer : _viewportConstrainedObjects)
    {
      if (!css::computed::IsViewportConstrained(renderer->Style().Position()))
      {
        continue;
      }
      if (renderer->IsComposited())
      {
        continue;
      }

      // A fixed object always has a layer.
      krys_debug_assert(renderer->HasLayer());
      auto *layer = renderer->Layer();
      if (!layer)
      {
        continue;
      }

      if (layer->GetViewportConstrainedNotCompositedReason() == RenderLayer::NotCompositedForBoundsOutOfView
          || layer->GetViewportConstrainedNotCompositedReason()
               == RenderLayer::NotCompositedForNoVisibleContent)
      {
        // An invisible fixed layer has nothing to paint.
        continue;
      }

      if (layer->HasAncestorWithFilterOutsets())
      {
        // A blur or drop shadow on an ancestor paints outside the fixed layer, and moving the contents would
        // carry that around the page: the whole view is painted again instead.
        return false;
      }

      // The repaint rects are whole pixels, so the layer's rect is enclosed rather than snapped.
      RectI updateRect = EnclosingRectI(layer->RepaintRectIncludingNonCompositingDescendants());
      updateRect = ContentsToView(updateRect);
      if (!isCompositedContentLayer)
      {
        updateRect.Intersect(rectToScroll);
      }
      if (!updateRect.IsEmpty())
      {
        regionToUpdate.Unite(Region(updateRect));
      }
    }

    // Move the contents, then paint what the fixed objects leave behind and cover.
    ScrollHostContents(scrollDelta, rectToScroll);

    for (auto updateRect : regionToUpdate.Rects())
    {
      RectI scrolledRect = updateRect;
      scrolledRect.Move(scrollDelta);
      updateRect.Unite(scrolledRect);
      if (isCompositedContentLayer)
      {
        updateRect = ViewToContents(updateRect);
        krys_debug_assert(GetRenderView());
        GetRenderViewForUpdate()->Layer()->SetBackingNeedsRepaintInRect(LayoutRect(updateRect));
        continue;
      }
      updateRect.Intersect(rectToScroll);
      InvalidateRect(updateRect);
    }

    return true;
  }

#pragma region Compositing

  void FrameView::WillRecalcStyle() noexcept
  {
    ChooseScrollAnchors();
    auto *renderView = GetRenderViewForUpdate();
    if (!renderView)
    {
      return;
    }

    renderView->Compositor().WillRecalcStyle();
  }

  void FrameView::SetIsInWindow(bool isInWindow) noexcept
  {
    // FIXME: Widgets (setParentVisible), once there are any.
    if (auto *renderView = GetRenderViewForUpdate())
    {
      renderView->SetIsInWindow(isInWindow);
    }
  }

  bool FrameView::FlushCompositingState() noexcept
  {
    auto *renderView = GetRenderViewForUpdate();
    if (!renderView)
    {
      return true; // Without a render view there's nothing to flush, now or later.
    }

    // Flushing before a pending layout would paint the layers' contents unlaid out; the next update flushes.
    if (_layoutContext.NeedsLayout())
    {
      return false;
    }

    renderView->Compositor().FlushPendingLayerChanges();

    return true;
  }

  bool FrameView::UsesCompositedScrolling() const noexcept
  {
    auto *renderView = GetRenderViewForUpdate();
    if (renderView && renderView->IsComposited())
    {
      GraphicsLayer *layer = renderView->Layer()->Backing()->GetGraphicsLayer();
      if (layer && layer->DrawsContent())
      {
        return true;
      }
    }

    return false;
  }

  void FrameView::SetNeedsCompositingConfigurationUpdate() noexcept
  {
    auto *renderView = GetRenderViewForUpdate();
    if (renderView && renderView->UsesCompositing())
    {
      if (auto *rootLayer = renderView->Layer())
      {
        rootLayer->SetNeedsCompositingConfigurationUpdate();
      }
      renderView->Compositor().ScheduleCompositingLayerUpdate();
    }
  }

  void FrameView::SetNeedsCompositingGeometryUpdate() noexcept
  {
    auto *renderView = GetRenderViewForUpdate();
    if (renderView && renderView->UsesCompositing())
    {
      if (auto *rootLayer = renderView->Layer())
      {
        rootLayer->SetNeedsCompositingGeometryUpdate();
      }
      renderView->Compositor().ScheduleCompositingLayerUpdate();
    }
  }

  void FrameView::SetDescendantsNeedUpdateBackingAndHierarchyTraversal() noexcept
  {
    auto *renderView = GetRenderViewForUpdate();
    if (renderView && renderView->UsesCompositing())
    {
      if (auto *rootLayer = renderView->Layer())
      {
        rootLayer->SetDescendantsNeedUpdateBackingAndHierarchyTraversal();
      }
      renderView->Compositor().ScheduleCompositingLayerUpdate();
    }
  }

  GraphicsLayer *FrameView::LayerForHorizontalScrollbar() const noexcept
  {
    auto *renderView = GetRenderViewForUpdate();
    if (!renderView || !renderView->UsesCompositing())
    {
      return nullptr;
    }
    return renderView->Compositor().LayerForHorizontalScrollbar();
  }

  GraphicsLayer *FrameView::LayerForVerticalScrollbar() const noexcept
  {
    auto *renderView = GetRenderViewForUpdate();
    if (!renderView || !renderView->UsesCompositing())
    {
      return nullptr;
    }
    return renderView->Compositor().LayerForVerticalScrollbar();
  }

  GraphicsLayer *FrameView::LayerForScrollCorner() const noexcept
  {
    auto *renderView = GetRenderViewForUpdate();
    if (!renderView || !renderView->UsesCompositing())
    {
      return nullptr;
    }
    return renderView->Compositor().LayerForScrollCorner();
  }

  namespace
  {
    void PositionScrollbarLayer(GraphicsLayer *graphicsLayer, Scrollbar *scrollbar) noexcept
    {
      if (!graphicsLayer || !scrollbar)
      {
        return;
      }

      RectI scrollbarRect = scrollbar->FrameRect();
      graphicsLayer->SetPosition(PointF(scrollbarRect.Location()));

      if (SizeF(scrollbarRect.Size()) == graphicsLayer->Size())
      {
        return;
      }

      graphicsLayer->SetSize(SizeF(scrollbarRect.Size()));

      if (graphicsLayer->UsesContentsLayer())
      {
        graphicsLayer->SetContentsRect(
          RectF(0, 0, static_cast<float>(scrollbarRect.Width()), static_cast<float>(scrollbarRect.Height())));
        return;
      }

      graphicsLayer->SetDrawsContent(true);
      graphicsLayer->SetNeedsDisplay();
    }

    void PositionScrollCornerLayer(GraphicsLayer *graphicsLayer, const RectI &cornerRect) noexcept
    {
      if (!graphicsLayer)
      {
        return;
      }
      graphicsLayer->SetDrawsContent(!cornerRect.IsEmpty());
      graphicsLayer->SetPosition(PointF(cornerRect.Location()));
      if (SizeF(cornerRect.Size()) != graphicsLayer->Size())
      {
        graphicsLayer->SetNeedsDisplay();
      }
      graphicsLayer->SetSize(SizeF(cornerRect.Size()));
    }
  }

  void FrameView::PositionScrollbarLayers() noexcept
  {
    PositionScrollbarLayer(LayerForHorizontalScrollbar(), _horizontalScrollbar.get());
    PositionScrollbarLayer(LayerForVerticalScrollbar(), _verticalScrollbar.get());
    PositionScrollCornerLayer(LayerForScrollCorner(), ScrollCornerRect());
  }

  void FrameView::InvalidateScrollCorner(const RectI &rect) noexcept
  {
    if (GraphicsLayer *graphicsLayer = LayerForScrollCorner())
    {
      graphicsLayer->SetNeedsDisplay();
      return;
    }

    InvalidateRect(rect);
  }

  Colour FrameView::DocumentBackgroundColor() const noexcept
  {
    // The root's and the body's background colours over the view's base colour; background images aren't
    // taken into account. An invalid colour when there's nothing to go on.
    // FIXME: The fullscreen document and element, once there's fullscreen.
    auto *backgroundDocument = Frame().Document();
    if (!backgroundDocument)
    {
      return Colour();
    }

    auto *htmlElement = backgroundDocument->DocumentElement().get();
    auto *bodyElement = backgroundDocument->BodyOrFrameset();

    Colour htmlBackgroundColor;
    Colour bodyBackgroundColor;
    if (htmlElement && htmlElement->BoxStyle())
    {
      htmlBackgroundColor =
        htmlElement->BoxStyle()->ColorResolvingCurrentColor(css::PropertyId::BackgroundColor);
    }
    if (bodyElement && bodyElement->BoxStyle())
    {
      bodyBackgroundColor =
        bodyElement->BoxStyle()->ColorResolvingCurrentColor(css::PropertyId::BackgroundColor);
    }

    if (!bodyBackgroundColor.IsValid())
    {
      if (!htmlBackgroundColor.IsValid())
      {
        return Colour();
      }
      return BlendSourceOver(BaseBackgroundColor(), htmlBackgroundColor);
    }

    if (!htmlBackgroundColor.IsValid())
    {
      return BlendSourceOver(BaseBackgroundColor(), bodyBackgroundColor);
    }

    // The base colour isn't the document's, but without it a translucent document colour would be no use.
    return BlendSourceOver(BlendSourceOver(BaseBackgroundColor(), htmlBackgroundColor), bodyBackgroundColor);
  }

  css::computed::ScrollbarGutter FrameView::ScrollbarGutterStyle() const noexcept
  {
    auto *document = Frame().Document();
    auto *documentElement = document ? dom::TreeQueries::DocumentElement(*document) : nullptr;
    if (const auto *style = documentElement ? documentElement->BoxStyle() : nullptr)
    {
      return style->ScrollbarGutter();
    }
    return css::keywords::Auto {};
  }

  int32 FrameView::ScrollbarGutterWidth(bool isHorizontalWritingMode) const noexcept
  {
    if (_verticalScrollbar && _verticalScrollbar->IsOverlayScrollbar())
    {
      return 0;
    }

    // A stable gutter keeps the scrollbar's space without it.
    auto &theme = ScrollbarTheme::Theme();
    if (!_verticalScrollbar && !(ScrollbarGutterStyle().IsAuto() || theme.UsesOverlayScrollbars())
        && isHorizontalWritingMode)
    {
      return theme.ScrollbarThickness(ScrollbarWidthStyle());
    }

    if (!_verticalScrollbar)
    {
      return 0;
    }

    return _verticalScrollbar->Width();
  }

  SizeI FrameView::TotalScrollbarSpace() const noexcept
  {
    SizeI scrollbarGutter(HorizontalScrollbarIntrusion(), VerticalScrollbarIntrusion());

    if (IsHorizontalWritingMode())
    {
      if (ScrollbarGutterStyle().IsStableBothEdges())
      {
        scrollbarGutter.SetWidth(ScrollbarGutterWidth() * 2);
      }
      else
      {
        scrollbarGutter.SetWidth(ScrollbarGutterWidth());
      }
    }
    return scrollbarGutter;
  }

  bool FrameView::IsHorizontalWritingMode() const noexcept
  {
    auto *renderView = GetRenderView();
    return renderView && renderView->GetWritingMode().IsHorizontal();
  }

  int32 FrameView::InsetForLeftScrollbarSpace() const noexcept
  {
    if (ScrollbarGutterStyle().IsStableBothEdges())
    {
      return ScrollbarGutterWidth();
    }
    if (ShouldPlaceVerticalScrollbarOnLeft())
    {
      return _verticalScrollbar ? _verticalScrollbar->OccupiedWidth() : 0;
    }
    return 0;
  }

  PointF FrameView::PositionForRootContentLayer() const noexcept
  {
    // FIXME: Obscured content insets and header layers, once there are any.
    return PointF(static_cast<float>(-ScrollOrigin().X()), static_cast<float>(-ScrollOrigin().Y()));
  }

  LayoutRect FrameView::FixedScrollableAreaBoundsInflatedForScrolling(
    const LayoutRect &uninflatedBounds) const noexcept
  {
    // FIXME: Visual viewports (layoutViewportRect, unscaledMinimumScrollPosition), once there are any.
    LayoutPoint scrollPosition = ScrollPositionRespectingCustomFixedPosition();
    LayoutSize topLeftExpansion = scrollPosition - LayoutPoint(MinimumScrollPosition());
    LayoutSize bottomRightExpansion = LayoutPoint(MaximumScrollPosition()) - scrollPosition;

    return LayoutRect(uninflatedBounds.Location() - topLeftExpansion,
                      uninflatedBounds.Size() + topLeftExpansion + bottomRightExpansion);
  }

  void FrameView::UpdateCompositingLayersAfterScrolling() noexcept
  {
    if (!_layoutContext.IsLayoutNested() && !_viewportConstrainedObjects.empty())
    {
      if (auto *renderView = GetRenderViewForUpdate())
      {
        renderView->Compositor().UpdateCompositingLayers(CompositingUpdateType::OnScroll);
      }
    }
  }

  void FrameView::AddedOrRemovedScrollbar() noexcept
  {
    if (auto *renderView = GetRenderViewForUpdate())
    {
      if (renderView->UsesCompositing())
      {
        renderView->Compositor().FrameViewDidAddOrRemoveScrollbars();
      }
    }

    // FIXME: The inspector, once there is one.
  }

#pragma endregion

  void FrameView::ScrollContentsSlowPath(const RectI &updateRect) noexcept
  {
    RepaintSlowRepaintObjects();

    InvalidateRect(updateRect);
  }

  void FrameView::RepaintSlowRepaintObjects() noexcept
  {
    // Fixed backgrounds don't move with the contents, so their renderers are painted again after a scroll,
    // composited or not.
    for (const auto *renderer : _slowRepaintObjects)
    {
      renderer->RepaintSlowRepaintObject();
    }
  }

  bool FrameView::UseSlowRepaints() const noexcept
  {
    // Only the slow repaint objects decide it: the host moves the page's own pixels, so neither opaque
    // contents nor a window to copy into come into it.
    // FIXME: Frames in frames use their parent's, once there are any.
    return HasSlowRepaintObjects();
  }

  void FrameView::AddSlowRepaintObject(const RenderElement &renderer) noexcept
  {
    // FIXME: The enclosing layer's scrolling tree update, once there's a scrolling tree.
    _slowRepaintObjects.insert(&renderer);
  }

  void FrameView::RemoveSlowRepaintObject(const RenderElement &renderer) noexcept
  {
    _slowRepaintObjects.erase(&renderer);
  }

  bool FrameView::HasSlowRepaintObject(const RenderElement &renderer) const noexcept
  {
    return _slowRepaintObjects.contains(&renderer);
  }

  void FrameView::AddViewportConstrainedObject(const RenderLayerModelObject &object) noexcept
  {
    // FIXME: The scrolling coordinator (and the anchor-positioned viewport-constrained objects it can't
    // scroll), once there's one.
    _viewportConstrainedObjects.insert(&object);
  }

  void FrameView::RemoveViewportConstrainedObject(const RenderLayerModelObject &object) noexcept
  {
    _viewportConstrainedObjects.erase(&object);
  }

  SizeI FrameView::GetLayoutSize() const noexcept
  {
    return _fixedLayoutSize.IsEmpty() || !_useFixedLayout ? UnobscuredContentRect().Size() : _fixedLayoutSize;
  }

  void FrameView::SetFixedLayoutSize(const SizeI &newSize) noexcept
  {
    if (FixedLayoutSize() == newSize)
    {
      return;
    }

    _fixedLayoutSize = newSize;
    if (_useFixedLayout)
    {
      AvailableContentSizeChanged(AvailableSizeChangeReason::AreaSizeChanged);
    }
  }

  void FrameView::SetUseFixedLayout(bool enable) noexcept
  {
    if (UseFixedLayout() == enable)
    {
      return;
    }
    _useFixedLayout = enable;
    if (!_fixedLayoutSize.IsEmpty())
    {
      AvailableContentSizeChanged(AvailableSizeChangeReason::AreaSizeChanged);
    }
  }

  RectI FrameView::VisibleContentRectInternal(
    VisibleContentRectIncludesScrollbars scrollbarInclusion) const noexcept
  {
    return UnobscuredContentRect(scrollbarInclusion);
  }

  RectI
    FrameView::UnobscuredContentRect(VisibleContentRectIncludesScrollbars scrollbarInclusion) const noexcept
  {
    // FIXME: Less the obscured content insets and the visible content scale, once there are those.
    return RectI(_scrollPosition, SizeForVisibleContent(scrollbarInclusion));
  }

  SizeI
    FrameView::SizeForVisibleContent(VisibleContentRectIncludesScrollbars scrollbarInclusion) const noexcept
  {
    SizeI scrollbarSpace;
    if (!ScrollbarGutterStyle().IsAuto() && scrollbarInclusion == VisibleContentRectIncludesScrollbars::No)
    {
      scrollbarSpace = TotalScrollbarSpace();
    }
    else if (scrollbarInclusion == VisibleContentRectIncludesScrollbars::No)
    {
      scrollbarSpace = ScrollbarIntrusion();
    }

    return SizeI(Width() - scrollbarSpace.Width(), Height() - scrollbarSpace.Height()).ExpandedTo(SizeI());
  }

  void FrameView::SetTransparent(bool isTransparent) noexcept
  {
    _changedArea.AddAll();
    if (_isTransparent == isTransparent)
    {
      return;
    }

    _isTransparent = isTransparent;
    _layoutContext.SetNeedsLayoutAfterViewConfigurationChange();
    SetNeedsCompositingConfigurationUpdate();
  }

  void FrameView::SetBaseBackgroundColor(const Colour &backgroundColor) noexcept
  {
    _baseBackgroundColor = backgroundColor.IsValid() ? backgroundColor : Colour(Colour::white);
    _changedArea.AddAll();
    RecalculateScrollbarOverlayStyle();
  }

  Maybe<LayoutSize> FrameView::LayeredScrollOffset(const Node &scroller) const noexcept
  {
    return _fragments ? _fragments->LayeredScrollOffset(scroller, *this) : Maybe<LayoutSize> {};
  }

  HashMap<const Node *, LayoutSize> FrameView::StickyOffsets() const noexcept
  {
    return _fragments ? _fragments->StickyOffsetsIn(*this) : HashMap<const Node *, LayoutSize> {};
  }

  void FrameView::PaintLayeredScrollbars(GraphicsContext &context, const Node &scroller,
                                         const LayoutRect &borderBox) const noexcept
  {
    if (_fragments)
    {
      _fragments->PaintLayeredScrollbars(context, scroller, borderBox, *this);
    }
  }

  void FrameView::PaintFragments(GraphicsContext &context, float deviceScaleFactor,
                                 painting::FragmentPieceRecorder *pieces) noexcept
  {
    auto *document = Frame().Document();
    if (!document)
    {
      return;
    }
    UpdateFragments(*document);
    _fragments->Paint(context, *this, deviceScaleFactor, pieces);
  }

  void FrameView::PaintFragments(GraphicsContext &context, float deviceScaleFactor,
                                 const painting::PaintedPart &part) noexcept
  {
    if (auto *document = Frame().Document())
    {
      UpdateFragments(*document);
      _fragments->PaintPart(context, *this, deviceScaleFactor, part);
    }
  }

  GraphicsLayer *FrameView::UpdateFragmentLayers() noexcept
  {
    if (!Frame().Document())
    {
      return nullptr;
    }
    if (!_fragmentLayers)
    {
      auto *factory = Frame().GetWebClient().GetGraphicsLayerFactory();
      if (!factory)
      {
        return nullptr;
      }
      _changedArea.AddAll();
      _fragmentLayers = CreateUnique<FragmentLayers>(*this, *factory);
    }
    auto *root = &_fragmentLayers->Update();
    if (const auto unanimated = _fragmentLayers->TakeUnanimated(); !unanimated.empty())
    {
      // The page runs those from here on, starting with this frame.
      for (const auto &target : unanimated)
      {
        const auto styleable = target.GetStyleable();
        if (const auto *effects = styleable ? styleable->GetKeyframeEffectStack() : nullptr)
        {
          effects->LayerWasRemoved();
        }
      }
      (void)Frame().Document()->UpdateLayout();
      root = &_fragmentLayers->Update();
    }
    return root;
  }

  FragmentLayers *FrameView::ExistingFragmentLayers() const noexcept
  {
    return _fragmentLayers.get();
  }

  bool FrameView::ShowDrawn(const HTMLCanvasElement &canvas) noexcept
  {
    return _fragmentLayers && _fragmentLayers->ShowDrawn(canvas);
  }

  Maybe<Region> FrameView::PaintedAreaOf(const Element &element) const noexcept
  {
    return _fragments ? _fragments->PaintedAreaOf(element, *this) : null;
  }

  ChangedArea FrameView::TakeChangedArea() noexcept
  {
    auto *document = Frame().Document();
    if (!document)
    {
      return {};
    }
    UpdateFragments(*document);
    _fragments->AddChangedState(*this, _changedArea);
    return std::exchange(_changedArea, ChangedArea::None());
  }

  bool FrameView::UpdateFragmentsIfPossible() noexcept
  {
    auto *document = Frame().Document();
    if (!document || !document->GetSettings().UsesBoxLayout || !document->HasLivingRenderTree())
    {
      return false;
    }
    // Styles, and layout itself, ask too.
    if (_isBuildingFragments || _layoutContext.IsInLayout() || document->InStyleRecalc()
        || document->InRenderTreeUpdate()
        || ((!_fragments || _fragmentsNeedStyles) && document->NeedsStyleRecalc()))
    {
      return false;
    }
    UpdateFragments(*document);
    return true;
  }

  void FrameView::UpdateFragmentsForStyle() noexcept
  {
    auto *document = Frame().Document();
    if (document && document->GetSettings().UsesBoxLayout && document->HasLivingRenderTree()
        && !_isBuildingFragments && !_layoutContext.IsInLayout() && !document->InRenderTreeUpdate())
    {
      // Others' styles are still to come, but what has been marked has its.
      _fragmentsNeedStyles = _fragmentsNeedStyles || !document->LayoutMarks().empty();
      UpdateFragments(*document);
    }
  }

  void FrameView::LayOutFragments() noexcept
  {
    auto *document = Frame().Document();
    if (document && document->GetSettings().UsesBoxLayout && document->HasLivingRenderTree()
        && !_isBuildingFragments)
    {
      _fragmentsNeedStyles = _fragmentsNeedStyles || !document->LayoutMarks().empty();
      UpdateFragments(*document);
    }
  }

  const painting::FragmentPlacement *FrameView::Placement() noexcept
  {
    return UpdateFragmentsIfPossible() ? &_fragments->PlacementIn(*this) : nullptr;
  }

  const painting::FragmentPlacement *FrameView::LastPlacement() noexcept
  {
    const auto *document = Frame().Document();
    return document && document->GetSettings().UsesBoxLayout && _fragments && !_isBuildingFragments
             ? &_fragments->PlacementIn(*this)
             : nullptr;
  }

  const painting::FragmentPlacement *FrameView::PlacementFor(const Node &node) noexcept
  {
    const auto *placement = Placement();
    if (auto *document = placement && Is<SVGElement>(node) ? Frame().Document() : nullptr)
    {
      UpdateSVGFragmentsOf(node, *document);
      placement = &_fragments->PlacementIn(*this);
    }
    if (!placement || !_measuresSkippedContent || !IsInSkippedContent(node))
    {
      return placement;
    }
    if (!_measuredFragments)
    {
      SetForScope isBuildingFragments(_isBuildingFragments, true);
      _measuredFragments =
        CreateUnique<FrameFragments>(*Frame().Document(), LayoutSize(FrameRect().Size()), nullptr, true);
    }
    return &_measuredFragments->PlacementIn(*this);
  }

  const ScrollTree *FrameView::ScrollContainers() noexcept
  {
    return Placement() ? &_fragments->ScrollContainersIn(*this) : nullptr;
  }

  ElementScroller *FrameView::ScrollerOf(Element &element) noexcept
  {
    const auto *tree = ScrollContainers();
    const auto *node = tree ? tree->NodeOf(element) : nullptr;
    if (!node)
    {
      return nullptr;
    }
    auto &scroller = element.EnsureScroller();
    if (std::ranges::none_of(_elementsWithScrollers,
                             [&](const auto &existing) { return existing.get() == &element; }))
    {
      _elementsWithScrollers.push_back(CreateWeakPtr<Element>(&element));
    }
    scroller.TakeLayout(*node, *tree);
    return &scroller;
  }

  void FrameView::UpdateScrollersAfterLayout() noexcept
  {
    auto *document = Frame().Document();
    auto *renderView = document ? document->GetRenderView() : nullptr;
    // Without anything that scrolls or snaps there's nothing to lay the boxes out for yet.
    if (!renderView
        || (_elementsWithScrollers.empty() && _scrollableAreas.empty()
            && renderView->BoxesWithScrollSnapPositions().empty()))
    {
      return;
    }
    const auto *tree = ScrollContainers();
    if (!tree)
    {
      return;
    }
    SmallList<WeakPtr<Element>, 8> elements;
    for (const auto &node : tree->Nodes())
    {
      elements.push_back(CreateWeakPtr<Element>(node.ScrolledElement));
    }
    for (const auto &element : std::exchange(_elementsWithScrollers, {}))
    {
      if (element && !tree->NodeOf(*element))
      {
        // Its box is gone, or isn't a scroll container any more.
        (void)element->EnsureScroller().StopAnimatedScroll();
      }
    }
    for (const auto &element : elements)
    {
      if (element)
      {
        (void)ScrollerOf(*element);
      }
    }
  }

  Maybe<bool> FrameView::HitTestFragments(const HitTestRequest &request, const HitTestLocation &location,
                                          HitTestResult &result) noexcept
  {
    return Placement() ? Maybe<bool>(_fragments->HitTest(request, location, result, *this)) : null;
  }

  void FrameView::DropPlacement() noexcept
  {
    if (_fragments)
    {
      _fragments->DropPlacement();
    }
    if (_measuredFragments)
    {
      _measuredFragments->DropPlacement();
    }
  }

  void FrameView::UpdateFragments(Document &document) noexcept
  {
    SetForScope isBuildingFragments(_isBuildingFragments, true);
    auto last = Maybe<FrameFragments::Last> {};
    const auto layOutAgain = [&]
    {
      if (!_changedArea.IsAll() && _fragments->IsFor(LayoutSize(FrameRect().Size()), FrameScaleFactor()))
      {
        last.emplace(_fragments->TakeLast());
      }
      OutdateFragments();
    };
    // What's marked may have changed neither styles nor the render tree's layout.
    if (_fragments
        && (_fragmentsNeedStyles || (!document.LayoutMarks().empty() && !document.NeedsStyleRecalc())))
    {
      _fragmentsNeedStyles = false;
      const auto size = LayoutSize(FrameRect().Size());
      const auto isSameSize = _fragments->IsFor(size, FrameScaleFactor());
      if (!isSameSize)
      {
        _changedArea.AddAll();
        _measuredFragments = nullptr;
        _measuresSkippedContent = false;
      }
      // What's changed besides the size is dealt with first, so that the rest of the boxes stay.
      if (_fragments->Update(document, _changedArea)
          && (isSameSize || _fragments->LayOutIn(size, document, _changedArea)))
      {
        document.ClearLayoutMarks();
      }
      else
      {
        layOutAgain();
      }
    }
    if (_fragments && !_fragments->UpdateOutdatedSVGs(document, _changedArea))
    {
      layOutAgain();
    }
    if (!_fragments)
    {
      _fragments =
        CreateUnique<FrameFragments>(document, LayoutSize(FrameRect().Size()), krys::move(_previousBoxes));
      if (last)
      {
        _fragments->AddChangesSince(krys::move(*last), *this, _changedArea);
      }
      else
      {
        _changedArea.AddAll();
      }
      document.ClearLayoutMarks();
    }
  }

  void FrameView::UpdateSVGFragmentsOf(const Node &node, Document &document) noexcept
  {
    SetForScope isBuildingFragments(_isBuildingFragments, true);
    if (!_fragments->UpdateOutdatedSVGs(document, _changedArea, &node))
    {
      OutdateFragments();
      UpdateFragments(document);
    }
  }

  void FrameView::OutdateFragmentStyles() noexcept
  {
    _fragmentsNeedStyles = _fragments != nullptr;
    _measuredFragments = nullptr;
    _measuresSkippedContent = false;
  }

  void FrameView::OutdateFragments() noexcept
  {
    _fragmentsNeedStyles = false;
    if (_fragments)
    {
      _previousBoxes = _fragments->TakeBoxes();
    }
    _fragments = nullptr;
    _measuredFragments = nullptr;
    _measuresSkippedContent = false;
  }

  void FrameView::DropFragments() noexcept
  {
    _fragments = nullptr;
    _fragmentsNeedStyles = false;
    _previousBoxes = nullptr;
    _measuredFragments = nullptr;
    _measuresSkippedContent = false;
  }

  void FrameView::Paint(GraphicsContext &context, const RectI &rect) noexcept
  {
    // FIXME: Painting disabled contexts and region contexts, once there are those.
    RectI documentDirtyRect = rect;
    // FIXME: Painting the entire contents (paintsEntireContents), once something asks for it.
    RectI visibleAreaWithoutScrollbars(FrameRect().Location(), VisibleContentRect().Size());
    documentDirtyRect.Intersect(visibleAreaWithoutScrollbars);

    if (!documentDirtyRect.IsEmpty())
    {
      GraphicsContextStateSaver stateSaver(context);

      PointI locationOfContents = FrameRect().Location();
      context.Translate(static_cast<float>(locationOfContents.X()),
                        static_cast<float>(locationOfContents.Y()));
      documentDirtyRect.MoveBy(-locationOfContents);

      context.Translate(static_cast<float>(-ScrollX()), static_cast<float>(-ScrollY()));
      documentDirtyRect.MoveBy(_scrollPosition);

      context.Clip(RectF(VisibleContentRect()));

      PaintContents(context, documentDirtyRect);
    }

    // Then the scrollbars, over the contents.
    if (!_scrollbarsSuppressed && (_horizontalScrollbar || _verticalScrollbar))
    {
      GraphicsContextStateSaver stateSaver(context);
      RectI scrollViewDirtyRect = rect;
      RectI visibleAreaWithScrollbars(
        FrameRect().Location(), UnobscuredContentRect(VisibleContentRectIncludesScrollbars::Yes).Size());
      scrollViewDirtyRect.Intersect(visibleAreaWithScrollbars);
      context.Translate(static_cast<float>(FrameRect().X()), static_cast<float>(FrameRect().Y()));
      scrollViewDirtyRect.MoveBy(-FrameRect().Location());
      context.Clip(RectF(RectI(PointI(), visibleAreaWithScrollbars.Size())));

      PaintScrollbarsBackground(context);
      PaintScrollbars(context, scrollViewDirtyRect);
    }

    if (_panScrollIconPosition)
    {
      GraphicsContextStateSaver stateSaver(context);
      // A light disc with a dot: the place the mouse pans the page from.
      auto disc = [&](float radius, const Colour &color)
      {
        context.SetFillColor(color);
        context.FillEllipse(RectF(static_cast<float>(_panScrollIconPosition->X()) - radius,
                                  static_cast<float>(_panScrollIconPosition->Y()) - radius, radius * 2,
                                  radius * 2));
      };
      disc(PanScrollIconSize / 2.0f, Colour::black);
      disc(PanScrollIconSize / 2.0f - 1, Colour::white);
      disc(2, Colour::black);
    }
  }

  void FrameView::AddPanScrollIcon(const PointI &iconPosition) noexcept
  {
    _panScrollIconPosition = iconPosition;
    InvalidatePanScrollIcon(iconPosition);
  }

  void FrameView::RemovePanScrollIcon() noexcept
  {
    if (auto position = std::exchange(_panScrollIconPosition, null))
    {
      InvalidatePanScrollIcon(*position);
    }
  }

  void FrameView::InvalidatePanScrollIcon(const PointI &iconPosition) noexcept
  {
    auto *frame = _frame.get();
    if (!frame)
    {
      return;
    }
    frame->GetWebClient().InvalidateContentsAndRootView(RectI(iconPosition.X() - PanScrollIconSize / 2,
                                                              iconPosition.Y() - PanScrollIconSize / 2,
                                                              PanScrollIconSize, PanScrollIconSize));
    if (auto *document = frame->Document())
    {
      document->ScheduleRenderingUpdate({});
    }
  }

  void FrameView::PaintScrollbars(GraphicsContext &context, const RectI &rect) noexcept
  {
    // Flattened paints (snapshots) paint the scrollbars into the contents, though they have layers.
    const bool flattening = _paintBehavior.contains(PaintBehavior::FlattenCompositingLayers);
    if (_horizontalScrollbar && (flattening || !LayerForHorizontalScrollbar()))
    {
      _horizontalScrollbar->Paint(context, rect);
    }
    if (_verticalScrollbar && (flattening || !LayerForVerticalScrollbar()))
    {
      _verticalScrollbar->Paint(context, rect);
    }

    if (flattening || !LayerForScrollCorner())
    {
      PaintScrollCorner(context, ScrollCornerRect());
    }
  }

  void FrameView::PaintScrollbarsBackground(GraphicsContext &context) noexcept
  {
    // Classic scrollbars have no track, so the canvas shows through: the root element paints its background
    // there too, as if the document extended under them.
    auto *rootView = GetRenderView();
    RefPtr documentElement = Frame().Document() ? Frame().Document()->DocumentElement() : nullptr;
    auto *rootBox = documentElement ? DynamicDowncast<RenderBox>(documentElement->Renderer()) : nullptr;
    if (rootView && rootBox)
    {
      float scale = FrameScaleFactor();
      auto paintUnder = [&](const RectI &rect)
      {
        if (rect.IsEmpty())
        {
          return;
        }
        GraphicsContextStateSaver stateSaver(context);
        context.Clip(RectF(rect));
        context.Translate(static_cast<float>(-ScrollX()), static_cast<float>(-ScrollY()));
        context.Scale(scale);

        RectF contentsRect(rect);
        contentsRect.Move(static_cast<float>(ScrollX()), static_cast<float>(ScrollY()));
        contentsRect.Scale(1 / scale);
        auto paintRect = LayoutRect(EnclosingRectI(contentsRect));
        auto extendedRect = rootView->UnextendedBackgroundRect();
        extendedRect.Unite(paintRect);
        SetForScope extendBackground(_extendedBackgroundRect, Maybe<RectI>(SnappedRectI(extendedRect)));

        PaintInfo paintInfo(context, paintRect, PaintPhase::BlockBackground, {});
        BackgroundPainter(*rootBox, paintInfo).PaintBackground(extendedRect, BleedAvoidance::None);
      };
      if (_horizontalScrollbar)
      {
        paintUnder(_horizontalScrollbar->FrameRect());
      }
      if (_verticalScrollbar)
      {
        paintUnder(_verticalScrollbar->FrameRect());
      }
      paintUnder(ScrollCornerRect());
      return;
    }

    // Without a root element, the base background colour, unless the view is transparent.
    Colour color = IsTransparent() ? Colour() : BaseBackgroundColor();
    if (auto *renderView = GetRenderView())
    {
      if (auto *rootBackground = renderView->RendererForRootBackground())
      {
        auto rootColor = rootBackground->Style().ColorResolvingCurrentColor(css::PropertyId::BackgroundColor);
        color = color.IsVisible() ? BlendSourceOver(color, rootColor) : rootColor;
      }
    }
    if (!color.IsVisible())
    {
      return;
    }

    if (_horizontalScrollbar)
    {
      context.FillRect(RectF(_horizontalScrollbar->FrameRect()), color);
    }
    if (_verticalScrollbar)
    {
      context.FillRect(RectF(_verticalScrollbar->FrameRect()), color);
    }
    if (auto cornerRect = ScrollCornerRect(); !cornerRect.IsEmpty())
    {
      context.FillRect(RectF(cornerRect), color);
    }
  }

  void FrameView::PaintScrollCorner(GraphicsContext &context, const RectI &cornerRect) noexcept
  {
    if (cornerRect.IsEmpty())
    {
      return;
    }
    ScrollbarTheme::Theme().PaintScrollCorner(*this, context, cornerRect);
  }

  RectI FrameView::ScrollCornerRect() const noexcept
  {
    RectI cornerRect;

    if (HasOverlayScrollbars())
    {
      return cornerRect;
    }

    int32 widthTrackedByScrollbar = Width();
    int32 heightTrackedByScrollbar = Height();

    if (_horizontalScrollbar && widthTrackedByScrollbar > _horizontalScrollbar->Width())
    {
      cornerRect.Unite(RectI(ShouldPlaceVerticalScrollbarOnLeft() ? 0 : _horizontalScrollbar->Width(),
                             Height() - _horizontalScrollbar->Height(),
                             Width() - _horizontalScrollbar->Width(), _horizontalScrollbar->Height()));
    }

    if (_verticalScrollbar && heightTrackedByScrollbar > _verticalScrollbar->Height())
    {
      cornerRect.Unite(RectI(ShouldPlaceVerticalScrollbarOnLeft() ? 0 : Width() - _verticalScrollbar->Width(),
                             _verticalScrollbar->Height(), _verticalScrollbar->Width(),
                             heightTrackedByScrollbar - _verticalScrollbar->Height()));
    }

    return cornerRect;
  }

  bool FrameView::IsPointInScrollbarCorner(const PointI &windowPoint) const noexcept
  {
    if (!ScrollbarCornerPresent())
    {
      return false;
    }

    // The view is the root of its (absent) widget tree, so the window's coordinates are its own.
    const auto &viewPoint = windowPoint;

    if (_horizontalScrollbar)
    {
      auto &frame = _horizontalScrollbar->FrameRect();
      return viewPoint.Y() > frame.Y() && viewPoint.Y() < frame.MaxY() && viewPoint.X() > frame.MaxX();
    }

    auto &frame = _verticalScrollbar->FrameRect();
    return viewPoint.X() > frame.X() && viewPoint.X() < frame.MaxX() && viewPoint.Y() > frame.MaxY();
  }

  bool FrameView::ScrollbarCornerPresent() const noexcept
  {
    return (_horizontalScrollbar && Width() - _horizontalScrollbar->Width() > 0)
           || (_verticalScrollbar && Height() - _verticalScrollbar->Height() > 0);
  }

  Scrollbar *FrameView::ScrollbarAtPoint(const PointI &windowPoint) const noexcept
  {
    // The view is the root of its (absent) widget tree, so the window's coordinates are its own.
    if (_horizontalScrollbar && _horizontalScrollbar->ShouldParticipateInHitTesting()
        && _horizontalScrollbar->FrameRect().Contains(windowPoint))
    {
      return _horizontalScrollbar.get();
    }
    if (_verticalScrollbar && _verticalScrollbar->ShouldParticipateInHitTesting()
        && _verticalScrollbar->FrameRect().Contains(windowPoint))
    {
      return _verticalScrollbar.get();
    }
    return nullptr;
  }

  void FrameView::SetScrollbarModes(ScrollbarMode horizontalMode, ScrollbarMode verticalMode,
                                    bool horizontalLock, bool verticalLock) noexcept
  {
    bool needsUpdate = false;

    if (horizontalMode != HorizontalScrollbarMode() && !_horizontalScrollbarLock)
    {
      _horizontalScrollbarMode = horizontalMode;
      needsUpdate = true;
    }

    if (verticalMode != VerticalScrollbarMode() && !_verticalScrollbarLock)
    {
      _verticalScrollbarMode = verticalMode;
      needsUpdate = true;
    }

    if (horizontalLock)
    {
      _horizontalScrollbarLock = true;
    }

    if (verticalLock)
    {
      _verticalScrollbarLock = true;
    }

    if (!needsUpdate)
    {
      return;
    }

    UpdateScrollbars(GetScrollPosition());
  }

  bool FrameView::SetHasHorizontalScrollbar(bool hasBar, bool *contentSizeAffected) noexcept
  {
    return SetHasScrollbarInternal(_horizontalScrollbar, ScrollbarOrientation::Horizontal, hasBar,
                                   contentSizeAffected);
  }

  bool FrameView::SetHasVerticalScrollbar(bool hasBar, bool *contentSizeAffected) noexcept
  {
    return SetHasScrollbarInternal(_verticalScrollbar, ScrollbarOrientation::Vertical, hasBar,
                                   contentSizeAffected);
  }

  bool FrameView::SetHasScrollbarInternal(RefPtr<Scrollbar> &scrollbar, ScrollbarOrientation orientation,
                                          bool hasBar, bool *contentSizeAffected) noexcept
  {
    if (hasBar && !scrollbar)
    {
      scrollbar = CreateScrollbar(orientation);
      DidAddScrollbar(scrollbar.get(), orientation);
      scrollbar->StyleChanged();
      if (contentSizeAffected)
      {
        *contentSizeAffected = !scrollbar->IsOverlayScrollbar();
      }
      return true;
    }

    if (!hasBar && scrollbar)
    {
      bool wasOverlayScrollbar = scrollbar->IsOverlayScrollbar();
      WillRemoveScrollbar(*scrollbar, orientation);
      scrollbar = nullptr;
      if (contentSizeAffected)
      {
        *contentSizeAffected = !wasOverlayScrollbar;
      }
      return true;
    }

    return false;
  }

  Ref<Scrollbar> FrameView::CreateScrollbar(ScrollbarOrientation orientation) noexcept
  {
    return Scrollbar::CreateNativeScrollbar(*this, orientation, ScrollbarWidthStyle());
  }

  void FrameView::UpdateScrollbarSteps() noexcept
  {
    // A page is what's in view less the root's scroll padding, which content scrolled to stays clear of.
    LayoutRect paddedViewRect(LayoutPoint(), LayoutSize(VisibleWidth(), VisibleHeight()));
    auto *document = Frame().Document();
    auto *documentElement = document ? dom::TreeQueries::DocumentElement(*document) : nullptr;
    if (auto *renderer = documentElement ? DynamicDowncast<RenderBox>(documentElement->Renderer()) : nullptr)
    {
      Contract(paddedViewRect, renderer->ScrollPaddingForViewportRect(paddedViewRect));
    }

    if (_horizontalScrollbar)
    {
      int32 width = paddedViewRect.Width().ToInt();
      _horizontalScrollbar->SetSteps(Scrollbar::PixelsPerLineStep(width), Scrollbar::PageStep(width));
    }
    if (_verticalScrollbar)
    {
      int32 height = paddedViewRect.Height().ToInt();
      _verticalScrollbar->SetSteps(Scrollbar::PixelsPerLineStep(height), Scrollbar::PageStep(height));
    }
  }

  void FrameView::UpdateContentsSize() noexcept
  {
    // FIXME: Not with a custom fixed position layout rect (shouldLayoutAfterContentsResized), once there is
    // one.
    if (!UseFixedLayout() && _layoutContext.NeedsLayout())
    {
      _layoutContext.Layout();
    }
  }

  ScrollbarWidth FrameView::ScrollbarWidthStyle() const noexcept
  {
    auto *document = Frame().Document();
    auto *documentElement = document ? dom::TreeQueries::DocumentElement(*document) : nullptr;
    const auto *style = documentElement ? documentElement->BoxStyle() : nullptr;
    if (style && GetRenderView())
    {
      return css::ToPlatform<css::computed::ScrollbarWidth> {}(style->ScrollbarWidth());
    }
    return ScrollbarWidth::Auto;
  }

  Maybe<ScrollbarColor> FrameView::ScrollbarColorStyle() const noexcept
  {
    // The root element's scrollbar-color is the viewport's.
    auto *document = Frame().Document();
    auto *documentElement = document ? dom::TreeQueries::DocumentElement(*document) : nullptr;
    const auto *style = documentElement ? documentElement->BoxStyle() : nullptr;
    if (style && GetRenderView())
    {
      return css::used::ScrollbarColor(*style);
    }
    return null;
  }

  void FrameView::ScrollbarAppearanceChanged() noexcept
  {
    ScrollableArea::ScrollbarAppearanceChanged();
    InvalidateScrollCorner(ScrollCornerRect());
  }

  void FrameView::ScrollbarStyleChanged() noexcept
  {
    ScrollableArea::ScrollbarStyleChanged();
    // Its scrollbars come and go with the space they take.
    UpdateScrollbars(GetScrollPosition());
  }

  bool FrameView::UseDarkAppearanceForScrollbars() const noexcept
  {
    auto *document = Frame().Document();
    auto *documentElement = document ? dom::TreeQueries::DocumentElement(*document) : nullptr;
    const auto *style = documentElement ? documentElement->BoxStyle() : nullptr;
    if (style && style->HasExplicitlySetColorScheme())
    {
      return document->UseDarkAppearance(style);
    }
    if (document && document->UseDarkAppearance(nullptr))
    {
      return true;
    }
    // Overlay scrollbars over a dark page are light; classic ones keep their appearance, as Chrome's do.
    return ScrollbarTheme::Theme().UsesOverlayScrollbars()
           && GetScrollbarOverlayStyle() == ScrollbarOverlayStyle::Light;
  }

  void FrameView::RecalculateScrollbarOverlayStyle() noexcept
  {
    auto style = [this]
    {
      if (auto *frame = &Frame())
      {
        if (auto clientStyle = frame->GetWebClient().PreferredScrollbarOverlayStyle())
        {
          return *clientStyle;
        }
      }
      auto background = DocumentBackgroundColor();
      if (background.IsVisible())
      {
        if (background.Lightness() <= .5)
        {
          return ScrollbarOverlayStyle::Light;
        }
      }
      else if (auto *document = Frame().Document(); document && document->UseDarkAppearance(nullptr))
      {
        return ScrollbarOverlayStyle::Light;
      }
      return ScrollbarOverlayStyle::Default;
    }();
    if (GetScrollbarOverlayStyle() != style)
    {
      // The scroll corner is repainted with the scrollbars, to match their new appearance.
      SetScrollbarOverlayStyle(style);
    }
  }

  bool FrameView::AddScrollableArea(ScrollableArea &scrollableArea) noexcept
  {
    // FIXME: Telling the scrolling coordinator (scrollableAreaSetChanged), once there's one.
    return _scrollableAreas.insert(&scrollableArea).second;
  }

  bool FrameView::RemoveScrollableArea(ScrollableArea &scrollableArea) noexcept
  {
    return _scrollableAreas.erase(&scrollableArea) != 0;
  }

  bool FrameView::ContainsScrollableArea(const ScrollableArea &scrollableArea) const noexcept
  {
    return _scrollableAreas.contains(const_cast<ScrollableArea *>(&scrollableArea));
  }

  void FrameView::ForEachScrollableArea(const Func<void(ScrollableArea &)> &function) noexcept
  {
    function(*this);
    // The function may lay out, which adds and removes areas, or destroy one, so it goes over a copy that
    // forgets the destroyed.
    List<WeakPtr<ScrollableArea>> areas;
    areas.reserve(_scrollableAreas.size());
    auto *document = Frame().Document();
    auto usesScrollers = document && document->GetSettings().UsesBoxLayout;
    for (auto *area : _scrollableAreas)
    {
      // The elements' scrollers are in place of their layers'.
      auto *layerArea = usesScrollers ? DynamicDowncast<RenderLayerScrollableArea>(*area) : nullptr;
      if (!(usesScrollers && area->IsRenderListBoxArea())
          && (!layerArea || !layerArea->Layer().Renderer().GetElement()))
      {
        areas.push_back(CreateWeakPtr(area));
      }
    }
    for (const auto &element : usesScrollers ? _elementsWithScrollers : decltype(_elementsWithScrollers) {})
    {
      // One that's been taken out of the document has no style, though something may still refer to it.
      if (auto *scroller = element && element->ExistingComputedStyle() ? &element->EnsureScroller() : nullptr;
          scroller
          && (scroller->IsScrollableOrRubberbandable() || scroller->HorizontalScrollbar()
              || scroller->VerticalScrollbar()))
      {
        areas.push_back(CreateWeakPtr<ScrollableArea>(scroller));
      }
    }
    for (auto &area : areas)
    {
      if (area)
      {
        function(*area);
      }
    }
  }

  void FrameView::InvalidateScrollbarsForAllScrollableAreas() noexcept
  {
    ForEachScrollableArea([](ScrollableArea &area) { area.ScrollbarAppearanceChanged(); });
  }

  void FrameView::QueueScrollableAreaForScrollAnchoringUpdate(ScrollableArea &scrollableArea) noexcept
  {
    _scrollableAreasNeedingScrollAnchoringUpdate.insert(&scrollableArea);
  }

  void FrameView::DequeueScrollableAreaForScrollAnchoringUpdate(ScrollableArea &scrollableArea) noexcept
  {
    _scrollableAreasNeedingScrollAnchoringUpdate.erase(&scrollableArea);
    _scrollableAreasNeedingAnchorChoice.erase(&scrollableArea);
  }

  void FrameView::QueueScrollableAreaForAnchorChoice(ScrollableArea &scrollableArea) noexcept
  {
    _scrollableAreasNeedingAnchorChoice.insert(&scrollableArea);
  }

  void FrameView::ChooseScrollAnchors() noexcept
  {
    for (auto *area : std::exchange(_scrollableAreasNeedingAnchorChoice, {}))
    {
      if (auto *controller = area->GetScrollAnchoringController())
      {
        controller->ChoosePendingAnchorElement();
      }
    }
  }

  void FrameView::UpdateScrollAnchoringElementsForScrollableAreas() noexcept
  {
    ForEachScrollableArea([](ScrollableArea &area) { area.UpdateScrollAnchoringElement(); });
  }

  void FrameView::UpdateScrollAnchoringPositionForScrollableAreas() noexcept
  {
    // Adjusting queues the areas again, for the layout after this one.
    List<WeakPtr<ScrollableArea>> areas;
    areas.reserve(_scrollableAreasNeedingScrollAnchoringUpdate.size());
    for (auto *area : std::exchange(_scrollableAreasNeedingScrollAnchoringUpdate, {}))
    {
      areas.push_back(CreateWeakPtr(area));
    }
    for (auto &area : areas)
    {
      if (area)
      {
        area->UpdateScrollPositionForScrollAnchoringController();
      }
    }
  }

  OverscrollBehavior FrameView::HorizontalOverscrollBehavior() const noexcept
  {
    auto *document = Frame().Document();
    auto *documentElement = document ? dom::TreeQueries::DocumentElement(*document) : nullptr;
    const auto *style = documentElement ? documentElement->BoxStyle() : nullptr;
    if (style && GetRenderView())
    {
      return css::ConvertToPlatform(style->OverscrollBehaviorX());
    }
    return OverscrollBehavior::Auto;
  }

  OverscrollBehavior FrameView::VerticalOverscrollBehavior() const noexcept
  {
    auto *document = Frame().Document();
    auto *documentElement = document ? dom::TreeQueries::DocumentElement(*document) : nullptr;
    const auto *style = documentElement ? documentElement->BoxStyle() : nullptr;
    if (style && GetRenderView())
    {
      return css::ConvertToPlatform(style->OverscrollBehaviorY());
    }
    return OverscrollBehavior::Auto;
  }

  void FrameView::ApplyOverflowToViewport(const RenderElement &renderer, ScrollbarMode &hMode,
                                          ScrollbarMode &vMode) const noexcept
  {
    // The overflow propagated to the viewport (from the root, or from an HTML body when the root's is
    // visible) gives the view's scrollbar modes.
    // https://drafts.csswg.org/css-overflow-3/#overflow-propagation

    // A page scaled up must still scroll to show what the scale pushed out of view, whatever its overflow.
    bool overrideHidden = Frame().FrameScaleFactor() > 1;

    css::computed::Overflow overflowX = renderer.Style().OverflowX();
    css::computed::Overflow overflowY = renderer.Style().OverflowY();

    switch (overflowX)
    {
      case css::computed::Overflow::Hidden:
      case css::computed::Overflow::Clip:
        hMode = overrideHidden ? ScrollbarMode::Auto : ScrollbarMode::AlwaysOff;
        break;
      case css::computed::Overflow::Scroll: hMode = ScrollbarMode::AlwaysOn; break;
      case css::computed::Overflow::Auto:   hMode = ScrollbarMode::Auto; break;
      default:
        // Visible leaves the mode as it is.
        break;
    }

    switch (overflowY)
    {
      case css::computed::Overflow::Hidden:
      case css::computed::Overflow::Clip:
        vMode = overrideHidden ? ScrollbarMode::Auto : ScrollbarMode::AlwaysOff;
        break;
      case css::computed::Overflow::Scroll: vMode = ScrollbarMode::AlwaysOn; break;
      case css::computed::Overflow::Auto:   vMode = ScrollbarMode::Auto; break;
      default:                              break;
    }
  }

  void FrameView::CalculateScrollbarModesForLayout(ScrollbarMode &hMode, ScrollbarMode &vMode,
                                                   ScrollbarModesCalculationStrategy strategy) const noexcept
  {
    if (_canHaveScrollbars || strategy == ScrollbarModesCalculationStrategy::RulesFromWebContentOnly)
    {
      hMode = ScrollbarMode::Auto;
      vMode = ScrollbarMode::Auto;
    }
    else
    {
      hMode = ScrollbarMode::AlwaysOff;
      vMode = ScrollbarMode::AlwaysOff;
    }

    if (_layoutContext.SubtreeLayoutRoot())
    {
      return;
    }

    auto *document = Frame().Document();
    if (!document)
    {
      return;
    }

    auto *documentElement = dom::TreeQueries::DocumentElement(*document);
    if (!documentElement)
    {
      return;
    }

    auto *bodyOrFrameset = document->BodyOrFrameset();
    auto *rootRenderer = documentElement->Renderer();
    if (!bodyOrFrameset || !bodyOrFrameset->Renderer())
    {
      if (rootRenderer)
      {
        ApplyOverflowToViewport(*rootRenderer, hMode, vMode);
      }
      return;
    }

    if (Is<HTMLBodyElement>(*bodyOrFrameset) && rootRenderer)
    {
      // Overflow is visible in both axes or in neither, so one axis tells.
      if (rootRenderer->EffectiveOverflowX() == css::computed::Overflow::Visible
          && Is<HTMLHtmlElement>(*documentElement))
      {
        if (auto *bodyRenderer = bodyOrFrameset->Renderer())
        {
          ApplyOverflowToViewport(*bodyRenderer, hMode, vMode);
        }
      }
      else
      {
        ApplyOverflowToViewport(*rootRenderer, hMode, vMode);
      }
    }
  }

  void FrameView::AdjustScrollbarsForLayout(bool isFirstLayout) noexcept
  {
    ScrollbarMode hMode;
    ScrollbarMode vMode;
    CalculateScrollbarModesForLayout(hMode, vMode);

    // The first layout starts with a vertical scrollbar and no horizontal one, as most pages are taller than
    // they are wide: it's made while the scrollbars are suppressed, then kept as the real modes are set.
    if (isFirstLayout && !_layoutContext.IsLayoutNested())
    {
      SetScrollbarsSuppressed(true);
      if (vMode == ScrollbarMode::Auto)
      {
        SetVerticalScrollbarMode(ScrollbarMode::AlwaysOn);
      }
      if (hMode == ScrollbarMode::Auto)
      {
        SetHorizontalScrollbarMode(ScrollbarMode::AlwaysOff);
      }
      SetScrollbarModes(hMode, vMode);
      SetScrollbarsSuppressed(false, true);
    }
    else if (hMode != HorizontalScrollbarMode() || vMode != VerticalScrollbarMode())
    {
      SetScrollbarModes(hMode, vMode);
    }
  }

  void FrameView::SetScrollbarsSuppressed(bool suppressed, bool repaintOnUnsuppress) noexcept
  {
    if (suppressed == _scrollbarsSuppressed)
    {
      return;
    }

    _scrollbarsSuppressed = suppressed;

    if (repaintOnUnsuppress && !suppressed)
    {
      if (_horizontalScrollbar)
      {
        _horizontalScrollbar->Invalidate();
      }
      if (_verticalScrollbar)
      {
        _verticalScrollbar->Invalidate();
      }

      // The scroll corner was hidden with the scrollbars, so it's painted again too.
      InvalidateRect(ScrollCornerRect());
    }
  }

  void FrameView::RestoreScrollbar() noexcept
  {
    SetScrollbarsSuppressed(false);
  }

  void FrameView::Clear() noexcept
  {
    // What the view keeps of the document goes with it.
    _lastViewportSize = SizeI();
    _lastUsedZoomFactor = 1;
    _layoutContext.ResetFirstLayoutFlag();
    _layoutContext.SetNeedsFullRepaint();

    SetScrollbarsSuppressed(true);
  }

  void FrameView::WillDoLayout(const RenderElement &layoutRoot) noexcept
  {
    bool subtreeLayout = !Is<RenderView>(layoutRoot);
    if (subtreeLayout)
    {
      return;
    }

    auto firstLayout = !_layoutContext.DidFirstLayout();
    if (firstLayout)
    {
      _lastViewportSize = SizeForResizeEvent();
      _lastUsedZoomFactor = layoutRoot.Style().UsedZoom();
      _lastFrameScaleFactor = Frame().FrameScaleFactor();
    }
    AdjustScrollbarsForLayout(firstLayout);

    auto oldSize = _lastUsedSizeForLayout;
    auto newSize = GetLayoutSize();
    if (oldSize != newSize)
    {
      _lastUsedSizeForLayout = newSize;
      _layoutContext.SetNeedsFullRepaint();
      if (!firstLayout)
      {
        MarkRootOrBodyRendererDirty();
      }
    }
  }

  void FrameView::MarkRootOrBodyRendererDirty() const noexcept
  {
    auto &document = *Frame().Document();
    auto *documentElement = dom::TreeQueries::DocumentElement(document);
    auto *rootRenderer = documentElement ? DynamicDowncast<RenderBox>(documentElement->Renderer()) : nullptr;
    auto *body = document.BodyOrFrameset();
    auto *bodyRenderer = rootRenderer && body ? DynamicDowncast<RenderBox>(body->Renderer()) : nullptr;
    if (bodyRenderer && bodyRenderer->StretchesToViewport())
    {
      bodyRenderer->SetChildNeedsLayout();
    }
    else if (rootRenderer && rootRenderer->StretchesToViewport())
    {
      rootRenderer->SetChildNeedsLayout();
    }
  }

  bool FrameView::LogicalScroll(ScrollLogicalDirection direction, ScrollGranularity granularity,
                                ScrollIsAnimated animated) noexcept
  {
    return Scroll(LogicalToPhysical(direction, IsVerticalDocument(), IsFlippedDocument()), granularity, 1,
                  animated);
  }

  bool FrameView::IsVerticalDocument() const noexcept
  {
    const RenderView *renderView = GetRenderView();
    if (!renderView)
    {
      return true;
    }

    return renderView->GetWritingMode().IsHorizontal();
  }

  bool FrameView::IsFlippedDocument() const noexcept
  {
    const RenderView *renderView = GetRenderView();
    if (!renderView)
    {
      return false;
    }

    return renderView->GetWritingMode().IsBlockFlipped();
  }

  bool FrameView::ScrollAnimatorEnabled() const noexcept
  {
    auto *document = Frame().Document();
    return document && document->GetSettings().ScrollAnimatorEnabled;
  }

  bool FrameView::IsScrollable() const noexcept
  {
    // Scrollable once laid out, when the contents overflow the view in an axis the root's overflow lets
    // scroll.
    if (!_layoutContext.DidFirstLayout())
    {
      return false;
    }

    SizeI totalContentsSize = TotalContentsSize();
    SizeI visibleContentSize = VisibleContentRect().Size();
    if (totalContentsSize.Height() <= visibleContentSize.Height()
        && totalContentsSize.Width() <= visibleContentSize.Width())
    {
      return false;
    }

    ScrollbarMode horizontalMode;
    ScrollbarMode verticalMode;
    CalculateScrollbarModesForLayout(horizontalMode, verticalMode,
                                     ScrollbarModesCalculationStrategy::RulesFromWebContentOnly);
    return horizontalMode != ScrollbarMode::AlwaysOff || verticalMode != ScrollbarMode::AlwaysOff;
  }

  void FrameView::PaintContents(GraphicsContext &context, const RectI &dirtyRect) noexcept
  {
    auto *renderView = const_cast<RenderView *>(GetRenderView());
    if (!renderView)
    {
      return;
    }

    if (!LayoutContext().InPaintableState())
    {
      return;
    }

    krys_debug_assert(!LayoutContext().NeedsLayout());
    if (LayoutContext().NeedsLayout())
    {
      return;
    }

    krys_debug_assert(!_isPainting);
    _isPainting = true;
    auto paintBehavior = _paintBehavior;

    // Only the subtree being painted on its own (SetSubtreeToPaint), if there is one.
    RenderObject *renderer = _subtreeToPaint ? _subtreeToPaint->Renderer() : nullptr;
    RenderLayer *rootLayer = renderView->Layer();
    rootLayer->Paint(context, LayoutRect(dirtyRect), LayoutSize(), _paintBehavior, renderer);
    if (auto *scrollableRootLayer = rootLayer->GetScrollableArea();
        scrollableRootLayer && scrollableRootLayer->ContainsDirtyOverlayScrollbars())
    {
      scrollableRootLayer->PaintOverlayScrollbars(context, LayoutRect(dirtyRect), _paintBehavior, renderer);
    }

    _paintBehavior = paintBehavior;
    _isPainting = false;
  }

  void FrameView::SetSubtreeToPaint(Node *node) noexcept
  {
    _subtreeToPaint = ShareRefPtr(node);
  }

  // Krystal.Web has one frame: its selection is the only one to clear and restore.
  void FrameView::PaintContentsForSnapshot(GraphicsContext &context, const RectI &imageRect,
                                           SelectionInSnapshot shouldPaintSelection,
                                           CoordinateSpaceForSnapshot coordinateSpace) noexcept
  {
    auto *document = Frame().Document();
    if (!document)
    {
      return;
    }
    (void)document->UpdateLayout();

    // Snapshots flatten the composited layers into the contents.
    auto oldBehavior = GetPaintBehavior();
    auto snapshotBehavior = oldBehavior;
    snapshotBehavior.Add({PaintBehavior::FlattenCompositingLayers, PaintBehavior::Snapshotting});
    SetPaintBehavior(snapshotBehavior);

    // Leaving out the selection clears it from the render tree only, so the DOM's brings it back after.
    if (shouldPaintSelection == ExcludeSelection)
    {
      if (auto *renderView = document->GetRenderView())
      {
        renderView->Selection().Clear();
      }
    }

    if (coordinateSpace == DocumentCoordinates)
    {
      PaintContents(context, imageRect);
    }
    else
    {
      // As the view shows it: scrolled where it is, with its scrollbars.
      Paint(context, imageRect);
    }

    if (shouldPaintSelection == ExcludeSelection)
    {
      document->Selection().UpdateAppearance();
    }

    SetPaintBehavior(oldBehavior);
  }

  void FrameView::AvailableContentSizeChanged(AvailableSizeChangeReason reason) noexcept
  {
    if (auto *document = Frame().Document())
    {
      // Not while a fixed layout view adjusts to its laid-out contents: viewport units following that
      // change could change the contents again, and the layouts go round and round.
      if (_layoutContext.GetLayoutPhase() != FrameViewLayoutContext::LayoutPhase::InViewSizeAdjust
          || !UseFixedLayout())
      {
        document->UpdateViewportUnitsOnResize();
      }
    }

    // FIXME: Update the layout viewport, once there's a visual viewport.
    _layoutContext.SetNeedsLayoutAfterViewConfigurationChange();

    ScrollableArea::AvailableContentSizeChanged(reason);
    if (reason != AvailableSizeChangeReason::ScrollbarsChanged)
    {
      UpdateScrollbars(GetScrollPosition());
    }
  }

  void FrameView::SetMediaType(const CSSOMStringAtom &mediaType) noexcept
  {
    if (_mediaType == mediaType)
    {
      return;
    }

    _mediaType = mediaType;

    if (auto *document = Frame().Document())
    {
      document->TreeScopeStyle().DidChangeStyleSheetEnvironment();
    }
  }

  void FrameView::ClearSizeOverrideForCSSDefaultViewportUnits() noexcept
  {
    if (!_defaultViewportSizeOverride)
    {
      return;
    }

    _defaultViewportSizeOverride = null;
    if (auto *document = Frame().Document())
    {
      document->TreeScopeStyle().DidChangeStyleSheetEnvironment();
    }
  }

  void FrameView::SetSizeForCSSDefaultViewportUnits(SizeF size) noexcept
  {
    SetOverrideSizeForCSSDefaultViewportUnits({size.Width(), size.Height()});
  }

  void FrameView::SetOverrideSizeForCSSDefaultViewportUnits(OverrideViewportSize size) noexcept
  {
    if (_defaultViewportSizeOverride == size)
    {
      return;
    }

    _defaultViewportSizeOverride = size;

    if (auto *document = Frame().Document())
    {
      document->TreeScopeStyle().DidChangeStyleSheetEnvironment();
    }
  }

  SizeF FrameView::SizeForCSSDefaultViewportUnits(const css::ComputedStyle *rootStyle) const noexcept
  {
    return CalculateSizeForCSSViewportUnitsOverride(_defaultViewportSizeOverride, rootStyle);
  }

  void FrameView::ClearSizeOverrideForCSSSmallViewportUnits() noexcept
  {
    if (!_smallViewportSizeOverride)
    {
      return;
    }

    _smallViewportSizeOverride = null;
    if (auto *document = Frame().Document())
    {
      document->UpdateViewportUnitsOnResize();
    }
  }

  void FrameView::SetSizeForCSSSmallViewportUnits(SizeF size) noexcept
  {
    SetOverrideSizeForCSSSmallViewportUnits({size.Width(), size.Height()});
  }

  void FrameView::SetOverrideSizeForCSSSmallViewportUnits(OverrideViewportSize size) noexcept
  {
    if (_smallViewportSizeOverride && *_smallViewportSizeOverride == size)
    {
      return;
    }

    _smallViewportSizeOverride = size;

    if (auto *document = Frame().Document())
    {
      document->UpdateViewportUnitsOnResize();
    }
  }

  SizeF FrameView::SizeForCSSSmallViewportUnits(const css::ComputedStyle *rootStyle) const noexcept
  {
    return CalculateSizeForCSSViewportUnitsOverride(_smallViewportSizeOverride, rootStyle);
  }

  void FrameView::ClearSizeOverrideForCSSLargeViewportUnits() noexcept
  {
    if (!_largeViewportSizeOverride)
    {
      return;
    }

    _largeViewportSizeOverride = null;
    if (auto *document = Frame().Document())
    {
      document->UpdateViewportUnitsOnResize();
    }
  }

  void FrameView::SetSizeForCSSLargeViewportUnits(SizeF size) noexcept
  {
    SetOverrideSizeForCSSLargeViewportUnits({size.Width(), size.Height()});
  }

  void FrameView::SetOverrideSizeForCSSLargeViewportUnits(OverrideViewportSize size) noexcept
  {
    if (_largeViewportSizeOverride && *_largeViewportSizeOverride == size)
    {
      return;
    }

    _largeViewportSizeOverride = size;

    if (auto *document = Frame().Document())
    {
      document->UpdateViewportUnitsOnResize();
    }
  }

  SizeF FrameView::SizeForCSSLargeViewportUnits(const css::ComputedStyle *rootStyle) const noexcept
  {
    return CalculateSizeForCSSViewportUnitsOverride(_largeViewportSizeOverride, rootStyle);
  }

  SizeF FrameView::ScrollbarSpaceForCSSViewportUnits(const css::ComputedStyle *rootStyle) const noexcept
  {
    if (!rootStyle)
    {
      auto *document = Frame().Document();
      auto *documentElement = document ? dom::TreeQueries::DocumentElement(*document) : nullptr;
      auto *rootRenderer = documentElement ? documentElement->Renderer() : nullptr;
      rootStyle = rootRenderer ? &rootRenderer->Style() : nullptr;
    }
    auto &theme = ScrollbarTheme::Theme();
    if (!rootStyle || theme.UsesOverlayScrollbars())
    {
      return {};
    }

    // A vertical scrollbar takes width, a horizontal one height. The body's overflow, which can give the
    // viewport its scrollbars, doesn't count.
    auto thickness = static_cast<float>(theme.ScrollbarThickness(
      css::ToPlatform<css::computed::ScrollbarWidth> {}(rootStyle->ScrollbarWidth())));
    bool vertical =
      rootStyle->OverflowY() == css::computed::Overflow::Scroll || !rootStyle->ScrollbarGutter().IsAuto();
    bool horizontal = rootStyle->OverflowX() == css::computed::Overflow::Scroll;
    return {vertical ? thickness : 0.f, horizontal ? thickness : 0.f};
  }

  SizeF
    FrameView::CalculateSizeForCSSViewportUnitsOverride(Maybe<OverrideViewportSize> override,
                                                        const css::ComputedStyle *rootStyle) const noexcept
  {
    OverrideViewportSize viewportSize;

    if (override)
    {
      viewportSize = *override;

      // An override may give only one of the sizes; the view gives the other.
      if (viewportSize.Width && viewportSize.Height)
      {
        return {*viewportSize.Width, *viewportSize.Height};
      }
    }

    if (UseFixedLayout())
    {
      auto fixedLayoutSize = FixedLayoutSize();
      viewportSize.Width = viewportSize.Width.value_or(static_cast<float>(fixedLayoutSize.Width()));
      viewportSize.Height = viewportSize.Height.value_or(static_cast<float>(fixedLayoutSize.Height()));
      return {*viewportSize.Width, *viewportSize.Height};
    }

    // https://drafts.csswg.org/css-values-4/#viewport-relative-lengths
    // The units assume there are no scrollbars, but for those the root always shows or keeps room for.
    auto visibleContentSizeIncludingScrollbars =
      SizeF(VisibleContentRectIncludingScrollbars().Size()) - ScrollbarSpaceForCSSViewportUnits(rootStyle);
    viewportSize.Width = viewportSize.Width.value_or(visibleContentSizeIncludingScrollbars.Width());
    viewportSize.Height = viewportSize.Height.value_or(visibleContentSizeIncludingScrollbars.Height());
    return {*viewportSize.Width, *viewportSize.Height};
  }

  SizeF FrameView::SizeForCSSDynamicViewportUnits(const css::ComputedStyle *rootStyle) const noexcept
  {
    // FIXME: The layout viewport override rect comes first, once there's a layout viewport.

    if (UseFixedLayout())
    {
      return SizeF(FixedLayoutSize());
    }

    return SizeF(VisibleContentRectIncludingScrollbars().Size())
           - ScrollbarSpaceForCSSViewportUnits(rootStyle);
  }

  namespace
  {
    void AdjustScrollRectToVisibleOptionsForHiddenOverflow(ScrollRectToVisibleOptions &options,
                                                           const css::ComputedStyle &style) noexcept
    {
      if (options.AllowOverflowHidden == AllowScrollingOverflowHidden::Yes)
      {
        return;
      }
      if (style.OverflowX() == css::computed::Overflow::Hidden)
      {
        options.AlignX = ScrollAlignment::NoScroll;
      }
      if (style.OverflowY() == css::computed::Overflow::Hidden)
      {
        options.AlignY = ScrollAlignment::NoScroll;
      }
    }

    void AdjustForScrollByAnchor(const RenderLayerModelObject &renderer, EnumSet<BoxAxis> &isFixed) noexcept
    {
      if (!renderer.IsFixedPositioned())
      {
        return;
      }
      const auto *renderBox = DynamicDowncast<RenderBox>(&renderer);
      krys_debug_assert(renderBox);

      if (!renderBox || !css::IsAnchorPositioned(renderBox->Style()))
      {
        return;
      }
      const auto *adjuster =
        renderBox->View().FrameView().LayoutContext().AnchorScrollAdjusterFor(*renderBox);
      if (!adjuster || !adjuster->HasViewportSnapshot())
      {
        return;
      }

      if (adjuster->MayNeedXAdjustment())
      {
        isFixed.Remove(BoxAxis::Horizontal);
      }
      if (adjuster->MayNeedYAdjustment())
      {
        isFixed.Remove(BoxAxis::Vertical);
      }
    }
  }

  bool FrameView::ScrollRectToVisible(const LayoutRect &absoluteRect, const Node &node, bool insideFixed,
                                      const ScrollRectToVisibleOptions &options) noexcept
  {
    RefPtr view = ShareRefPtr(node.NodeDocument().View());
    const auto *tree = view ? view->ScrollContainers() : nullptr;
    if (!tree)
    {
      return node.Renderer() && ScrollRectToVisible(absoluteRect, *node.Renderer(), insideFixed, options);
    }
    if (options.RevealMode == SelectionRevealMode::DoNotReveal || IsSkippedInRendering(node))
    {
      return false;
    }

    auto adjustedRect = absoluteRect;
    auto adjustedOptions = options;
    // The scroll containers around it, and its own, for what's in that.
    const auto *nodeElement = DynamicDowncast<Element>(node);
    const auto *element = nodeElement ? nodeElement : node.ParentElementInComposedTree();
    // A list box has revealed its row by now, and isn't scrolled to its own box.
    const auto *own = element && !Is<HTMLSelectElement>(*element) ? tree->NodeOf(*element) : nullptr;
    auto fragments =
      element ? view->Placement()->FragmentsOf(*element) : Span<const painting::PlacedFragment> {};
    auto index = own ? Maybe<size_t>(static_cast<size_t>(own - tree->Nodes().data()))
                     : (fragments.empty() ? null : tree->IndexAround(fragments.front().GeneratingBox()));
    EnumSet<BoxAxis> isFixed;
    if (insideFixed)
    {
      isFixed = {BoxAxis::Horizontal, BoxAxis::Vertical};
      // One that follows an anchor which isn't moves as the page is scrolled.
      const auto *box = fragments.empty() ? nullptr : &fragments.front().GeneratingBox();
      for (; box && box->HasParent(); box = &box->Parent())
      {
        if (!painting::IsFixedToViewport(*box) || !layout::FollowsItsAnchor(*box))
        {
          continue;
        }
        const auto &boxes = view->Placement()->Tree();
        const auto *anchored = boxes.GeneratingElement(*box);
        const auto *anchor = anchored ? css::DefaultAnchorElementFor(*anchored, box->Style()) : nullptr;
        const auto *anchorBox = anchor ? boxes.BoxOf(*anchor) : nullptr;
        if (anchorBox && !painting::IsInFixedBox(*anchorBox))
        {
          for (const auto axis : css::ScrollCompensatedAxes(
                 box->Style(), box->OutOfFlowContainingBlock().Style().GetWritingMode()))
          {
            isFixed.Remove(axis);
          }
        }
      }
    }

    // (Scrolling can lay the page out, and place its boxes again.)
    for (auto *scrolledElement : tree->ElementsFrom(index))
    {
      const auto &style = *scrolledElement->ExistingComputedStyle();
      auto hides = style.OverflowX() == css::computed::Overflow::Hidden
                   && style.OverflowY() == css::computed::Overflow::Hidden;
      auto *scroller = view->ScrollerOf(*scrolledElement);
      // Dragging a selection only scrolls what the user could, or could edit.
      if (scroller && view->Frame().GetEventHandler().AutoscrollInProgress() && !scroller->CanAutoscroll())
      {
        continue;
      }
      if (!scroller || (hides && adjustedOptions.AllowOverflowHidden == AllowScrollingOverflowHidden::No))
      {
        continue;
      }
      AdjustScrollRectToVisibleOptionsForHiddenOverflow(adjustedOptions, style);
      adjustedRect = scroller->ScrollRectToVisible(adjustedRect, adjustedOptions);
      if (adjustedOptions.VisibilityCheckRect)
      {
        adjustedOptions.VisibilityCheckRect->SetLocation(adjustedRect.Location());
      }
    }

    view->ScrollRectToVisibleInTopLevelView(adjustedRect, isFixed, adjustedOptions);
    return true;
  }

  bool FrameView::ScrollRectToVisible(const LayoutRect &absoluteRect, const RenderObject &renderer,
                                      bool insideFixed, const ScrollRectToVisibleOptions &options) noexcept
  {
    if (options.RevealMode == SelectionRevealMode::DoNotReveal)
    {
      return false;
    }

    if (renderer.IsSkippedContent())
    {
      return false;
    }

    auto *layer = renderer.EnclosingLayer();
    if (!layer)
    {
      return false;
    }

    // Every containing block layer, not only the scrollable ones: an overflow: hidden box can be scrolled
    // programmatically too.
    auto adjustedRect = absoluteRect;
    auto adjustedOptions = options;
    EnumSet<BoxAxis> isFixed =
      insideFixed ? EnumSet<BoxAxis> {BoxAxis::Horizontal, BoxAxis::Vertical} : EnumSet<BoxAxis> {};

    for (; layer; layer = layer->EnclosingContainingBlockLayer(CrossFrameBoundaries::No))
    {
      if (layer->ShouldTryToScrollForScrollIntoView(adjustedOptions))
      {
        AdjustScrollRectToVisibleOptionsForHiddenOverflow(adjustedOptions, layer->Renderer().Style());
        adjustedRect = layer->EnsureLayerScrollableArea()->ScrollRectToVisible(adjustedRect, adjustedOptions);
        if (adjustedOptions.VisibilityCheckRect)
        {
          adjustedOptions.VisibilityCheckRect->SetLocation(adjustedRect.Location());
        }
      }
      // FIXME: Scroll anchoring adjustments for what isn't fixed position.
      if (insideFixed)
      {
        AdjustForScrollByAnchor(layer->Renderer(), isFixed);
      }
    }

    renderer.View().FrameView().ScrollRectToVisibleInTopLevelView(adjustedRect, isFixed, adjustedOptions);
    return true;
  }

  void FrameView::ScrollRectToVisibleInTopLevelView(const LayoutRect &absoluteRect, EnumSet<BoxAxis> isFixed,
                                                    const ScrollRectToVisibleOptions &options) noexcept
  {
    // FIXME: Delegating the scroll to the client (DelegateMainFrameScroll), once there's a client.
    if (options.RevealMode == SelectionRevealMode::RevealUpToMainFrame)
    {
      return;
    }

    auto minScrollPosition = MinimumScrollPosition();
    auto maxScrollPosition = MaximumScrollPosition();

    auto viewRect = LayoutRect(VisibleContentRect());

    // Into the view's contents coordinates.
    auto targetRect = absoluteRect;
    targetRect.Move(0, HeaderHeight());

    // The root's scroll-padding narrows the view; growing the target by it has the same effect.
    auto *document = Frame().Document();
    auto *element = document ? dom::TreeQueries::DocumentElement(*document) : nullptr;
    if (auto *renderBox = element ? DynamicDowncast<RenderBox>(element->Renderer()) : nullptr)
    {
      Expand(targetRect, renderBox->ScrollPaddingForViewportRect(viewRect));
    }

    LayoutRect revealRect =
      GetPossiblyFixedRectToExpose(viewRect, targetRect, isFixed, options.AlignX, options.AlignY);

    // No scroll at all when the rect is already where it should be, not even one to its rounded position.
    if (revealRect != viewRect
        && (options.OnlyAllowForward == OnlyAllowForwardScrolling::No || revealRect.Y() > viewRect.Y()))
    {
      ScrollOffset clampedScrollPosition =
        RoundedPointI(revealRect.Location()).ConstrainedBetween(minScrollPosition, maxScrollPosition);
      auto scrollPositionOptions = ScrollPositionChangeOptions::CreateProgrammatic();
      if (Frame().GetEventHandler().IsAutoscrolling())
      {
        // An autoscroll moves bit by bit: it snaps when it ends.
        scrollPositionOptions.SnapPointSelectionMethod = ScrollSnapPointSelectionMethod::None;
      }
      else if (element && UseSmoothScrolling(options.Behavior, element))
      {
        scrollPositionOptions.Animated = ScrollIsAnimated::Yes;
      }
      SetScrollPosition(clampedScrollPosition, scrollPositionOptions);
    }

    // FIXME: Scrolling the client's containing scroll views (scrollContainingScrollViewsToRevealRect).
  }

  LayoutRect FrameView::GetPossiblyFixedRectToExpose(const LayoutRect &visibleRect,
                                                     const LayoutRect &exposeRect, EnumSet<BoxAxis> isFixed,
                                                     const ScrollAlignment &alignX,
                                                     const ScrollAlignment &alignY) const noexcept
  {
    if (!isFixed.ContainsAny({BoxAxis::Horizontal, BoxAxis::Vertical}))
    {
      return GetPossiblyFixedRectToExpose(visibleRect, exposeRect, false, alignX, alignY);
    }
    if (isFixed.ContainsAll({BoxAxis::Horizontal, BoxAxis::Vertical}))
    {
      return GetPossiblyFixedRectToExpose(visibleRect, exposeRect, true, alignX, alignY);
    }

    auto fixedRect = GetPossiblyFixedRectToExpose(visibleRect, exposeRect, true, alignX, alignY);
    auto scrollRect = GetPossiblyFixedRectToExpose(visibleRect, exposeRect, false, alignX, alignY);
    if (isFixed.contains(BoxAxis::Horizontal))
    {
      return {fixedRect.X(), scrollRect.Y(), fixedRect.Width(), scrollRect.Height()};
    }
    return {scrollRect.X(), fixedRect.Y(), scrollRect.Width(), fixedRect.Height()};
  }

  LayoutRect FrameView::GetPossiblyFixedRectToExpose(const LayoutRect &visibleRect,
                                                     const LayoutRect &exposeRect, bool isFixed,
                                                     const ScrollAlignment &alignX,
                                                     const ScrollAlignment &alignY) const noexcept
  {
    if (!isFixed)
    {
      return GetRectToExposeForScrollIntoView(visibleRect, exposeRect, alignX, alignY);
    }

    // Something fixed doesn't move with the scroll position unless the page is scaled.
    if (FrameScaleFactor() == 1)
    {
      return visibleRect;
    }

    // Scaled, scrolling the scaled contents can bring it into view.
    // FIXME: The visual viewport's case (visualViewportEnabled), once there are visual viewports.
    return GetRectToExposeForScrollIntoView(visibleRect, exposeRect, alignX, alignY);
  }

  ScrollPosition FrameView::MaximumScrollPosition() const noexcept
  {
    ScrollPosition maximumPosition = ScrollableArea::MaximumScrollPosition();
    // Contents smaller than the view leave nothing to scroll to: the maximum isn't below the origin.
    maximumPosition.ClampNegativeToZero();
    return maximumPosition;
  }

  ScrollPosition
    FrameView::AdjustScrollPositionWithinRange(const ScrollPosition &scrollPosition) const noexcept
  {
    if (GetScrollClamping() == ScrollClamping::Unclamped)
    {
      return scrollPosition;
    }

    return scrollPosition.ConstrainedBetween(MinimumScrollPosition(), MaximumScrollPosition());
  }

  void FrameView::SetContentsSize(const SizeI &newSize) noexcept
  {
    if (ContentsSize() == newSize)
    {
      return;
    }
    _contentsSize = newSize;
    if (!_prohibitsScrollingWhenChangingContentSizeCount)
    {
      UpdateScrollbars(GetScrollPosition());
    }
  }

  ProhibitScrollingWhenChangingContentSizeForScope::ProhibitScrollingWhenChangingContentSizeForScope(
    FrameView &view) noexcept
      : _view(CreateWeakPtr(static_cast<ScrollableArea *>(&view)))
  {
    ++view._prohibitsScrollingWhenChangingContentSizeCount;
  }

  ProhibitScrollingWhenChangingContentSizeForScope::
    ~ProhibitScrollingWhenChangingContentSizeForScope() noexcept
  {
    auto *view = static_cast<FrameView *>(_view.get());
    if (!view)
    {
      return;
    }
    krys_debug_assert(view->_prohibitsScrollingWhenChangingContentSizeCount);
    if (!view->_prohibitsScrollingWhenChangingContentSizeCount
        || --view->_prohibitsScrollingWhenChangingContentSizeCount)
    {
      return;
    }

    // The contents size may have changed meanwhile: the scrollbars catch up now, or after the layout that's
    // due.
    if (auto *document = view->Frame().Document())
    {
      if (!document->NeedsStyleRecalc() && !view->LayoutContext().NeedsLayout()
          && !view->LayoutContext().IsInLayout())
      {
        view->UpdateScrollbars(view->GetScrollPosition());
      }
      else
      {
        view->_needsDeferredScrollbarsUpdate = true;
      }
    }
  }

  UniquePtr<ProhibitScrollingWhenChangingContentSizeForScope>
    FrameView::ProhibitScrollingWhileContentSizeChanges() noexcept
  {
    return CreateUnique<ProhibitScrollingWhenChangingContentSizeForScope>(*this);
  }

  void FrameView::HandleDeferredScrollbarsUpdate() noexcept
  {
    if (!std::exchange(_needsDeferredScrollbarsUpdate, false))
    {
      return;
    }
    UpdateScrollbars(GetScrollPosition());
  }

  void FrameView::AdjustViewSize() noexcept
  {
    auto *renderView = GetRenderView();
    if (!renderView)
    {
      return;
    }

    const auto usesBoxLayout = _fragments && renderView->GetDocument().GetSettings().UsesBoxLayout;
    const RectI rect = usesBoxLayout ? _fragments->DocumentRect() : renderView->DocumentRect();
    const SizeI &size = rect.Size();

    // A new scroll origin moves the scroll position at once if the contents size isn't changing too.
    PointI scrollOrigin(-rect.X(), -rect.Y());
    if (scrollOrigin != ScrollOrigin())
    {
      SetScrollOrigin(scrollOrigin);
      if (size == ContentsSize())
      {
        UpdateScrollbars(GetScrollPosition());
      }
    }

    SetContentsSize(size);

    // The layout may have been for other scrollbars, though it's as large.
    if (usesBoxLayout && !_scrollbarsSuppressed && !_prohibitsScrollingWhenChangingContentSizeCount
        && ((_verticalScrollbarMode == ScrollbarMode::Auto
             && _fragments->HasVerticalScrollbar() != static_cast<bool>(_verticalScrollbar))
            || (_horizontalScrollbarMode == ScrollbarMode::Auto
                && _fragments->HasHorizontalScrollbar() != static_cast<bool>(_horizontalScrollbar))))
    {
      UpdateScrollbars(GetScrollPosition());
    }
  }

  void FrameView::SetScrollPosition(const ScrollPosition &scrollPosition,
                                    const ScrollPositionChangeOptions &options) noexcept
  {
    SetScrollOffsetWithOptions(ScrollOffsetFromPosition(scrollPosition), options);
  }

  void FrameView::SetScrollOffsetWithOptions(Maybe<int32> x, Maybe<int32> y,
                                             const ScrollPositionChangeOptions &options) noexcept
  {
    if (x && y)
    {
      SetScrollOffsetWithOptions(ScrollOffset(*x, *y), options);
      return;
    }

    auto offset = ScrollOffsetFromPosition(GetScrollPosition());

    if (x)
    {
      offset.SetX(*x);
    }

    if (y)
    {
      offset.SetY(*y);
    }

    SetScrollOffsetWithOptions(offset, options);
  }

  void FrameView::SetScrollOffsetWithOptions(const ScrollOffset &scrollOffset,
                                             const ScrollPositionChangeOptions &options) noexcept
  {
    auto oldScrollType = CurrentScrollType();
    SetCurrentScrollType(options.Type);

    _maintainScrollPositionAnchor = nullptr;
    CancelScheduledScrolls();

    auto position = ScrollPositionFromOffset(
      ScrollOffsetAdjustedForSnapping(scrollOffset, options.SnapPointSelectionMethod));

    if (options.Animated == ScrollIsAnimated::Yes)
    {
      ScrollToPositionWithAnimation(position, options);
      SetCurrentScrollType(oldScrollType);
      return;
    }

    bool stoppedAnimation = StopAnimatedScroll();
    auto newScrollPosition =
      options.Clamping == ScrollClamping::Clamped ? AdjustScrollPositionWithinRange(position) : position;
    bool scrollPositionChanged = newScrollPosition != GetScrollPosition();

    if (CurrentScrollType() != ScrollType::User || scrollPositionChanged)
    {
      if (!RequestScrollToPosition(newScrollPosition, options))
      {
        UpdateScrollbars(newScrollPosition);
      }
    }
    if (stoppedAnimation && !scrollPositionChanged)
    {
      ScrollDidEnd();
    }

    SetCurrentScrollType(oldScrollType);
  }

  void FrameView::UpdateScrollbars(const ScrollPosition &desiredPosition) noexcept
  {
    if (_inUpdateScrollbars)
    {
      return;
    }

    auto scrollToPosition = [&](ScrollPosition position)
    {
      auto adjustedScrollPosition = AdjustScrollPositionWithinRange(position);
      if (adjustedScrollPosition != GetScrollPosition() || ScrollOriginChanged())
      {
        (void)ScrollToPositionWithoutAnimation(adjustedScrollPosition);
        ResetScrollOriginChanged();
      }
    };

    bool scrollbarCanTakeSpace = CanShowNonOverlayScrollbars();

    // A layout that's due (after a resize, say) comes first. It doesn't come back here, or count as one of
    // the passes.
    if (!_scrollbarsSuppressed && scrollbarCanTakeSpace)
    {
      SetForScope inUpdateScrollbarsScope(_inUpdateScrollbars, true);
      UpdateContentsSize();
    }

    RectI oldScrollCornerRect = ScrollCornerRect();

    bool hasHorizontalScrollbar = static_cast<bool>(_horizontalScrollbar);
    bool hasVerticalScrollbar = static_cast<bool>(_verticalScrollbar);

    bool newHasHorizontalScrollbar = hasHorizontalScrollbar;
    bool newHasVerticalScrollbar = hasVerticalScrollbar;

    ScrollbarMode hScroll = _horizontalScrollbarMode;
    ScrollbarMode vScroll = _verticalScrollbarMode;

    if (hScroll != ScrollbarMode::Auto)
    {
      newHasHorizontalScrollbar = hScroll == ScrollbarMode::AlwaysOn;
    }
    if (vScroll != ScrollbarMode::Auto)
    {
      newHasVerticalScrollbar = vScroll == ScrollbarMode::AlwaysOn;
    }

    bool scrollbarAddedOrRemoved = false;

    if (_scrollbarsSuppressed || (hScroll != ScrollbarMode::Auto && vScroll != ScrollbarMode::Auto))
    {
      if (hasHorizontalScrollbar != newHasHorizontalScrollbar
          && SetHasHorizontalScrollbar(newHasHorizontalScrollbar))
      {
        scrollbarAddedOrRemoved = true;
      }

      if (hasVerticalScrollbar != newHasVerticalScrollbar && SetHasVerticalScrollbar(newHasVerticalScrollbar))
      {
        scrollbarAddedOrRemoved = true;
      }
    }
    else
    {
      bool sendContentResizedNotification = false;

      SizeI docSize = TotalContentsSize();
      SizeI fullVisibleSize = UnobscuredContentRect(VisibleContentRectIncludesScrollbars::Yes).Size();

      if (hScroll == ScrollbarMode::Auto)
      {
        newHasHorizontalScrollbar = docSize.Width() > VisibleWidth();
      }
      if (vScroll == ScrollbarMode::Auto)
      {
        newHasVerticalScrollbar = docSize.Height() > VisibleHeight();
      }

      bool needAnotherPass = false;
      const auto *document = Frame().Document();
      if (_fragments && document && document->GetSettings().UsesBoxLayout)
      {
        // The layout has made room for those that it needs.
        newHasHorizontalScrollbar =
          hScroll == ScrollbarMode::Auto ? _fragments->HasHorizontalScrollbar() : newHasHorizontalScrollbar;
        newHasVerticalScrollbar =
          vScroll == ScrollbarMode::Auto ? _fragments->HasVerticalScrollbar() : newHasVerticalScrollbar;
      }
      else if (scrollbarCanTakeSpace)
      {
        // Once one scrollbar goes, the other doesn't come; and no pass both adds and removes one.
        if (!_updateScrollbarsPass && docSize.Width() <= fullVisibleSize.Width()
            && docSize.Height() <= fullVisibleSize.Height())
        {
          if (hScroll == ScrollbarMode::Auto)
          {
            newHasHorizontalScrollbar = false;
          }
          if (vScroll == ScrollbarMode::Auto)
          {
            newHasVerticalScrollbar = false;
          }
        }
        if (!newHasHorizontalScrollbar && hasHorizontalScrollbar && vScroll != ScrollbarMode::AlwaysOn
            && !hasVerticalScrollbar)
        {
          newHasVerticalScrollbar = false;
          needAnotherPass = true;
        }
        if (!newHasVerticalScrollbar && hasVerticalScrollbar && hScroll != ScrollbarMode::AlwaysOn
            && !hasHorizontalScrollbar)
        {
          newHasHorizontalScrollbar = false;
          needAnotherPass = true;
        }
      }

      if (hasHorizontalScrollbar != newHasHorizontalScrollbar)
      {
        if (ScrollOrigin().Y() && !newHasHorizontalScrollbar)
        {
          SetScrollOrigin(
            PointI(ScrollOrigin().X(), ScrollOrigin().Y() - _horizontalScrollbar->OccupiedHeight()));
        }
        if (_horizontalScrollbar)
        {
          _horizontalScrollbar->Invalidate();
        }

        bool changeAffectsContentSize = false;
        if (SetHasHorizontalScrollbar(newHasHorizontalScrollbar, &changeAffectsContentSize))
        {
          scrollbarAddedOrRemoved = true;
          sendContentResizedNotification |= changeAffectsContentSize;
        }
      }

      if (hasVerticalScrollbar != newHasVerticalScrollbar)
      {
        if (ScrollOrigin().X() && !newHasVerticalScrollbar)
        {
          SetScrollOrigin(
            PointI(ScrollOrigin().X() - _verticalScrollbar->OccupiedWidth(), ScrollOrigin().Y()));
        }
        if (_verticalScrollbar)
        {
          _verticalScrollbar->Invalidate();
        }

        bool changeAffectsContentSize = false;
        if (SetHasVerticalScrollbar(newHasVerticalScrollbar, &changeAffectsContentSize))
        {
          scrollbarAddedOrRemoved = true;
          sendContentResizedNotification |= changeAffectsContentSize;
        }
      }

      constexpr uint32 maxUpdateScrollbarsPass = 3;
      if ((sendContentResizedNotification || needAnotherPass)
          && _updateScrollbarsPass < maxUpdateScrollbarsPass)
      {
        ++_updateScrollbarsPass;
        AvailableContentSizeChanged(AvailableSizeChangeReason::ScrollbarsChanged);
        UpdateContentsSize();
        SizeI newDocSize = TotalContentsSize();
        if (newDocSize == docSize)
        {
          // The layout left the document's size as it was, so nothing called back here: go round again.
          UpdateScrollbars(desiredPosition);
        }
        --_updateScrollbarsPass;
      }
    }

    if (scrollbarAddedOrRemoved)
    {
      AddedOrRemovedScrollbar();
    }

    // The scrollbars' ranges and steps are set once, by the outermost call.
    if (_updateScrollbarsPass)
    {
      return;
    }

    SetForScope inUpdateScrollbarsScope(_inUpdateScrollbars, true);

    if (_horizontalScrollbar)
    {
      int32 clientWidth = VisibleWidth();
      RectI oldRect(_horizontalScrollbar->FrameRect());
      _horizontalScrollbar->SetFrameRect(RectI(
        ShouldPlaceVerticalScrollbarOnLeft() && _verticalScrollbar ? _verticalScrollbar->OccupiedWidth() : 0,
        Height() - _horizontalScrollbar->Height(),
        Width() - (_verticalScrollbar ? _verticalScrollbar->OccupiedWidth() : 0),
        _horizontalScrollbar->Height()));
      if (!_scrollbarsSuppressed && oldRect != _horizontalScrollbar->FrameRect())
      {
        _horizontalScrollbar->Invalidate();
      }

      if (_scrollbarsSuppressed)
      {
        _horizontalScrollbar->SetSuppressInvalidation(true);
      }
      _horizontalScrollbar->SetEnabled(ContentsSize().Width() > clientWidth);
      _horizontalScrollbar->SetProportion(clientWidth, ContentsSize().Width());
      if (_scrollbarsSuppressed)
      {
        _horizontalScrollbar->SetSuppressInvalidation(false);
      }
    }

    if (_verticalScrollbar)
    {
      int32 clientHeight = VisibleHeight();
      RectI oldRect(_verticalScrollbar->FrameRect());
      _verticalScrollbar->SetFrameRect(
        RectI(ShouldPlaceVerticalScrollbarOnLeft() ? 0 : Width() - _verticalScrollbar->Width(), 0,
              _verticalScrollbar->Width(),
              Height() - (_horizontalScrollbar ? _horizontalScrollbar->OccupiedHeight() : 0)));
      if (!_scrollbarsSuppressed && oldRect != _verticalScrollbar->FrameRect())
      {
        _verticalScrollbar->Invalidate();
      }

      if (_scrollbarsSuppressed)
      {
        _verticalScrollbar->SetSuppressInvalidation(true);
      }
      _verticalScrollbar->SetEnabled(TotalContentsSize().Height() > clientHeight);
      _verticalScrollbar->SetProportion(clientHeight, TotalContentsSize().Height());
      if (_scrollbarsSuppressed)
      {
        _verticalScrollbar->SetSuppressInvalidation(false);
      }
    }

    UpdateScrollbarSteps();

    PositionScrollbarLayers();
    if (hasHorizontalScrollbar != newHasHorizontalScrollbar
        || hasVerticalScrollbar != newHasVerticalScrollbar)
    {
      // The corner the scrollbars left goes with them. (There are no custom scroll corners to update.)
      if (!_horizontalScrollbar && !_verticalScrollbar)
      {
        InvalidateScrollCorner(oldScrollCornerRect);
      }
    }

    scrollToPosition(desiredPosition);

    // The scrollbars show the new position.
    if (_horizontalScrollbar)
    {
      _horizontalScrollbar->OffsetDidChange();
    }
    if (_verticalScrollbar)
    {
      _verticalScrollbar->OffsetDidChange();
    }
  }

  void FrameView::SetScrollOffset(const ScrollOffset &offset) noexcept
  {
    auto constrainedOffset = offset;
    if (GetScrollClamping() == ScrollClamping::Clamped)
    {
      constrainedOffset = constrainedOffset.ConstrainedBetween(MinimumScrollOffset(), MaximumScrollOffset());
    }

    ScrollTo(ScrollPositionFromOffset(constrainedOffset));
  }

  void FrameView::ScrollTo(const ScrollPosition &newPosition) noexcept
  {
    PointI oldPosition = GetScrollPosition();
    SizeI scrollDelta = newPosition - _scrollPosition;
    if (scrollDelta.IsZero())
    {
      return;
    }

    _scrollPosition = newPosition;
    DropPlacement();

    // A view that's loading repaints all of itself; what's fixed moves with its next layout.
    // FIXME: Deferring the update while the contents size changes.
    if (_scrollbarsSuppressed)
    {
      if (oldPosition != GetScrollPosition())
      {
        ScrollPositionChanged(oldPosition, GetScrollPosition());
      }
      return;
    }

    // completeUpdatesAfterScrollTo: the fixed layers move with the scroll position, then the painted contents
    // move.
    if (!LayoutContext().IsInRenderTreeLayout())
    {
      if (auto *renderView = const_cast<RenderView *>(GetRenderView()); renderView && renderView->Layer())
      {
        renderView->Layer()->UpdateLayerPositionsAfterDocumentScroll();
      }
    }
    ScrollContents(scrollDelta);
    UpdateCompositingLayersAfterScrolling();

    if (oldPosition != GetScrollPosition())
    {
      ScrollPositionChanged(oldPosition, GetScrollPosition());
    }

    // FIXME: Telling the page overlays, the inspector and the client (didChangeScrollOffset), once there are
    // those.
  }

  void FrameView::ScrollPositionChanged(const ScrollPosition &, const ScrollPosition &) noexcept
  {
    ScheduleScrollEvent();

    if (auto *renderView = GetRenderViewForUpdate())
    {
      if (renderView->UsesCompositing())
      {
        renderView->Compositor().FrameViewDidScroll();
      }
    }

    // FIXME: The layout viewport (updateLayoutViewport) and the editor, once there are those.
    LayoutOrVisualViewportChanged();
    ViewportContentsChanged();
  }

  void FrameView::ViewportContentsChanged() noexcept
  {
    if (!Frame().View())
    {
      // The frame is going away.
      return;
    }

    // What's in view changed (a scroll, resize, restyle or layout): animated images that came into view play.
    ResumeVisibleImageAnimations(VisibleContentRect());
  }

  PausedImages &FrameView::EnsurePausedImages() noexcept
  {
    if (!_pausedImages)
    {
      _pausedImages = CreateUnique<PausedImages>();
    }
    return *_pausedImages;
  }

  void FrameView::ResumeVisibleImageAnimations() noexcept
  {
    ResumeVisibleImageAnimations(VisibleContentRect());
  }

  void FrameView::ResumeVisibleImageAnimations(const RectI &visibleRect) noexcept
  {
    if (visibleRect.IsEmpty())
    {
      return;
    }

    auto *document = Frame().Document();
    if (auto *renderView = document ? document->GetRenderView() : nullptr)
    {
      renderView->ResumePausedImageAnimationsIfNeeded(visibleRect);
    }
    if (_pausedImages)
    {
      _pausedImages->ResumeVisible();
    }
  }

  void FrameView::DidUserScroll(Maybe<UserScrollType> userScrollType) noexcept
  {
    CancelScheduledScrolls();
    if (CurrentScrollType() == ScrollType::Programmatic)
    {
      return;
    }

    RefPtr<web::Document> document = ShareRefPtr(Frame().Document());
    if (userScrollType && document)
    {
      document->SetGotoAnchorNeededAfterStylesheetsLoad(false);
    }

    _maintainScrollPositionAnchor = nullptr;
  }

  void FrameView::ScheduleScrollEvent() noexcept
  {
    SetIsAwaitingScrollend(true);
    Frame().GetEventHandler().ScheduleScrollEvent();
    Frame().GetEventHandler().DispatchFakeMouseMoveEventSoon();
  }

  void FrameView::UpdateSnapOffsetsAndResnap() noexcept
  {
    auto *document = Frame().Document();
    auto *documentElement = document ? dom::TreeQueries::DocumentElement(*document) : nullptr;
    auto *rootRenderer = documentElement ? DynamicDowncast<RenderBox>(documentElement->Renderer()) : nullptr;
    if (!rootRenderer || rootRenderer->Style().ScrollSnapType().IsNone())
    {
      ClearSnapOffsets();
      return;
    }

    // Snap positions are found relative to the scroll container's padding box, but the view's viewport
    // includes the root's margins.
    LayoutRect viewport(LayoutPoint(), BaseLayoutViewportSize());
    viewport.Move(-rootRenderer->MarginLeft(), -rootRenderer->MarginTop());
    if (const auto *tree = ScrollContainers())
    {
      const auto &placement = *Placement();
      List<SnapBox> boxes;
      for (auto *element : tree->ViewportSnapElements())
      {
        auto bounds = Maybe<LayoutRect> {};
        for (const auto &placed : placement.FragmentsOf(*element))
        {
          // Where it is in the document, before it sticks.
          auto rect = LayoutRect(placement.ToView(placed, placed.Rect).BoundingBox());
          rect.MoveBy(LayoutPoint(GetScrollPosition()));
          rect.Move(-placed.StickyOffset);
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
      UpdateSnapOffsets(*this, rootRenderer->Style(), LayoutRect(LayoutPoint(), BaseLayoutViewportSize()),
                        boxes);
    }
    else
    {
      UpdateSnapOffsetsForScrollableArea(*this, *rootRenderer, viewport);
    }
    ResnapAfterLayout();
  }

  void FrameView::RegisterForAnimatedScroll() noexcept
  {
    AddScrollableAreaForAnimatedScroll(*this);
  }

  void FrameView::AddScrollableAreaForAnimatedScroll(ScrollableArea &area) noexcept
  {
    auto isArea = [&](const WeakPtr<ScrollableArea> &existing)
    {
      return existing.get() == &area;
    };
    if (std::none_of(_scrollableAreasForAnimatedScroll.begin(), _scrollableAreasForAnimatedScroll.end(),
                     isArea))
    {
      _scrollableAreasForAnimatedScroll.push_back(CreateWeakPtr<ScrollableArea>(&area));
    }
    if (auto *document = Frame().Document())
    {
      document->ScheduleRenderingUpdate(RenderingUpdateStep::Scroll);
    }
  }

  void FrameView::ServiceScrollAnimations(MonotonicTime::duration now) noexcept
  {
    auto areas = krys::move(_scrollableAreasForAnimatedScroll);
    _scrollableAreasForAnimatedScroll.clear();
    bool inProgress = false;
    for (auto &weakArea : areas)
    {
      auto *area = weakArea.get();
      auto *animator = area ? area->ExistingScrollAnimator() : nullptr;
      if (animator && animator->ServiceScrollAnimation(now))
      {
        inProgress = true;
        _scrollableAreasForAnimatedScroll.push_back(krys::move(weakArea));
      }
    }
    if (inProgress)
    {
      if (auto *document = Frame().Document())
      {
        document->ScheduleRenderingUpdate(RenderingUpdateStep::Scroll);
      }
    }
  }

  void FrameView::ScrollDidEnd() noexcept
  {
    if (!IsAwaitingScrollend())
    {
      return;
    }
    SetIsAwaitingScrollend(false);
    if (auto *document = Frame().Document())
    {
      document->AddPendingScrollEventTarget(*document, dom::ScrollEventType::Scrollend);
    }
  }

  void FrameView::UpdateAnchorPositionedAfterScroll() noexcept
  {
    if (const auto *document = Frame().Document())
    {
      css::InvalidateAnchoredAfterScroll(*document);
    }
    if (auto *view = GetRenderViewForUpdate())
    {
      css::UpdateScrollAdjustments(*view);
    }
  }

  LayoutPoint FrameView::ScrollPositionForFixedPosition() const noexcept
  {
    // FIXME: The layout viewport's origin (visualViewportEnabled), once there are visual viewports.
    LayoutPoint position(GetScrollPosition());
    LayoutRect visibleContentRect(VisibleContentRect());
    LayoutSize totalContentsSize(ContentsSize());
    float frameScaleFactor = FrameScaleFactor();

    LayoutSize maxSize = totalContentsSize - visibleContentRect.Size();

    float dragFactorX =
      !maxSize.Width()
        ? 1
        : (totalContentsSize.Width() - visibleContentRect.Width() * frameScaleFactor) / maxSize.Width();
    float dragFactorY =
      !maxSize.Height()
        ? 1
        : (totalContentsSize.Height() - visibleContentRect.Height() * frameScaleFactor) / maxSize.Height();

    return LayoutPoint(LayoutUnit(position.X() * dragFactorX / frameScaleFactor),
                       LayoutUnit(position.Y() * dragFactorY / frameScaleFactor));
  }

  LayoutRect FrameView::RectForFixedPositionLayout() const noexcept
  {
    // FIXME: The layout viewport (visualViewportEnabled), once there are visual viewports.
    return LayoutRect(VisibleContentRect());
  }

  LayoutSize FrameView::BaseLayoutViewportSize() const noexcept
  {
    return GetRenderView() ? GetRenderView()->Size() : LayoutSize(Size());
  }

  LayoutRect FrameView::LayoutViewportRect() const noexcept
  {
    // FIXME: The layout viewport's own origin and its override (updateLayoutViewport), once there are visual
    // viewports; until then it's at the scroll position.
    // Size of initial containing block, anchored at scroll position, in document coordinates (unchanged by
    // scale factor).
    return LayoutRect(ScrollPositionForFixedPosition(), BaseLayoutViewportSize());
  }

  bool FrameView::ShouldPlaceVerticalScrollbarOnLeft() const noexcept
  {
    auto *renderView = GetRenderView();
    return renderView && css::computed::ShouldPlaceVerticalScrollbarOnLeft(renderView->Style());
  }

  PointI FrameView::ViewToContents(const PointI &point) const noexcept
  {
    return point + ToSizeI(DocumentScrollPositionRelativeToViewOrigin());
  }

  PointI FrameView::ContentsToView(const PointI &point) const noexcept
  {
    return point - ToSizeI(DocumentScrollPositionRelativeToViewOrigin());
  }

  PointF FrameView::ViewToContents(const PointF &point) const noexcept
  {
    return point + SizeF(ToSizeI(DocumentScrollPositionRelativeToViewOrigin()));
  }

  PointF FrameView::ContentsToView(const PointF &point) const noexcept
  {
    return point - SizeF(ToSizeI(DocumentScrollPositionRelativeToViewOrigin()));
  }

  RectI FrameView::ViewToContents(RectI rect) const noexcept
  {
    rect.Move(ToSizeI(DocumentScrollPositionRelativeToViewOrigin()));
    return rect;
  }

  RectI FrameView::ContentsToView(RectI rect) const noexcept
  {
    rect.Move(-ToSizeI(DocumentScrollPositionRelativeToViewOrigin()));
    return rect;
  }

  void FrameView::ScheduleSelectionUpdate() noexcept
  {
    if (LayoutContext().NeedsLayout())
    {
      return;
    }
    // A selection change changes no geometry, but whether the render tree is settled isn't known here, so
    // the update rides on a layout of the root.
    LayoutContext().SetNeedsLayoutAfterViewConfigurationChange();
  }

  void FrameView::ScheduleScrollToFocusedElement(SelectionRevealMode selectionRevealMode) noexcept
  {
    if (selectionRevealMode == SelectionRevealMode::DoNotReveal)
    {
      return;
    }

    _selectionRevealModeForFocusedElement = selectionRevealMode;
    if (_shouldScrollToFocusedElement)
    {
      return;
    }
    _shouldScrollToFocusedElement = true;
    _delayedScrollToFocusedElementTimer.StartOneShot({});
  }

  void FrameView::CancelScheduledScrolls() noexcept
  {
    _shouldScrollToFocusedElement = false;
    _delayedScrollToFocusedElementTimer.Stop();
  }

  namespace
  {
    KRYS_NODISCARD RefPtr<SVGSvgElement> SVGRootElement(const Document &document) noexcept
    {
      auto documentElement = document.DocumentElement();
      auto *svgElement = documentElement ? DynamicDowncast<SVGElement>(*documentElement) : nullptr;
      return svgElement ? ShareRefPtr(DynamicDowncast<SVGSvgElement>(const_cast<SVGElement &>(*svgElement)))
                        : nullptr;
    }
  }

  bool FrameView::ScrollToFragment(const net::Url &url) noexcept
  {
    krys_assert(Frame().Document());

    // https://html.spec.whatwg.org/multipage/browsing-the-web.html#the-indicated-part-of-the-document
    // 1. If document's URL does not equal url with exclude fragments set to true, then return null.
    // (url is the document's.)
    // 2. Let fragment be url's fragment.
    auto fragmentIdentifier = url.FragmentIdentifier();
    // 3. If fragment is the empty string, then return the special value top of the document.
    // 4. Let potentialIndicatedElement be the result of finding a potential indicated element given document
    //    and fragment.
    // 5. If potentialIndicatedElement is not null, then return potentialIndicatedElement.
    // (ScrollToAnchorFragment also takes a fragment that's "top" to be the top of the document, as step 10
    // would.)
    if (ScrollToAnchorFragment(fragmentIdentifier))
    {
      return true;
    }

    if (fragmentIdentifier.data())
    {
      // 6. Let fragmentBytes be the result of percent-decoding fragment.
      // 7. Let decodedFragment be the result of running UTF-8 decode without BOM on fragmentBytes.
      auto decoded = net::UrlParser::PercentDecode(fragmentIdentifier);
      // 8. Set potentialIndicatedElement to the result of finding a potential indicated element given
      //    document and decodedFragment.
      // 9. If potentialIndicatedElement is not null, then return potentialIndicatedElement.
      // 10. If decodedFragment is an ASCII case-insensitive match for the string top, then return the top of
      //     the document.
      if (decoded != fragmentIdentifier && ScrollToAnchorFragment(decoded))
      {
        return true;
      }
    }

    // 11. Return null.
    ResetScrollAnchor();
    return false;
  }

  bool FrameView::ScrollToAnchorFragment(DOMStringView fragmentIdentifier) noexcept
  {
    // Without a fragment there's nowhere to scroll to.
    if (!fragmentIdentifier.data())
    {
      return false;
    }

    auto &document = *Frame().Document();
    krys_debug_assert(document.HaveStylesheetsLoaded());

    RefPtr<Element> anchorElement = ShareRefPtr(document.FindAnchor(fragmentIdentifier));

    // https://html.spec.whatwg.org/multipage/browsing-the-web.html#scroll-to-the-fragment-identifier
    // 1. If document's indicated part is null, then set document's target element to null.
    // 2a. Set document's target element to null.
    // 3a. Assert: document's indicated part is an element.
    // 3b. Let target be document's indicated part.
    // 3c. Set document's target element to target.
    document.SetCSSTarget(anchorElement.get());

    if (Is<SVGDocument>(document))
    {
      if (fragmentIdentifier.empty())
      {
        return false;
      }
      if (auto rootElement = SVGRootElement(document))
      {
        if (rootElement->ScrollToFragment(fragmentIdentifier))
        {
          return true;
        }
        // An SVG fragment that isn't a view or an element has nothing else to scroll to.
        if (!anchorElement)
        {
          return false;
        }
      }
    }
    else if (!anchorElement
             && !(fragmentIdentifier.empty() || text::IsASCIICaselessEqual(fragmentIdentifier, u8"top")))
    {
      // Only an empty fragment or "top" is the top of the document (step 3 of the indicated part).
      return false;
    }

    // 3d. Run the ancestor revealing algorithm on target.
    if (anchorElement)
    {
      (void)html::RevealClosedDetailsAndHiddenUntilFoundAncestors(*anchorElement);
    }

    // 2. Otherwise, if document's indicated part is top of the document:
    // 2b. Scroll to the beginning of the document for document.
    // 3e. Scroll target into view, with behavior set to "auto", block set to "start", and inline set to
    //     "nearest".
    // (The scroll position is kept at the anchor while layout changes, until the user scrolls.)
    ContainerNode *scrollPositionAnchor = anchorElement.get();
    if (!scrollPositionAnchor)
    {
      scrollPositionAnchor = &document;
    }
    MaintainScrollPositionAtAnchor(scrollPositionAnchor);

    if (anchorElement)
    {
      // 3f. Run the focusing steps for target, with the Document's viewport as the fallback target.
      // 3g. Move the sequential focus navigation starting point to target.
      html::FocusOptions options;
      options.FocusVisible = true;
      html::FocusAlgorithms::FocusingSteps(*anchorElement, &document, options);
      document.SetSequentialFocusNavigationStartingPoint(anchorElement.get());
    }

    return true;
  }

  void FrameView::MaintainScrollPositionAtAnchor(ContainerNode *anchorNode) noexcept
  {
    _maintainScrollPositionAnchor = CreateWeakPtr(anchorNode);
    if (!anchorNode)
    {
      return;
    }

    CancelScheduledScrolls();

    if (auto *element = DynamicDowncast<Element>(anchorNode))
    {
      Frame().Document()->UpdateContentRelevancyForScrollIfNeeded(*element);
    }

    // The anchor's position is only known once style and layout are up to date.
    auto &document = *Frame().Document();
    document.UpdateStyleIfNeeded();
    if (GetRenderView() && LayoutContext().NeedsLayout())
    {
      LayoutContext().Layout();
    }
    else
    {
      ScheduleScrollToAnchor();
    }

    ScrollToAnchorNowIfNeeded();
  }

  int32 FrameView::MapFromLayoutToCSSUnits(LayoutUnit value) const noexcept
  {
    return static_cast<int32>(value / (Frame().PageZoomFactor() * Frame().FrameScaleFactor()));
  }

  LayoutUnit FrameView::MapFromCSSToLayoutUnits(int32 value) const noexcept
  {
    return LayoutUnit(value * Frame().PageZoomFactor() * Frame().FrameScaleFactor());
  }

  SizeI FrameView::SizeForResizeEvent() const noexcept
  {
    // FIXME: The fixed layout size when scrolling is delegated, once it can be.
    return VisibleContentRectIncludingScrollbars().Size();
  }

  void FrameView::ScheduleResizeEventIfNeeded() noexcept
  {
    if (_layoutContext.IsInRenderTreeLayout() || _layoutContext.NeedsLayout())
    {
      return;
    }

    auto *renderView = GetRenderView();
    if (!renderView)
    {
      return;
    }

    if (Frame().GetWebClient().IsSVGImageWebClient())
    {
      return;
    }

    auto currentSize = SizeForResizeEvent();
    float currentZoomFactor = renderView->Style().UsedZoom();
    float currentFrameScaleFactor = Frame().FrameScaleFactor();

    if (currentSize == _lastViewportSize && currentZoomFactor == _lastUsedZoomFactor
        && currentFrameScaleFactor == _lastFrameScaleFactor)
    {
      return;
    }

    _lastViewportSize = currentSize;
    _lastUsedZoomFactor = currentZoomFactor;
    _lastFrameScaleFactor = currentFrameScaleFactor;

    if (!_layoutContext.DidFirstLayout())
    {
      return;
    }

    InvalidateScrollAnchoringElement();
    UpdateScrollAnchoringElement();
    Frame().Document()->SetNeedsDOMWindowResizeEvent();
  }

  void FrameView::LayoutOrVisualViewportChanged() noexcept
  {
    if (auto *window = Frame().Window())
    {
      if (auto *visualViewport = window->OptionalVisualViewport())
      {
        visualViewport->Update();
      }
    }
  }

  void FrameView::ScheduleScrollToAnchor() noexcept
  {
    auto *anchorNode = _maintainScrollPositionAnchor.get();
    if (!anchorNode)
    {
      return;
    }

    _scheduledMaintainScrollPositionAnchor = CreateWeakPtr(anchorNode);

    if (_scheduledToScrollToAnchor)
    {
      return;
    }

    auto *document = Frame().Document();
    if (!document)
    {
      return;
    }

    _scheduledToScrollToAnchor = true;
    html::EventLoop::Current().QueueTask(html::TaskSource::DOMManipulation, *document,
                                         [protectedThis = ShareRef(*this)]
                                         {
                                           if (!protectedThis->_maintainScrollPositionAnchor)
                                           {
                                             SetForScope scrollPositionAnchor(
                                               protectedThis->_maintainScrollPositionAnchor,
                                               protectedThis->_scheduledMaintainScrollPositionAnchor);
                                             protectedThis->ScrollToAnchorNowIfNeeded();
                                           }
                                           else
                                           {
                                             protectedThis->ScrollToAnchorNowIfNeeded();
                                           }
                                           protectedThis->_scheduledMaintainScrollPositionAnchor = nullptr;
                                         });
  }

  void FrameView::ScrollToAnchorNowIfNeeded() noexcept
  {
    if (!_scheduledToScrollToAnchor)
    {
      return;
    }

    _scheduledToScrollToAnchor = false;
    ScrollToAnchor();
  }

  void FrameView::ScrollToAnchor() noexcept
  {
    RefPtr<ContainerNode> anchorNode = ShareRefPtr(_maintainScrollPositionAnchor.get());
    if (!anchorNode)
    {
      return;
    }

    const auto *style = Is<Document>(*anchorNode) && anchorNode->NodeDocument().HasLivingRenderTree()
                          ? &anchorNode->NodeDocument().RenderViewStyle()
                          : RenderedStyleOf(*anchorNode);
    if (!style)
    {
      return;
    }

    CancelScheduledScrolls();

    const auto *anchorElement = DynamicDowncast<Element>(*anchorNode);
    const auto area = anchorElement ? RevealedAreaOf(*anchorElement) : null;

    // Every scroller up from the anchor scrolls to reveal it,
    // aligned to the top and to the nearest side, as the spec's block "start" and inline "nearest".
    ScrollRectToVisibleOptions options;
    auto writingMode = style->GetWritingMode();
    if (writingMode.IsHorizontal())
    {
      options.AlignX = ScrollAlignment::AlignToEdgeIfNeeded;
      options.AlignY = ScrollAlignment::AlignTopAlways;
    }
    else if (writingMode.BlockDirection() == FlowDirection::RightToLeft)
    {
      options.AlignX = ScrollAlignment::AlignRightAlways;
      options.AlignY = ScrollAlignment::AlignToEdgeIfNeeded;
    }
    else
    {
      options.AlignX = ScrollAlignment::AlignLeftAlways;
      options.AlignY = ScrollAlignment::AlignToEdgeIfNeeded;
    }
    ScrollRectToVisible(area ? area->WithScrollMargin : LayoutRect {}, *anchorNode, area && area->IsFixed,
                        options);

    if (auto *cache = Frame().Document() ? Frame().Document()->ExistingAXObjectCache() : nullptr)
    {
      cache->HandleScrolledToAnchor(*anchorNode);
    }

    // scrollRectToVisible can call into setScrollPosition(), which resets _maintainScrollPositionAnchor.
    _maintainScrollPositionAnchor = CreateWeakPtr(anchorNode.get());
    CancelScheduledScrolls();
  }

  void FrameView::ScrollToFocusedElementTimerFired() noexcept
  {
    ScrollToFocusedElementInternal();
  }

  void FrameView::ScrollToFocusedElementInternal() noexcept
  {
    krys_assert(_shouldScrollToFocusedElement);
    auto *document = Frame().Document();
    if (!document)
    {
      return;
    }

    document->UpdateLayoutIgnorePendingStylesheets();
    if (!_shouldScrollToFocusedElement || _delayedScrollToFocusedElementTimer.IsActive())
    {
      return; // Updating the layout may have ran scripts.
    }

    _shouldScrollToFocusedElement = false;

    auto *focusedElement = document->FocusedElement();
    if (!focusedElement)
    {
      return;
    }

    auto updateTarget = focusedElement->FocusAppearanceUpdateTarget();
    if (!updateTarget)
    {
      return;
    }

    // Get the scroll-margin of the shadow host when we're inside a user agent shadow root.
    if (updateTarget->IsInUserAgentShadowTree())
    {
      updateTarget = ShareRefPtr(dom::TreeTraversal::ShadowHost(*updateTarget));
    }

    const auto area = RevealedAreaOf(*updateTarget);
    if (!area)
    {
      return;
    }

    ScrollRectToVisibleOptions options;
    options.RevealMode = _selectionRevealModeForFocusedElement;
    options.VisibilityCheckRect = area->Bounds;
    ScrollRectToVisible(area->WithScrollMargin, *updateTarget, area->IsFixed, options);
  }

  float FrameView::FrameScaleFactor() const noexcept
  {
    return Frame().FrameScaleFactor();
  }

  float FrameView::DocumentToAbsoluteScaleFactor(Maybe<float> usedZoom) const noexcept
  {
    // If usedZoom is passed, it already factors in pageZoomFactor().
    return (usedZoom ? *usedZoom : Frame().PageZoomFactor()) * Frame().FrameScaleFactor();
  }

  float FrameView::AbsoluteToDocumentScaleFactor(Maybe<float> usedZoom) const noexcept
  {
    // If usedZoom is passed, it already factors in pageZoomFactor().
    return 1 / DocumentToAbsoluteScaleFactor(usedZoom);
  }

  RectF FrameView::AbsoluteToDocumentRect(RectF rect, Maybe<float> usedZoom) const noexcept
  {
    rect.Scale(AbsoluteToDocumentScaleFactor(usedZoom));
    return rect;
  }

  SizeF FrameView::DocumentToClientOffset() const noexcept
  {
    auto clientOrigin =
      -SizeF(static_cast<float>(VisibleContentRect().X()), static_cast<float>(VisibleContentRect().Y()));

    // Client coordinates are unzoomed and unscaled: the page zoom and scale are divided out.
    return clientOrigin.Scaled(1 / (Frame().PageZoomFactor() * Frame().FrameScaleFactor()));
  }

  RectF FrameView::DocumentToClientRect(RectF rect) const noexcept
  {
    rect.Move(DocumentToClientOffset());
    return rect;
  }

  RectF FrameView::AbsoluteToClientRect(RectF rect, Maybe<float> usedZoom) const noexcept
  {
    return DocumentToClientRect(AbsoluteToDocumentRect(rect, usedZoom));
  }

  RectF FrameView::AbsoluteToLayoutViewportRect(RectF rect) const noexcept
  {
    rect.Scale(1 / Frame().FrameScaleFactor());
    rect.MoveBy(-PointF(LayoutViewportRect().Location()));
    return rect;
  }

  PointD FrameView::AbsoluteToDocumentPoint(PointD point, Maybe<float> usedZoom) const noexcept
  {
    return point.Scaled(AbsoluteToDocumentScaleFactor(usedZoom));
  }

  PointD FrameView::DocumentToClientPoint(PointD point) const noexcept
  {
    return point + SizeD(DocumentToClientOffset());
  }

  // The window is the view's own coordinates: it's the root of its (absent) widget tree, at the origin.
  // FIXME: The conversions through the root view (rootViewToContents), once views are widgets in a tree.

  PointD FrameView::WindowToContents(const PointD &point) const noexcept
  {
    return point + SizeD(ToSizeI(DocumentScrollPositionRelativeToViewOrigin()));
  }

  PointI FrameView::WindowToContents(const PointI &point) const noexcept
  {
    return ViewToContents(point);
  }

  PointI FrameView::ContentsToWindow(const PointI &point) const noexcept
  {
    return ContentsToView(point);
  }

  RectI FrameView::ContentsToWindow(const RectI &rect) const noexcept
  {
    return ContentsToView(rect);
  }

  RectI FrameView::ContentsToScreen(const RectI &rect) const noexcept
  {
    auto *frame = _frame.get();
    if (!frame)
    {
      return {};
    }
    return frame->GetWebClient().RootViewToScreen(ContentsToWindow(rect));
  }

  PointI FrameView::ScreenToContents(const PointI &point) const noexcept
  {
    auto *frame = _frame.get();
    if (!frame)
    {
      return {};
    }
    return WindowToContents(frame->GetWebClient().ScreenToRootView(point));
  }

  void FrameView::ResetScrollAnchor() noexcept
  {
    krys_assert(Frame().Document());
    auto &document = *Frame().Document();

    // Nothing is :target any more.
    document.SetCSSTarget(nullptr);

    if (Is<SVGDocument>(document))
    {
      if (auto rootElement = SVGRootElement(document))
      {
        // Style first, so resetting the SVG view sees it up to date.
        (void)document.UpdateStyleIfNeeded();
        rootElement->ResetScrollAnchor();
      }
    }
  }
}
