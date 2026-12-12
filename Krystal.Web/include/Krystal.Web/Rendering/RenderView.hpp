/*
 * Copyright (C) 1999 Lars Knoll (knoll@kde.org)
 * Copyright (C) 2006-2025 Apple Inc. All rights reserved.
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
 *
 */

#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/HashMap.hpp"
#include "Krystal.Core/Containers/HashSet.hpp"
#include "Krystal.Core/Macros.hpp"
#include "Krystal.Core/Memory/UniquePtr.hpp"
#include "Krystal.Core/Memory/WeakPtr.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Core/TypeCast.hpp"
#include "Krystal.Maths/Geometry/Size.hpp"
#include "Krystal.Web/Rendering/RenderBlockFlow.hpp"
#include "Krystal.Web/Rendering/Selection/RenderSelection.hpp"

namespace krys::web::layout
{
  class InitialContainingBlock;
  class LayoutState;
}

namespace krys::web
{
  class CachedImage;
  class FrameView;
  class RenderCounter;

  class RenderLayerCompositor;

  /// @brief Counters whose text needs updating, keyed by address; the weak pointer tells whether the counter
  /// is still alive.
  using RenderCounterSet = HashMap<const RenderCounter *, WeakPtr<RenderCounter>>;

  /// @brief The root of a document's render tree, shown in the document's view.
  class RenderView final : public RenderBlockFlow
  {
    KRYS_NON_COPY_MOVABLE(RenderView);
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(RenderView);

  private:
    web::FrameView &_frameView;
    // Note that currently RenderView::layoutBox(), if it exists, is a child of _initialContainingBlock.
    const UniquePtr<layout::InitialContainingBlock> _initialContainingBlock;
    const UniquePtr<layout::LayoutState> _layoutState;
    uint64 _rendererCount {1};
    bool _hasQuotesNeedingUpdate {false};
    RenderCounterSet _countersNeedingUpdate;
    // Keyed by address: a box unregisters itself when it's destroyed or stops being a query container.
    HashSet<const RenderBox *> _containerQueryBoxes;
    HashSet<const RenderBox *> _boxesWithScrollSnapPositions;
    // Keyed by address: a renderer unregisters itself when it's destroyed or stops being an anchor.
    HashSet<const RenderBoxModelObject *> _anchors;
    // Keyed by address: a box unregisters itself when it's destroyed or stops having position-try fallbacks.
    HashSet<const RenderBox *> _positionTryBoxes;
    // Renderers remove themselves when they're destroyed or stop being an image's client.
    HashMap<RenderElement *, List<CachedImage *>> _renderersWithPausedImageAnimation;
    mutable UniquePtr<Region> _accumulatedRepaintRegion;
    UniquePtr<RenderLayerCompositor> _compositor;
    RenderSelection _selection;

  public:
    RenderView(Document &document, css::ComputedStyle &&style) noexcept;

    ~RenderView() noexcept override;

    KRYS_NODISCARD utf8_stringview RenderName() const noexcept override
    {
      return u8"RenderView";
    }

    KRYS_NODISCARD bool IsChildAllowed(const RenderObject &child,
                                       const css::ComputedStyle &) const noexcept override;

    KRYS_NODISCARD float ZoomFactor() const noexcept;

    void UpdateHitTestResult(HitTestResult &result, const LayoutPoint &point) const noexcept override;

    /// @brief The root element.
    KRYS_NODISCARD Node *NodeForHitTest() const noexcept override;

    KRYS_NODISCARD web::FrameView &FrameView() const noexcept
    {
      return _frameView;
    }

    KRYS_NODISCARD RenderSelection &Selection() noexcept
    {
      return _selection;
    }

    KRYS_NODISCARD const RenderSelection &Selection() const noexcept
    {
      return _selection;
    }

    KRYS_NODISCARD RenderLayerCompositor &Compositor() noexcept;

    KRYS_NODISCARD bool RootBackgroundIsEntirelyFixed() const noexcept;

    KRYS_NODISCARD bool UsesCompositing() const noexcept;

    void SetIsInWindow(bool isInWindow) noexcept;

    KRYS_NODISCARD layout::InitialContainingBlock &GetInitialContainingBlock() noexcept
    {
      return *_initialContainingBlock;
    }

    KRYS_NODISCARD const layout::InitialContainingBlock &GetInitialContainingBlock() const noexcept
    {
      return *_initialContainingBlock;
    }

    KRYS_NODISCARD layout::LayoutState &GetLayoutState() noexcept
    {
      return *_layoutState;
    }

    void UpdateQuirksMode() noexcept;

    KRYS_NODISCARD uint64 RendererCount() const noexcept
    {
      return _rendererCount;
    }

    void DidCreateRenderer() noexcept
    {
      ++_rendererCount;
    }

    void WillDestroyRenderer() noexcept
    {
      --_rendererCount;
    }

    void Layout() noexcept override;

#pragma region Painting

    void Paint(PaintInfo &, const LayoutPoint &) noexcept override;

    void PaintBoxDecorations(PaintInfo &, const LayoutPoint &) noexcept override;

    /// @brief The renderer whose background paints the canvas: the root element's, or the body's when the
    /// root has none (in HTML).
    KRYS_NODISCARD RenderElement *RendererForRootBackground() const noexcept;

    /// @brief The rect the root background is painted over.
    KRYS_NODISCARD LayoutRect BackgroundRect() const noexcept;

    KRYS_NODISCARD LayoutRect UnextendedBackgroundRect() const noexcept;

    KRYS_NODISCARD RectI UnscaledDocumentRect() const noexcept;

    /// @brief The document's rect, transformed by the view's transform if it has one.
    KRYS_NODISCARD RectI DocumentRect() const noexcept;

    /// @brief Whether the view fills with the base background colour first.
    KRYS_NODISCARD bool ShouldPaintBaseBackground() const noexcept;

    KRYS_NODISCARD bool RootElementShouldPaintBaseBackground() const noexcept;

#pragma endregion

    KRYS_NODISCARD bool RequiresLayer() const noexcept override
    {
      return true;
    }

    KRYS_NODISCARD LogicalExtentComputedValues
      ComputeLogicalHeight(LayoutUnit logicalHeight, LayoutUnit logicalTop) const noexcept override;

    void UpdateLogicalWidth() noexcept override;

    KRYS_NODISCARD LayoutUnit
      AvailableLogicalHeight(AvailableLogicalHeightType heightType) const noexcept override;

    // The same as the FrameView's layoutHeight/layoutWidth but with null check guards.
    KRYS_NODISCARD int32 ViewHeight() const noexcept;

    KRYS_NODISCARD int32 ViewWidth() const noexcept;

    KRYS_NODISCARD int32 ViewLogicalWidth() const noexcept;

    KRYS_NODISCARD int32 ViewLogicalHeight() const noexcept;

    KRYS_NODISCARD LayoutUnit PageOrViewLogicalHeight() const noexcept;

    KRYS_NODISCARD LayoutUnit ClientLogicalWidthForFixedPosition() const noexcept;

    KRYS_NODISCARD LayoutUnit ClientLogicalHeightForFixedPosition() const noexcept;

    KRYS_NODISCARD static bool ShouldUsePrintingLayout() noexcept
    {
      return false;
    }

    KRYS_NODISCARD bool HasQuotesNeedingUpdate() const noexcept
    {
      return _hasQuotesNeedingUpdate;
    }

    void SetHasQuotesNeedingUpdate(bool b) noexcept
    {
      _hasQuotesNeedingUpdate = b;
    }

    void AddCounterNeedingUpdate(RenderCounter &renderer) noexcept;

    KRYS_NODISCARD RenderCounterSet TakeCountersNeedingUpdate() noexcept;

    /// @brief The sizes the viewport units are percentages of (FrameView::SizeForCSSDefaultViewportUnits).
    KRYS_NODISCARD SizeF
      SizeForCSSSmallViewportUnits(const css::ComputedStyle *rootStyle = nullptr) const noexcept;

    KRYS_NODISCARD SizeF
      SizeForCSSLargeViewportUnits(const css::ComputedStyle *rootStyle = nullptr) const noexcept;

    KRYS_NODISCARD SizeF
      SizeForCSSDynamicViewportUnits(const css::ComputedStyle *rootStyle = nullptr) const noexcept;

    KRYS_NODISCARD SizeF
      SizeForCSSDefaultViewportUnits(const css::ComputedStyle *rootStyle = nullptr) const noexcept;

    void RegisterBoxWithScrollSnapPositions(const RenderBox &box) noexcept
    {
      _boxesWithScrollSnapPositions.insert(&box);
    }

    void UnregisterBoxWithScrollSnapPositions(const RenderBox &box) noexcept
    {
      _boxesWithScrollSnapPositions.erase(&box);
    }

    KRYS_NODISCARD const HashSet<const RenderBox *> &BoxesWithScrollSnapPositions() const noexcept
    {
      return _boxesWithScrollSnapPositions;
    }

    void RegisterContainerQueryBox(const RenderBox &box) noexcept
    {
      _containerQueryBoxes.insert(&box);
    }

    void UnregisterContainerQueryBox(const RenderBox &box) noexcept
    {
      _containerQueryBoxes.erase(&box);
    }

    /// @brief The boxes of the query containers.
    KRYS_NODISCARD const HashSet<const RenderBox *> &ContainerQueryBoxes() const noexcept
    {
      return _containerQueryBoxes;
    }

    void RegisterAnchor(const RenderBoxModelObject &renderer) noexcept
    {
      _anchors.insert(&renderer);
    }

    void UnregisterAnchor(const RenderBoxModelObject &renderer) noexcept
    {
      _anchors.erase(&renderer);
    }

    /// @brief The renderers that are anchors: they have an anchor name or are an implicit anchor.
    KRYS_NODISCARD const HashSet<const RenderBoxModelObject *> &Anchors() const noexcept
    {
      return _anchors;
    }

    void RegisterPositionTryBox(const RenderBox &box) noexcept
    {
      _positionTryBoxes.insert(&box);
    }

    void UnregisterPositionTryBox(const RenderBox &box) noexcept;

    /// @brief The out-of-flow boxes with position-try fallbacks.
    KRYS_NODISCARD const HashSet<const RenderBox *> &PositionTryBoxes() const noexcept
    {
      return _positionTryBoxes;
    }

    void MapLocalToContainer(const RenderLayerModelObject *ancestorContainer, TransformState &transformState,
                             EnumSet<MapCoordinatesMode> mode, bool *wasFixed) const noexcept override;

    void MapAbsoluteToLocalPoint(EnumSet<MapCoordinatesMode> mode,
                                 TransformState &transformState) const noexcept override;

    const RenderElement *PushMappingToContainer(const RenderLayerModelObject *ancestorToStopAt,
                                                RenderGeometryMap &geometryMap) const noexcept override;

    void BoundingRects(List<LayoutRect> &rects, const LayoutPoint &accumulatedOffset) const noexcept override;

    void AbsoluteQuads(List<QuadF> &quads, bool *wasFixed = nullptr) const noexcept override;

#pragma region Repaint

    KRYS_NODISCARD Maybe<RepaintRects>
      ComputeVisibleRectsInContainer(const RepaintRects &rects, const RenderLayerModelObject *container,
                                     VisibleRectContext context) const noexcept override;

    /// @brief Repaints the whole of the view's contents (its layout overflow).
    void RepaintRootContents() noexcept;

    /// @brief Repaints @p repaintRect, in the view's (the contents') coordinates.
    void RepaintViewRectangle(const LayoutRect &repaintRect) noexcept;

    void RepaintViewAndCompositedLayers() noexcept;

    /// @brief The part of the contents the view shows.
    KRYS_NODISCARD LayoutRect ViewRect() const noexcept;

    /// @brief While one exists, repaints in the view are united into a region, and the frame view is told of
    /// it all at once when the outermost goes away.
    class RepaintRegionAccumulator
    {
      KRYS_NON_COPY_MOVABLE(RepaintRegionAccumulator);

    private:
      bool _wasAccumulatingRepaintRegion {false};
      WeakPtr<RenderView> _view;

    public:
      explicit RepaintRegionAccumulator(RenderView *view) noexcept;

      ~RepaintRegionAccumulator() noexcept;
    };

  private:
    KRYS_NODISCARD static bool ShouldRepaint(const LayoutRect &rect) noexcept;

    /// @return Whether the whole view is now dirty.
    bool AccumulateRepaintRect(RectI rect, RectI viewRect) noexcept;

    void FlushAccumulatedRepaintRegion() const noexcept;

  public:
#pragma endregion

    /// @brief Resumes the paused image animations of the renderers now visible in @p visibleRect.
    void ResumePausedImageAnimationsIfNeeded(const RectI &visibleRect) noexcept;

    void AddRendererWithPausedImageAnimations(RenderElement &renderer, CachedImage &image) noexcept;

    void RemoveRendererWithPausedImageAnimations(RenderElement &renderer) noexcept;

    void RemoveRendererWithPausedImageAnimations(RenderElement &renderer, CachedImage &image) noexcept;

  private:
    void UpdateInitialContainingBlockSize() noexcept;
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::RenderView)
  KRYS_NODISCARD static bool IsType(const krys::web::RenderObject &renderer) noexcept
  {
    return renderer.IsRenderView();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END()
