/*
 * Copyright (C) 1999 Lars Knoll (knoll@kde.org)
 * Copyright (C) 2004, 2005, 2006, 2007, 2008, 2009 Apple Inc. All rights reserved.
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public License
 * along with this library; see the file COPYING.LIB.  If not, write to
 * the Free Software Foundation, Inc., 51 Franklin Street, Fifth Floor,
 * Boston, MA 02110-1301, USA.
 */

#include "Krystal.Web/Rendering/RenderView.hpp"
#include "Krystal.Maths/Geometry/Quad.hpp"
#include "Krystal.Maths/Geometry/Region.hpp"
#include "Krystal.Web/CSS/Backgrounds/FillLayers.hpp"
#include "Krystal.Web/CSS/Borders/Computed/BordersQueries.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Display/Used/Visibility.hpp"
#include "Krystal.Web/CSS/Resolution/Styleable.hpp"
#include "Krystal.Web/CSS/Resolution/TreeScopeStyle.hpp"
#include "Krystal.Web/CSS/Transforms/Computed/TransformsQueries.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContext.hpp"
#include "Krystal.Web/Graphics/Transforms/TransformState.hpp"
#include "Krystal.Web/HTML/Elements/HTMLBodyElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLHtmlElement.hpp"
#include "Krystal.Web/Layout/Integration/LayoutIntegrationFormattingContextLayout.hpp"
#include "Krystal.Web/Layout/LayoutState.hpp"
#include "Krystal.Web/Layout/LayoutTree/LayoutInitialContainingBlock.hpp"
#include "Krystal.Web/Page/Frame.hpp"
#include "Krystal.Web/Page/FrameView.hpp"
#include "Krystal.Web/Rendering/GeneratedContent/RenderCounter.hpp"
#include "Krystal.Web/Rendering/HitTesting/HitTestResult.hpp"
#include "Krystal.Web/Rendering/Iterators/RenderChildIterator.hpp"
#include "Krystal.Web/Rendering/Layers/RenderLayer.hpp"
#include "Krystal.Web/Rendering/Layers/RenderLayerBacking.hpp"
#include "Krystal.Web/Rendering/Layers/RenderLayerCompositor.hpp"
#include "Krystal.Web/Rendering/Painting/PaintInfo.hpp"
#include "Krystal.Web/Rendering/RenderGeometryMap.hpp"
#include "Krystal.Web/Rendering/RenderLayoutState.hpp"

namespace krys::web
{
  RenderView::RenderView(Document &document, css::ComputedStyle &&style) noexcept
      : RenderBlockFlow(Type::View, document, krys::move(style)), _frameView(*document.View()),
        _initialContainingBlock(
          CreateUnique<layout::InitialContainingBlock>(css::ComputedStyle::Clone(Style()))),
        _layoutState(CreateUnique<layout::LayoutState>(
          document, *_initialContainingBlock, layout::LayoutState::Type::Primary,
          layout_integration::LayoutWithFormattingContextForBox,
          layout_integration::FormattingContextRootLogicalWidthForType,
          layout_integration::FormattingContextRootLogicalHeightForType,
          layout_integration::LayoutWithFormattingContextForBlockInInline)),
        _selection(*this)
  {
    // FIXME: We should find a way to enforce this at compile time.
    krys_debug_assert(document.View());

    // init RenderObject attributes
    SetInline(false);

    _minPreferredLogicalWidth = 0;
    _maxPreferredLogicalWidth = 0;

    SetNeedsPreferredWidthsUpdate(MarkingBehavior::MarkOnlyThis);

    SetPositionState(css::computed::PositionType::Absolute); // to 0,0 :)

    krys_debug_assert(IsRenderView());
  }

  RenderView::~RenderView() noexcept
  {
    krys_debug_assert_msg(!_rendererCount, "All renderers should be in the process of being deleted.");
    // Its line layout (it has one for a root element that isn't in flow) uses the layout state it owns.
    SetChildrenInline(false);
  }

  bool RenderView::IsChildAllowed(const RenderObject &child, const css::ComputedStyle &) const noexcept
  {
    return child.IsRenderBox();
  }

  float RenderView::ZoomFactor() const noexcept
  {
    return _frameView.Frame().PageZoomFactor();
  }

  SizeF RenderView::SizeForCSSSmallViewportUnits(const css::ComputedStyle *rootStyle) const noexcept
  {
    return _frameView.SizeForCSSSmallViewportUnits(rootStyle);
  }

  SizeF RenderView::SizeForCSSLargeViewportUnits(const css::ComputedStyle *rootStyle) const noexcept
  {
    return _frameView.SizeForCSSLargeViewportUnits(rootStyle);
  }

  SizeF RenderView::SizeForCSSDynamicViewportUnits(const css::ComputedStyle *rootStyle) const noexcept
  {
    return _frameView.SizeForCSSDynamicViewportUnits(rootStyle);
  }

  SizeF RenderView::SizeForCSSDefaultViewportUnits(const css::ComputedStyle *rootStyle) const noexcept
  {
    return _frameView.SizeForCSSDefaultViewportUnits(rootStyle);
  }

  void RenderView::UpdateQuirksMode() noexcept
  {
    _layoutState->UpdateQuirksMode(GetDocument());
  }

  void RenderView::UpdateInitialContainingBlockSize() noexcept
  {
    // Initial containing block has no margin/padding/border.
    _layoutState->EnsureGeometryForBox(*_initialContainingBlock).SetContentBoxSize(FrameView().Size());
  }

  void RenderView::AddCounterNeedingUpdate(RenderCounter &renderer) noexcept
  {
    _countersNeedingUpdate.try_emplace(&renderer, CreateWeakPtr(&renderer));
  }

  RenderCounterSet RenderView::TakeCountersNeedingUpdate() noexcept
  {
    return std::exchange(_countersNeedingUpdate, {});
  }

#pragma region Painting

  void RenderView::UnregisterPositionTryBox(const RenderBox &box) noexcept
  {
    _positionTryBoxes.erase(&box);

    // Explicitly forget the last successful position option here, so if the box ever comes back (i.e display:
    // none to non-none), we don't accidentally reuse the last successful position option.
    if (auto styleable = css::Styleable::FromRenderer(box))
    {
      GetDocument().TreeScopeStyle().AnchorPositioning().ForgetLastSuccessfulPositionOptionIndex(*styleable);
    }
  }

  void RenderView::Paint(PaintInfo &paintInfo, const LayoutPoint &paintOffset) noexcept
  {
    // If we ever require layout but receive a paint anyway, something has gone horribly wrong.
    krys_debug_assert(!NeedsLayout());
    // RenderViews should never be called to paint with an offset not on device pixels.
    krys_debug_assert(LayoutPoint(PointI(paintOffset.X().ToInt(), paintOffset.Y().ToInt())) == paintOffset);

    PaintObject(paintInfo, paintOffset);
  }

  RenderElement *RenderView::RendererForRootBackground() const noexcept
  {
    auto *firstChild = FirstChild();
    if (!firstChild)
    {
      return nullptr;
    }

    auto &documentRenderer = Downcast<RenderElement>(*firstChild);
    if (documentRenderer.HasBackground())
    {
      return &documentRenderer;
    }

    // We propagate the background only for HTML content.
    if (!Is<HTMLHtmlElement>(documentRenderer.GetElement()))
    {
      return &documentRenderer;
    }

    if (documentRenderer.ShouldApplyAnyContainment())
    {
      return nullptr;
    }

    if (auto body = GetDocument().Body())
    {
      if (auto *renderer = body->Renderer())
      {
        if (!renderer->ShouldApplyAnyContainment())
        {
          return renderer;
        }
      }
    }
    return &documentRenderer;
  }

  namespace
  {
    KRYS_NODISCARD bool RendererObscuresBackground(const RenderElement &rootElement) noexcept
    {
      const auto &style = rootElement.Style();
      if (css::used::Visibility(style) != css::computed::Visibility::Visible || !style.Opacity().IsOpaque()
          || css::computed::HasTransform(style))
      {
        return false;
      }

      if (css::computed::HasBorderRadius(style))
      {
        return false;
      }

      if (rootElement.IsComposited())
      {
        return false;
      }

      if (rootElement.HasClipPath() && rootElement.IsLegacyRenderSVGRoot())
      {
        return false;
      }

      auto *rendererForBackground = rootElement.View().RendererForRootBackground();
      if (!rendererForBackground)
      {
        return false;
      }

      if (css::computed::ClipsToText(rendererForBackground->Style().BackgroundLayers().UsedFirst().GetClip()))
      {
        return false;
      }

      return true;
    }
  }

  void RenderView::PaintBoxDecorations(PaintInfo &paintInfo, const LayoutPoint &) noexcept
  {
    if (!paintInfo.ShouldPaintWithinRoot(*this))
    {
      return;
    }

    if (!ShouldPaintBaseBackground())
    {
      return;
    }

    if (paintInfo.SkipRootBackground())
    {
      return;
    }

    bool rootFillsViewport = false;
    bool rootObscuresBackground = false;
    if (auto documentElement = GetDocument().DocumentElement())
    {
      if (auto *rootRenderer = documentElement->Renderer())
      {
        // The document element's renderer is currently forced to be a block, but may not always be.
        auto *rootBox = DynamicDowncast<RenderBox>(*rootRenderer);
        rootFillsViewport = rootBox && !rootBox->X() && !rootBox->Y() && rootBox->Width() >= Width()
                            && rootBox->Height() >= Height();
        rootObscuresBackground = RendererObscuresBackground(*rootRenderer);
      }
    }

    Compositor().RootBackgroundColorOrTransparencyChanged();

    auto *frame = GetDocument().Frame();
    float pageScaleFactor = frame ? frame->PageScaleFactor() : 1;

    // If painting will entirely fill the view, no need to fill the background.
    if (rootFillsViewport && rootObscuresBackground && pageScaleFactor >= 1
        && RootElementShouldPaintBaseBackground())
    {
      return;
    }

    // This code typically only executes if the root element's visibility has been set to hidden,
    // if there is a transform on the <html>, or if there is a page scale factor less than 1.
    // Only fill with a background color (typically white) if we're the root document,
    // since iframes/frames with no background in the child document should show the parent's background.
    auto &frameView = FrameView();
    if (!frameView.IsTransparent())
    {
      const auto backgroundColor = frameView.BaseBackgroundColor();
      if (backgroundColor.IsVisible())
      {
        CompositeOperator previousOperator = paintInfo.Context().CompositeOperation();
        paintInfo.Context().SetCompositeOperation(CompositeOperator::Copy);
        paintInfo.Context().FillRect(RectF(paintInfo.Rect), backgroundColor);
        paintInfo.Context().SetCompositeOperation(previousOperator);
      }
      else
      {
        paintInfo.Context().ClearRect(RectF(paintInfo.Rect));
      }
    }
  }

  RectI RenderView::UnscaledDocumentRect() const noexcept
  {
    LayoutRect overflowRect(LayoutOverflowRect());
    FlipForWritingMode(overflowRect);
    return SnappedRectI(overflowRect);
  }

  RectI RenderView::DocumentRect() const noexcept
  {
    RectF overflowRect(UnscaledDocumentRect());
    if (HasTransformRelatedProperty())
    {
      overflowRect = Layer()->CurrentTransform().MapRect(overflowRect);
    }
    return RectI(overflowRect);
  }

  bool RenderView::ShouldPaintBaseBackground() const noexcept
  {
    // Fill with a base color if we're the root document.
    // Every view is its page's main frame.
    return !FrameView().IsTransparent();
  }

  bool RenderView::RootElementShouldPaintBaseBackground() const noexcept
  {
    if (auto documentElement = GetDocument().DocumentElement())
    {
      if (auto *rootRenderer = documentElement->Renderer())
      {
        // The document element's renderer is currently forced to be a block, but may not always be.
        auto *rootBox = DynamicDowncast<RenderBox>(*rootRenderer);
        if (rootBox && rootBox->HasLayer())
        {
          RenderLayer *layer = rootBox->Layer();
          if (layer->IsolatesBlending() || layer->IsBackdropRoot())
          {
            return false;
          }
        }
      }
    }
    return ShouldPaintBaseBackground();
  }

  LayoutRect RenderView::UnextendedBackgroundRect() const noexcept
  {
    // FIXME: What is this? Need to patch for new columns?
    return UnscaledDocumentRect();
  }

  LayoutRect RenderView::BackgroundRect() const noexcept
  {
    // FIXME: New columns care about this?
    if (FrameView().HasExtendedBackgroundRectForPainting())
    {
      return FrameView().ExtendedBackgroundRectForPainting();
    }

    return UnextendedBackgroundRect();
  }

#pragma endregion

  void RenderView::Layout() noexcept
  {
    // Use calcWidth/Height to get the new width/height, since this will take the full page zoom factor into
    // account.
    bool relayoutChildren =
      !ShouldUsePrintingLayout() && (Width() != ViewWidth() || Height() != ViewHeight());
    if (relayoutChildren)
    {
      SetChildNeedsLayout(MarkingBehavior::MarkOnlyThis);

      for (auto &box : ChildrenOfType<RenderBox>(*this))
      {
        if (box.HasRelativeLogicalHeight() || box.Style().LogicalHeight().IsPercentOrCalculated()
            || box.Style().LogicalMinHeight().IsPercentOrCalculated()
            || box.Style().LogicalMaxHeight().IsPercentOrCalculated())
        {
          box.SetChildNeedsLayout(MarkingBehavior::MarkOnlyThis);
        }
      }
    }

    krys_debug_assert(!FrameView().LayoutContext().LayoutState());
    if (!NeedsLayout())
    {
      return;
    }

    LayoutStateMaintainer statePusher(*this, {}, false);

    // FIXME: This should be called only when frame view (or the canvas we render onto) size changes.
    UpdateInitialContainingBlockSize();
    RenderBlockFlow::Layout();

#if KRYS_DEBUG
    FrameView().LayoutContext().CheckLayoutState();
#endif
  }

  RenderBox::LogicalExtentComputedValues RenderView::ComputeLogicalHeight(LayoutUnit logicalHeight,
                                                                          LayoutUnit) const noexcept
  {
    return {!ShouldUsePrintingLayout() ? LayoutUnit(ViewLogicalHeight()) : logicalHeight, 0_lu,
            ComputedMarginValues()};
  }

  int32 RenderView::ViewLogicalWidth() const noexcept
  {
    return Style().GetWritingMode().IsHorizontal() ? ViewWidth() : ViewHeight();
  }

  void RenderView::UpdateLogicalWidth() noexcept
  {
    SetLogicalWidth(LayoutUnit(ViewLogicalWidth()));
  }

  LayoutUnit RenderView::AvailableLogicalHeight(AvailableLogicalHeightType) const noexcept
  {
    // There are no paginated views (a view laid out in columns), so this is the view's extent.
    auto layoutSize = _frameView.GetLayoutSize();
    return LayoutUnit(IsHorizontalWritingMode() ? layoutSize.Height() : layoutSize.Width());
  }

  LayoutUnit RenderView::PageOrViewLogicalHeight() const noexcept
  {
    return LayoutUnit(ViewLogicalHeight());
  }

  int32 RenderView::ViewHeight() const noexcept
  {
    int32 height = 0;
    if (!ShouldUsePrintingLayout())
    {
      height = _frameView.LayoutHeight();
      height = _frameView.UseFixedLayout()
                 ? static_cast<int32>(std::ceil(Style().UsedZoom() * static_cast<float>(height)))
                 : height;
    }
    return height;
  }

  int32 RenderView::ViewWidth() const noexcept
  {
    int32 width = 0;
    if (!ShouldUsePrintingLayout())
    {
      width = _frameView.LayoutWidth();
      width = _frameView.UseFixedLayout()
                ? static_cast<int32>(std::ceil(Style().UsedZoom() * static_cast<float>(width)))
                : width;
    }
    return width;
  }

  int32 RenderView::ViewLogicalHeight() const noexcept
  {
    return Style().GetWritingMode().IsHorizontal() ? ViewHeight() : ViewWidth();
  }

  LayoutUnit RenderView::ClientLogicalWidthForFixedPosition() const noexcept
  {
    // FIXME: The layout viewport (visualViewportEnabled), once there are visual viewports.
    return ClientLogicalWidth();
  }

  LayoutUnit RenderView::ClientLogicalHeightForFixedPosition() const noexcept
  {
    // FIXME: The layout viewport (visualViewportEnabled), once there are visual viewports.
    return ClientLogicalHeight();
  }

  void RenderView::MapLocalToContainer(KRYS_MAYBE_UNUSED const RenderLayerModelObject *ancestorContainer,
                                       TransformState &transformState, EnumSet<MapCoordinatesMode> mode,
                                       KRYS_MAYBE_UNUSED bool *wasFixed) const noexcept
  {
    // If a container was specified, and was not nullptr or the RenderView,
    // then we should have found it by now.
    krys_debug_assert(!ancestorContainer || ancestorContainer == this);
    krys_debug_assert(!wasFixed || *wasFixed == mode.contains(MapCoordinatesMode::IsFixed));

    if (mode.contains(MapCoordinatesMode::IsFixed))
    {
      transformState.Move(ToLayoutSize(FrameView().ScrollPositionRespectingCustomFixedPosition()));
    }

    if (!ancestorContainer && mode.contains(MapCoordinatesMode::UseTransforms)
        && ShouldUseTransformFromContainer(nullptr))
    {
      TransformationMatrix t;
      GetTransformFromContainer(LayoutSize(), t);
      transformState.ApplyTransform(t);
    }
  }

  const RenderElement *RenderView::PushMappingToContainer(const RenderLayerModelObject *ancestorToStopAt,
                                                          RenderGeometryMap &geometryMap) const noexcept
  {
    // If a container was specified, and was not nullptr or the RenderView, then we should have found it by
    // now.
    krys_debug_assert(!ancestorToStopAt || ancestorToStopAt == this);
    (void)ancestorToStopAt;

    LayoutPoint scrollPosition = FrameView().ScrollPositionRespectingCustomFixedPosition();

    if (!ancestorToStopAt && ShouldUseTransformFromContainer(nullptr))
    {
      TransformationMatrix t;
      GetTransformFromContainer(LayoutSize(), t);
      geometryMap.PushView(this, ToLayoutSize(scrollPosition), &t);
    }
    else
    {
      geometryMap.PushView(this, ToLayoutSize(scrollPosition));
    }

    return nullptr;
  }

  void RenderView::MapAbsoluteToLocalPoint(EnumSet<MapCoordinatesMode> mode,
                                           TransformState &transformState) const noexcept
  {
    if (mode.contains(MapCoordinatesMode::UseTransforms) && ShouldUseTransformFromContainer(nullptr))
    {
      TransformationMatrix t;
      GetTransformFromContainer(LayoutSize(), t);
      transformState.ApplyTransform(t);
    }

    if (mode.contains(MapCoordinatesMode::IsFixed))
    {
      transformState.Move(ToLayoutSize(FrameView().ScrollPositionRespectingCustomFixedPosition()));
    }
  }

  void RenderView::BoundingRects(List<LayoutRect> &rects, const LayoutPoint &accumulatedOffset) const noexcept
  {
    // FIXME: It's weird that this gets is size from the layer.
    rects.emplace_back(accumulatedOffset, LayoutSize(Layer()->Size()));
  }

  void RenderView::AbsoluteQuads(List<QuadF> &quads, bool *wasFixed) const noexcept
  {
    if (wasFixed)
    {
      *wasFixed = false;
    }
    quads.emplace_back(RectF(PointF(), SizeF(Layer()->Size())));
  }

  Node *RenderView::NodeForHitTest() const noexcept
  {
    return GetDocument().DocumentElement().get();
  }

  void RenderView::UpdateHitTestResult(HitTestResult &result, const LayoutPoint &point) const noexcept
  {
    if (result.InnerNode())
    {
      return;
    }

    if (auto *node = NodeForHitTest())
    {
      result.SetInnerNode(node);
      if (!result.InnerNonSharedNode())
      {
        result.SetInnerNonSharedNode(node);
      }

      LayoutPoint adjustedPoint = point;
      OffsetForContents(adjustedPoint);

      result.SetLocalPoint(adjustedPoint);
    }
  }

  void RenderView::AddRendererWithPausedImageAnimations(RenderElement &renderer, CachedImage &image) noexcept
  {
    krys_debug_assert(!renderer.HasPausedImageAnimations()
                      || _renderersWithPausedImageAnimation.contains(&renderer));

    renderer.SetHasPausedImageAnimations(true);
    auto &images = _renderersWithPausedImageAnimation[&renderer];
    if (std::ranges::find(images, &image) == images.end())
    {
      images.push_back(&image);
    }
  }

  void RenderView::RemoveRendererWithPausedImageAnimations(RenderElement &renderer) noexcept
  {
    krys_debug_assert(renderer.HasPausedImageAnimations());
    krys_debug_assert(_renderersWithPausedImageAnimation.contains(&renderer));

    renderer.SetHasPausedImageAnimations(false);
    _renderersWithPausedImageAnimation.erase(&renderer);
  }

  void RenderView::RemoveRendererWithPausedImageAnimations(RenderElement &renderer,
                                                           CachedImage &image) noexcept
  {
    krys_debug_assert(renderer.HasPausedImageAnimations());

    auto it = _renderersWithPausedImageAnimation.find(&renderer);
    krys_debug_assert(it != _renderersWithPausedImageAnimation.end());

    auto &images = it->second;
    auto found = std::ranges::find(images, &image);
    if (found == images.end())
    {
      return;
    }

    if (images.size() == 1)
    {
      RemoveRendererWithPausedImageAnimations(renderer);
    }
    else
    {
      images.erase(found);
    }
  }

#pragma region Repaint

  bool RenderView::ShouldRepaint(const LayoutRect &rect) noexcept
  {
    return !rect.IsEmpty();
  }

  void RenderView::RepaintRootContents() noexcept
  {
    if (Layer()->IsComposited())
    {
      Layer()->SetBackingNeedsRepaint(GraphicsLayerShouldClipToLayer::DoNotClip);
      return;
    }

    // Always use layoutOverflowRect() to fix rdar://problem/27182267.
    // This should be cleaned up via webkit.org/b/159913 and webkit.org/b/159914.
    const auto *repaintContainer = ContainerForRepaint().Renderer;
    RepaintUsingContainer(repaintContainer, ComputeRectForRepaint(LayoutOverflowRect(), repaintContainer));
  }

  void RenderView::RepaintViewRectangle(const LayoutRect &repaintRect) noexcept
  {
    if (!ShouldRepaint(repaintRect))
    {
      return;
    }

    // FIXME: enclosingRect is needed as long as we integral snap ScrollView/FrameView/RenderWidget
    // size/position.
    auto enclosingRect = EnclosingRectI(repaintRect);
    auto viewRect = ViewRect();

    if (_accumulatedRepaintRegion)
    {
      AccumulateRepaintRect(enclosingRect, EnclosingRectI(viewRect));
    }
    else
    {
      FrameView().RepaintContentRectangle(enclosingRect);
    }
  }

  bool RenderView::AccumulateRepaintRect(RectI rect, RectI viewRect) noexcept
  {
    _accumulatedRepaintRegion->Unite(Region(rect));

    bool entireViewDirty = false;
    // Region will get slow if it gets too complex. Merge all rects so far to bounds if this happens.
    // FIXME: Maybe there should be a region type that does this automatically.
    constexpr uint32 maximumRepaintRegionGridSize = 16 * 16;
    if (_accumulatedRepaintRegion->GridSize() > maximumRepaintRegionGridSize)
    {
      auto dirtyBounds = _accumulatedRepaintRegion->Bounds();
      auto dirtyArea = static_cast<uint64>(dirtyBounds.Width()) * static_cast<uint64>(dirtyBounds.Height());
      auto viewArea = static_cast<uint64>(viewRect.Width()) * static_cast<uint64>(viewRect.Height());
      constexpr auto dirtyEntireViewThreshold = 0.75; // Derived empirically.
      if (static_cast<double>(dirtyArea) >= static_cast<double>(viewArea) * dirtyEntireViewThreshold)
      {
        dirtyBounds = viewRect;
        entireViewDirty = true;
      }

      _accumulatedRepaintRegion = CreateUnique<Region>(dirtyBounds);
    }
    else
    {
      entireViewDirty = rect.Contains(viewRect);
    }

    return entireViewDirty;
  }

  void RenderView::FlushAccumulatedRepaintRegion() const noexcept
  {
    krys_debug_assert(_accumulatedRepaintRegion);
    auto repaintRects = _accumulatedRepaintRegion->Rects();
    for (const auto &rect : repaintRects)
    {
      FrameView().RepaintContentRectangle(rect);
    }
    _accumulatedRepaintRegion = nullptr;
  }

  void RenderView::RepaintViewAndCompositedLayers() noexcept
  {
    RepaintRootContents();

    RenderLayerCompositor &compositor = Compositor();
    if (compositor.UsesCompositing())
    {
      compositor.RepaintCompositedLayers();
    }
  }

  bool RenderView::RootBackgroundIsEntirelyFixed() const noexcept
  {
    if (auto *rootBackgroundRenderer = RendererForRootBackground())
    {
      return css::HasEntirelyFixedBackground(rootBackgroundRenderer->Style().BackgroundLayers());
    }
    return false;
  }

  bool RenderView::UsesCompositing() const noexcept
  {
    return _compositor && _compositor->UsesCompositing();
  }

  RenderLayerCompositor &RenderView::Compositor() noexcept
  {
    if (!_compositor)
    {
      _compositor = CreateUnique<RenderLayerCompositor>(*this);
    }

    return *_compositor;
  }

  void RenderView::SetIsInWindow(bool isInWindow) noexcept
  {
    if (_compositor)
    {
      _compositor->SetIsInWindow(isInWindow);
    }
  }

  LayoutRect RenderView::ViewRect() const noexcept
  {
    if (ShouldUsePrintingLayout())
    {
      return LayoutRect(LayoutPoint(), Size());
    }
    return LayoutRect(FrameView().VisibleContentRect());
  }

  auto RenderView::ComputeVisibleRectsInContainer(const RepaintRects &rects,
                                                  KRYS_MAYBE_UNUSED const RenderLayerModelObject *container,
                                                  VisibleRectContext context) const noexcept
    -> Maybe<RepaintRects>
  {
    // If a container was specified, and was not nullptr or the RenderView,
    // then we should have found it by now.
    krys_debug_assert(!container || container == this);

    auto adjustedRects = rects;
    if (GetWritingMode().IsBlockFlipped())
    {
      // We have to flip by hand since the view's logical height has not been determined.  We
      // can use the viewport width and height.
      adjustedRects.FlipForWritingMode(LayoutSize(ViewWidth(), ViewHeight()),
                                       GetWritingMode().IsHorizontal());
    }

    if (context.HasPositionFixedDescendant)
    {
      adjustedRects.MoveBy(FrameView().ScrollPositionRespectingCustomFixedPosition());
    }

    // Apply our transform if we have one (because of full page zooming).
    if (!container && HasLayer() && Layer()->Transform())
    {
      adjustedRects.Transform(*Layer()->Transform(), GetDocument().DeviceScaleFactor());
    }

    return adjustedRects;
  }

  RenderView::RepaintRegionAccumulator::RepaintRegionAccumulator(RenderView *view) noexcept
  {
    if (!view)
    {
      return;
    }

    _wasAccumulatingRepaintRegion = !!view->_accumulatedRepaintRegion;
    if (!_wasAccumulatingRepaintRegion)
    {
      view->_accumulatedRepaintRegion = CreateUnique<Region>();
    }
    _view = CreateWeakPtr(view);
  }

  RenderView::RepaintRegionAccumulator::~RepaintRegionAccumulator() noexcept
  {
    if (_wasAccumulatingRepaintRegion)
    {
      return;
    }
    if (!_view)
    {
      return;
    }
    _view->FlushAccumulatedRepaintRegion();
  }

#pragma endregion

  void RenderView::ResumePausedImageAnimationsIfNeeded(const RectI &visibleRect) noexcept
  {
    List<Pair<RenderElement *, CachedImage *>> toRemove;
    for (auto &[renderer, images] : _renderersWithPausedImageAnimation)
    {
      for (auto *image : images)
      {
        if (renderer->RepaintForPausedImageAnimationsIfNeeded(visibleRect, *image))
        {
          toRemove.emplace_back(renderer, image);
        }
      }
    }
    for (auto &[renderer, image] : toRemove)
    {
      RemoveRendererWithPausedImageAnimations(*renderer, *image);
    }
  }
}
