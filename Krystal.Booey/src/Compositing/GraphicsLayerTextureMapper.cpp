/*
    Copyright (C) 2009 Nokia Corporation and/or its subsidiary(-ies)
    Copyright (C) 2022 Sony Interactive Entertainment Inc.

    This library is free software; you can redistribute it and/or
    modify it under the terms of the GNU Library General Public
    License as published by the Free Software Foundation; either
    version 2 of the License, or (at your option) any later version.

    This library is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
    Library General Public License for more details.

    You should have received a copy of the GNU Library General Public License
    along with this library; see the file COPYING.LIB.  If not, write to
    the Free Software Foundation, Inc., 51 Franklin Street, Fifth Floor,
    Boston, MA 02110-1301, USA.
*/

#include "Krystal.Booey/Compositing/GraphicsLayerTextureMapper.hpp"
#include "Krystal.Booey/Compositing/PlatformLayerDisplayDelegate.hpp"
#include "Krystal.Booey/Compositing/TextureMapper.hpp"
#include "Krystal.Maths/Geometry/Quad.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutRect.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutUnit.hpp"
#include "Krystal.Web/Graphics/Images/Image.hpp"
#include "Krystal.Web/Graphics/Layers/GraphicsLayerFilterAnimationValue.hpp"
#include "Krystal.Web/Graphics/Transforms/LayoutTransforms.hpp"
#include "Krystal.Web/Html/EventLoop/EventLoop.hpp"

namespace krys::boo
{
  Ref<web::GraphicsLayer>
    GraphicsLayerFactoryTextureMapper::CreateGraphicsLayer(web::GraphicsLayerType type,
                                                           web::GraphicsLayerClient &client) noexcept
  {
    return AdoptRef(*new GraphicsLayerTextureMapper(type, client));
  }

  GraphicsLayerTextureMapper::GraphicsLayerTextureMapper(Type layerType,
                                                         web::GraphicsLayerClient &client) noexcept
      : GraphicsLayer(layerType, client)
  {
  }

  void GraphicsLayerTextureMapper::NotifyChange(ChangeMask changeMask) noexcept
  {
    bool flushRequired = _changeMask == NoChanges;
    _changeMask |= changeMask;

    if (flushRequired)
    {
      GraphicsLayer::Client().NotifyFlushRequired(this);
    }
  }

  GraphicsLayerTextureMapper::~GraphicsLayerTextureMapper() noexcept
  {
    if (_contentsLayer)
    {
      _contentsLayer->SetClient(nullptr);
    }

    WillBeDestroyed();
  }

  void GraphicsLayerTextureMapper::SetNeedsDisplay() noexcept
  {
    if (!DrawsContent())
    {
      return;
    }

    // The current size might change, thus we need to update the whole display.
    _needsDisplay = true;
    NotifyChange(DisplayChange);
    AddRepaintRect(RectF(PointF(), _size));
  }

  void GraphicsLayerTextureMapper::SetContentsNeedsDisplay() noexcept
  {
    NotifyChange(DisplayChange);
    AddRepaintRect(ContentsRect());
  }

  void GraphicsLayerTextureMapper::SetNeedsDisplayInRect(const RectF &rect, ShouldClipToLayer) noexcept
  {
    if (!DrawsContent())
    {
      return;
    }

    if (_needsDisplay)
    {
      return;
    }
    _needsDisplayRect.Unite(rect);
    NotifyChange(DisplayChange);
    AddRepaintRect(rect);
  }

  bool GraphicsLayerTextureMapper::SetChildren(List<Ref<GraphicsLayer>> children) noexcept
  {
    if (GraphicsLayer::SetChildren(krys::move(children)))
    {
      NotifyChange(ChildrenChange);
      return true;
    }
    return false;
  }

  void GraphicsLayerTextureMapper::AddChild(Ref<GraphicsLayer> &&layer) noexcept
  {
    NotifyChange(ChildrenChange);
    GraphicsLayer::AddChild(krys::move(layer));
  }

  void GraphicsLayerTextureMapper::AddChildAtIndex(Ref<GraphicsLayer> &&layer, int32 index) noexcept
  {
    GraphicsLayer::AddChildAtIndex(krys::move(layer), index);
    NotifyChange(ChildrenChange);
  }

  void GraphicsLayerTextureMapper::AddChildAbove(Ref<GraphicsLayer> &&layer, GraphicsLayer *sibling) noexcept
  {
    GraphicsLayer::AddChildAbove(krys::move(layer), sibling);
    NotifyChange(ChildrenChange);
  }

  void GraphicsLayerTextureMapper::AddChildBelow(Ref<GraphicsLayer> &&layer, GraphicsLayer *sibling) noexcept
  {
    GraphicsLayer::AddChildBelow(krys::move(layer), sibling);
    NotifyChange(ChildrenChange);
  }

  bool GraphicsLayerTextureMapper::ReplaceChild(GraphicsLayer *oldChild,
                                                Ref<GraphicsLayer> &&newChild) noexcept
  {
    if (GraphicsLayer::ReplaceChild(oldChild, krys::move(newChild)))
    {
      NotifyChange(ChildrenChange);
      return true;
    }
    return false;
  }

  void GraphicsLayerTextureMapper::SetMaskLayer(RefPtr<GraphicsLayer> &&value) noexcept
  {
    if (value == MaskLayer())
    {
      return;
    }

    GraphicsLayer *rawLayer = value.get();
    GraphicsLayer::SetMaskLayer(krys::move(value));
    NotifyChange(MaskLayerChange);

    if (!rawLayer)
    {
      return;
    }
    rawLayer->SetSize(Size());
    rawLayer->SetContentsVisible(ContentsAreVisible());
  }

  void GraphicsLayerTextureMapper::SetReplicatedByLayer(RefPtr<GraphicsLayer> &&value) noexcept
  {
    if (value == ReplicaLayer())
    {
      return;
    }
    GraphicsLayer::SetReplicatedByLayer(krys::move(value));
    NotifyChange(ReplicaLayerChange);
  }

  void GraphicsLayerTextureMapper::SetPosition(const PointF &value) noexcept
  {
    if (value == Position())
    {
      return;
    }
    GraphicsLayer::SetPosition(value);
    NotifyChange(PositionChange);
  }

  void GraphicsLayerTextureMapper::SetBoundsOrigin(const PointF &value) noexcept
  {
    if (value == BoundsOrigin())
    {
      return;
    }
    GraphicsLayer::SetBoundsOrigin(value);
    NotifyChange(BoundsOriginChange);
  }

  void GraphicsLayerTextureMapper::SetAnchorPoint(const Point3F &value) noexcept
  {
    if (value == AnchorPoint())
    {
      return;
    }
    GraphicsLayer::SetAnchorPoint(value);
    NotifyChange(AnchorPointChange);
  }

  void GraphicsLayerTextureMapper::SetSize(const SizeF &value) noexcept
  {
    if (value == Size())
    {
      return;
    }

    GraphicsLayer::SetSize(value);
    if (MaskLayer())
    {
      MaskLayer()->SetSize(value);
    }
    NotifyChange(SizeChange);
  }

  void GraphicsLayerTextureMapper::SetTransform(const TransformationMatrix &value) noexcept
  {
    if (value == Transform())
    {
      return;
    }

    GraphicsLayer::SetTransform(value);
    NotifyChange(TransformChange);
  }

  void GraphicsLayerTextureMapper::SetChildrenTransform(const TransformationMatrix &value) noexcept
  {
    if (value == ChildrenTransform())
    {
      return;
    }
    GraphicsLayer::SetChildrenTransform(value);
    NotifyChange(ChildrenTransformChange);
  }

  void GraphicsLayerTextureMapper::SetPreserves3D(bool value) noexcept
  {
    if (value == Preserves3D())
    {
      return;
    }
    GraphicsLayer::SetPreserves3D(value);
    NotifyChange(Preserves3DChange);
  }

  void GraphicsLayerTextureMapper::SetMasksToBounds(bool value) noexcept
  {
    if (value == MasksToBounds())
    {
      return;
    }
    GraphicsLayer::SetMasksToBounds(value);
    NotifyChange(MasksToBoundsChange);
  }

  void GraphicsLayerTextureMapper::SetDrawsContent(bool value) noexcept
  {
    if (value == DrawsContent())
    {
      return;
    }
    GraphicsLayer::SetDrawsContent(value);
    NotifyChange(DrawsContentChange);

    if (value)
    {
      SetNeedsDisplay();
    }
  }

  void GraphicsLayerTextureMapper::SetContentsMinificationFilter(ScalingFilter filter) noexcept
  {
    if (filter == ContentsMinificationFilter())
    {
      return;
    }
    GraphicsLayer::SetContentsMinificationFilter(filter);
    NotifyChange(ContentsScalingFiltersChange);
  }

  void GraphicsLayerTextureMapper::SetContentsMagnificationFilter(ScalingFilter filter) noexcept
  {
    if (filter == ContentsMagnificationFilter())
    {
      return;
    }
    GraphicsLayer::SetContentsMagnificationFilter(filter);
    NotifyChange(ContentsScalingFiltersChange);
  }

  void GraphicsLayerTextureMapper::SetContentsVisible(bool value) noexcept
  {
    if (value == ContentsAreVisible())
    {
      return;
    }
    NotifyChange(ContentsVisibleChange);
    GraphicsLayer::SetContentsVisible(value);
    if (MaskLayer())
    {
      MaskLayer()->SetContentsVisible(value);
    }
  }

  void GraphicsLayerTextureMapper::SetContentsOpaque(bool value) noexcept
  {
    if (value == ContentsOpaque())
    {
      return;
    }
    NotifyChange(ContentsOpaqueChange);
    GraphicsLayer::SetContentsOpaque(value);
  }

  void GraphicsLayerTextureMapper::SetBackfaceVisibility(bool value) noexcept
  {
    if (value == BackfaceVisibility())
    {
      return;
    }
    GraphicsLayer::SetBackfaceVisibility(value);
    NotifyChange(BackfaceVisibilityChange);
  }

  void GraphicsLayerTextureMapper::SetBackgroundColor(const web::Color &value) noexcept
  {
    if (value == BackgroundColor())
    {
      return;
    }
    GraphicsLayer::SetBackgroundColor(value);
    NotifyChange(BackgroundColorChange);
  }

  void GraphicsLayerTextureMapper::SetOpacity(float value) noexcept
  {
    if (value == Opacity())
    {
      return;
    }
    GraphicsLayer::SetOpacity(value);
    NotifyChange(OpacityChange);
  }

  void GraphicsLayerTextureMapper::SetContentsRect(const RectF &value) noexcept
  {
    if (value == ContentsRect())
    {
      return;
    }
    GraphicsLayer::SetContentsRect(value);
    NotifyChange(ContentsRectChange);
  }

  void GraphicsLayerTextureMapper::SetContentsClippingRect(const web::FloatRoundedRect &rect) noexcept
  {
    if (rect == _contentsClippingRect)
    {
      return;
    }

    GraphicsLayer::SetContentsClippingRect(rect);
    NotifyChange(ContentsRectChange);
  }

  void GraphicsLayerTextureMapper::SetContentsRectClipsDescendants(bool contentsRectClipsDescendants) noexcept
  {
    if (contentsRectClipsDescendants == _contentsRectClipsDescendants)
    {
      return;
    }

    GraphicsLayer::SetContentsRectClipsDescendants(contentsRectClipsDescendants);
    NotifyChange(ContentsRectChange);
  }

  void GraphicsLayerTextureMapper::SetContentsToSolidColor(const web::Color &color) noexcept
  {
    if (color == _solidColor)
    {
      return;
    }

    _solidColor = color;
    NotifyChange(SolidColorChange);
  }

  void GraphicsLayerTextureMapper::SetContentsToImage(web::Image *image) noexcept
  {
    if (image)
    {
      // Make the decision about whether the image has changed. This code makes the assumption that pointer
      // equality on a native image is a valid way to tell if the image is changed: an animated image has a
      // native image per frame.
      auto newNativeImage = image->CurrentNativeImage();
      if (!newNativeImage)
      {
        return;
      }

      if (newNativeImage == _compositedNativeImage)
      {
        return;
      }

      _compositedNativeImage = krys::move(newNativeImage);
      if (!_compositedImage)
      {
        _compositedImage = TextureMapperTiledBackingStore::Create();
      }
      _compositedImage->SetContentsToImage(image);
      _compositedImage->UpdateContentsScale(PageScaleFactor() * DeviceScaleFactor());
    }
    else
    {
      _compositedNativeImage = nullptr;
      _compositedImage = nullptr;
    }

    SetContentsToPlatformLayer(_compositedImage.get(), ContentsLayerPurpose::Image);
    NotifyChange(ContentChange);
    GraphicsLayer::SetContentsToImage(image);
  }

  void GraphicsLayerTextureMapper::SetContentsDisplayDelegate(
    RefPtr<web::GraphicsLayerContentsDisplayDelegate> &&delegate, ContentsLayerPurpose purpose) noexcept
  {
    // Krystal.Booey makes every delegate its layers are given.
    auto *platformLayer =
      delegate ? static_cast<PlatformLayerDisplayDelegate &>(*delegate).PlatformLayer() : nullptr;
    SetContentsToPlatformLayer(platformLayer, purpose);
    _contentsDisplayDelegate = krys::move(delegate);
  }

  void GraphicsLayerTextureMapper::SetContentsToPlatformLayer(TextureMapperPlatformLayer *platformLayer,
                                                              ContentsLayerPurpose) noexcept
  {
    if (platformLayer == _contentsLayer)
    {
      return;
    }

    NotifyChange(ContentChange);

    if (_contentsLayer)
    {
      _contentsLayer->SetClient(nullptr);
    }

    _contentsLayer = platformLayer;

    if (_contentsLayer)
    {
      _contentsLayer->SetClient(this);
    }
  }

  void GraphicsLayerTextureMapper::SetShowDebugBorder(bool show) noexcept
  {
    if (IsShowingDebugBorder() == show)
    {
      return;
    }

    GraphicsLayer::SetShowDebugBorder(show);
    NotifyChange(DebugVisualsChange);
  }

  void GraphicsLayerTextureMapper::SetShowRepaintCounter(bool show) noexcept
  {
    if (IsShowingRepaintCounter() == show)
    {
      return;
    }

    GraphicsLayer::SetShowRepaintCounter(show);
    NotifyChange(RepaintCountChange);
  }

  void GraphicsLayerTextureMapper::FlushCompositingStateForThisLayerOnly() noexcept
  {
    PrepareBackingStoreIfNeeded();
    CommitLayerChanges();
    _layer->SyncAnimations(web::html::EventLoop::Current().Now());
  }

  void GraphicsLayerTextureMapper::PrepareBackingStoreIfNeeded() noexcept
  {
    if (ShouldHaveBackingStore())
    {
      if (!_backingStore)
      {
        _backingStore = TextureMapperTiledBackingStore::Create();
        _changeMask |= BackingStoreChange;
      }
    }
    else
    {
      if (_backingStore)
      {
        _backingStore = nullptr;
        _changeMask |= BackingStoreChange;
      }
    }

    UpdateDebugBorderAndRepaintCount();
  }

  void GraphicsLayerTextureMapper::UpdateDebugBorderAndRepaintCount() noexcept
  {
    if (IsShowingDebugBorder())
    {
      UpdateDebugIndicators();
    }

    // When this has its own backing store, update the repaint count before calling
    // TextureMapperLayer::flushCompositingStateForThisLayerOnly().
    bool needsToRepaint = ShouldHaveBackingStore() && (_needsDisplay || !_needsDisplayRect.IsEmpty());
    if (IsShowingRepaintCounter() && needsToRepaint)
    {
      IncrementRepaintCount();
      _changeMask |= RepaintCountChange;
    }
  }

  void GraphicsLayerTextureMapper::SetDebugBorder(const web::Color &color, float width) noexcept
  {
    _debugBorderColor = color;
    _debugBorderWidth = width;
    _changeMask |= DebugVisualsChange;
  }

  void GraphicsLayerTextureMapper::CommitLayerChanges() noexcept
  {
    if (_changeMask == NoChanges)
    {
      return;
    }

    if (_changeMask & ChildrenChange)
    {
      List<TextureMapperLayer *> rawChildren;
      rawChildren.reserve(Children().size());
      for (auto &child : Children())
      {
        rawChildren.push_back(&Downcast<GraphicsLayerTextureMapper>(*child).Layer());
      }
      _layer->SetChildren(rawChildren);
    }

    if (_changeMask & MaskLayerChange)
    {
      auto *layer = DynamicDowncast<GraphicsLayerTextureMapper>(MaskLayer());
      _layer->SetMaskLayer(layer ? &layer->Layer() : nullptr);
    }

    if (_changeMask & ReplicaLayerChange)
    {
      auto *layer = DynamicDowncast<GraphicsLayerTextureMapper>(ReplicaLayer());
      _layer->SetReplicaLayer(layer ? &layer->Layer() : nullptr);
    }

    if (_changeMask & BackdropLayerChange)
    {
      if (NeedsBackdrop())
      {
        if (!_backdropLayer)
        {
          _backdropLayer = CreateUnique<TextureMapperLayer>();
          _backdropLayer->SetAnchorPoint(Point3F());
          _backdropLayer->SetContentsVisible(true);
          _backdropLayer->SetMasksToBounds(true);
        }
        _backdropLayer->SetFilters(BackdropFilters());
        _backdropLayer->SetSize(BackdropFiltersRect().Rect().Size());
        _backdropLayer->SetPosition(BackdropFiltersRect().Rect().Location());
      }
      else
      {
        _backdropLayer = nullptr;
      }
      _layer->SetBackdropLayer(_backdropLayer.get());
      _layer->SetBackdropFiltersRect(BackdropFiltersRect());
    }

    if (_changeMask & PositionChange)
    {
      _layer->SetPosition(Position());
    }

    if (_changeMask & BoundsOriginChange)
    {
      _layer->SetBoundsOrigin(BoundsOrigin());
    }

    if (_changeMask & AnchorPointChange)
    {
      _layer->SetAnchorPoint(AnchorPoint());
    }

    if (_changeMask & SizeChange)
    {
      _layer->SetSize(Size());
    }

    if (_changeMask & TransformChange)
    {
      _layer->SetTransform(Transform());
    }

    if (_changeMask & ChildrenTransformChange)
    {
      _layer->SetChildrenTransform(ChildrenTransform());
    }

    if (_changeMask & Preserves3DChange)
    {
      _layer->SetPreserves3D(Preserves3D());
    }

    if (_changeMask & ContentsRectChange)
    {
      _layer->SetContentsRect(ContentsRect());
      _layer->SetContentsClippingRect(ContentsClippingRect());
      _layer->SetContentsRectClipsDescendants(ContentsRectClipsDescendants());
    }

    if (_changeMask & MasksToBoundsChange)
    {
      _layer->SetMasksToBounds(MasksToBounds());
    }

    if (_changeMask & DrawsContentChange)
    {
      _layer->SetDrawsContent(DrawsContent());
    }

    if (_changeMask & ContentsVisibleChange)
    {
      _layer->SetContentsVisible(ContentsAreVisible());
    }

    if (_changeMask & ContentsScalingFiltersChange)
    {
      _layer->SetContentsScalingFilters(ContentsMinificationFilter(), ContentsMagnificationFilter());
    }

    if (_changeMask & ContentsOpaqueChange)
    {
      _layer->SetContentsOpaque(ContentsOpaque());
    }

    if (_changeMask & BackfaceVisibilityChange)
    {
      _layer->SetBackfaceVisibility(BackfaceVisibility());
    }

    if (_changeMask & BackgroundColorChange)
    {
      _layer->SetBackgroundColor(BackgroundColor());
    }

    if (_changeMask & OpacityChange)
    {
      _layer->SetOpacity(Opacity());
    }

    if (_changeMask & SolidColorChange)
    {
      _layer->SetSolidColor(_solidColor);
    }

    if (_changeMask & FilterChange)
    {
      _layer->SetFilters(Filters());
    }

    if (_changeMask & BackingStoreChange)
    {
      _layer->SetBackingStore(_backingStore.get());
    }

    if (_changeMask & DebugVisualsChange)
    {
      _layer->SetShowDebugBorder(IsShowingDebugBorder());
      _layer->SetDebugBorderColor(DebugBorderColor());
      _layer->SetDebugBorderWidth(DebugBorderWidth());
    }

    if (_changeMask & RepaintCountChange)
    {
      _layer->SetShowRepaintCounter(IsShowingRepaintCounter());
      _layer->SetRepaintCount(RepaintCount());
    }

    if (_changeMask & ContentChange)
    {
      _layer->SetContentsLayer(_contentsLayer);
    }

    if (_changeMask & (AnimationChange | TransformChange | BackdropLayerChange))
    {
      // The individual transform properties that don't animate keep their static values.
      auto &client = GraphicsLayer::Client();
      _animations.SetTranslate(client.TransformMatrixForProperty(web::AnimatedProperty::Translate));
      _animations.SetRotate(client.TransformMatrixForProperty(web::AnimatedProperty::Rotate));
      _animations.SetScale(client.TransformMatrixForProperty(web::AnimatedProperty::Scale));
      _animations.SetTransform(client.TransformMatrixForProperty(web::AnimatedProperty::Transform));

      // Backdrop filter animations filter the backdrop layer, not this one.
      auto layerAnimations = _animations;
      TextureMapperAnimations backdropAnimations;
      std::erase_if(layerAnimations.Animations(),
                    [&](const TextureMapperAnimation &animation)
                    {
                      if (animation.Keyframes().Property() != web::AnimatedProperty::WebkitBackdropFilter)
                      {
                        return false;
                      }
                      backdropAnimations.Add(animation);
                      return true;
                    });
      _layer->SetAnimations(layerAnimations);
      if (_backdropLayer)
      {
        _backdropLayer->SetAnimations(backdropAnimations);
      }
    }

    if (_changeMask & AnimationStarted)
    {
      GraphicsLayer::Client().NotifyAnimationStarted(this, {}, _animationStartTime);
    }

    _changeMask = NoChanges;
  }

  void GraphicsLayerTextureMapper::FlushCompositingState(const RectF &rect) noexcept
  {
    FlushCompositingStateForThisLayerOnly();
    UpdateVisibleRects(rect);

    auto now = web::html::EventLoop::Current().Now();

    if (MaskLayer())
    {
      MaskLayer()->FlushCompositingState(rect);
    }
    if (ReplicaLayer())
    {
      ReplicaLayer()->FlushCompositingState(rect);
      Downcast<GraphicsLayerTextureMapper>(*ReplicaLayer()).Layer().ApplyAnimationsRecursively(now);
    }
    if (_backdropLayer)
    {
      _backdropLayer->ApplyAnimationsRecursively(now);
    }
    for (auto &child : Children())
    {
      child->FlushCompositingState(rect);
    }
  }

  void GraphicsLayerTextureMapper::UpdateVisibleRects(const RectF &rect) noexcept
  {
    _layerTransform.SetLocalTransform(Transform());
    _layerTransform.SetAnchorPoint(AnchorPoint());
    _layerTransform.SetPosition(PointF(Position() - BoundsOrigin()));
    _layerTransform.SetSize(Size());
    _layerTransform.SetFlattening(!Preserves3D());
    _layerTransform.SetChildrenTransform(ChildrenTransform());
    auto *parent = DynamicDowncast<GraphicsLayerTextureMapper>(Parent());
    _layerTransform.CombineTransforms(parent ? parent->_layerTransform.CombinedForChildren()
                                             : TransformationMatrix());

    // Non-invertible layers are not visible.
    auto inverse = _layerTransform.Combined().Inverse();
    if (!inverse)
    {
      _visibleRect = {};
      return;
    }

    // A projection of the rect (surface coordinates) onto the layer's plane (layer coordinates). The
    // resulting quad might be skewed and the result is the bounding box of this quad, so it might spread
    // further than the real visible area.
    RectF visibleRect(web::ClampedBoundsOfProjectedQuad(*inverse, QuadF(rect)));
    if (visibleRect.Width() >= web::LayoutUnit::NearlyMax().ToFloat()
        || visibleRect.Width() <= web::LayoutUnit::NearlyMin().ToFloat())
    {
      visibleRect.SetX(0);
      visibleRect.SetWidth(_size.Width());
    }
    if (visibleRect.Height() >= web::LayoutUnit::NearlyMax().ToFloat()
        || visibleRect.Height() <= web::LayoutUnit::NearlyMin().ToFloat())
    {
      visibleRect.SetY(0);
      visibleRect.SetHeight(_size.Height());
    }
    _visibleRect = EnclosingRectI(visibleRect);
  }

  void GraphicsLayerTextureMapper::UpdateBackingStoreIncludingSubLayers(TextureMapper &textureMapper) noexcept
  {
    UpdateBackingStoreIfNeeded(textureMapper);

    if (MaskLayer())
    {
      Downcast<GraphicsLayerTextureMapper>(*MaskLayer()).UpdateBackingStoreIfNeeded(textureMapper);
    }
    if (ReplicaLayer())
    {
      Downcast<GraphicsLayerTextureMapper>(*ReplicaLayer())
        .UpdateBackingStoreIncludingSubLayers(textureMapper);
    }
    for (auto &child : Children())
    {
      Downcast<GraphicsLayerTextureMapper>(*child).UpdateBackingStoreIncludingSubLayers(textureMapper);
    }
  }

  void GraphicsLayerTextureMapper::UpdateBackingStoreIfNeeded(TextureMapper &textureMapper) noexcept
  {
    if (!ShouldHaveBackingStore())
    {
      krys_debug_assert(!_backingStore);
      return;
    }
    krys_debug_assert(_backingStore);

    RectI dirtyRect = EnclosingRectI(RectF(PointF(), _size));
    if (!_needsDisplay)
    {
      dirtyRect.Intersect(EnclosingRectI(_needsDisplayRect));
    }

    // The tiles follow what's visible of the layer even when nothing in it changed.
    float scale = PageScaleFactor() * DeviceScaleFactor();
    _backingStore->UpdateContentsScale(scale);

    dirtyRect.Scale(scale);
    _backingStore->UpdateContents(textureMapper, *this, _size, dirtyRect, _visibleRect,
                                  ExpandedSizeI(GraphicsLayer::Client().EnclosingFrameViewVisibleSize()));

    _needsDisplay = false;
    _needsDisplayRect = {};
  }

  bool GraphicsLayerTextureMapper::ShouldHaveBackingStore() const noexcept
  {
    return DrawsContent() && ContentsAreVisible() && !_size.IsEmpty();
  }

  bool GraphicsLayerTextureMapper::AddAnimation(const web::GraphicsLayerKeyframeValueList &valueList,
                                                const web::GraphicsLayerAnimation *animation,
                                                const utf8_string &keyframesName, double timeOffset) noexcept
  {
    krys_debug_assert(!keyframesName.empty());

    if (!animation || animation->IsZeroDuration() || valueList.Size() < 2)
    {
      return false;
    }

    switch (valueList.Property())
    {
      case web::AnimatedProperty::Translate:
      case web::AnimatedProperty::Rotate:
      case web::AnimatedProperty::Scale:
      case web::AnimatedProperty::Transform:
      case web::AnimatedProperty::Opacity:
      case web::AnimatedProperty::Filter:    break;
      case web::AnimatedProperty::WebkitBackdropFilter:
        // Without a backdrop layer there's nothing to filter, so the animation runs on the page.
        if (!NeedsBackdrop())
        {
          return false;
        }
        break;
      default: return false;
    }

    if (valueList.Property() == web::AnimatedProperty::Filter
        || valueList.Property() == web::AnimatedProperty::WebkitBackdropFilter)
    {
      int32 listIndex = ValidateFilterOperations(valueList);
      if (listIndex < 0)
      {
        return false;
      }

      const auto &filters = static_cast<const web::GraphicsLayerFilterAnimationValue &>(
                              valueList.At(static_cast<size_t>(listIndex)))
                              .Value();
      // The animation of drop-shadow filter with currentColor isn't supported yet.
      if (filters.HasFilterOfType<web::FilterOperation::Type::DropShadowWithStyleColor>())
      {
        return false;
      }
      if (!FiltersCanBeComposited(filters))
      {
        return false;
      }
    }

    const auto currentTime = web::html::EventLoop::Current().Now();
    const auto offset = std::chrono::duration_cast<MonotonicTime::duration>(web::Seconds(timeOffset));
    _animations.Add(TextureMapperAnimation(keyframesName, valueList, *animation, currentTime - offset, {},
                                           TextureMapperAnimation::State::Playing));
    // _animationStartTime is the time of the first real frame of animation, now or delayed by a negative
    // offset.
    if (timeOffset > 0)
    {
      _animationStartTime = currentTime;
    }
    else
    {
      _animationStartTime = currentTime - offset;
    }
    NotifyChange(AnimationChange);
    NotifyChange(AnimationStarted);
    return true;
  }

  void GraphicsLayerTextureMapper::PauseAnimation(const utf8_string &animationName,
                                                  double timeOffset) noexcept
  {
    _animations.Pause(animationName, web::Seconds(timeOffset));
    NotifyChange(AnimationChange);
  }

  void GraphicsLayerTextureMapper::SuspendAnimations(MonotonicTime::duration time) noexcept
  {
    _animations.Suspend(time);
    NotifyChange(AnimationChange);
  }

  void GraphicsLayerTextureMapper::ResumeAnimations() noexcept
  {
    _animations.Resume(web::html::EventLoop::Current().Now());
    NotifyChange(AnimationChange);
  }

  void GraphicsLayerTextureMapper::RemoveAnimation(const utf8_string &animationName,
                                                   Maybe<web::AnimatedProperty>) noexcept
  {
    _animations.Remove(animationName);
    NotifyChange(AnimationChange);
  }

  bool GraphicsLayerTextureMapper::FiltersCanBeComposited(const web::FilterOperations &filters) noexcept
  {
    if (!filters.size())
    {
      return false;
    }

    return !filters.HasReferenceFilter();
  }

  bool GraphicsLayerTextureMapper::SetFilters(const web::FilterOperations &filters) noexcept
  {
    bool canCompositeFilters = FiltersCanBeComposited(filters);
    if (GraphicsLayer::Filters() == filters)
    {
      return canCompositeFilters;
    }

    if (canCompositeFilters)
    {
      if (!GraphicsLayer::SetFilters(filters))
      {
        return false;
      }
      NotifyChange(FilterChange);
    }
    else if (GraphicsLayer::Filters().size())
    {
      ClearFilters();
      NotifyChange(FilterChange);
    }

    return canCompositeFilters;
  }

  bool GraphicsLayerTextureMapper::SetBackdropFilters(const web::FilterOperations &filters) noexcept
  {
    bool canCompositeFilters = FiltersCanBeComposited(filters);
    if (_backdropFilters == filters)
    {
      return canCompositeFilters;
    }

    if (canCompositeFilters)
    {
      GraphicsLayer::SetBackdropFilters(filters);
    }
    else
    {
      ClearBackdropFilters();
    }

    NotifyChange(BackdropLayerChange);

    return canCompositeFilters;
  }

  void GraphicsLayerTextureMapper::SetBackdropFiltersRect(
    const web::FloatRoundedRect &backdropFiltersRect) noexcept
  {
    if (_backdropFiltersRect == backdropFiltersRect)
    {
      return;
    }

    GraphicsLayer::SetBackdropFiltersRect(backdropFiltersRect);
    NotifyChange(BackdropLayerChange);
  }
}
