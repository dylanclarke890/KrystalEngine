#include "Krystal.Web/Page/FragmentLayers.hpp"
#include "Krystal.Core/Containers/HashMap.hpp"
#include "Krystal.Core/Containers/HashSet.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutBox.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContext.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContextStateSaver.hpp"
#include "Krystal.Web/Graphics/DisplayLists/DisplayList.hpp"
#include "Krystal.Web/Graphics/DisplayLists/DisplayListRecorder.hpp"
#include "Krystal.Web/HTML/Canvas/CanvasRenderingContext.hpp"
#include "Krystal.Web/HTML/Elements/HTMLCanvasElement.hpp"
#include "Krystal.Web/Page/ChangedArea.hpp"
#include "Krystal.Web/Page/Clients/WebClient.hpp"
#include "Krystal.Web/Page/Frame.hpp"
#include "Krystal.Web/Page/FrameView.hpp"
#include "Krystal.Web/Rendering/Layers/RenderLayerCompositor.hpp"
#include "Krystal.Web/Rendering/RenderView.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

namespace krys::web
{
  namespace
  {
    /// @brief Calls @p visit with each of @p layers and those in them, from the bottom one up.
    void VisitLayers(auto &layers, const auto &visit) noexcept
    {
      for (auto &layer : layers)
      {
        visit(layer);
        VisitLayers(layer.Children, visit);
      }
    }

    /// @brief What a layer for the box of @p node is called.
    KRYS_NODISCARD utf8_string NameFor(const Node *node) noexcept
    {
      const auto *element = node ? DynamicDowncast<Element>(*node) : nullptr;
      if (!element)
      {
        return u8"a box's fragments";
      }
      auto name = utf8_string(element->LocalName().View());
      if (const auto id = element->IdForStyleResolution(); !id.empty())
      {
        name += u8"#" + id;
      }
      return name;
    }

    /// @brief Whether the layer of @p owner 's box, in @p pieces, has its effects.
    KRYS_NODISCARD bool HasEffects(Span<const painting::FragmentPiece> pieces, const Node *owner) noexcept
    {
      return std::ranges::any_of(
        pieces,
        [&](const painting::FragmentPiece &piece)
        {
          return piece.Effects && (piece.Box->GeneratingNode() == owner || HasEffects(piece.Children, owner));
        });
    }

    /// @brief The piece in @p pieces whose layer in @p layers, which are those they were given, is @p layer.
    template <typename TLayer>
    KRYS_NODISCARD Pair<const TLayer *, const painting::FragmentPiece *>
      FindLayer(const List<TLayer> &layers, Span<const painting::FragmentPiece> pieces,
                const GraphicsLayer &layer) noexcept
    {
      for (size_t index = 0; index < layers.size(); ++index)
      {
        const auto *piece = index < pieces.size() ? &pieces[index] : nullptr;
        if (layers[index].Layer.get() == &layer)
        {
          return {&layers[index], piece};
        }
        const auto inIt = piece ? Span<const painting::FragmentPiece>(piece->Children)
                                : Span<const painting::FragmentPiece> {};
        if (auto found = FindLayer(layers[index].Children, inIt, layer); found.first)
        {
          return found;
        }
      }
      return {nullptr, nullptr};
    }
  }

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
    _recording = Recording {rect, scale, krys::move(taken), pieces.TakePlaced(), pieces.PaintsBackdrops()};
  }

  void FragmentLayers::RemoveLayers(PieceLayer &piece) noexcept
  {
    for (auto &child : piece.Children)
    {
      RemoveLayers(child);
    }
    piece.Children.clear();
    GraphicsLayer::UnparentAndClear(piece.Layer);
    while (!piece.Clips.empty())
    {
      GraphicsLayer::UnparentAndClear(piece.Clips.back());
      piece.Clips.pop_back();
    }
  }

  Ref<GraphicsLayer> FragmentLayers::ClipLayer(PieceLayer &piece, Span<const RoundedRect> shapes,
                                               const RectI &container) noexcept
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
    auto inner = ShareRef(*piece.Layer);
    for (size_t index = shapes.size(); index-- > 0;)
    {
      auto &layer = *piece.Clips[index];
      auto shape = shapes[index];
      if (!shape.IsRounded())
      {
        // It may go on for ever along an axis.
        auto rect = shape.Rect();
        rect.Intersect(RectF(container));
        shape = RoundedRect(rect);
      }
      layer.SetSize(SizeF(container.Size()));
      // What's in it is where it is in the container's space, not from its corner.
      layer.SetPosition(index ? PointF() : PointF(-container.Location()));
      layer.SetContentsClippingRect(shape);
      (void)layer.SetChildren({inner});
      inner = ShareRef(layer);
    }
    return inner;
  }

  namespace
  {
    /// @brief The smallest rect around @p rect whose edges are between pixels of a device at @p scale, so
    /// that a layer of it is as sharp as what's painted into it, or @p rect if that's too far out.
    KRYS_NODISCARD RectI AlignedToDevicePixels(const RectI &rect, float scale) noexcept
    {
      constexpr auto FurthestStep = 20;
      constexpr auto Tolerance = .001f;
      for (auto step = 1; step <= FurthestStep; ++step)
      {
        const auto inDevice = static_cast<float>(step) * scale;
        if (std::abs(inDevice - std::round(inDevice)) > Tolerance)
        {
          continue;
        }
        const auto before = [step](int32 edge)
        {
          return edge - ((edge % step) + step) % step;
        };
        const auto x = before(rect.X());
        const auto y = before(rect.Y());
        return RectI(x, y, -before(-rect.MaxX()) - x, -before(-rect.MaxY()) - y);
      }
      return rect;
    }
  }

  List<Ref<GraphicsLayer>> FragmentLayers::MatchLayers(Span<const painting::FragmentPiece> pieces,
                                                       List<PieceLayer> &layers,
                                                       const Container &container) noexcept
  {
    const auto scale = _recording->DeviceScaleFactor;
    auto last = std::exchange(layers, {});
    List<Ref<GraphicsLayer>> children;
    for (const auto &piece : pieces)
    {
      auto *node = piece.Box ? piece.Box->GeneratingNode() : nullptr;
      const auto it = std::ranges::find_if(last,
                                           [&](const PieceLayer &layer)
                                           {
                                             return layer.Layer && layer.HasBox == (piece.Box != nullptr)
                                                    && layer.HasCanvas == (piece.Canvas != nullptr)
                                                    && (!piece.Box || (node && layer.Box.get() == node));
                                           });
      auto &layer = layers.emplace_back();
      if (it != last.end())
      {
        layer = krys::move(*it);
        *it = {};
      }
      else
      {
        layer.Layer = GraphicsLayer::Create(_view.Frame().GetWebClient().GetGraphicsLayerFactory(), *this);
        layer.Layer->SetName(piece.Box ? NameFor(node) : utf8_string(u8"fragments between"));
        layer.Layer->SetAnchorPoint({});
        layer.HasCanvas = piece.Canvas != nullptr;
        layer.Layer->SetDrawsContent(!layer.HasCanvas);
        layer.Layer->SetNeedsDisplay();
        layer.HasBox = piece.Box != nullptr;
        if (node)
        {
          layer.Box = CreateWeakPtr<Node>(node);
        }
      }
      const auto isOwners = piece.Box && painting::IsOwnFragmentPiece(*piece.Box);
      auto *owner = isOwners ? node : container.Owner;
      layer.HasOwner = isOwners || container.HasOwner;
      layer.Owner = owner ? CreateWeakPtr<Node>(owner) : WeakPtr<Node> {};
      layer.IsInPage = container.IsInPage || piece.IsPage;

      const auto *effects = piece.Effects ? &*piece.Effects : nullptr;
      if (layer.ToContainer.has_value() != (effects != nullptr))
      {
        // It's painted in another space.
        layer.Rect = {};
        layer.Layer->SetNeedsDisplay();
      }
      auto rect = container.Rect;
      if (effects)
      {
        rect = EnclosingRectI(effects->Contents);
      }
      else if (piece.Bounds)
      {
        auto bounds = *piece.Bounds;
        bounds.Scale(1 / scale);
        rect.Intersect(EnclosingRectI(bounds));
      }
      rect = AlignedToDevicePixels(rect, scale);
      layer.ToContainer = effects ? Maybe<TransformationMatrix>(effects->ToContainer) : null;
      layer.ToView = effects ? container.ToView * effects->ToContainer : container.ToView;
      layer.IsFlat =
        container.IsFlat && (!effects || (effects->ToContainer.IsAffine() && !effects->IsInPerspective));
      if (rect != layer.Rect)
      {
        layer.Rect = rect;
        layer.Layer->SetSize(SizeF(rect.Size()));
        layer.Layer->SetNeedsDisplay();
      }
      // What clips it has its container's origin.
      const auto isClipped = effects && !effects->Clips.empty();
      auto position = isClipped ? PointF() : PointF(-container.Rect.Location());
      auto transform = TransformationMatrix {};
      const auto flat = effects && effects->ToContainer.IsAffine()
                          ? Maybe<AffineTransform>(effects->ToContainer.ToAffineTransform())
                          : null;
      if (effects && (!flat || !flat->IsIdentityOrTranslation()))
      {
        transform = effects->ToContainer;
        transform.Translate(static_cast<double>(rect.X()), static_cast<double>(rect.Y()));
      }
      else
      {
        position.MoveBy(PointF(rect.Location()));
        if (flat)
        {
          position.Move(static_cast<float>(flat->E()), static_cast<float>(flat->F()));
        }
      }
      layer.Layer->SetPreserves3D(effects && effects->Preserves3D);
      (void)layer.Layer->SetFilters(effects ? effects->Filters : List<krys::FilterFunction> {});
      (void)layer.Layer->SetBackdropFilters(effects ? effects->BackdropFilters
                                                    : List<krys::FilterFunction> {});
      auto backdropRect = effects ? effects->BackdropRect : RoundedRect {};
      backdropRect.Move(SizeF(-static_cast<float>(rect.X()), -static_cast<float>(rect.Y())));
      layer.Layer->SetBackdropFiltersRect(backdropRect);
      layer.Layer->SetIsBackdropRoot(effects && effects->IsBackdropRoot);
      layer.Layer->SetBackfaceVisibility(!effects || !effects->HidesBackface);
      layer.Layer->SetPosition(position);
      layer.Layer->SetTransform(transform);
      layer.Layer->SetOpacity(effects ? effects->Opacity : 1.f);
      if (auto *canvas = piece.Canvas)
      {
        auto contents = effects->Contents;
        contents.MoveBy(-PointF(rect.Location()));
        auto clip = piece.CanvasClip;
        clip.Move(SizeF(-static_cast<float>(rect.X()), -static_cast<float>(rect.Y())));
        const auto filter =
          piece.IsPixelated ? GraphicsLayerScalingFilter::Nearest : GraphicsLayerScalingFilter::Linear;
        layer.Layer->SetContentsRect(contents);
        layer.Layer->SetContentsClippingRect(clip);
        layer.Layer->SetContentsMinificationFilter(filter);
        layer.Layer->SetContentsMagnificationFilter(filter);
        canvas->RenderingContext()->SetContentsToLayer(*layer.Layer);
      }
      (void)layer.Layer->SetChildren(
        MatchLayers(piece.Children, layer.Children,
                    {.Rect = rect,
                     .ToView = effects && effects->Preserves3D ? layer.ToView : layer.ToView.To2dTransform(),
                     .IsFlat = layer.IsFlat,
                     .IsInPage = layer.IsInPage,
                     .Owner = owner,
                     .HasOwner = layer.HasOwner}));
      children.push_back(
        ClipLayer(layer, effects ? Span<const RoundedRect>(effects->Clips) : Span<const RoundedRect> {},
                  container.Rect));
    }
    for (auto &gone : last)
    {
      RemoveLayers(gone);
    }
    return children;
  }

  void FragmentLayers::SetNeedsDisplayIn(const PieceLayer &piece, const TransformationMatrix &toView,
                                         const Region &region) noexcept
  {
    // FIXME: Only what shows there of one in perspective.
    const auto fromView = piece.IsFlat ? toView.ToAffineTransform().Inverse() : null;
    for (auto rect : region.Rects())
    {
      rect = fromView ? EnclosingRectI(fromView->MapRect(RectF(rect))) : piece.Rect;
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
    HashMap<const GraphicsLayer *, TransformationMatrix> lastPlaces;
    VisitLayers(_layers, [&](const PieceLayer &piece)
                { lastPlaces.insert_or_assign(piece.Layer.get(), piece.ToView); });
    if (isAll || !changedRect.IsEmpty() || !changed.ChangedLayers().empty())
    {
      Record(isAll ? null : Maybe<RectF>(changedRect));
      // A layer that isn't painted by itself has what's changed about it in it.
      if (!isAll
          && std::ranges::any_of(changed.ChangedLayers(), [&](const WeakPtr<Node> &owner)
                                 { return !HasEffects(_recording->Pieces, owner.get()); }))
      {
        isAll = true;
        Record(null);
      }
      _paintsBackdrops = _recording->PaintsBackdrops;
      if (!isAll && _paintsBackdrops)
      {
        // FIXME: Only those that what's changed is under.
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
      (void)_root->SetChildren(
        MatchLayers(_recording->Pieces, _layers, {.Rect = RectI({}, _view.FrameRect().Size())}));
    }
    // A box that could have a layer may not, in a filter, say.
    HashSet<const Node *> owners;
    VisitLayers(_layers, [&](const PieceLayer &piece) { owners.insert(piece.Owner.get()); });
    isAll = isAll
            || std::ranges::any_of(changed.Parts(), [&](const ChangedArea::Part &part)
                                   { return part.HasOwner && !owners.contains(part.Owner.get()); });
    VisitLayers(_layers,
                [&](const PieceLayer &piece)
                {
                  const auto lastPlace = lastPlaces.find(piece.Layer.get());
                  const auto hasMoved = lastPlace != lastPlaces.end() && lastPlace->second != piece.ToView;
                  if (isAll || (hasMoved && !piece.IsFlat && !changedRect.IsEmpty()))
                  {
                    piece.Layer->SetNeedsDisplay();
                    return;
                  }
                  const auto repaint = [&](const Region &region)
                  {
                    SetNeedsDisplayIn(piece, piece.ToView, region);
                    if (hasMoved)
                    {
                      // It may have changed before that.
                      SetNeedsDisplayIn(piece, lastPlace->second, region);
                    }
                  };
                  repaint(changed.Anywhere());
                  for (const auto &part : changed.Parts())
                  {
                    const auto *owner = part.Owner.get();
                    if (part.HasOwner != piece.HasOwner || piece.Owner.get() != owner)
                    {
                      continue;
                    }
                    if (piece.HasBox && !piece.ToContainer)
                    {
                      // It may be filtered as it's painted, and so further than where it is.
                      piece.Layer->SetNeedsDisplay();
                      return;
                    }
                    repaint(part.Region);
                  }
                });
    const auto page =
      std::ranges::find_if(_layers, [](const PieceLayer &piece) { return piece.IsInPage && piece.HasBox; });
    if (page != _layers.end())
    {
      if (const auto last = lastPlaces.find(page->Layer.get());
          last != lastPlaces.end() && last->second != page->ToView)
      {
        // The scrollbars are over it.
        for (auto over = page + 1; over != _layers.end(); ++over)
        {
          over->Layer->SetNeedsDisplay();
        }
      }
    }
    _root->FlushCompositingState(view);
    return *_root;
  }

  bool FragmentLayers::ShowDrawn(const HTMLCanvasElement &canvas) noexcept
  {
    auto isShown = false;
    VisitLayers(_layers,
                [&](const PieceLayer &piece)
                {
                  if (piece.HasCanvas && piece.Box.get() == &canvas)
                  {
                    piece.Layer->SetContentsNeedsDisplay();
                    isShown = true;
                  }
                });
    // Its pixels are in the backdrops that are painted.
    return isShown && !_paintsBackdrops;
  }

  void FragmentLayers::PaintContents(const GraphicsLayer &layer, GraphicsContext &context, const RectF &clip,
                                     EnumSet<GraphicsLayerPaintBehavior>) noexcept
  {
    const auto *painted = FindLayer(_layers, Span<const painting::FragmentPiece> {}, layer).first;
    if (!painted)
    {
      return;
    }
    auto inView = clip;
    inView.MoveBy(PointF(painted->Rect.Location()));
    inView = painted->ToView.MapRect(inView);
    // Between pixels, as it may be turned.
    constexpr auto Slack = .01f;
    const auto frame = SizeF(_view.FrameRect().Size());
    const auto isRecorded = [&]
    {
      if (!_recording || _recording->DeviceScaleFactor != DeviceScaleFactor())
      {
        return false;
      }
      // One in perspective is recorded whole.
      if (!painted->IsFlat || (!_recording->Rect && !painted->IsInPage))
      {
        return true;
      }
      auto recorded = _recording->Rect.value_or(painting::FragmentPieceRecorder::AroundView(frame));
      recorded.Inflate(Slack);
      return recorded.Contains(inView);
    };
    if (!isRecorded())
    {
      // It's shown more than has changed. In the page, what's beside that is likely to be next.
      auto rect = Maybe<RectF> {};
      if (painted->IsInPage)
      {
        rect = painting::FragmentPieceRecorder::AroundView(frame);
        rect->SetY(inView.Y());
        rect->SetHeight(inView.Height());
        rect->Unite(inView);
      }
      Record(rect);
    }
    const auto *piece =
      FindLayer(_layers, Span<const painting::FragmentPiece>(_recording->Pieces), layer).second;
    if (!piece)
    {
      return;
    }
    GraphicsContextStateSaver stateSaver(context);
    context.Clip(clip);
    context.Translate(-static_cast<float>(painted->Rect.X()), -static_cast<float>(painted->Rect.Y()));
    context.Scale(1 / _recording->DeviceScaleFactor);
    for (const auto &contents : piece->Contents)
    {
      GraphicsContextStateSaver contentsStateSaver(context);
      context.DrawDisplayList(*contents);
    }
  }

  bool FragmentLayers::IsTrackingRepaints() const noexcept
  {
    // FIXME: Not the render tree's to say.
    auto *renderView = _view.GetRenderViewForUpdate();
    return renderView
           && static_cast<const GraphicsLayerClient &>(renderView->Compositor()).IsTrackingRepaints();
  }

  float FragmentLayers::DeviceScaleFactor() const noexcept
  {
    const auto *document = _view.Frame().Document();
    return document ? document->DeviceScaleFactor() : 1.f;
  }
}
