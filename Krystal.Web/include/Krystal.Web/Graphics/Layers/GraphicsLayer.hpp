/*
 * Copyright (C) 2009-2023 Apple Inc. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. ``AS IS'' AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL APPLE INC. OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Colour/Colour.hpp"
#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Memory/CanMakeWeakPtr.hpp"
#include "Krystal.Core/Memory/RefCounted.hpp"
#include "Krystal.Core/Memory/UniquePtr.hpp"
#include "Krystal.Core/Strings/String.hpp"
#include "Krystal.Core/Time/MonotonicTime.hpp"
#include "Krystal.Core/TypeCast.hpp"
#include "Krystal.Core/Types/Func.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Maths/Geometry/Point.hpp"
#include "Krystal.Maths/Geometry/Point3.hpp"
#include "Krystal.Maths/Geometry/RoundedRect.hpp"
#include "Krystal.Maths/Geometry/Size.hpp"
#include "Krystal.Maths/Geometry/TransformationMatrix.hpp"
#include "Krystal.Paint/FilterFunction.hpp"
#include "Krystal.Paint/WindRule.hpp"
#include "Krystal.Web/Graphics/GraphicsTypes.hpp"
#include "Krystal.Web/Graphics/Layers/GraphicsLayerClient.hpp"
#include "Krystal.Web/Graphics/Layers/GraphicsLayerEnums.hpp"
#include "Krystal.Web/Graphics/Path.hpp"
#include "Krystal.Web/Platform/Scrolling/ScrollTypes.hpp"

namespace krys
{
  class TextStream;
}

namespace krys::web
{
  class GraphicsContext;
  struct GraphicsLayerAnimation;
  class GraphicsLayerContentsDisplayDelegate;
  class GraphicsLayerFactory;
  class GraphicsLayerKeyframeValueList;
  class Image;
  class ImageBuffer;

  KRYS_NODISCARD utf8_stringview AnimatedPropertyIDAsString(AnimatedProperty property) noexcept;

  /// @brief An abstraction for a rendering surface with backing store, which may have associated
  /// transformation and animations.
  // FIXME: Event regions (EventRegion), once there's touch and interaction region tracking; asynchronous
  // contents display delegates and video gravity, once there are videos;
  // threaded animations (AcceleratedEffectStack), with threaded
  // compositing.
  class GraphicsLayer : public RefCounted<GraphicsLayer>, public CanMakeWeakPtr<GraphicsLayer>
  {
  public:
    // Enums from GraphicsLayerEnums.hpp:
    using Type = GraphicsLayerType;
    using ShouldSetNeedsDisplay = GraphicsLayerShouldSetNeedsDisplay;
    using ShouldClipToLayer = GraphicsLayerShouldClipToLayer;
    using ScalingFilter = GraphicsLayerScalingFilter;
    using ContentsLayerPurpose = GraphicsLayerContentsLayerPurpose;

  protected:
    GraphicsLayerClient *_client; // Always non-null.
    utf8_string _name;

    // Offset from the owning renderer
    SizeF _offsetFromRenderer;

    // Scroll offset of the content layer inside its scrolling parent layer.
    ScrollOffset _scrollOffset;

    // Position is relative to the parent GraphicsLayer
    PointF _position;

    Point3F _anchorPoint {0.5f, 0.5f, 0};
    SizeF _size;
    PointF _boundsOrigin;

    UniquePtr<TransformationMatrix> _transform;
    UniquePtr<TransformationMatrix> _childrenTransform;

    Colour _backgroundColor;
    float _opacity {1};

    List<krys::FilterFunction> _filters;
    List<krys::FilterFunction> _backdropFilters;

    BlendMode _blendMode {BlendMode::Normal};

    const Type _type;

    EnumSet<GraphicsLayerPaintingPhase> _paintingPhase {GraphicsLayerPaintingPhase::Foreground,
                                                        GraphicsLayerPaintingPhase::Background};

    bool _beingDestroyed : 1 {false};
    bool _contentsOpaque : 1 {false};
    bool _preserves3D : 1;
    bool _backfaceVisibility : 1 {true};
    bool _masksToBounds : 1 {false};
    bool _drawsContent : 1 {false};
    bool _contentsVisible : 1 {true};
    bool _contentsRectClipsDescendants : 1 {false};
    bool _usesDisplayListDrawing : 1 {false};
    bool _appliesDeviceScale : 1 {true};
    bool _showDebugBorder : 1 {false};
    bool _showRepaintCounter : 1 {false};
    bool _isMaskLayer : 1 {false};
    bool _isBackdropRoot : 1 {false};
    bool _canDetachBackingStore : 1 {true};

    int32 _repaintCount {0};

    List<Ref<GraphicsLayer>> _children;
    GraphicsLayer *_parent {nullptr};

    RefPtr<GraphicsLayer> _maskLayer; // Reference to mask layer.

    // A layer that replicates this layer. We only allow one, for now. The replica is not parented; this is
    // the primary reference to it.
    RefPtr<GraphicsLayer> _replicaLayer;
    GraphicsLayer *_replicatedLayer {nullptr}; // For a replica layer, a reference to the original layer.

    RectF _contentsRect;
    RoundedRect _contentsClippingRect;
    SizeF _contentsTilePhase;
    SizeF _contentsTileSize;
    ScalingFilter _contentsMinificationFilter {ScalingFilter::Linear};
    ScalingFilter _contentsMagnificationFilter {ScalingFilter::Linear};
    RoundedRect _backdropFiltersRect;
    Maybe<RectF> _animationExtent;

  public:
    /// @brief A layer from @p factory, which must be given: graphics layers are the host's.
    KRYS_NODISCARD static Ref<GraphicsLayer>
      Create(GraphicsLayerFactory *factory, GraphicsLayerClient &client, Type type = Type::Normal) noexcept;

    virtual ~GraphicsLayer() noexcept;

    // Unparent, clear the client, and clear the RefPtr.
    static void UnparentAndClear(RefPtr<GraphicsLayer> &layer) noexcept;

    // Clear the client, and clear the RefPtr, but leave parented.
    static void Clear(RefPtr<GraphicsLayer> &layer) noexcept;

    void ClearClient() noexcept;

    void SetClient(GraphicsLayerClient &client) noexcept;

    KRYS_NODISCARD Type GetType() const noexcept
    {
      return _type;
    }

    virtual void Initialize(Type) noexcept
    {
    }

    KRYS_NODISCARD GraphicsLayerClient &Client() const noexcept
    {
      return *_client;
    }

    // Layer name. Only used to identify layers in debug output
    KRYS_NODISCARD const utf8_string &Name() const noexcept
    {
      return _name;
    }

    virtual void SetName(const utf8_string &name) noexcept
    {
      _name = name;
    }

    KRYS_NODISCARD virtual utf8_string DebugName() const noexcept;

    KRYS_NODISCARD GraphicsLayer *Parent() const noexcept
    {
      return _parent;
    }

    void SetParent(GraphicsLayer *layer) noexcept; // Internal use only.

    // Returns true if the layer has the given layer as an ancestor (excluding self).
    KRYS_NODISCARD bool HasAncestor(GraphicsLayer *ancestor) const noexcept;

    KRYS_NODISCARD const List<Ref<GraphicsLayer>> &Children() const noexcept
    {
      return _children;
    }

    KRYS_NODISCARD List<Ref<GraphicsLayer>> &Children() noexcept
    {
      return _children;
    }

    // Returns true if the child list changed.
    virtual bool SetChildren(List<Ref<GraphicsLayer>> newChildren) noexcept;

    // Add child layers. If the child is already parented, it will be removed from its old parent.
    virtual void AddChild(Ref<GraphicsLayer> &&childLayer) noexcept;

    virtual void AddChildAtIndex(Ref<GraphicsLayer> &&childLayer, int32 index) noexcept;

    virtual void AddChildAbove(Ref<GraphicsLayer> &&childLayer, GraphicsLayer *sibling) noexcept;

    virtual void AddChildBelow(Ref<GraphicsLayer> &&childLayer, GraphicsLayer *sibling) noexcept;

    virtual bool ReplaceChild(GraphicsLayer *oldChild, Ref<GraphicsLayer> &&newChild) noexcept;

    void RemoveAllChildren() noexcept;

    void RemoveFromParent() noexcept;

    // The parent() of a maskLayer is set to the layer being masked.
    KRYS_NODISCARD GraphicsLayer *MaskLayer() const noexcept
    {
      return _maskLayer.get();
    }

    virtual void SetMaskLayer(RefPtr<GraphicsLayer> &&layer) noexcept;

    void SetIsMaskLayer(bool isMask) noexcept
    {
      _isMaskLayer = isMask;
    }

    KRYS_NODISCARD bool IsMaskLayer() const noexcept
    {
      return _isMaskLayer;
    }

    virtual void SetIsBackdropRoot(bool isBackdropRoot) noexcept
    {
      _isBackdropRoot = isBackdropRoot;
    }

    KRYS_NODISCARD bool IsBackdropRoot() const noexcept
    {
      return _isBackdropRoot;
    }

    // The given layer will replicate this layer and its children; the replica renders behind this layer.
    virtual void SetReplicatedByLayer(RefPtr<GraphicsLayer> &&layer) noexcept;

    // Whether this layer is being replicated by another layer.
    KRYS_NODISCARD bool IsReplicated() const noexcept
    {
      return _replicaLayer != nullptr;
    }

    // The layer that replicates this layer (if any).
    KRYS_NODISCARD GraphicsLayer *ReplicaLayer() const noexcept
    {
      return _replicaLayer.get();
    }

    // Offset is origin of the renderer minus origin of the graphics layer.
    KRYS_NODISCARD SizeF OffsetFromRenderer() const noexcept
    {
      return _offsetFromRenderer;
    }

    void SetOffsetFromRenderer(
      const SizeF &offset, ShouldSetNeedsDisplay shouldSetNeedsDisplay = ShouldSetNeedsDisplay::Set) noexcept;

    // Scroll offset of the content layer inside its scrolling parent layer.
    KRYS_NODISCARD ScrollOffset GetScrollOffset() const noexcept
    {
      return _scrollOffset;
    }

    void SetScrollOffset(const ScrollOffset &offset,
                         ShouldSetNeedsDisplay shouldSetNeedsDisplay = ShouldSetNeedsDisplay::Set) noexcept;

    // The position of the layer (the location of its top-left corner in its parent)
    KRYS_NODISCARD const PointF &Position() const noexcept
    {
      return _position;
    }

    virtual void SetPosition(const PointF &p) noexcept
    {
      _position = p;
    }

    // Anchor point: (0, 0) is top left, (1, 1) is bottom right. The anchor point affects the origin of the
    // transforms.
    KRYS_NODISCARD const Point3F &AnchorPoint() const noexcept
    {
      return _anchorPoint;
    }

    virtual void SetAnchorPoint(const Point3F &p) noexcept
    {
      _anchorPoint = p;
    }

    // The size of the layer.
    KRYS_NODISCARD const SizeF &Size() const noexcept
    {
      return _size;
    }

    virtual void SetSize(const SizeF &size) noexcept;

    // The boundOrigin affects the offset at which content is rendered, and sublayers are positioned.
    KRYS_NODISCARD const PointF &BoundsOrigin() const noexcept
    {
      return _boundsOrigin;
    }

    virtual void SetBoundsOrigin(const PointF &origin) noexcept
    {
      _boundsOrigin = origin;
    }

    KRYS_NODISCARD const TransformationMatrix &Transform() const noexcept;

    virtual void SetTransform(const TransformationMatrix &matrix) noexcept;

    KRYS_NODISCARD const TransformationMatrix &ChildrenTransform() const noexcept;

    virtual void SetChildrenTransform(const TransformationMatrix &matrix) noexcept;

    KRYS_NODISCARD bool Preserves3D() const noexcept
    {
      return _preserves3D;
    }

    virtual void SetPreserves3D(bool b) noexcept;

    KRYS_NODISCARD bool MasksToBounds() const noexcept
    {
      return _masksToBounds;
    }

    virtual void SetMasksToBounds(bool b) noexcept;

    KRYS_NODISCARD bool DrawsContent() const noexcept
    {
      return _drawsContent;
    }

    virtual void SetDrawsContent(bool b) noexcept;

    KRYS_NODISCARD bool ContentsAreVisible() const noexcept
    {
      return _contentsVisible;
    }

    virtual void SetContentsVisible(bool b) noexcept
    {
      _contentsVisible = b;
    }

    KRYS_NODISCARD bool UsesDisplayListDrawing() const noexcept
    {
      return _usesDisplayListDrawing;
    }

    virtual void SetUsesDisplayListDrawing(bool b) noexcept
    {
      _usesDisplayListDrawing = b;
    }

    KRYS_NODISCARD bool NeedsBackdrop() const noexcept;

    // The color used to paint the layer background. Pass an invalid color to remove it. Note that this covers
    // the entire layer. Use setContentsToSolidColor() if the color should only cover the contentsRect.
    KRYS_NODISCARD const Colour &BackgroundColor() const noexcept
    {
      return _backgroundColor;
    }

    virtual void SetBackgroundColor(const Colour &color) noexcept;

    // opaque means that we know the layer contents have no alpha
    KRYS_NODISCARD bool ContentsOpaque() const noexcept
    {
      return _contentsOpaque;
    }

    virtual void SetContentsOpaque(bool b) noexcept
    {
      _contentsOpaque = b;
    }

    KRYS_NODISCARD bool BackfaceVisibility() const noexcept
    {
      return _backfaceVisibility;
    }

    virtual void SetBackfaceVisibility(bool b) noexcept
    {
      _backfaceVisibility = b;
    }

    KRYS_NODISCARD float Opacity() const noexcept
    {
      return _opacity;
    }

    virtual void SetOpacity(float opacity) noexcept;

    KRYS_NODISCARD const List<krys::FilterFunction> &Filters() const noexcept
    {
      return _filters;
    }

    // Returns true if filter can be rendered by the compositor.
    virtual bool SetFilters(List<krys::FilterFunction> filters) noexcept;

    KRYS_NODISCARD const List<krys::FilterFunction> &BackdropFilters() const noexcept
    {
      return _backdropFilters;
    }

    virtual bool SetBackdropFilters(List<krys::FilterFunction> filters) noexcept
    {
      _backdropFilters = krys::move(filters);
      return true;
    }

    virtual void SetBackdropFiltersRect(const RoundedRect &backdropFiltersRect) noexcept
    {
      _backdropFiltersRect = backdropFiltersRect;
    }

    KRYS_NODISCARD const RoundedRect &BackdropFiltersRect() const noexcept
    {
      return _backdropFiltersRect;
    }

    KRYS_NODISCARD BlendMode GetBlendMode() const noexcept
    {
      return _blendMode;
    }

    virtual void SetBlendMode(BlendMode blendMode) noexcept
    {
      _blendMode = blendMode;
    }

    // Some GraphicsLayers paint only the foreground or the background content
    KRYS_NODISCARD EnumSet<GraphicsLayerPaintingPhase> PaintingPhase() const noexcept
    {
      return _paintingPhase;
    }

    void SetPaintingPhase(EnumSet<GraphicsLayerPaintingPhase> phase) noexcept;

    virtual void SetNeedsDisplay() noexcept = 0;

    // mark the given rect (in layer coords) as needing dispay. Never goes deep.
    virtual void SetNeedsDisplayInRect(const RectF &rect,
                                       ShouldClipToLayer shouldClip = ShouldClipToLayer::Clip) noexcept = 0;

    virtual void SetContentsNeedsDisplay() noexcept
    {
    }

    virtual void SetContentsNeedsDisplayInRect(const RectF &) noexcept
    {
      SetContentsNeedsDisplay();
    }

    // The tile phase is relative to the GraphicsLayer bounds.
    virtual void SetContentsTilePhase(const SizeF &p) noexcept
    {
      _contentsTilePhase = p;
    }

    KRYS_NODISCARD SizeF ContentsTilePhase() const noexcept
    {
      return _contentsTilePhase;
    }

    virtual void SetContentsTileSize(const SizeF &s) noexcept
    {
      _contentsTileSize = s;
    }

    KRYS_NODISCARD SizeF ContentsTileSize() const noexcept
    {
      return _contentsTileSize;
    }

    KRYS_NODISCARD bool HasContentsTiling() const noexcept
    {
      return !_contentsTileSize.IsEmpty();
    }

    // Set that the position/size of the contents (image or video).
    KRYS_NODISCARD RectF ContentsRect() const noexcept
    {
      return _contentsRect;
    }

    virtual void SetContentsRect(const RectF &r) noexcept
    {
      _contentsRect = r;
    }

    // Set a rounded rect that will be used to clip the layer contents.
    KRYS_NODISCARD RoundedRect ContentsClippingRect() const noexcept
    {
      return _contentsClippingRect;
    }

    virtual void SetContentsClippingRect(const RoundedRect &roundedRect) noexcept
    {
      _contentsClippingRect = roundedRect;
    }

    // If true, contentsClippingRect is used to clip child GraphicsLayers.
    KRYS_NODISCARD bool ContentsRectClipsDescendants() const noexcept
    {
      return _contentsRectClipsDescendants;
    }

    virtual void SetContentsRectClipsDescendants(bool b) noexcept
    {
      _contentsRectClipsDescendants = b;
    }

    // Transitions are identified by a special animation name that cannot clash with a keyframe identifier.
    KRYS_NODISCARD static utf8_string AnimationNameForTransition(AnimatedProperty property) noexcept;

    // Return true if the animation is handled by the compositing system.
    virtual bool AddAnimation(const GraphicsLayerKeyframeValueList &, const GraphicsLayerAnimation &,
                              const utf8_string & /*animationName*/, double /*timeOffset*/) noexcept
    {
      return false;
    }

    virtual void PauseAnimation(const utf8_string & /*animationName*/, double /*timeOffset*/) noexcept
    {
    }

    virtual void RemoveAnimation(const utf8_string & /*animationName*/, Maybe<AnimatedProperty>) noexcept
    {
    }

    virtual void TransformRelatedPropertyDidChange() noexcept
    {
    }

    virtual void SuspendAnimations(MonotonicTime::duration) noexcept;

    virtual void ResumeAnimations() noexcept;

    // Layer contents
    virtual void SetContentsToImage(Image *) noexcept
    {
    }

    KRYS_NODISCARD virtual bool ShouldDirectlyCompositeImage(Image *) const noexcept
    {
      return true;
    }

    // Pass an invalid color to remove the contents layer.
    virtual void SetContentsToSolidColor(const Colour &) noexcept
    {
    }

    /// @brief Shows what @p delegate displays as the layer's contents, or removes them if it's null.
    // NOLINTNEXTLINE(cppcoreguidelines-rvalue-reference-param-not-moved): overrides take it.
    virtual void SetContentsDisplayDelegate(RefPtr<GraphicsLayerContentsDisplayDelegate> &&,
                                            ContentsLayerPurpose) noexcept
    {
    }

    KRYS_NODISCARD virtual bool UsesContentsLayer() const noexcept
    {
      return false;
    }

    // Callback from the underlying graphics system to draw layer contents.
    void
      PaintGraphicsLayerContents(GraphicsContext &context, const RectF &clip,
                                 EnumSet<GraphicsLayerPaintBehavior> layerPaintBehavior = {}) const noexcept;

    virtual void SetContentsMinificationFilter(ScalingFilter filter) noexcept
    {
      _contentsMinificationFilter = filter;
    }

    KRYS_NODISCARD ScalingFilter ContentsMinificationFilter() const noexcept
    {
      return _contentsMinificationFilter;
    }

    virtual void SetContentsMagnificationFilter(ScalingFilter filter) noexcept
    {
      _contentsMagnificationFilter = filter;
    }

    KRYS_NODISCARD ScalingFilter ContentsMagnificationFilter() const noexcept
    {
      return _contentsMagnificationFilter;
    }

    void DumpLayer(TextStream &ts, EnumSet<LayerTreeAsTextOptions> options = {}) const noexcept;

    virtual void SetShowDebugBorder(bool show) noexcept
    {
      _showDebugBorder = show;
    }

    KRYS_NODISCARD bool IsShowingDebugBorder() const noexcept
    {
      return _showDebugBorder;
    }

    virtual void SetShowRepaintCounter(bool show) noexcept
    {
      _showRepaintCounter = show;
    }

    KRYS_NODISCARD bool IsShowingRepaintCounter() const noexcept
    {
      return _showRepaintCounter;
    }

    // FIXME: this is really a paint count.
    KRYS_NODISCARD int32 RepaintCount() const noexcept
    {
      return _repaintCount;
    }

    int32 IncrementRepaintCount() noexcept
    {
      return ++_repaintCount;
    }

    virtual void SetDebugBorder(const Colour &, float /*borderWidth*/) noexcept
    {
    }

    void SetAppliesDeviceScale(bool appliesScale = true) noexcept
    {
      _appliesDeviceScale = appliesScale;
    }

    KRYS_NODISCARD bool AppliesDeviceScale() const noexcept
    {
      return _appliesDeviceScale;
    }

    KRYS_NODISCARD float PageScaleFactor() const noexcept
    {
      return Client().PageScaleFactor();
    }

    KRYS_NODISCARD float DeviceScaleFactor() const noexcept
    {
      return AppliesDeviceScale() ? Client().DeviceScaleFactor() : 1.f;
    }

    // Whether this layer can throw away backing store to save memory. False for layers that can be revealed
    // by async scrolling.
    virtual void SetAllowsBackingStoreDetaching(bool) noexcept
    {
    }

    KRYS_NODISCARD virtual bool AllowsBackingStoreDetaching() const noexcept
    {
      return true;
    }

    virtual void DeviceOrPageScaleFactorChanged() noexcept
    {
    }

    void NoteDeviceOrPageScaleFactorChangedIncludingDescendants() noexcept;

    // Some compositing systems may do internal batching to synchronize compositing updates with updates drawn
    // into the window. These methods flush internal batched state on this layer and descendant layers, and
    // this layer only.
    virtual void FlushCompositingState(const RectF & /* clipRect */) noexcept
    {
    }

    virtual void FlushCompositingStateForThisLayerOnly() noexcept
    {
    }

    // If the exposed rect of this layer changes, returns true if this or descendant layers need a flush, for
    // example to allocate new tiles.
    KRYS_NODISCARD virtual bool VisibleRectChangeRequiresFlush(const RectF & /* clipRect */) const noexcept
    {
      return false;
    }

    KRYS_NODISCARD static RectF AdjustCoverageRectForMovement(const RectF &coverageRect,
                                                              const RectF &previousVisibleRect,
                                                              const RectF &currentVisibleRect) noexcept;

    // Return a string with a human readable form of the layer tree, If debug is true pointers for the layers
    // and timing data will be included in the returned string.
    KRYS_NODISCARD utf8_string LayerTreeAsText(EnumSet<LayerTreeAsTextOptions> options = {},
                                               uint32 baseIndent = 0) const noexcept;

    KRYS_NODISCARD virtual bool BackingStoreAttached() const noexcept
    {
      return true;
    }

    KRYS_NODISCARD virtual bool BackingStoreAttachedForTesting() const noexcept
    {
      return BackingStoreAttached();
    }

    void ResetTrackedRepaints() noexcept;

    void AddRepaintRect(const RectF &repaintRect) noexcept;

    KRYS_NODISCARD static bool SupportsContentsTiling() noexcept;

    void UpdateDebugIndicators() noexcept;

    KRYS_NODISCARD virtual bool IsGraphicsLayerTextureMapper() const noexcept
    {
      return false;
    }

    KRYS_NODISCARD const Maybe<RectF> &AnimationExtent() const noexcept
    {
      return _animationExtent;
    }

    void SetAnimationExtent(Maybe<RectF> animationExtent) noexcept
    {
      _animationExtent = animationExtent;
    }

    static void Traverse(GraphicsLayer &layer, const Func<void(GraphicsLayer &)> &traversalFunc) noexcept;

  protected:
    explicit GraphicsLayer(Type type, GraphicsLayerClient &layerClient) noexcept;

    // Should be called from derived class destructors. Should call willBeDestroyed() on super.
    void WillBeDestroyed() noexcept;

    KRYS_NODISCARD bool BeingDestroyed() const noexcept
    {
      return _beingDestroyed;
    }

    virtual void WillModifyChildren() noexcept
    {
    }

    // This method is used by platform GraphicsLayer classes to clear the filters when compositing is not done
    // in hardware. It is not virtual, so the caller needs to notifiy the change to the platform layer as
    // needed.
    void ClearFilters() noexcept
    {
      _filters = {};
    }

    void ClearBackdropFilters() noexcept
    {
      _backdropFilters = {};
    }

    /// @brief The index of the first keyframe of @p valueList, a list of filters, whose filter isn't empty,
    /// when the others' are empty or the same functions in the same order; -1 when not.
    KRYS_NODISCARD static int32
      ValidateFilterKeyframes(const GraphicsLayerKeyframeValueList &valueList) noexcept;

    KRYS_NODISCARD virtual bool ShouldRepaintOnSizeChange() const noexcept
    {
      return DrawsContent();
    }

    void RemoveFromParentInternal() noexcept;

    // The layer being replicated.
    KRYS_NODISCARD GraphicsLayer *ReplicatedLayer() const noexcept
    {
      return _replicatedLayer;
    }

    virtual void SetReplicatedLayer(GraphicsLayer *layer) noexcept
    {
      _replicatedLayer = layer;
    }

    void DumpProperties(TextStream &ts, EnumSet<LayerTreeAsTextOptions> options) const noexcept;

    virtual void DumpAdditionalProperties(TextStream &, EnumSet<LayerTreeAsTextOptions>) const noexcept
    {
    }

    virtual void GetDebugBorderInfo(Colour &color, float &width) const noexcept;
  };
}

#define KRYS_SPECIALIZE_TYPE_TRAITS_GRAPHICSLAYER(ToValueTypeName, predicate)                                \
  KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(ToValueTypeName)                                                    \
    KRYS_NODISCARD static bool IsType(const krys::web::GraphicsLayer &layer) noexcept                        \
    {                                                                                                        \
      return layer.predicate;                                                                                \
    }                                                                                                        \
  KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END()
