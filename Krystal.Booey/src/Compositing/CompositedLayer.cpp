#include "Krystal.Booey/Compositing/CompositedLayer.hpp"
#include "Krystal.Booey/Compositing/PlatformLayerDisplayDelegate.hpp"
#include "Krystal.Core/Assert.hpp"
#include "Krystal.Maths/Geometry/Quad.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutUnit.hpp"
#include "Krystal.Web/Graphics/Images/Image.hpp"
#include "Krystal.Web/Graphics/Transforms/LayoutTransforms.hpp"
#include "Krystal.Web/HTML/EventLoop/EventLoop.hpp"
#include <algorithm>

namespace krys::boo
{
  namespace
  {
    KRYS_NODISCARD MonotonicTime::duration CompositingNow() noexcept
    {
      return web::html::EventLoop::Current().Now();
    }

    /// @brief Only filters that do something are composited.
    KRYS_NODISCARD bool CompositesFilters(Span<const krys::FilterFunction> filters) noexcept
    {
      return !filters.empty();
    }
  }

  Ref<web::GraphicsLayer>
    CompositedLayerFactory::CreateGraphicsLayer(web::GraphicsLayerType type,
                                                web::GraphicsLayerClient &client) noexcept
  {
    return AdoptRef(*new CompositedLayer(type, client));
  }

  CompositedLayer::CompositedLayer(Type type, web::GraphicsLayerClient &client) noexcept
      : GraphicsLayer(type, client)
  {
  }

  CompositedLayer::~CompositedLayer() noexcept
  {
    WillBeDestroyed();
  }

  void CompositedLayer::RequestFlush() noexcept
  {
    if (!_flushRequested)
    {
      _flushRequested = true;
      Client().NotifyFlushRequired(this);
    }
  }

#pragma region Children and mask

  void CompositedLayer::WillModifyChildren() noexcept
  {
    RequestFlush();
  }

  bool CompositedLayer::SetChildren(List<Ref<GraphicsLayer>> children) noexcept
  {
    if (!GraphicsLayer::SetChildren(krys::move(children)))
    {
      return false;
    }
    RequestFlush();
    return true;
  }

  void CompositedLayer::AddChild(Ref<GraphicsLayer> &&layer) noexcept
  {
    GraphicsLayer::AddChild(krys::move(layer));
    RequestFlush();
  }

  void CompositedLayer::AddChildAtIndex(Ref<GraphicsLayer> &&layer, int32 index) noexcept
  {
    GraphicsLayer::AddChildAtIndex(krys::move(layer), index);
    RequestFlush();
  }

  void CompositedLayer::AddChildAbove(Ref<GraphicsLayer> &&layer, GraphicsLayer *sibling) noexcept
  {
    GraphicsLayer::AddChildAbove(krys::move(layer), sibling);
    RequestFlush();
  }

  void CompositedLayer::AddChildBelow(Ref<GraphicsLayer> &&layer, GraphicsLayer *sibling) noexcept
  {
    GraphicsLayer::AddChildBelow(krys::move(layer), sibling);
    RequestFlush();
  }

  bool CompositedLayer::ReplaceChild(GraphicsLayer *oldChild, Ref<GraphicsLayer> &&newChild) noexcept
  {
    if (!GraphicsLayer::ReplaceChild(oldChild, krys::move(newChild)))
    {
      return false;
    }
    RequestFlush();
    return true;
  }

  void CompositedLayer::SetMaskLayer(RefPtr<GraphicsLayer> layer) noexcept
  {
    if (layer == MaskLayer())
    {
      return;
    }

    GraphicsLayer::SetMaskLayer(krys::move(layer));
    RequestFlush();
    // A mask covers its layer, and shows while its contents do.
    if (auto *mask = MaskLayer())
    {
      mask->SetSize(Size());
      mask->SetContentsVisible(ContentsAreVisible());
    }
  }

#pragma endregion

#pragma region Geometry

  void CompositedLayer::SetPosition(const PointF &position) noexcept
  {
    if (position != Position())
    {
      GraphicsLayer::SetPosition(position);
      RequestFlush();
    }
  }

  void CompositedLayer::SetBoundsOrigin(const PointF &origin) noexcept
  {
    if (origin != BoundsOrigin())
    {
      GraphicsLayer::SetBoundsOrigin(origin);
      RequestFlush();
    }
  }

  void CompositedLayer::SetAnchorPoint(const Point3F &point) noexcept
  {
    if (point != AnchorPoint())
    {
      GraphicsLayer::SetAnchorPoint(point);
      RequestFlush();
    }
  }

  void CompositedLayer::SetSize(const SizeF &size) noexcept
  {
    if (size == Size())
    {
      return;
    }
    GraphicsLayer::SetSize(size);
    if (auto *mask = MaskLayer())
    {
      mask->SetSize(size);
    }
    RequestFlush();
  }

  void CompositedLayer::SetTransform(const TransformationMatrix &transform) noexcept
  {
    if (transform != Transform())
    {
      GraphicsLayer::SetTransform(transform);
      RequestFlush();
    }
  }

  void CompositedLayer::SetChildrenTransform(const TransformationMatrix &transform) noexcept
  {
    if (transform != ChildrenTransform())
    {
      GraphicsLayer::SetChildrenTransform(transform);
      RequestFlush();
    }
  }

  void CompositedLayer::SetPreserves3D(bool preserves3D) noexcept
  {
    if (preserves3D != Preserves3D())
    {
      GraphicsLayer::SetPreserves3D(preserves3D);
      RequestFlush();
    }
  }

  void CompositedLayer::SetMasksToBounds(bool masksToBounds) noexcept
  {
    if (masksToBounds != MasksToBounds())
    {
      GraphicsLayer::SetMasksToBounds(masksToBounds);
      RequestFlush();
    }
  }

  void CompositedLayer::SetBackfaceVisibility(bool visible) noexcept
  {
    if (visible != BackfaceVisibility())
    {
      GraphicsLayer::SetBackfaceVisibility(visible);
      RequestFlush();
    }
  }

#pragma endregion

#pragma region What it draws

  void CompositedLayer::SetDrawsContent(bool drawsContent) noexcept
  {
    if (drawsContent == DrawsContent())
    {
      return;
    }
    GraphicsLayer::SetDrawsContent(drawsContent);
    RequestFlush();
    if (drawsContent)
    {
      SetNeedsDisplay();
    }
  }

  void CompositedLayer::SetContentsVisible(bool visible) noexcept
  {
    if (visible == ContentsAreVisible())
    {
      return;
    }
    GraphicsLayer::SetContentsVisible(visible);
    if (auto *mask = MaskLayer())
    {
      mask->SetContentsVisible(visible);
    }
    RequestFlush();
  }

  void CompositedLayer::SetContentsMinificationFilter(ScalingFilter filter) noexcept
  {
    if (filter != ContentsMinificationFilter())
    {
      GraphicsLayer::SetContentsMinificationFilter(filter);
      RequestFlush();
    }
  }

  void CompositedLayer::SetContentsMagnificationFilter(ScalingFilter filter) noexcept
  {
    if (filter != ContentsMagnificationFilter())
    {
      GraphicsLayer::SetContentsMagnificationFilter(filter);
      RequestFlush();
    }
  }

  void CompositedLayer::SetBackgroundColor(const Colour &colour) noexcept
  {
    if (colour != BackgroundColor())
    {
      GraphicsLayer::SetBackgroundColor(colour);
      RequestFlush();
    }
  }

  void CompositedLayer::SetOpacity(float opacity) noexcept
  {
    if (opacity != Opacity())
    {
      GraphicsLayer::SetOpacity(opacity);
      RequestFlush();
    }
  }

  bool CompositedLayer::SetFilters(List<krys::FilterFunction> filters) noexcept
  {
    const bool composites = CompositesFilters(filters);
    if (filters == Filters())
    {
      return composites;
    }

    if (composites)
    {
      if (!GraphicsLayer::SetFilters(krys::move(filters)))
      {
        return false;
      }
      RequestFlush();
    }
    else if (!Filters().empty())
    {
      ClearFilters();
      RequestFlush();
    }
    return composites;
  }

  bool CompositedLayer::SetBackdropFilters(List<krys::FilterFunction> filters) noexcept
  {
    const bool composites = CompositesFilters(filters);
    if (filters == BackdropFilters())
    {
      return composites;
    }

    if (composites)
    {
      GraphicsLayer::SetBackdropFilters(krys::move(filters));
    }
    else
    {
      ClearBackdropFilters();
    }
    RequestFlush();
    return composites;
  }

  void CompositedLayer::SetBackdropFiltersRect(const RoundedRect &rect) noexcept
  {
    if (rect != BackdropFiltersRect())
    {
      GraphicsLayer::SetBackdropFiltersRect(rect);
      RequestFlush();
    }
  }

  void CompositedLayer::SetNeedsDisplay() noexcept
  {
    if (!DrawsContent())
    {
      return;
    }
    // All of it, whatever size it has by the time it's painted.
    _needsDisplay = true;
    AddRepaintRect({PointF(), Size()});
    RequestFlush();
  }

  void CompositedLayer::SetNeedsDisplayInRect(const RectF &rect, ShouldClipToLayer) noexcept
  {
    if (!DrawsContent() || _needsDisplay)
    {
      return;
    }
    constexpr size_t MostRects = 16;
    if (_needsDisplayRects.size() < MostRects)
    {
      _needsDisplayRects.push_back(rect);
    }
    else
    {
      _needsDisplayRects.back().Unite(rect);
    }
    AddRepaintRect(rect);
    RequestFlush();
  }

  void CompositedLayer::SetContentsNeedsDisplay() noexcept
  {
    AddRepaintRect(ContentsRect());
    RequestFlush();
  }

  void CompositedLayer::SetContentsRect(const RectF &rect) noexcept
  {
    if (rect != ContentsRect())
    {
      GraphicsLayer::SetContentsRect(rect);
      RequestFlush();
    }
  }

  void CompositedLayer::SetContentsClippingRect(const RoundedRect &rect) noexcept
  {
    if (rect != ContentsClippingRect())
    {
      GraphicsLayer::SetContentsClippingRect(rect);
      RequestFlush();
    }
  }

  void CompositedLayer::SetContentsRectClipsDescendants(bool clips) noexcept
  {
    if (clips != ContentsRectClipsDescendants())
    {
      GraphicsLayer::SetContentsRectClipsDescendants(clips);
      RequestFlush();
    }
  }

  void CompositedLayer::SetContents(LayerContents *contents) noexcept
  {
    if (contents != _contents)
    {
      _contents = contents;
      RequestFlush();
    }
  }

  void CompositedLayer::SetContentsToImage(web::Image *image) noexcept
  {
    if (image)
    {
      // An image changes when the frame it shows does: an animated image has one per frame.
      auto frame = image->CurrentNativeImage();
      if (!frame || frame == _imageFrame)
      {
        return;
      }
      _imageFrame = krys::move(frame);
      if (_imageContents)
      {
        _imageContents->SetImage(*image);
      }
      else
      {
        _imageContents = ImageContents::Create(*image);
      }
      SetContents(_imageContents.get());
    }
    else
    {
      SetContents(nullptr);
      _imageFrame = nullptr;
      _imageContents = nullptr;
    }
    RequestFlush();
    GraphicsLayer::SetContentsToImage(image);
  }

  void CompositedLayer::SetContentsToSolidColor(const Colour &colour) noexcept
  {
    if (colour != _solidColour)
    {
      _solidColour = colour;
      RequestFlush();
    }
  }

  void CompositedLayer::SetContentsDisplayDelegate(RefPtr<web::GraphicsLayerContentsDisplayDelegate> delegate,
                                                   ContentsLayerPurpose) noexcept
  {
    // Krystal.Booey makes every delegate its layers are given.
    SetContents(delegate ? static_cast<PlatformLayerDisplayDelegate &>(*delegate).Contents() : nullptr);
    _contentsDisplayDelegate = krys::move(delegate);
  }

#pragma endregion

#pragma region Animations

  bool CompositedLayer::AddAnimation(const web::GraphicsLayerKeyframeValueList &keyframes,
                                     const web::GraphicsLayerAnimation &animation, const utf8_string &name,
                                     double timeOffset) noexcept
  {
    krys_debug_assert(!name.empty());
    if (animation.IsInstant() || keyframes.Size() < 2)
    {
      return false;
    }

    const auto property = keyframes.Property();
    switch (property)
    {
      case web::AnimatedProperty::Translate:
      case web::AnimatedProperty::Rotate:
      case web::AnimatedProperty::Scale:
      case web::AnimatedProperty::Transform:
      case web::AnimatedProperty::Opacity:
      case web::AnimatedProperty::Filter:    break;
      case web::AnimatedProperty::BackdropFilter:
        // Without a backdrop there's nothing to filter: it runs on the page.
        if (!NeedsBackdrop())
        {
          return false;
        }
        break;
      default: return false;
    }

    if (property == web::AnimatedProperty::Filter || property == web::AnimatedProperty::BackdropFilter)
    {
      const int32 listIndex = ValidateFilterKeyframes(keyframes);
      if (listIndex < 0
          || !CompositesFilters(
            keyframes.At(static_cast<size_t>(listIndex)).Get<List<krys::FilterFunction>>()))
      {
        return false;
      }
    }

    const auto now = CompositingNow();
    const web::Seconds offset(timeOffset);
    LayerAnimation added(name, keyframes, animation, now, offset);
    (property == web::AnimatedProperty::BackdropFilter ? _backdropAnimations : _animations)
      .Add(krys::move(added));

    // Its first frame is now, or earlier for one already under way.
    _animationStartTime =
      timeOffset > 0 ? now : now - std::chrono::duration_cast<MonotonicTime::duration>(offset);
    RequestFlush();
    return true;
  }

  void CompositedLayer::PauseAnimation(const utf8_string &name, double timeOffset) noexcept
  {
    _animations.Pause(name, web::Seconds(timeOffset));
    _backdropAnimations.Pause(name, web::Seconds(timeOffset));
    RequestFlush();
  }

  void CompositedLayer::SuspendAnimations(MonotonicTime::duration time) noexcept
  {
    _animations.Suspend(time);
    _backdropAnimations.Suspend(time);
    RequestFlush();
  }

  void CompositedLayer::ResumeAnimations() noexcept
  {
    const auto now = CompositingNow();
    _animations.Resume(now);
    _backdropAnimations.Resume(now);
    RequestFlush();
  }

  void CompositedLayer::RemoveAnimation(const utf8_string &name, Maybe<web::AnimatedProperty>) noexcept
  {
    _animations.Remove(name);
    _backdropAnimations.Remove(name);
    RequestFlush();
  }

  void CompositedLayer::SampleOwnAnimations(MonotonicTime::duration now) noexcept
  {
    AnimatedValues values;
    _animations.Sample(values, now);
    _animatedTransform = krys::move(values.Transform);
    _animatedOpacity = values.Opacity;
    _animatedFilters = krys::move(values.Filters);

    AnimatedValues backdrop;
    _backdropAnimations.Sample(backdrop, now);
    _animatedBackdropFilters = krys::move(backdrop.Filters);
  }

  bool CompositedLayer::SampleAnimations(MonotonicTime::duration now) noexcept
  {
    SampleOwnAnimations(now);
    bool playing = _animations.IsPlaying() || _backdropAnimations.IsPlaying();
    if (auto *mask = MaskLayer())
    {
      playing |= Downcast<CompositedLayer>(*mask).SampleAnimations(now);
    }
    for (auto &child : Children())
    {
      playing |= Downcast<CompositedLayer>(*child).SampleAnimations(now);
    }
    return playing;
  }

  bool CompositedLayer::HasPlayingAnimations() const noexcept
  {
    if (_animations.IsPlaying() || _backdropAnimations.IsPlaying())
    {
      return true;
    }
    if (const auto *mask = MaskLayer(); mask && Downcast<CompositedLayer>(*mask).HasPlayingAnimations())
    {
      return true;
    }
    return std::ranges::any_of(Children(), [](const Ref<GraphicsLayer> &child)
                               { return Downcast<CompositedLayer>(*child).HasPlayingAnimations(); });
  }

  Span<const krys::FilterFunction> CompositedLayer::CurrentFilters() const noexcept
  {
    return _animatedFilters ? Span<const krys::FilterFunction>(*_animatedFilters) : Filters();
  }

  Span<const krys::FilterFunction> CompositedLayer::CurrentBackdropFilters() const noexcept
  {
    return _animatedBackdropFilters ? Span<const krys::FilterFunction>(*_animatedBackdropFilters)
                                    : BackdropFilters();
  }

#pragma endregion

#pragma region Debug indicators

  void CompositedLayer::SetShowDebugBorder(bool show) noexcept
  {
    if (show != IsShowingDebugBorder())
    {
      GraphicsLayer::SetShowDebugBorder(show);
      RequestFlush();
    }
  }

  void CompositedLayer::SetDebugBorder(const Colour &colour, float width) noexcept
  {
    _debugBorderColour = colour;
    _debugBorderWidth = width;
  }

  void CompositedLayer::SetShowRepaintCounter(bool show) noexcept
  {
    if (show != IsShowingRepaintCounter())
    {
      GraphicsLayer::SetShowRepaintCounter(show);
      RequestFlush();
    }
  }

#pragma endregion

#pragma region Flushing

  void CompositedLayer::FlushCompositingStateForThisLayerOnly() noexcept
  {
    _flushRequested = false;

    // It keeps tiles while it draws content that's visible.
    if (DrawsContent() && ContentsAreVisible() && !Size().IsEmpty())
    {
      if (!_backingStore)
      {
        _backingStore = CreateUnique<LayerBackingStore>();
      }
    }
    else
    {
      _backingStore = nullptr;
    }

    if (IsShowingDebugBorder())
    {
      UpdateDebugIndicators();
    }
    if (IsShowingRepaintCounter() && _backingStore && (_needsDisplay || !_needsDisplayRects.empty()))
    {
      IncrementRepaintCount();
    }

    // The transform properties that don't animate keep the values the client gives them.
    if (!_animations.IsEmpty())
    {
      auto &client = Client();
      _animations.SetStaticTransforms({
        .Translate = client.TransformMatrixForProperty(*this, web::AnimatedProperty::Translate),
        .Rotate = client.TransformMatrixForProperty(*this, web::AnimatedProperty::Rotate),
        .Scale = client.TransformMatrixForProperty(*this, web::AnimatedProperty::Scale),
        .Transform = client.TransformMatrixForProperty(*this, web::AnimatedProperty::Transform),
      });
    }
    SampleOwnAnimations(CompositingNow());

    if (_animationStartTime)
    {
      Client().NotifyAnimationStarted(this, {}, *_animationStartTime);
      _animationStartTime = null;
    }
  }

  TransformationMatrix CompositedLayer::ParentTransform() const noexcept
  {
    const auto *parent = DynamicDowncast<CompositedLayer>(Parent());
    if (!parent)
    {
      return {};
    }
    return IsMaskLayer() ? parent->_placement.Layer : parent->_placement.Children;
  }

  void CompositedLayer::FlushCompositingState(const RectF &visibleRect) noexcept
  {
    FlushCompositingStateForThisLayerOnly();
    _placement = web::GraphicsLayerTransform::For(*this, ParentTransform(), CurrentTransform());
    UpdateVisibleRect(visibleRect);

    if (auto *mask = MaskLayer())
    {
      mask->FlushCompositingState(visibleRect);
    }
    for (auto &child : Children())
    {
      child->FlushCompositingState(visibleRect);
    }
  }

  void CompositedLayer::UpdateVisibleRect(const RectF &visibleRect) noexcept
  {
    // A layer whose transform can't be inverted is flattened to nothing: none of it is visible.
    const auto inverse = _placement.Layer.Inverse();
    if (!inverse)
    {
      _visibleRect = {};
      return;
    }

    // The visible rect projected onto the layer's plane: the bounds of a quad that may be skewed, so it can
    // take in more than is visible. Where it runs off to infinity, the layer's extent stands in.
    RectF rect(web::ClampedBoundsOfProjectedQuad(*inverse, QuadF(visibleRect)));
    const float largest = web::LayoutUnit::NearlyMax().ToFloat();
    const float smallest = web::LayoutUnit::NearlyMin().ToFloat();
    if (rect.Width() >= largest || rect.Width() <= smallest)
    {
      rect.SetX(0);
      rect.SetWidth(Size().Width());
    }
    if (rect.Height() >= largest || rect.Height() <= smallest)
    {
      rect.SetY(0);
      rect.SetHeight(Size().Height());
    }
    _visibleRect = EnclosingRectI(rect);
  }

  void CompositedLayer::UpdateBackingStores(TextureMapper &textureMapper, bool isFiltered) noexcept
  {
    isFiltered = isFiltered || !CurrentFilters().empty();
    if (_backingStore)
    {
      if (_needsDisplay)
      {
        _needsDisplayRects = {RectF(PointF(), Size())};
      }
      _backingStore->Update(textureMapper, *this, Size(), PageScaleFactor() * DeviceScaleFactor(),
                            _needsDisplayRects, _visibleRect, isFiltered);
      _needsDisplay = false;
      _needsDisplayRects.clear();
    }

    if (auto *mask = MaskLayer())
    {
      Downcast<CompositedLayer>(*mask).UpdateBackingStores(textureMapper, isFiltered);
    }
    for (auto &child : Children())
    {
      Downcast<CompositedLayer>(*child).UpdateBackingStores(textureMapper, isFiltered);
    }
  }

#pragma endregion
}
