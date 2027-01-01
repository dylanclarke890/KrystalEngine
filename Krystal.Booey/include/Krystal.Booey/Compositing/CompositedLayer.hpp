#pragma once

#include "Krystal.Booey/Compositing/ImageContents.hpp"
#include "Krystal.Booey/Compositing/LayerAnimation.hpp"
#include "Krystal.Booey/Compositing/LayerBackingStore.hpp"
#include "Krystal.Core/Memory/UniquePtr.hpp"
#include "Krystal.Web/Graphics/Images/NativeImage.hpp"
#include "Krystal.Web/Graphics/Layers/GraphicsLayer.hpp"
#include "Krystal.Web/Graphics/Layers/GraphicsLayerFactory.hpp"
#include "Krystal.Web/Graphics/Layers/GraphicsLayerTransform.hpp"

namespace krys::boo
{
  class LayerContents;
  class TextureMapper;

  /// @brief Krystal.Booey's graphics layer, which draws itself. Krystal.Web sets its properties; a flush
  /// brings its tiles' coverage and its animations up to date; then, each frame, its animations are
  /// sampled, its tiles painted where they're dirty, and the tree drawn from its root.
  /// @note It draws from the properties it holds as a graphics layer: they're flushed and drawn on the same
  /// thread, so there's no copy of them for drawing to keep in step.
  // FIXME: 3D rendering contexts and flattening (their layers draw flattened, as Render2D is 2D only);
  // damage tracking (the whole tree is drawn each frame); contents tiling (ContentsTileSize and
  // ContentsTilePhase), once TextureMapper repeats textures.
  class CompositedLayer final : public web::GraphicsLayer
  {
  public:
    /// @brief Where a draw is, as it goes down the tree.
    struct DrawState;
    struct LayerPlane;

  private:
    UniquePtr<LayerBackingStore> _backingStore;
    /// @brief Contents shown in the contents rect: an image's, or a display delegate's.
    LayerContents *_contents {nullptr};
    RefPtr<ImageContents> _imageContents;
    /// @brief The frame of the image last shown, to tell when it changes.
    RefPtr<web::NativeImage> _imageFrame;
    /// @brief Keeps the delegate whose contents it shows alive.
    RefPtr<web::GraphicsLayerContentsDisplayDelegate> _contentsDisplayDelegate;
    Colour _solidColour;
    Colour _debugBorderColour;
    float _debugBorderWidth {0};

    /// @brief Whether it's asked its client for a flush that hasn't happened yet.
    bool _flushRequested {false};
    bool _needsDisplay {false};
    /// @brief What of it needs painting, if not all of it: a few apart, so that what's between isn't.
    List<RectF> _needsDisplayRects;

    LayerAnimations _animations;
    /// @brief Its animations of `backdrop-filter`, which filter its backdrop.
    LayerAnimations _backdropAnimations;
    /// @brief When the animations last added started, to tell the client at the next flush.
    Maybe<MonotonicTime::duration> _animationStartTime;
    Maybe<TransformationMatrix> _animatedTransform;
    Maybe<float> _animatedOpacity;
    Maybe<List<krys::FilterFunction>> _animatedFilters;
    Maybe<List<krys::FilterFunction>> _animatedBackdropFilters;

    /// @brief Where it and its children are, in the root's coordinates.
    web::GraphicsLayerTransform _placement;
    /// @brief What's visible of it, in its coordinates, as of its last flush.
    RectI _visibleRect;

  public:
    CompositedLayer(Type type, web::GraphicsLayerClient &client) noexcept;

    ~CompositedLayer() noexcept override;

#pragma region The graphics layer

    bool SetChildren(List<Ref<GraphicsLayer>> children) noexcept override;

    void AddChild(Ref<GraphicsLayer> &&layer) noexcept override;

    void AddChildAtIndex(Ref<GraphicsLayer> &&layer, int32 index) noexcept override;

    void AddChildAbove(Ref<GraphicsLayer> &&layer, GraphicsLayer *sibling) noexcept override;

    void AddChildBelow(Ref<GraphicsLayer> &&layer, GraphicsLayer *sibling) noexcept override;

    bool ReplaceChild(GraphicsLayer *oldChild, Ref<GraphicsLayer> &&newChild) noexcept override;

    void SetMaskLayer(RefPtr<GraphicsLayer> layer) noexcept override;

    void SetPosition(const PointF &position) noexcept override;

    void SetBoundsOrigin(const PointF &origin) noexcept override;

    void SetAnchorPoint(const Point3F &point) noexcept override;

    void SetSize(const SizeF &size) noexcept override;

    void SetTransform(const TransformationMatrix &transform) noexcept override;

    void SetChildrenTransform(const TransformationMatrix &transform) noexcept override;

    void SetPreserves3D(bool preserves3D) noexcept override;

    void SetMasksToBounds(bool masksToBounds) noexcept override;

    void SetDrawsContent(bool drawsContent) noexcept override;

    void SetContentsVisible(bool visible) noexcept override;

    void SetContentsMinificationFilter(ScalingFilter filter) noexcept override;

    void SetContentsMagnificationFilter(ScalingFilter filter) noexcept override;

    void SetBackfaceVisibility(bool visible) noexcept override;

    void SetBackgroundColor(const Colour &colour) noexcept override;

    void SetOpacity(float opacity) noexcept override;

    bool SetFilters(List<krys::FilterFunction> filters) noexcept override;

    bool SetBackdropFilters(List<krys::FilterFunction> filters) noexcept override;

    void SetBackdropFiltersRect(const RoundedRect &rect) noexcept override;

    void SetNeedsDisplay() noexcept override;

    void SetNeedsDisplayInRect(const RectF &rect,
                               ShouldClipToLayer = ShouldClipToLayer::Clip) noexcept override;

    void SetContentsNeedsDisplay() noexcept override;

    void SetContentsRect(const RectF &rect) noexcept override;

    void SetContentsClippingRect(const RoundedRect &rect) noexcept override;

    void SetContentsRectClipsDescendants(bool clips) noexcept override;

    void SetContentsToImage(web::Image *image) noexcept override;

    void SetContentsToSolidColor(const Colour &colour) noexcept override;

    void SetContentsDisplayDelegate(RefPtr<web::GraphicsLayerContentsDisplayDelegate> delegate,
                                    ContentsLayerPurpose purpose) noexcept override;

    KRYS_NODISCARD bool UsesContentsLayer() const noexcept override
    {
      return _contents != nullptr;
    }

    bool AddAnimation(const web::GraphicsLayerKeyframeValueList &keyframes,
                      const web::GraphicsLayerAnimation &animation, const utf8_string &name,
                      double timeOffset) noexcept override;

    void PauseAnimation(const utf8_string &name, double timeOffset) noexcept override;

    void SuspendAnimations(MonotonicTime::duration time) noexcept override;

    void ResumeAnimations() noexcept override;

    void RemoveAnimation(const utf8_string &name, Maybe<web::AnimatedProperty>) noexcept override;

    void SetShowDebugBorder(bool show) noexcept override;

    void SetDebugBorder(const Colour &colour, float width) noexcept override;

    void SetShowRepaintCounter(bool show) noexcept override;

    /// @brief Flushes it and its descendants, with @p visibleRect visible (in the root's coordinates).
    void FlushCompositingState(const RectF &visibleRect) noexcept override;

    void FlushCompositingStateForThisLayerOnly() noexcept override;

    KRYS_NODISCARD bool IsCompositedLayer() const noexcept override
    {
      return true;
    }

#pragma endregion

#pragma region Drawing

    /// @brief Samples its and its descendants' animations at @p now.
    /// @return Whether any is still playing, so the next frame differs.
    bool SampleAnimations(MonotonicTime::duration now) noexcept;

    /// @brief Whether any of its or its descendants' animations is playing.
    KRYS_NODISCARD bool HasPlayingAnimations() const noexcept;

    /// @brief Paints what's dirty of its and its descendants' tiles.
    /// @param isFiltered Whether what it's in is, so that more than what's visible of it may show.
    void UpdateBackingStores(TextureMapper &textureMapper, bool isFiltered = false) noexcept;

    /// @brief Draws it and its descendants, as the root of the tree.
    void Draw(TextureMapper &textureMapper) noexcept;

#pragma endregion

    /// @brief What's visible of it, in its coordinates, as of its last flush.
    KRYS_NODISCARD const RectI &VisibleRect() const noexcept
    {
      return _visibleRect;
    }

    KRYS_NODISCARD const LayerBackingStore *BackingStore() const noexcept
    {
      return _backingStore.get();
    }

  private:
    void WillModifyChildren() noexcept override;

    /// @brief Asks the client for a flush, once until it's flushed.
    void RequestFlush() noexcept;

    void SetContents(LayerContents *contents) noexcept;

    /// @brief Its parent's transform for it: the parent's for its children, or the parent's own for its mask.
    KRYS_NODISCARD TransformationMatrix ParentTransform() const noexcept;

    KRYS_NODISCARD TransformationMatrix CurrentTransform() const noexcept
    {
      return _animatedTransform.value_or(Transform());
    }

    KRYS_NODISCARD float CurrentOpacity() const noexcept
    {
      return _animatedOpacity.value_or(Opacity());
    }

    KRYS_NODISCARD Span<const krys::FilterFunction> CurrentFilters() const noexcept;

    KRYS_NODISCARD Span<const krys::FilterFunction> CurrentBackdropFilters() const noexcept;

    void SampleOwnAnimations(MonotonicTime::duration now) noexcept;

    void UpdateVisibleRect(const RectF &visibleRect) noexcept;

    /// @brief Places it and its descendants for drawing, from @p parentTransform.
    void Place(const TransformationMatrix &parentTransform) noexcept;

    KRYS_NODISCARD bool IsDrawn() const noexcept;

    KRYS_NODISCARD bool FacesViewer() const noexcept;

    /// @brief Whether it draws its subtree as one: at less than full opacity, filtered or masked.
    KRYS_NODISCARD bool DrawsAsGroup() const noexcept;

    /// @brief The layer its backdrop is drawn from: its nearest ancestor that draws as a group, else the
    /// root.
    KRYS_NODISCARD CompositedLayer &BackdropRoot() noexcept;

    void DrawLayer(DrawState &state) noexcept;

    void DrawGroup(DrawState &state) noexcept;

    void DrawSelfAndChildren(DrawState &state) noexcept;

    /// @brief Draws the 3D rendering context that this layer, which preserves 3D, establishes: itself and
    /// what's in it by how near they are.
    void DrawInDepthOrder(DrawState &state) noexcept;

    /// @brief Adds what's in this layer's 3D rendering context to @p planes: it, and each of its children
    /// that doesn't preserve 3D with all that's in that. @p opacity is what it's drawn at.
    void CollectPlanes(List<LayerPlane> &planes, float opacity) noexcept;

    /// @brief The bounds of what's drawn of this layer and what's in it, in its coordinates.
    KRYS_NODISCARD RectF DrawnBounds() const noexcept;

    /// @brief Adds where this layer and what's in it are in the view to @p bounds.
    void AddDrawnQuads(List<QuadF> &quads) const noexcept;

    void DrawSelf(DrawState &state) noexcept;

    void DrawBackdrop(DrawState &state) noexcept;

    void DrawAsMask(DrawState &state) noexcept;
  };

  /// @brief Makes Krystal.Booey's graphics layers.
  class CompositedLayerFactory final : public web::GraphicsLayerFactory
  {
  public:
    KRYS_NODISCARD Ref<web::GraphicsLayer>
      CreateGraphicsLayer(web::GraphicsLayerType type, web::GraphicsLayerClient &client) noexcept override;
  };
}

KRYS_SPECIALIZE_TYPE_TRAITS_GRAPHICSLAYER(krys::boo::CompositedLayer, IsCompositedLayer())
