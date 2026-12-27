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
      GraphicsLayer::UnparentAndClear(piece.Layer);
    }
    GraphicsLayer::UnparentAndClear(_root);
  }

  void FragmentLayers::Record(const RectF &rect) noexcept
  {
    const auto scale = DeviceScaleFactor();
    // Scaled as it's recorded, so that what's drawn in buffers is at the device's scale.
    DisplayListRecorder recorder(SizeF(_view.FrameRect().Size()) * scale);
    recorder.Scale(scale);
    recorder.Clip(rect);
    painting::FragmentPieceRecorder pieces(recorder);
    _view.PaintFragments(recorder, scale, &pieces);
    auto taken = pieces.Take();
    _recording = Recording {rect, scale, krys::move(taken), pieces.TakePlaced()};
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
      children.push_back(ShareRef(*layer.Layer));
    }
    for (auto &gone : last)
    {
      GraphicsLayer::UnparentAndClear(gone.Layer);
    }
    (void)_root->SetChildren(krys::move(children));
  }

  void FragmentLayers::SetNeedsDisplayIn(const PieceLayer &piece, const Region &region) noexcept
  {
    for (const auto &rect : region.Rects())
    {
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
    const auto changedRect = isAll ? view : RectF(changed.Region().Bounds());
    _recording = null;
    if (!changedRect.IsEmpty())
    {
      Record(changedRect);
      if (_recording->Placed != _placed)
      {
        // What's in another layer than it was has to go from that, wherever it is.
        if (!isAll)
        {
          isAll = true;
          Record(view);
        }
        _placed = _recording->Placed;
      }
      MatchLayers();
    }
    for (const auto &piece : _layers)
    {
      if (isAll)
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
    if (!_recording || !_recording->Rect.Contains(inView)
        || _recording->DeviceScaleFactor != DeviceScaleFactor())
    {
      // It's shown more than has changed.
      Record(RectF(RectI({}, _view.FrameRect().Size())));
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
