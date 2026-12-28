#include "Krystal.Booey/Compositing/CompositedLayer.hpp"
#include "Krystal.Booey/Compositing/LayerContents.hpp"
#include "Krystal.Booey/Compositing/TextureMapper.hpp"
#include "Krystal.Core/Utils/SetForScope.hpp"
#include "Krystal.Web/Graphics/Layers/DepthOrder.hpp"

namespace krys::boo
{
  struct CompositedLayer::DrawState
  {
    TextureMapper &Mapper;
    /// @brief The opacity what's drawn next is drawn at: that of the layers above it that don't draw as a
    /// group.
    float Opacity {1};
    /// @brief The layer whose backdrop is being drawn, at which drawing stops: what's after it is above it.
    const CompositedLayer *BackdropOwner {nullptr};
    bool ReachedBackdropOwner {false};
  };

  /// @brief A layer that's flat in a 3D rendering context.
  struct CompositedLayer::LayerPlane
  {
    CompositedLayer *Layer {nullptr};
    /// @brief Whether it's only what the layer draws itself: what's in it is in the context too.
    bool IsAlone {false};
    /// @brief The opacity of what it's in.
    float Opacity {1};
  };

  namespace
  {
    /// @brief Layers fainter than this aren't drawn at all.
    constexpr float MinimumDrawnOpacity = 0.01f;
  }

  void CompositedLayer::Draw(TextureMapper &textureMapper) noexcept
  {
    Place({});
    DrawState state {.Mapper = textureMapper};
    DrawLayer(state);
  }

  void CompositedLayer::Place(const TransformationMatrix &parentTransform) noexcept
  {
    // An empty layer that clips draws nothing, nor do its descendants.
    if (Size().IsEmpty() && MasksToBounds())
    {
      return;
    }

    _placement = web::GraphicsLayerTransform::For(*this, parentTransform, CurrentTransform());
    if (auto *mask = MaskLayer())
    {
      Downcast<CompositedLayer>(*mask).Place(_placement.Layer);
    }
    for (auto &child : Children())
    {
      Downcast<CompositedLayer>(*child).Place(_placement.Children);
    }
  }

  bool CompositedLayer::FacesViewer() const noexcept
  {
    return BackfaceVisibility() || !_placement.Layer.IsBackFaceVisible();
  }

  bool CompositedLayer::IsDrawn() const noexcept
  {
    // Without children, a layer only draws its own contents; with them, it draws them whatever it draws
    // itself, unless it clips them to nothing.
    const bool hasChildren = !Children().empty();
    if (Size().IsEmpty() && (MasksToBounds() || MaskLayer() || !hasChildren))
    {
      return false;
    }
    if (!hasChildren && (!FacesViewer() || !ContentsAreVisible()))
    {
      return false;
    }
    return CurrentOpacity() >= MinimumDrawnOpacity;
  }

  bool CompositedLayer::DrawsAsGroup() const noexcept
  {
    // A layer that preserves 3D passes its opacity on to its descendants instead (they draw flattened).
    return (CurrentOpacity() < 1 && !Preserves3D()) || !CurrentFilters().empty() || MaskLayer()
           || GetBlendMode() != BlendMode::Normal || IsolatesBlending();
  }

  CompositedLayer &CompositedLayer::BackdropRoot() noexcept
  {
    // The nearest ancestor that composites its subtree on its own: at less than full opacity, filtered or
    // masked, or that says it is one.
    CompositedLayer *topmost = this;
    for (auto *ancestor = Parent(); ancestor; ancestor = ancestor->Parent())
    {
      auto &layer = Downcast<CompositedLayer>(*ancestor);
      if (layer.IsBackdropRoot() || layer.CurrentOpacity() < 1 || layer.MaskLayer()
          || !layer.CurrentFilters().empty())
      {
        return layer;
      }
      topmost = &layer;
    }
    return *topmost;
  }

  void CompositedLayer::DrawLayer(DrawState &state) noexcept
  {
    if (!IsDrawn())
    {
      return;
    }

    SetForScope opacity(state.Opacity, state.Opacity * CurrentOpacity());
    if (DrawsAsGroup())
    {
      DrawGroup(state);
    }
    else
    {
      DrawSelfAndChildren(state);
    }
  }

  void CompositedLayer::DrawGroup(DrawState &state) noexcept
  {
    // The subtree is drawn as one, filtered, then masked, and composited at the layer's opacity. A mask is
    // applied to a group of its own around the filtered one, clipped to the layer: the mask covers no more,
    // and the filtered group leaves its outsets out.
    auto &mapper = state.Mapper;
    auto *mask = MaskLayer() ? &Downcast<CompositedLayer>(*MaskLayer()) : nullptr;
    if (mask)
    {
      mapper.BeginClip(_placement.Layer, RoundedRect(RectF(PointF(), Size())));
      mapper.BeginGroup(state.Opacity, GetBlendMode(), {});
    }
    mapper.BeginGroup(mask ? 1.f : state.Opacity, mask ? BlendMode::Normal : GetBlendMode(),
                      CurrentFilters());
    {
      SetForScope opacity(state.Opacity, 1.f);
      DrawSelfAndChildren(state);
    }
    mapper.EndGroup();

    if (mask)
    {
      SetForScope opacity(state.Opacity, 1.f);
      mask->DrawAsMask(state);
      mapper.EndGroup();
      mapper.EndClip();
    }
  }

  void CompositedLayer::DrawAsMask(DrawState &state) noexcept
  {
    state.Mapper.SetMaskMode(true);
    DrawSelf(state);
    state.Mapper.SetMaskMode(false);
  }

  void CompositedLayer::DrawSelfAndChildren(DrawState &state) noexcept
  {
    if (Preserves3D())
    {
      DrawInDepthOrder(state);
      return;
    }
    if (NeedsBackdrop())
    {
      if (state.BackdropOwner == this)
      {
        state.ReachedBackdropOwner = true;
        return;
      }
      // A backdrop drawn for another layer leaves this one's out.
      if (!state.BackdropOwner)
      {
        DrawBackdrop(state);
      }
    }

    DrawSelf(state);

    if (Children().empty())
    {
      return;
    }
    auto &mapper = state.Mapper;
    const bool clips = (MasksToBounds() || ContentsRectClipsDescendants()) && !Preserves3D();
    if (clips)
    {
      if (ContentsRectClipsDescendants())
      {
        mapper.BeginClip(_placement.Layer, ContentsClippingRect());
      }
      else
      {
        // The bounds stay where the layer is as its contents scroll by its bounds origin.
        auto bounds = _placement.Layer;
        bounds.Translate(BoundsOrigin().X(), BoundsOrigin().Y());
        mapper.BeginClip(bounds, RoundedRect(RectF(PointF(), Size())));
      }
      if (mapper.ClipBounds().IsEmpty())
      {
        mapper.EndClip();
        return;
      }
    }

    for (auto &child : Children())
    {
      Downcast<CompositedLayer>(*child).DrawLayer(state);
      if (state.ReachedBackdropOwner)
      {
        break;
      }
    }

    if (clips)
    {
      mapper.EndClip();
    }
  }

  void CompositedLayer::AddDrawnQuads(List<QuadF> &quads) const noexcept
  {
    if (!IsDrawn())
    {
      return;
    }
    if (!Size().IsEmpty())
    {
      quads.push_back(_placement.Layer.MapQuad(QuadF(RectF(PointF(), Size()))));
    }
    if (MasksToBounds())
    {
      return;
    }
    for (const auto &child : Children())
    {
      Downcast<CompositedLayer>(*child).AddDrawnQuads(quads);
    }
  }

  RectF CompositedLayer::DrawnBounds() const noexcept
  {
    auto bounds = RectF(PointF(), Size());
    const auto inverse = _placement.Layer.Inverse();
    if (MasksToBounds() || Children().empty() || !inverse)
    {
      return bounds;
    }
    List<QuadF> quads;
    for (const auto &child : Children())
    {
      Downcast<CompositedLayer>(*child).AddDrawnQuads(quads);
    }
    for (const auto &quad : quads)
    {
      bounds.Unite(inverse->ProjectQuad(quad).BoundingBox());
    }
    return bounds;
  }

  void CompositedLayer::CollectPlanes(List<LayerPlane> &planes, float opacity) noexcept
  {
    planes.push_back({.Layer = this, .IsAlone = true, .Opacity = opacity});
    for (auto &child : Children())
    {
      auto &layer = Downcast<CompositedLayer>(*child);
      if (!layer.IsDrawn())
      {
        continue;
      }
      if (layer.Preserves3D() && !layer.DrawsAsGroup())
      {
        layer.CollectPlanes(planes, opacity * layer.CurrentOpacity());
      }
      else
      {
        planes.push_back({.Layer = &layer, .IsAlone = false, .Opacity = opacity});
      }
    }
  }

  void CompositedLayer::DrawInDepthOrder(DrawState &state) noexcept
  {
    List<LayerPlane> planes;
    CollectPlanes(planes, state.Opacity);
    List<web::PlaneInSpace> inSpace;
    inSpace.reserve(planes.size());
    for (const auto &plane : planes)
    {
      const auto &layer = *plane.Layer;
      inSpace.push_back({.ToView = layer._placement.Layer,
                         .Bounds = plane.IsAlone ? RectF(PointF(), layer.Size()) : layer.DrawnBounds()});
    }
    auto &mapper = state.Mapper;
    for (const auto &part : web::OrderByDepth(inSpace))
    {
      const auto &plane = planes[part.Plane];
      for (const auto &cut : part.Cuts)
      {
        mapper.BeginCut(cut);
      }
      {
        SetForScope opacity(state.Opacity, plane.Opacity);
        plane.IsAlone ? plane.Layer->DrawSelf(state) : plane.Layer->DrawLayer(state);
      }
      for (size_t index = 0; index < part.Cuts.size(); ++index)
      {
        mapper.EndClip();
      }
      if (state.ReachedBackdropOwner)
      {
        break;
      }
    }
  }

  void CompositedLayer::DrawBackdrop(DrawState &state) noexcept
  {
    // What's beneath the layer, from its backdrop root up to it, filtered, in its backdrop rect.
    const auto &rect = BackdropFiltersRect();
    const auto filters = CurrentBackdropFilters();
    if (rect.Rect().IsEmpty() || filters.empty())
    {
      return;
    }

    auto &mapper = state.Mapper;
    mapper.BeginClip(_placement.Layer, rect);
    mapper.BeginGroup(state.Opacity, BlendMode::Normal, filters, FilterEdgeMode::Duplicate);
    // Only what's behind its box is filtered; its corners apply to the result.
    mapper.BeginClip(_placement.Layer, RoundedRect(rect.Rect()));
    {
      SetForScope opacity(state.Opacity, 1.f);
      SetForScope owner(state.BackdropOwner, this);
      SetForScope reached(state.ReachedBackdropOwner, false);
      BackdropRoot().DrawSelfAndChildren(state);
    }
    mapper.EndClip();
    mapper.EndGroup();
    mapper.EndClip();
  }

  void CompositedLayer::DrawSelf(DrawState &state) noexcept
  {
    const RectF bounds(PointF(), Size());
    if (!FacesViewer() || !ContentsAreVisible() || bounds.IsEmpty())
    {
      return;
    }

    auto &mapper = state.Mapper;
    const auto &transform = _placement.Layer;
    const bool showsBorders = IsShowingDebugBorder();

    // A background colour stands in for what's painted.
    if (BackgroundColor().IsValid())
    {
      mapper.DrawSolidColor(bounds, transform, BackgroundColor().ColourWithAlphaMultipliedBy(state.Opacity),
                            true);
      if (showsBorders)
      {
        mapper.DrawBorder(_debugBorderColour, _debugBorderWidth, bounds, transform);
      }
    }
    else if (_backingStore)
    {
      _backingStore->Draw(mapper, bounds, transform, state.Opacity);
      if (showsBorders)
      {
        _backingStore->DrawDebugBorders(mapper, bounds, transform, _debugBorderColour, _debugBorderWidth);
      }
      if (IsShowingRepaintCounter())
      {
        _backingStore->DrawRepaintCount(mapper, bounds, transform, RepaintCount(), _debugBorderColour);
      }
    }

    // Then its contents, in its contents rect, clipped if the clip cuts them.
    const bool solid = _solidColour.IsValid() && _solidColour.IsVisible();
    if (!solid && !_contents)
    {
      return;
    }
    const auto &clip = ContentsClippingRect();
    const bool clipsContents = clip.IsRounded() || !clip.Rect().Contains(ContentsRect());
    if (clipsContents)
    {
      mapper.BeginClip(transform, clip);
    }
    if (solid)
    {
      mapper.DrawSolidColor(ContentsRect(), transform,
                            _solidColour.ColourWithAlphaMultipliedBy(state.Opacity), true);
    }
    else
    {
      mapper.SetScalingFilters(ContentsMinificationFilter(), ContentsMagnificationFilter());
      _contents->Draw(mapper, ContentsRect(), transform, state.Opacity);
      mapper.SetScalingFilters(web::GraphicsLayerScalingFilter::Linear,
                               web::GraphicsLayerScalingFilter::Linear);
    }
    if (clipsContents)
    {
      mapper.EndClip();
    }

    if (showsBorders)
    {
      if (solid)
      {
        mapper.DrawBorder(_debugBorderColour, _debugBorderWidth, ContentsRect(), transform);
      }
      else
      {
        _contents->DrawDebugBorder(mapper, _debugBorderColour, _debugBorderWidth, ContentsRect(), transform);
      }
    }
  }
}
