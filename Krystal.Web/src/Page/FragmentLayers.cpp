#include "Krystal.Web/Page/FragmentLayers.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutBox.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContext.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContextStateSaver.hpp"
#include "Krystal.Web/Graphics/DisplayLists/DisplayList.hpp"
#include "Krystal.Web/Graphics/DisplayLists/DisplayListRecorder.hpp"
#include "Krystal.Web/Page/ChangedArea.hpp"
#include "Krystal.Web/Page/Clients/WebClient.hpp"
#include "Krystal.Web/Page/Frame.hpp"
#include "Krystal.Web/Page/FrameView.hpp"

#include <algorithm>
#include <utility>

namespace krys::web
{
  FragmentLayers::FragmentLayers(FrameView &view, GraphicsLayerFactory &factory) noexcept
      : _view(view), _root(GraphicsLayer::Create(&factory, *this))
  {
    _root->SetName(u8"fragments");
  }

  FragmentLayers::~FragmentLayers() noexcept
  {
    for (auto &piece : _layers)
    {
      RemoveLayers(piece);
    }
    GraphicsLayer::UnparentAndClear(_root);
  }

  void FragmentLayers::Record(const Maybe<RectF> &rect) noexcept
  {
    const auto scale = DeviceScaleFactor();
    // Scaled as it's recorded, so that what's drawn in buffers is at the device's scale.
    DisplayListRecorder recorder(SizeF(_view.FrameRect().Size()) * scale);
    recorder.Scale(scale);
    recorder.Clip(rect.value_or(RectF({}, SizeF(_view.FrameRect().Size()))));
    painting::FragmentPieceRecorder pieces(recorder, rect, scale);
    _view.PaintFragments(recorder, scale, &pieces);
    auto taken = pieces.Take();
    _recording = Recording {rect, scale, krys::move(taken), pieces.TakePlaced()};
  }

  void FragmentLayers::RemoveLayers(PieceLayer &piece) noexcept
  {
    GraphicsLayer::UnparentAndClear(piece.Layer);
    while (!piece.Clips.empty())
    {
      GraphicsLayer::UnparentAndClear(piece.Clips.back());
      piece.Clips.pop_back();
    }
  }

  Ref<GraphicsLayer> FragmentLayers::ClipLayer(PieceLayer &piece, Span<const RoundedRect> shapes) noexcept
  {
    while (piece.Clips.size() > shapes.size())
    {
      GraphicsLayer::UnparentAndClear(piece.Clips.back());
      piece.Clips.pop_back();
    }
    while (piece.Clips.size() < shapes.size())
    {
      auto layer = GraphicsLayer::Create(_view.Frame().GetWebClient().GetGraphicsLayerFactory(), *this);
      layer->SetName(u8"a clip");
      layer->SetContentsRectClipsDescendants(true);
      piece.Clips.push_back(krys::move(layer));
    }
    const auto view = RectF({}, SizeF(_view.FrameRect().Size()));
    auto inner = ShareRef(*piece.Layer);
    for (size_t index = shapes.size(); index-- > 0;)
    {
      auto &layer = *piece.Clips[index];
      auto shape = shapes[index];
      if (!shape.IsRounded())
      {
        // It may go on for ever along an axis.
        auto rect = shape.Rect();
        rect.Intersect(view);
        shape = RoundedRect(rect);
      }
      layer.SetSize(view.Size());
      layer.SetContentsClippingRect(shape);
      (void)layer.SetChildren({inner});
      inner = ShareRef(layer);
    }
    return inner;
  }

  void FragmentLayers::MatchLayers() noexcept
  {
    const auto view = RectI({}, _view.FrameRect().Size());
    const auto scale = _recording->DeviceScaleFactor;
    auto last = std::exchange(_layers, {});
    size_t shared = 0;
    List<Ref<GraphicsLayer>> children;
    for (const auto &piece : _recording->Pieces)
    {
      auto *owner = piece.Box ? piece.Box->GeneratingNode() : nullptr;
      size_t others = shared;
      auto it = std::ranges::find_if(last,
                                     [&](const PieceLayer &layer)
                                     {
                                       if (!layer.Layer || layer.HasOwner != (piece.Box != nullptr))
                                       {
                                         return false;
                                       }
                                       return piece.Box ? owner && layer.Owner.get() == owner : !others--;
                                     });
      auto &layer = _layers.emplace_back();
      if (it != last.end())
      {
        layer = krys::move(*it);
        *it = {};
      }
      else
      {
        layer.Layer = GraphicsLayer::Create(_view.Frame().GetWebClient().GetGraphicsLayerFactory(), *this);
        layer.Layer->SetName(piece.Box ? u8"a box's fragments" : u8"fragments between");
        layer.Layer->SetDrawsContent(true);
        layer.Layer->SetNeedsDisplay();
        layer.HasOwner = piece.Box != nullptr;
        if (owner)
        {
          layer.Owner = CreateWeakPtr<Node>(owner);
        }
      }
      shared += !piece.Box && it == last.end();
      auto rect = view;
      if (const auto &effects = piece.Effects)
      {
        rect = EnclosingRectI(effects->Contents);
        if (layer.ToView != effects->ToView || rect != layer.Rect)
        {
          layer.ToView = effects->ToView;
          // What only moves it stays its position.
          const auto isMoved = effects->ToView.IsIdentityOrTranslation();
          auto position = PointF(rect.Location());
          if (isMoved)
          {
            position.Move(static_cast<float>(effects->ToView.E()), static_cast<float>(effects->ToView.F()));
          }
          layer.Layer->SetAnchorPoint({});
          layer.Layer->SetPosition(isMoved ? position : PointF());
          layer.Layer->SetTransform(
            isMoved
              ? TransformationMatrix()
              : TransformationMatrix(AffineTransform(effects->ToView).Translate(PointF(rect.Location()))));
        }
        layer.Layer->SetOpacity(effects->Opacity);
        if (rect != layer.Rect)
        {
          layer.Rect = rect;
          layer.Layer->SetSize(SizeF(rect.Size()));
          layer.Layer->SetNeedsDisplay();
        }
        children.push_back(ClipLayer(layer, effects->Clips));
        continue;
      }
      if (layer.ToView)
      {
        layer.ToView = null;
        layer.Rect = {};
        layer.Layer->SetTransform({});
        layer.Layer->SetOpacity(1);
        layer.Layer->SetNeedsDisplay();
      }
      if (piece.Bounds)
      {
        auto bounds = *piece.Bounds;
        bounds.Scale(1 / scale);
        rect.Intersect(EnclosingRectI(bounds));
      }
      if (rect != layer.Rect)
      {
        layer.Rect = rect;
        layer.Layer->SetPosition(PointF(rect.Location()));
        layer.Layer->SetSize(SizeF(rect.Size()));
        layer.Layer->SetNeedsDisplay();
      }
      children.push_back(ClipLayer(layer, {}));
    }
    for (auto &gone : last)
    {
      RemoveLayers(gone);
    }
    (void)_root->SetChildren(krys::move(children));
  }

  void FragmentLayers::SetNeedsDisplayIn(const PieceLayer &piece, const Region &region) noexcept
  {
    const auto fromView = piece.ToView ? piece.ToView->Inverse() : null;
    for (auto rect : region.Rects())
    {
      if (piece.ToView)
      {
        rect = fromView ? EnclosingRectI(fromView->MapRect(RectF(rect))) : piece.Rect;
      }
      if (auto inLayer = Intersection(rect, piece.Rect); !inLayer.IsEmpty())
      {
        inLayer.MoveBy(-piece.Rect.Location());
        piece.Layer->SetNeedsDisplayInRect(RectF(inLayer));
      }
    }
  }

  GraphicsLayer &FragmentLayers::Update() noexcept
  {
    const auto size = SizeF(_view.FrameRect().Size());
    const auto view = RectF({}, size);
    _root->SetSize(size);
    const auto changed = _view.TakeChangedArea();
    auto isAll = changed.IsAll() || _layers.empty();
    const auto changedRect = RectF(changed.Region().Bounds());
    _recording = null;
    List<Pair<const GraphicsLayer *, Maybe<AffineTransform>>> lastPlaces;
    for (const auto &piece : _layers)
    {
      lastPlaces.push_back({piece.Layer.get(), piece.ToView});
    }
    if (isAll || !changedRect.IsEmpty() || !changed.ChangedLayers().empty())
    {
      Record(isAll ? null : Maybe<RectF>(changedRect));
      // A layer that isn't painted by itself has what's changed about it in it.
      if (!isAll
          && std::ranges::any_of(changed.ChangedLayers(),
                                 [&](const WeakPtr<Node> &owner)
                                 {
                                   return std::ranges::none_of(
                                     _recording->Pieces, [&](const painting::FragmentPiece &piece)
                                     { return piece.Effects && piece.Box->GeneratingNode() == owner.get(); });
                                 }))
      {
        isAll = true;
        Record(null);
      }
      if (_recording->Placed != _placed)
      {
        // What's in another layer than it was has to go from that, wherever it is.
        if (!isAll)
        {
          isAll = true;
          Record(null);
        }
        _placed = _recording->Placed;
      }
      MatchLayers();
    }
    for (const auto &piece : _layers)
    {
      // Where what's changed was in it isn't known once it's moved.
      const auto last =
        std::ranges::find_if(lastPlaces, [&](const auto &place) { return place.first == piece.Layer.get(); });
      const auto hasMoved = piece.ToView && last != lastPlaces.end() && last->second != piece.ToView;
      if (isAll || (hasMoved && !changedRect.IsEmpty()))
      {
        piece.Layer->SetNeedsDisplay();
        continue;
      }
      SetNeedsDisplayIn(piece, changed.Anywhere());
      for (const auto &part : changed.Parts())
      {
        const auto *owner = part.Owner.get();
        // A box that could have a layer may not, in a group, say.
        const auto isInAny = part.HasOwner
                             && std::ranges::none_of(_layers, [&](const PieceLayer &layer)
                                                     { return owner && layer.Owner.get() == owner; });
        if (isInAny || (part.HasOwner == piece.HasOwner && piece.Owner.get() == owner))
        {
          SetNeedsDisplayIn(piece, part.Region);
        }
      }
    }
    _root->FlushCompositingState(view);
    return *_root;
  }

  void FragmentLayers::PaintContents(const GraphicsLayer &layer, GraphicsContext &context, const RectF &clip,
                                     EnumSet<GraphicsLayerPaintBehavior>) noexcept
  {
    const auto it =
      std::ranges::find_if(_layers, [&](const PieceLayer &piece) { return piece.Layer.get() == &layer; });
    if (it == _layers.end())
    {
      return;
    }
    auto inView = clip;
    inView.MoveBy(PointF(it->Rect.Location()));
    if (it->ToView)
    {
      inView = it->ToView->MapRect(inView);
    }
    // Between pixels, as it may be turned.
    constexpr auto Slack = .01f;
    auto recorded = _recording && _recording->Rect ? *_recording->Rect : RectF {};
    recorded.Inflate(Slack);
    if (!_recording || (_recording->Rect && !recorded.Contains(inView))
        || _recording->DeviceScaleFactor != DeviceScaleFactor())
    {
      // It's shown more than has changed.
      Record(null);
    }
    const auto index = static_cast<size_t>(it - _layers.begin());
    if (index >= _recording->Pieces.size())
    {
      return;
    }
    GraphicsContextStateSaver stateSaver(context);
    context.Clip(clip);
    context.Translate(-static_cast<float>(it->Rect.X()), -static_cast<float>(it->Rect.Y()));
    context.Scale(1 / _recording->DeviceScaleFactor);
    for (const auto &contents : _recording->Pieces[index].Contents)
    {
      GraphicsContextStateSaver contentsStateSaver(context);
      context.DrawDisplayList(*contents);
    }
  }

  float FragmentLayers::DeviceScaleFactor() const noexcept
  {
    const auto *document = _view.Frame().Document();
    return document ? document->DeviceScaleFactor() : 1.f;
  }
}
