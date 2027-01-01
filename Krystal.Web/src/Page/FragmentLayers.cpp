#include "Krystal.Web/Page/FragmentLayers.hpp"
#include "Krystal.Core/Containers/HashMap.hpp"
#include "Krystal.Core/Containers/HashSet.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Hashing/FastHash.hpp"
#include "Krystal.Core/Types/Pair.hpp"
#include "Krystal.Core/Utils/ScopeExit.hpp"
#include "Krystal.Web/Animation/Keyframes/BlendingKeyframes.hpp"
#include "Krystal.Web/Animation/Keyframes/LayerKeyframes.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutBox.hpp"
#include "Krystal.Web/CSS/Transforms/Computed/Rotate.hpp"
#include "Krystal.Web/CSS/Transforms/Computed/Scale.hpp"
#include "Krystal.Web/CSS/Transforms/Computed/Transform.hpp"
#include "Krystal.Web/CSS/Transforms/Computed/Translate.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/DOM/Nodes/PseudoElement.hpp"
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
#include "Krystal.Web/Painting/Layers/LayerQueries.hpp"
#include "Krystal.Web/Painting/Layers/ScrollerLayers.hpp"
#include "Krystal.Web/Platform/Scrolling/ScrollbarTheme.hpp"
#include "Krystal.Web/Rendering/Layers/RenderLayerCompositor.hpp"
#include "Krystal.Web/Rendering/RenderView.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <ranges>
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

    /// @brief Has all of the layer of @p piece painted again, or only @p rect of it, with what masks it.
    template <typename TLayer>
    void SetNeedsDisplay(const TLayer &piece, const Maybe<RectF> &rect = null) noexcept
    {
      for (auto *layer : {piece.Layer.get(), piece.Mask.get()})
      {
        if (layer)
        {
          rect ? layer->SetNeedsDisplayInRect(*rect) : layer->SetNeedsDisplay();
        }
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

    /// @brief The piece in @p pieces whose layer in @p layers, which are those they were given, is @p layer.
    template <typename TLayer>
    KRYS_NODISCARD Pair<const TLayer *, const painting::FragmentPiece *>
      FindLayer(const List<TLayer> &layers, Span<const painting::FragmentPiece> pieces,
                const GraphicsLayer &layer) noexcept
    {
      for (size_t index = 0; index < layers.size(); ++index)
      {
        const auto *piece = index < pieces.size() ? &pieces[index] : nullptr;
        if (layers[index].Layer.get() == &layer || layers[index].Mask.get() == &layer)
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

  class FragmentLayers::LayersAround final
  {
    KRYS_NON_COPY_MOVABLE(LayersAround);

  public:
    /// @brief The layers of what's painted in a box's own, or in the view: those whose own that is, as one in
    /// columns may have several, and of those in them the ones that may show what's around others'.
    struct Inside
    {
      SmallList<const PieceLayer *, 1> Holders;
      List<const PieceLayer *> Around;
    };

  private:
    /// @brief What a layer that's no box's is in, and over.
    struct OverKey
    {
      const void *Container {nullptr};
      bool IsInScroller {false};
      const void *Over {nullptr};

      KRYS_NODISCARD size_t Hash() const noexcept
      {
        return CombineFastHashes(Container, IsInScroller, Over);
      }

      KRYS_NODISCARD bool operator==(const OverKey &) const noexcept = default;
    };

    const List<PieceLayer> &_layers;
    bool _isFound {false};
    HashMap<Pair<const void *, bool>, Inside> _inside;
    HashMap<OverKey, SmallList<const PieceLayer *, 1>> _over;

  public:
    explicit LayersAround(const List<PieceLayer> &layers) noexcept : _layers(layers)
    {
    }

    /// @brief Those in what @p placed is in, or null if it has no layer.
    KRYS_NODISCARD const Inside *In(const painting::PlacedInPiece &placed) noexcept
    {
      Find();
      const auto it = _inside.find({placed.Container, placed.Container && placed.IsInScroller});
      return it != _inside.end() ? &it->second : nullptr;
    }

    /// @brief Those there over the same box as @p placed.
    KRYS_NODISCARD Span<const PieceLayer *const> Over(const painting::PlacedInPiece &placed) noexcept
    {
      Find();
      const auto it =
        _over.find({placed.Container, placed.Container && placed.IsInScroller, placed.Over.Node});
      return it != _over.end() ? Span<const PieceLayer *const>(it->second) : Span<const PieceLayer *const> {};
    }

  private:
    void Find() noexcept
    {
      if (std::exchange(_isFound, true))
      {
        return;
      }
      Add(_layers, nullptr, false);
      VisitLayers(_layers,
                  [&](const PieceLayer &layer)
                  {
                    const auto *node = layer.Box.get();
                    if (node && layer.ToContainer && !layer.HasCanvas && !layer.IsScrollbars)
                    {
                      Add(layer.Children, node, layer.IsScroller).Holders.push_back(&layer);
                    }
                  });
    }

    Inside &Add(const List<PieceLayer> &layers, const void *container, bool isInScroller) noexcept
    {
      auto &inside = _inside[{container, isInScroller}];
      for (const auto &layer : layers)
      {
        if (!layer.HasBox || !layer.ToContainer)
        {
          inside.Around.push_back(&layer);
        }
        if (!layer.HasBox)
        {
          _over[{container, isInScroller, layer.Over.Node}].push_back(&layer);
        }
      }
      return inside;
    }
  };

  FragmentLayers::FragmentLayers(FrameView &view, GraphicsLayerFactory &factory) noexcept
      : _view(view), _root(GraphicsLayer::Create(&factory, *this))
  {
    _root->SetName(u8"fragments");
  }

  FragmentLayers::~FragmentLayers() noexcept
  {
    for (auto &piece : _layers | std::views::reverse)
    {
      RemoveLayers(piece);
    }
    GraphicsLayer::UnparentAndClear(_root);
  }

  void FragmentLayers::Record(const Maybe<RectF> &rect, bool skipsPage) noexcept
  {
    const auto scale = DeviceScaleFactor();
    // Scaled as it's recorded, so that what's drawn in buffers is at the device's scale.
    DisplayListRecorder recorder(SizeF(_view.FrameRect().Size()) * scale);
    recorder.Scale(scale);
    recorder.Clip(rect.value_or(RectF({}, SizeF(_view.FrameRect().Size()))));
    painting::FragmentPieceRecorder pieces(recorder, rect, scale);
    if (skipsPage)
    {
      pieces.SkipPage();
    }
    pieces.Keep(_kept);
    if (_keepsBlendedWhole)
    {
      pieces.KeepBlendedWhole();
    }
    _view.PaintFragments(recorder, scale, &pieces);
    auto taken = pieces.Take();
    _recording = Recording {rect,
                            scale,
                            krys::move(taken),
                            pieces.TakePlaced(),
                            pieces.TakeBackdrops(),
                            skipsPage,
                            pieces.TakeStaying(),
                            pieces.BlendsAcross()};
  }

  bool FragmentLayers::MovePage() noexcept
  {
    const auto page = std::ranges::find_if(_layers, [](const PieceLayer &layer)
                                           { return layer.IsPage && layer.ToContainer; });
    if (page == _layers.end())
    {
      return false;
    }
    const auto from = page->ToContainer->ToAffineTransform();
    const auto scrolledBy =
      painting::LayerScrollOffset(ToLayoutSize(LayoutPoint(_view.GetScrollPosition())), DeviceScaleFactor());
    const auto distance = SizeF(-scrolledBy.Width() - static_cast<float>(from.E()),
                                -scrolledBy.Height() - static_cast<float>(from.F()));
    MoveLayer(*page, distance);
    VisitLayers(page->Children,
                [&](PieceLayer &layer)
                {
                  if (layer.StaysInView && !layer.IsSticky)
                  {
                    MoveLayer(layer, -distance);
                  }
                });
    return true;
  }

  bool FragmentLayers::MoveScrolled(const ChangedArea &changed, bool hasPageMoved) noexcept
  {
    if ((hasPageMoved && !MovePage()) || !MoveScrollers(changed.Scrolled()))
    {
      return false;
    }
    MoveSticky();
    return true;
  }

  void FragmentLayers::MoveLayer(PieceLayer &layer, const SizeF &distance) noexcept
  {
    const auto moved = TransformationMatrix(AffineTransform().Translate(
      static_cast<double>(distance.Width()), static_cast<double>(distance.Height())));
    auto position = layer.Layer->Position();
    position.Move(distance.Width(), distance.Height());
    layer.Layer->SetPosition(position);
    // It's only moved in that, so the order doesn't matter.
    layer.ToContainer = moved * *layer.ToContainer;
    const auto toView = layer.ToView * moved;
    if (const auto fromView = layer.ToView.Inverse())
    {
      const auto movedInView = toView * *fromView;
      VisitLayers(layer.Children, [&](PieceLayer &child) { child.ToView = movedInView * child.ToView; });
    }
    layer.ToView = toView;
  }

  void FragmentLayers::MoveSticky() noexcept
  {
    auto hasSticky = false;
    VisitLayers(_layers, [&](const PieceLayer &layer) { hasSticky = hasSticky || layer.IsSticky; });
    if (!hasSticky)
    {
      return;
    }
    const auto offsets = _view.StickyOffsets();
    const auto move = [&](this const auto &self, List<PieceLayer> &layers, LayoutSize scrolled) -> void
    {
      for (auto &layer : layers)
      {
        auto inIt = scrolled;
        if (layer.IsPage)
        {
          inIt = ToLayoutSize(LayoutPoint(_view.GetScrollPosition()));
        }
        else if (layer.IsScroller)
        {
          inIt = _view.LayeredScrollOffset(*layer.Box).value_or(LayoutSize {});
        }
        else if (layer.IsSticky)
        {
          const auto it = offsets.find(layer.Box.get());
          auto offset = it == offsets.end() ? LayoutSize {} : it->second;
          if (layer.StaysInView)
          {
            // It's kept in the view, and moved from there with its anchor.
            offset += scrolled;
          }
          const auto stuckBy = painting::LayerStickyOffset(offset, scrolled, DeviceScaleFactor());
          MoveLayer(layer, stuckBy - layer.StuckBy);
          layer.StuckBy = stuckBy;
        }
        if (layer.StaysInView)
        {
          inIt = {};
        }
        self(layer.Children, inIt);
      }
    };
    move(_layers, {});
  }

  bool FragmentLayers::MoveScrollers(const List<WeakPtr<Node>> &scrollers) noexcept
  {
    HashSet<const Node *> moved;
    VisitLayers(_layers,
                [&](PieceLayer &layer)
                {
                  const auto *node = layer.Box.get();
                  if (!layer.IsScroller
                      || std::ranges::none_of(scrollers, [&](const WeakPtr<Node> &scroller)
                                              { return scroller.get() == node; }))
                  {
                    return;
                  }
                  if (const auto scrolled = _view.LayeredScrollOffset(*node))
                  {
                    const auto scrolledBy = painting::LayerScrollOffset(*scrolled, DeviceScaleFactor());
                    MoveLayer(layer, layer.ScrolledBy - scrolledBy);
                    layer.ScrolledBy = scrolledBy;
                    moved.insert(node);
                  }
                });
    return moved.size() == scrollers.size();
  }

  void FragmentLayers::RemoveLayers(PieceLayer &piece) noexcept
  {
    // From the last, which moves none of those that are still to go.
    for (auto &child : piece.Children | std::views::reverse)
    {
      RemoveLayers(child);
    }
    piece.Children.clear();
    if (piece.RunsAnimations && piece.Target)
    {
      _unanimated.push_back(*piece.Target);
    }
    if (piece.Mask)
    {
      piece.Layer->SetMaskLayer(nullptr);
      GraphicsLayer::Clear(piece.Mask);
    }
    GraphicsLayer::UnparentAndClear(piece.Layer);
    PutInPerspective(piece, null, {});
    while (!piece.Clips.empty())
    {
      GraphicsLayer::UnparentAndClear(piece.Clips.back());
      piece.Clips.pop_back();
    }
  }

  void FragmentLayers::MaskLayer(PieceLayer &piece, bool isMasked) noexcept
  {
    if (isMasked == (piece.Mask != nullptr))
    {
      return;
    }
    if (isMasked)
    {
      piece.Mask = GraphicsLayer::Create(_view.Frame().GetWebClient().GetGraphicsLayerFactory(), *this);
      piece.Mask->SetName(u8"a mask");
      piece.Mask->SetDrawsContent(true);
      piece.Layer->SetMaskLayer(piece.Mask);
    }
    else
    {
      piece.Layer->SetMaskLayer(nullptr);
      GraphicsLayer::Clear(piece.Mask);
    }
    // What's painted into it was masked itself, or is now.
    SetNeedsDisplay(piece);
  }

  void FragmentLayers::PutInPerspective(PieceLayer &piece, const Maybe<TransformationMatrix> &perspective,
                                        PointF position) noexcept
  {
    if (!perspective)
    {
      if (piece.Perspective)
      {
        GraphicsLayer::UnparentAndClear(piece.Perspective);
      }
      return;
    }
    if (!piece.Perspective)
    {
      piece.Perspective =
        GraphicsLayer::Create(_view.Frame().GetWebClient().GetGraphicsLayerFactory(), *this);
      piece.Perspective->SetName(u8"a perspective");
      piece.Perspective->SetPreserves3D(true);
      piece.Perspective->SetAnchorPoint({});
    }
    piece.Perspective->SetPosition(position);
    piece.Perspective->SetTransform(*perspective);
    (void)piece.Perspective->SetChildren({ShareRef(*piece.Layer)});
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
    auto inner = ShareRef(piece.Perspective ? *piece.Perspective : *piece.Layer);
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
    /// @brief The pixels that are wholly in @p rect.
    KRYS_NODISCARD Region PixelsWithin(const RectF &rect) noexcept
    {
      auto pixels = EnclosingRectI(rect);
      if (RectF(pixels) != rect)
      {
        pixels.Inflate(-1);
      }
      return pixels.IsEmpty() ? Region {} : Region(pixels);
    }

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

  namespace
  {
    /// @brief What each of the transform properties of @p style does by itself, for a box whose reference box
    /// is @p size large.
    KRYS_NODISCARD HashMap<AnimatedProperty, TransformationMatrix>
      OwnTransformsOf(const css::ComputedStyle &style, const SizeF &size) noexcept
    {
      const auto matrixOf = [](const Maybe<TransformOperation> &operation)
      {
        auto matrix = TransformationMatrix {};
        if (operation)
        {
          operation->Apply(matrix);
        }
        return matrix;
      };
      const auto zoom = style.UsedZoomForLength();
      auto transform = TransformationMatrix {};
      css::ToPlatform<css::computed::Transform> {}(style.Transform(), size, zoom).Apply(transform);
      HashMap<AnimatedProperty, TransformationMatrix> transforms;
      transforms.insert_or_assign(AnimatedProperty::Transform, transform);
      transforms.insert_or_assign(
        AnimatedProperty::Translate,
        matrixOf(css::ToPlatform<css::computed::Translate> {}(style.Translate(), size, zoom)));
      transforms.insert_or_assign(AnimatedProperty::Rotate,
                                  matrixOf(css::ToPlatform<css::computed::Rotate> {}(style.Rotate(), size)));
      transforms.insert_or_assign(AnimatedProperty::Scale,
                                  matrixOf(css::ToPlatform<css::computed::Scale> {}(style.Scale(), size)));
      return transforms;
    }
  }

  List<Ref<GraphicsLayer>> FragmentLayers::MatchLayers(Span<const painting::FragmentPiece> pieces,
                                                       List<PieceLayer> &layers,
                                                       const Container &container) noexcept
  {
    const auto scale = _recording->DeviceScaleFactor;
    const auto isOf = [](const PieceLayer &layer, const painting::FragmentPiece &piece)
    {
      const auto *node = piece.Box ? piece.Box->GeneratingNode() : nullptr;
      return layer.Layer && layer.HasBox == (piece.Box != nullptr) && layer.IsScroller == piece.IsScroller
             && layer.IsScrollbars == piece.IsScrollbars && layer.HasCanvas == (piece.Canvas != nullptr)
             && layer.HasNode == (node != nullptr)
             && layer.Over == piece.Over
             // Those without a node keep their order, or all of it is painted again.
             && (!node || layer.Box.get() == node);
    };
    // They're mostly the ones that there were, which stay where they are.
    auto areSame = layers.size() == pieces.size();
    for (size_t index = 0; areSame && index < pieces.size(); ++index)
    {
      areSame = isOf(layers[index], pieces[index]);
    }
    auto last = areSame ? List<PieceLayer> {} : std::exchange(layers, {});
    layers.reserve(pieces.size());
    // By their node's, or what they're over, in order.
    HashMap<const void *, SmallList<size_t, 1>> lastOf;
    for (size_t index = 0; index < last.size(); ++index)
    {
      const void *node = last[index].HasBox ? last[index].Box.get() : last[index].Over.Node;
      lastOf[node].push_back(index);
    }
    List<Ref<GraphicsLayer>> children;
    children.reserve(pieces.size());
    for (size_t index = 0; index < pieces.size(); ++index)
    {
      const auto &piece = pieces[index];
      auto *node = piece.Box ? piece.Box->GeneratingNode() : nullptr;
      auto *found = static_cast<PieceLayer *>(nullptr);
      if (const auto its = lastOf.find(piece.Box ? static_cast<const void *>(node) : piece.Over.Node);
          its != lastOf.end())
      {
        const auto it = std::ranges::find_if(its->second, [&](size_t at) { return isOf(last[at], piece); });
        found = it != its->second.end() ? &last[*it] : nullptr;
      }
      auto &layer = areSame ? layers[index] : layers.emplace_back();
      if (areSame || found)
      {
        if (!areSame)
        {
          layer = krys::move(*found);
          *found = {};
        }
        if (piece.IsKept)
        {
          // It's as it was.
          children.push_back(ShareRef(*layer.Outermost));
          continue;
        }
      }
      else
      {
        layer.Layer = GraphicsLayer::Create(_view.Frame().GetWebClient().GetGraphicsLayerFactory(), *this);
        layer.Layer->SetName(piece.Box ? NameFor(node) + (piece.IsScrollbars ? u8" scrollbars" : u8"")
                                       : utf8_string(u8"fragments between"));
        layer.Layer->SetAnchorPoint({});
        layer.HasCanvas = piece.Canvas != nullptr;
        layer.Layer->SetDrawsContent(!layer.HasCanvas);
        layer.Layer->SetNeedsDisplay();
        layer.HasBox = piece.Box != nullptr;
        if (node)
        {
          layer.Box = CreateWeakPtr<Node>(node);
          layer.HasNode = true;
        }
      }
      const auto isOwners = piece.Box && painting::IsOwnFragmentPiece(*piece.Box);
      auto *owner = isOwners ? node : container.Owner;
      // What changes in a box that has no node can't be said to be in its layer, as in a `::backdrop`'s.
      layer.HasOwner = isOwners ? node != nullptr : container.HasOwner;
      layer.Owner = owner ? CreateWeakPtr<Node>(owner) : WeakPtr<Node> {};
      layer.IsInPage = container.IsInPage || piece.IsPage;
      layer.IsPage = piece.IsPage;
      layer.StaysInView = piece.StaysInView;
      layer.IsSticky = piece.IsSticky;
      layer.StuckBy = piece.StuckBy;
      layer.IsScroller = piece.IsScroller;
      layer.ScrolledBy = piece.ScrolledBy;
      layer.IsScrollbars = piece.IsScrollbars;
      layer.ScrollerBox = piece.ScrollerBox;
      layer.IsInScroller = container.IsInScroller || piece.IsScroller;

      layer.Bounds = piece.Bounds;
      layer.Over = piece.Over;

      const auto *effects = piece.Effects.get();
      if (piece.IsPage && !effects->Clips.empty())
      {
        _pageInView = effects->Clips.front().Rect();
      }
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
        SetNeedsDisplay(layer);
      }
      MaskLayer(layer, effects && effects->Mask);
      const auto target = isOwners && effects && !piece.IsScroller && !piece.IsScrollbars
                            ? painting::StyleableOf(*piece.Box)
                            : Maybe<css::Styleable> {};
      layer.Target = target ? Maybe<css::WeakStyleable>(css::WeakStyleable(*target)) : null;
      const auto *animated = effects && effects->Animated ? &*effects->Animated : nullptr;
      layer.Animated = animated ? CreateUnique<AnimatedLayer>(AnimatedLayer {
                                    *animated, OwnTransformsOf(piece.Box->Style(), animated->ReferenceSize)})
                                : nullptr;
      // What clips it has its container's origin.
      const auto isClipped = effects && !effects->Clips.empty();
      auto position = isClipped ? PointF() : PointF(-container.Rect.Location());
      auto transform = TransformationMatrix {};
      auto anchor = Point3F {};
      const TransformationMatrix *perspective = nullptr;
      auto perspectivePosition = PointF {};
      const auto flat = effects && effects->ToContainer.IsAffine()
                          ? Maybe<AffineTransform>(effects->ToContainer.ToAffineTransform())
                          : null;
      if (animated && !rect.IsEmpty())
      {
        // About its origin, which the animation's transforms are too.
        const auto &origin = animated->Origin;
        anchor = {(origin.X() - static_cast<float>(rect.X())) / static_cast<float>(rect.Width()),
                  (origin.Y() - static_cast<float>(rect.Y())) / static_cast<float>(rect.Height()),
                  origin.Z()};
        transform = animated->Matrix;
        if (animated->Perspective)
        {
          perspective = &*animated->Perspective;
          perspectivePosition = std::exchange(position, PointF());
        }
        position.MoveBy(PointF(rect.Location()));
        position.MoveBy(animated->Location);
      }
      else if (effects && (!flat || !flat->IsIdentityOrTranslation()))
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
      layer.Layer->SetBlendMode(effects ? effects->Blend : BlendMode::Normal);
      layer.Layer->SetIsolatesBlending(effects && effects->IsolatesBlending);
      layer.Layer->SetBackfaceVisibility(!effects || !effects->HidesBackface);
      layer.Layer->SetAnchorPoint(anchor);
      layer.Layer->SetPosition(position);
      layer.Layer->SetTransform(transform);
      PutInPerspective(layer, perspective ? Maybe<TransformationMatrix>(*perspective) : null,
                       perspectivePosition);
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
                     .IsInScroller = layer.IsInScroller,
                     .Owner = owner,
                     .HasOwner = layer.HasOwner}));
      layer.Outermost =
        ClipLayer(layer, effects ? Span<const RoundedRect>(effects->Clips) : Span<const RoundedRect> {},
                  container.Rect);
      children.push_back(ShareRef(*layer.Outermost));
    }
    // From the last, which moves none of those that are still to go.
    for (auto &gone : last | std::views::reverse)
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
        SetNeedsDisplay(piece, RectF(inLayer));
      }
    }
  }

  void FragmentLayers::AddNoted() noexcept
  {
    if (!_recording->Rect)
    {
      _backdrops = _recording->Backdrops;
      _staying = _recording->Staying;
      return;
    }
    // Those in what wasn't painted are as they were.
    const auto add = [](List<painting::PlacedInPiece> &to, const List<painting::PlacedInPiece> &from)
    {
      for (const auto &noted : from)
      {
        const auto last = std::ranges::find_if(to,
                                               [&](const painting::PlacedInPiece &other)
                                               {
                                                 return other.Node == noted.Node
                                                        && other.Container == noted.Container
                                                        && other.IsInScroller == noted.IsInScroller;
                                               });
        if (last == to.end())
        {
          to.push_back(noted);
        }
        else if (noted.Node || !noted.Bounds || !last->Bounds)
        {
          last->Bounds = noted.Bounds;
        }
        else
        {
          // Which background it is isn't known.
          last->Bounds->Unite(*noted.Bounds);
        }
      }
    };
    add(_backdrops, _recording->Backdrops);
    add(_staying, _recording->Staying);
  }

  Maybe<Region> FragmentLayers::AreaOf(LayersAround &around,
                                       const painting::PlacedInPiece &backdrop) const noexcept
  {
    if (!backdrop.Bounds)
    {
      return null;
    }
    auto bounds = *backdrop.Bounds;
    bounds.Scale(1 / DeviceScaleFactor());
    auto area = Maybe<Region>(Region {});
    VisitAround(around, backdrop,
                [&](const PieceLayer &layer)
                {
                  if (area && layer.IsFlat)
                  {
                    area->Unite(Region(EnclosingRectI(layer.ToView.MapRect(bounds))));
                    return;
                  }
                  area = null;
                });
    return area;
  }

  Region FragmentLayers::RepaintBackdrops(LayersAround &around, Region changed,
                                          bool isAnywhere) const noexcept
  {
    auto repainted = Region {};
    SmallList<const painting::PlacedInPiece *, 8> left;
    for (const auto &backdrop : _backdrops)
    {
      left.push_back(&backdrop);
    }
    // One may be under another.
    for (auto isAny = true; isAny;)
    {
      isAny = false;
      for (auto *&backdrop : left)
      {
        if (!backdrop)
        {
          continue;
        }
        const auto area = AreaOf(around, *backdrop);
        if (!isAnywhere && area && !area->Intersects(changed))
        {
          continue;
        }
        const auto painted = RepaintPlaced(around, {*std::exchange(backdrop, nullptr), true});
        changed.Unite(painted);
        repainted.Unite(painted);
        isAny = true;
      }
    }
    return repainted;
  }

  Region FragmentLayers::RepaintLayers(const ChangedArea &changed) const noexcept
  {
    if (changed.RepaintedLayers().empty() && changed.ChangedLayers().empty() && changed.Parts().empty()
        && !changed.RepaintsUnlayered())
    {
      return {};
    }
    HashSet<const Node *> layered;
    HashSet<const Node *> withEffects;
    VisitLayers(_layers,
                [&](const PieceLayer &layer)
                {
                  if (const auto *owner = layer.HasOwner ? layer.Owner.get() : nullptr)
                  {
                    layered.insert(owner);
                  }
                  if (const auto *node = layer.ToContainer ? layer.Box.get() : nullptr)
                  {
                    withEffects.insert(node);
                  }
                });
    const auto owns = [&](const Node *node)
    {
      return node && layered.contains(node);
    };
    HashSet<const Node *> owners;
    auto isUnlayered = changed.RepaintsUnlayered();
    const auto add = [&](const Node *node)
    {
      if (owns(node))
      {
        owners.insert(node);
        return;
      }
      // It has none of its own after all, as it's in something painted as a whole, so it's in that of what's
      // around it: or none, as is what's in the top layer.
      isUnlayered = true;
      while (node && !owns(node))
      {
        const auto *pseudoElement = DynamicDowncast<PseudoElement>(*node);
        node = pseudoElement ? pseudoElement->HostElement() : node->ParentInComposedTree();
      }
      if (node)
      {
        owners.insert(node);
      }
    };
    for (const auto &owner : changed.RepaintedLayers())
    {
      add(owner.get());
    }
    for (const auto &owner : changed.ChangedLayers())
    {
      const auto *node = owner.get();
      if (!node || !withEffects.contains(node))
      {
        add(node);
      }
    }
    for (const auto &part : changed.Parts())
    {
      if (part.HasOwner && !owns(part.Owner.get()))
      {
        add(part.Owner.get());
      }
    }
    auto repainted = Region {};
    if (owners.empty() && !isUnlayered)
    {
      return repainted;
    }
    VisitLayers(_layers,
                [&](const PieceLayer &layer)
                {
                  if (layer.HasOwner ? owners.contains(layer.Owner.get()) : isUnlayered)
                  {
                    SetNeedsDisplay(layer);
                    if (layer.IsFlat)
                    {
                      repainted.Unite(Region(EnclosingRectI(layer.ToView.MapRect(RectF(layer.Rect)))));
                    }
                  }
                });
    return repainted;
  }

  void FragmentLayers::RecordWith(const Region &repainted, RectF &changedRect) noexcept
  {
    auto inView = repainted;
    inView.Intersect(Region(RectI({}, _view.FrameRect().Size())));
    if (inView.IsEmpty() || changedRect.Contains(RectF(inView.Bounds())))
    {
      return;
    }
    // What's drawn between pixels takes from those beside it.
    constexpr auto Margin = 8.f;
    auto rect = RectF(inView.Bounds());
    rect.Inflate(Margin);
    changedRect.Unite(rect);
    Record(changedRect);
  }

  void FragmentLayers::FindKept(const ChangedArea &changed, bool hasScrolled) noexcept
  {
    const auto view = RectF({}, SizeF(_view.FrameRect().Size()));
    _kept.clear();
    HashSet<const Node *> repeated;
    HashSet<const void *> others;
    for (const auto &part : changed.Parts())
    {
      others.insert(part.Owner.get());
    }
    for (const auto &owner : changed.ChangedLayers())
    {
      others.insert(owner.get());
    }
    for (const auto &backdrop : _backdrops)
    {
      others.insert(backdrop.Container);
    }
    VisitLayers(
      _layers,
      [&](const PieceLayer &piece)
      {
        const auto *node = piece.Box.get();
        if (!node || !piece.ToContainer || piece.HasCanvas || piece.IsPage || piece.IsScroller
            || piece.IsScrollbars || !piece.Children.empty() || piece.Owner.get() != node)
        {
          return;
        }
        const auto inView = piece.ToView.MapRect(RectF(piece.Rect));
        // What wasn't in the view may not have been painted, and may have come into it.
        if ((hasScrolled && piece.IsFlat && !view.Contains(inView))
            || (!changed.Anywhere().IsEmpty()
                && (!piece.IsFlat || changed.Anywhere().Intersects(Region(EnclosingRectI(inView))))))
        {
          return;
        }
        if (!others.contains(node) && !_kept.try_emplace(node, piece.Bounds).second)
        {
          // One in columns may have several.
          repeated.insert(node);
        }
      });
    for (const auto *node : repeated)
    {
      _kept.erase(node);
    }
  }

  bool FragmentLayers::AreLayersOf(const List<PieceLayer> &layers,
                                   Span<const painting::FragmentPiece> pieces) const noexcept
  {
    const auto scale = _recording->DeviceScaleFactor;
    return std::ranges::equal(
      layers, pieces,
      [&](const PieceLayer &layer, const painting::FragmentPiece &piece)
      {
        const auto *node = piece.Box ? piece.Box->GeneratingNode() : nullptr;
        if (!layer.Layer || layer.HasBox != (piece.Box != nullptr) || layer.HasNode != (node != nullptr)
            || (node && layer.Box.get() != node) || layer.Bounds != piece.Bounds)
        {
          return false;
        }
        if (piece.IsKept)
        {
          return layer.Children.empty();
        }
        const auto &effects = piece.Effects;
        return layer.IsScroller == piece.IsScroller && layer.IsScrollbars == piece.IsScrollbars
               && layer.IsPage == piece.IsPage && layer.HasCanvas == (piece.Canvas != nullptr)
               && layer.ToContainer.has_value() == (effects != nullptr)
               && (!effects
                   || (*layer.ToContainer == effects->ToContainer
                       && layer.Rect == AlignedToDevicePixels(EnclosingRectI(effects->Contents), scale)
                       && (layer.Mask != nullptr) == (effects->Mask != nullptr)))
               && AreLayersOf(layer.Children, piece.Children);
      });
  }

  bool FragmentLayers::KeptStayInPlace(const List<PieceLayer> &layers,
                                       Span<const painting::FragmentPiece> pieces) const noexcept
  {
    const auto isKept = [](const painting::FragmentPiece &piece)
    {
      return piece.IsKept;
    };
    HashMap<const Node *, SmallList<const PieceLayer *, 1>> layersOf;
    if (std::ranges::any_of(pieces,
                            [](const painting::FragmentPiece &piece) { return !piece.Children.empty(); }))
    {
      for (const auto &layer : layers)
      {
        if (const auto *node = layer.Box.get())
        {
          layersOf[node].push_back(&layer);
        }
      }
    }
    const auto layerOf = [&](const painting::FragmentPiece &piece) -> const PieceLayer *
    {
      const auto its = layersOf.find(piece.Box ? piece.Box->GeneratingNode() : nullptr);
      if (its == layersOf.end())
      {
        return nullptr;
      }
      const auto it = std::ranges::find_if(
        its->second, [&](const PieceLayer *layer)
        { return layer->IsScroller == piece.IsScroller && layer->IsScrollbars == piece.IsScrollbars; });
      return it != its->second.end() ? *it : nullptr;
    };
    return std::ranges::all_of(pieces,
                               [&](const painting::FragmentPiece &piece)
                               {
                                 if (piece.Children.empty())
                                 {
                                   return true;
                                 }
                                 const auto *layer = layerOf(piece);
                                 if (!layer)
                                 {
                                   return std::ranges::none_of(piece.Children, isKept);
                                 }
                                 const auto isInPlace =
                                   layer->ToContainer && piece.Effects
                                   && *layer->ToContainer == piece.Effects->ToContainer
                                   && layer->Rect
                                        == AlignedToDevicePixels(EnclosingRectI(piece.Effects->Contents),
                                                                 _recording->DeviceScaleFactor)
                                   && layer->Layer->Preserves3D() == piece.Effects->Preserves3D;
                                 return (isInPlace || std::ranges::none_of(piece.Children, isKept))
                                        && KeptStayInPlace(layer->Children, piece.Children);
                               });
  }

  List<FragmentLayers::PlacedOtherwise> FragmentLayers::FindPlacedOtherwise() const noexcept
  {
    const auto &placed = _recording->Placed;
    List<PlacedOtherwise> otherwise;
    SmallList<bool, 64> isMatched;
    isMatched.resize(_placed.size(), false);

    // Where the same things were, in order, and how many of those have been matched from the first on.
    struct Places
    {
      SmallList<size_t, 1> Indices;
      size_t First {0};
    };

    HashMap<size_t, Places> places;
    const auto keyOf = [](const painting::PlacedInPiece &piece)
    {
      return CombineFastHashes(piece.Node, piece.Container, piece.IsOwn, piece.IsInScroller);
    };
    const auto findSame = [&](const painting::PlacedInPiece &now)
    {
      if (places.empty())
      {
        for (size_t last = 0; last < _placed.size(); ++last)
        {
          places[keyOf(_placed[last])].Indices.push_back(last);
        }
      }
      const auto it = places.find(keyOf(now));
      if (it == places.end())
      {
        return _placed.size();
      }
      auto &same = it->second;
      while (same.First < same.Indices.size() && isMatched[same.Indices[same.First]])
      {
        ++same.First;
      }
      for (auto at = same.First; at < same.Indices.size(); ++at)
      {
        if (const auto last = same.Indices[at]; !isMatched[last] && _placed[last].IsSame(now))
        {
          return last;
        }
      }
      return _placed.size();
    };
    // The last that something painted before each was at: what was after that is over it now, or was under
    // it.
    size_t furthest = 0;
    for (size_t index = 0; index < placed.size(); ++index)
    {
      const auto &now = placed[index];
      auto last = index;
      if (last >= _placed.size() || isMatched[last] || !_placed[last].IsSame(now))
      {
        last = findSame(now);
      }
      if (last == _placed.size())
      {
        otherwise.push_back({now, true});
        continue;
      }
      isMatched[last] = true;
      const auto isInOrder = last >= furthest;
      furthest = std::max(furthest, last);
      // A box's own has a layer to itself, which is put in order with it.
      if (!now.IsOwn && (!isInOrder || !_placed[last].IsInSamePiece(now)))
      {
        otherwise.push_back({_placed[last]});
        otherwise.push_back({now});
      }
    }
    for (size_t last = 0; last < _placed.size(); ++last)
    {
      if (!isMatched[last])
      {
        otherwise.push_back({_placed[last], true});
      }
    }
    return otherwise;
  }

  Maybe<Region> FragmentLayers::AreaAroundOwn(const Node &node, const Region &changed) const noexcept
  {
    const auto *element = DynamicDowncast<Element>(node);
    auto area = element ? _view.PaintedAreaOf(*element) : null;
    if (area)
    {
      area->Unite(changed);
    }
    return area;
  }

  void FragmentLayers::VisitAround(LayersAround &around, const painting::PlacedInPiece &own,
                                   const auto &visit) noexcept
  {
    const auto *inside = around.In(own);
    if (!inside)
    {
      return;
    }
    for (const auto *holder : inside->Holders)
    {
      visit(*holder);
    }
    for (const auto *layer : inside->Around)
    {
      // A box's own that does nothing may show what's in it, which is in one that it isn't known to be in.
      if (!layer->HasBox || !own.Bounds || (own.Node && layer->Box.get() == own.Node))
      {
        visit(*layer);
      }
    }
  }

  Region FragmentLayers::RepaintPlaced(LayersAround &around, const PlacedOtherwise &otherwise) const noexcept
  {
    const auto &placed = otherwise.Placed;
    auto inView = Region {};
    const auto repaint = [&](const PieceLayer &layer)
    {
      auto rect = layer.Rect;
      if (placed.Bounds)
      {
        auto bounds = *placed.Bounds;
        bounds.Scale(1 / DeviceScaleFactor());
        rect.Intersect(EnclosingRectI(bounds));
      }
      if (rect.IsEmpty())
      {
        return;
      }
      if (layer.IsFlat)
      {
        inView.Unite(Region(EnclosingRectI(layer.ToView.MapRect(RectF(rect)))));
      }
      rect.MoveBy(-layer.Rect.Location());
      SetNeedsDisplay(layer, RectF(rect));
    };
    if (otherwise.IsUnmatched)
    {
      VisitAround(around, placed, repaint);
      return inView;
    }
    if (placed.Container && !placed.Index)
    {
      // The first of what's in it is painted into its own.
      if (const auto *inside = around.In(placed))
      {
        for (const auto *holder : inside->Holders)
        {
          repaint(*holder);
        }
      }
      return inView;
    }
    for (const auto *layer : around.Over(placed))
    {
      if (layer->Over == placed.Over)
      {
        repaint(*layer);
      }
    }
    return inView;
  }

  bool FragmentLayers::UpdateChangedLayers(const ChangedArea &changed, RectF changedRect,
                                           bool hasScrolled) noexcept
  {
    FindKept(changed, hasScrolled);
    auto clearKept = MakeScopeExit([&] { _kept.clear(); });
    Record(changedRect);
    if (!KeptStayInPlace(_layers, _recording->Pieces))
    {
      // What they're in has moved, and they with it.
      _kept.clear();
      Record(changedRect);
    }
    if (_recording->BlendsAcross)
    {
      return false;
    }
    const auto otherwise = FindPlacedOtherwise();
    // The nodes of those that have layers now or did, but for those that are gone.
    HashMap<const void *, WeakPtr<Node>> nodes;
    const auto addNodes = [&]
    {
      VisitLayers(_layers,
                  [&](const PieceLayer &layer)
                  {
                    if (auto *node = layer.Box.get())
                    {
                      nodes.insert_or_assign(static_cast<const void *>(node), layer.Box);
                    }
                  });
    };
    const auto hasOtherLayers =
      std::ranges::any_of(otherwise, [](const PlacedOtherwise &piece) { return piece.Placed.IsOwn; });
    if (hasOtherLayers)
    {
      addNodes();
    }
    if (changed.IsRestyled() || !changed.ChangedLayers().empty() || !otherwise.empty()
        || !AreLayersOf(_layers, _recording->Pieces))
    {
      _pageInView = null;
      (void)_root->SetChildren(
        MatchLayers(_recording->Pieces, _layers, {.Rect = RectI({}, _view.FrameRect().Size())}));
    }
    if (hasOtherLayers)
    {
      addNodes();
    }
    _placed = _recording->Placed;
    auto around = LayersAround(_layers);
    HashMap<const Node *, Region> changedOf;
    if (hasOtherLayers)
    {
      for (const auto &part : changed.Parts())
      {
        changedOf[part.Owner.get()].Unite(part.Region);
      }
    }
    auto repainted = Region {};
    for (const auto &piece : otherwise)
    {
      const auto &placed = piece.Placed;
      if (!placed.IsOwn)
      {
        repainted.Unite(RepaintPlaced(around, piece));
        continue;
      }
      // It was painted in what's around it, or is now.
      const auto node = nodes.find(placed.Node);
      auto area = Maybe<Region> {};
      if (node != nodes.end())
      {
        const auto its = changedOf.find(node->second.get());
        area = AreaAroundOwn(*node->second, its != changedOf.end() ? its->second : Region {});
      }
      if (node == nodes.end() && placed.Node)
      {
        // It's gone, and what's changed is where it was.
        continue;
      }
      VisitAround(around, placed,
                  [&](const PieceLayer &layer)
                  {
                    if (area)
                    {
                      SetNeedsDisplayIn(layer, layer.ToView, *area);
                      repainted.Unite(*area);
                      return;
                    }
                    SetNeedsDisplay(layer);
                    repainted.Unite(Region(EnclosingRectI(layer.ToView.MapRect(RectF(layer.Rect)))));
                  });
    }
    repainted.Unite(RepaintLayers(changed));
    const auto stayed = _staying;
    AddNoted();
    if (hasScrolled)
    {
      // It's painted elsewhere in what scrolled, or as it is there.
      for (const auto *staying : std::array<const List<painting::PlacedInPiece> *, 2> {&stayed, &_staying})
      {
        for (const auto &placed : *staying)
        {
          repainted.Unite(RepaintPlaced(around, {placed, true}));
        }
      }
    }
    auto under = changed.Region();
    under.Unite(repainted);
    // Where a layer that's shown otherwise was isn't known.
    repainted.Unite(
      RepaintBackdrops(around, krys::move(under), hasScrolled || !changed.ChangedLayers().empty()));
    RecordWith(repainted, changedRect);
    return true;
  }

  void FragmentLayers::RecordAll() noexcept
  {
    Record(null);
    if (_recording->BlendsAcross)
    {
      _keepsBlendedWhole = true;
      Record(null);
    }
    AddNoted();
    _placed = _recording->Placed;
    _pageInView = null;
    (void)_root->SetChildren(
      MatchLayers(_recording->Pieces, _layers, {.Rect = RectI({}, _view.FrameRect().Size())}));
  }

  GraphicsLayer &FragmentLayers::Update() noexcept
  {
    const auto size = SizeF(_view.FrameRect().Size());
    const auto view = RectF({}, size);
    _root->SetSize(size);
    const auto changed = _view.TakeChangedArea();
    auto isAll = changed.IsAll() || _layers.empty();
    // A page may have changed all the way down, and what's of that and of the view may be apart.
    const auto aroundView = painting::FragmentPieceRecorder::AroundView(size);
    // The view's scrollbars show how far the page is scrolled, and are beside it.
    const auto *documentElement =
      _view.Frame().Document() ? _view.Frame().Document()->DocumentElement().get() : nullptr;
    const auto hasPageMoved =
      _pageInView
      && std::ranges::any_of(changed.ChangedLayers(), [&](const WeakPtr<Node> &owner)
                             { return documentElement && owner.get() == documentElement; });
    auto changedAroundView = changed.Region();
    auto beside = Region {};
    if (hasPageMoved)
    {
      beside = Region(RectI({}, _view.FrameRect().Size()));
      // Overlay scrollbars are over the page, and show how far it's scrolled.
      if (!ScrollbarTheme::Theme().UsesOverlayScrollbars())
      {
        beside.Subtract(PixelsWithin(*_pageInView));
      }
      // That's recorded by itself, without the page.
      if (!ScrollbarTheme::Theme().UsesOverlayScrollbars())
      {
        changedAroundView.Subtract(beside);
      }
    }
    const auto lastScroll = std::exchange(_lastScroll, _view.GetScrollPosition());
    if (hasPageMoved)
    {
      // What's changed is painted where it was before that too.
      auto before = changedAroundView;
      before.Translate(RoundedSizeI(SizeF(static_cast<float>(lastScroll.X() - _lastScroll.X()),
                                          static_cast<float>(lastScroll.Y() - _lastScroll.Y()))
                                    * _view.FrameScaleFactor()));
      changedAroundView.Unite(before);
    }
    // Only what's in the view shows, but what's between pixels at the edges of that is drawn too.
    changedAroundView.Intersect(Region(RectI({}, _view.FrameRect().Size())));
    auto changedRect = RectF(changedAroundView.Bounds());
    if (!changedRect.IsEmpty())
    {
      changedRect.Inflate(-aroundView.X());
      changedRect.Intersect(aroundView);
    }
    if (changed.RepaintsUnlayered())
    {
      changedRect = aroundView;
    }
    if (hasPageMoved && lastScroll.X() == _lastScroll.X())
    {
      // What scrolling brings into the view is painted next, so it's recorded with that if they're near.
      const auto distance = static_cast<float>(_lastScroll.Y() - lastScroll.Y()) * _view.FrameScaleFactor();
      constexpr auto Margin = 4.f;
      auto shown = aroundView;
      shown.SetHeight(std::min(aroundView.Height(), std::abs(distance) - aroundView.Y() + Margin));
      if (distance > 0)
      {
        shown.SetY(aroundView.MaxY() - shown.Height());
      }
      auto both = shown;
      both.Unite(changedRect);
      if (changedRect.IsEmpty() || both.Height() - changedRect.Height() - shown.Height() <= size.Height() / 2)
      {
        changedRect = both;
      }
    }
    _recording = null;
    _otherRecordings.clear();
    HashMap<const GraphicsLayer *, TransformationMatrix> lastPlaces;
    VisitLayers(_layers, [&](const PieceLayer &piece)
                { lastPlaces.insert_or_assign(piece.Layer.get(), piece.ToView); });
    // Nothing that shows has changed, nor has what has a layer. What has is painted once it's in the view.
    auto around = LayersAround(_layers);
    const auto isUnderBackdrop = [&](const painting::PlacedInPiece &backdrop)
    {
      const auto area = AreaOf(around, backdrop);
      return !area || area->Intersects(changed.Region());
    };
    const auto isOutOfView =
      !isAll && !changed.IsRestyled() && changed.ChangedLayers().empty() && changed.Scrolled().empty()
      && !changed.RepaintsUnlayered() && changed.Scrollbars().IsEmpty() && !changed.Region().IsEmpty()
      && changedAroundView.IsEmpty() && std::ranges::none_of(_backdrops, isUnderBackdrop);
    const auto hasScrolled = hasPageMoved || !changed.Scrolled().empty();
    if (!isAll && hasScrolled)
    {
      // What's scrolled is only moved. What else has changed is found as if it hadn't been.
      isAll = !MoveScrolled(changed, hasPageMoved);
    }
    const auto onlyScrolls = !isAll && hasScrolled && !_hasChangedOutOfView && _backdrops.empty()
                             && _staying.empty() && !changed.RepaintsUnlayered() && changed.Parts().empty()
                             && changed.Anywhere().IsEmpty()
                             && changed.ChangedLayers().size() == (hasPageMoved ? 1u : 0u)
                             && (hasPageMoved || changed.Region().IsEmpty());
    const auto recordBeside = [&]
    {
      if (beside.IsEmpty())
      {
        return;
      }
      // What's beside the page is all around it, so it's recorded without that.
      auto page = krys::move(_recording);
      Record(RectF(beside.Bounds()), true);
      if (page)
      {
        _otherRecordings.push_back(krys::move(*_recording));
        _recording = krys::move(page);
      }
    };
    if (isOutOfView)
    {
      _hasChangedOutOfView = true;
      (void)RepaintLayers(changed);
    }
    else if (onlyScrolls)
    {
      recordBeside();
    }
    else if (isAll || !changed.Region().IsEmpty() || !changed.ChangedLayers().empty() || hasScrolled
             || changed.RepaintsUnlayered())
    {
      _hasChangedOutOfView = false;
      if (changed.IsAll())
      {
        _keepsBlendedWhole = false;
      }
      // What's changed is known to be in some of the layers, and the rest stay as they are.
      if (!isAll && UpdateChangedLayers(changed, changedRect, hasScrolled))
      {
        recordBeside();
      }
      else
      {
        isAll = true;
        RecordAll();
      }
    }
    const auto onlyPage = _pageInView && !ScrollbarTheme::Theme().UsesOverlayScrollbars()
                            ? PixelsWithin(*_pageInView)
                            : Region {};
    auto besidePage = Region(RectI({}, _view.FrameRect().Size()));
    besidePage.Subtract(onlyPage);
    auto isOverPage = false;
    VisitLayers(_layers,
                [&](const PieceLayer &piece)
                {
                  const auto lastPlace = lastPlaces.find(piece.Layer.get());
                  const auto hasMoved = lastPlace != lastPlaces.end() && lastPlace->second != piece.ToView;
                  // Where one in 3D, or that an animation moves, shows what's changed isn't known.
                  if (isAll || (!piece.IsFlat && !changed.Anywhere().IsEmpty()))
                  {
                    SetNeedsDisplay(piece);
                    return;
                  }
                  const auto repaint = [&](Region region)
                  {
                    if (!piece.IsInPage)
                    {
                      // Only the page is there.
                      region.Subtract(onlyPage);
                    }
                    SetNeedsDisplayIn(piece, piece.ToView, region);
                    if (hasMoved)
                    {
                      // It may have changed before that.
                      SetNeedsDisplayIn(piece, lastPlace->second, region);
                    }
                  };
                  repaint(changed.Anywhere());
                  if (piece.IsScrollbars
                      && std::ranges::any_of(changed.Scrolled(), [&](const WeakPtr<Node> &scroller)
                                             { return scroller.get() == piece.Box.get(); }))
                  {
                    SetNeedsDisplay(piece);
                    return;
                  }
                  isOverPage = isOverPage || piece.IsInPage;
                  // The view's own aren't in a box's layer that an animation moves.
                  if (piece.IsFlat && (!_pageInView || (isOverPage && !piece.IsInPage)))
                  {
                    repaint(changed.Scrollbars());
                    if (hasPageMoved)
                    {
                      repaint(besidePage);
                    }
                  }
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
                      SetNeedsDisplay(piece);
                      return;
                    }
                    repaint(part.Region);
                  }
                });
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
    return isShown && _backdrops.empty();
  }

  List<css::WeakStyleable> FragmentLayers::TakeUnanimated() noexcept
  {
    return std::exchange(_unanimated, {});
  }

  FragmentLayers::PieceLayer *FragmentLayers::OwnLayerOf(const css::Styleable &target) noexcept
  {
    PieceLayer *own = nullptr;
    VisitLayers(_layers,
                [&](PieceLayer &layer)
                {
                  const auto styleable = layer.Target ? layer.Target->GetStyleable() : null;
                  if (styleable && *styleable == target)
                  {
                    own = &layer;
                  }
                });
    return own;
  }

  bool FragmentLayers::CanAnimate(const css::Styleable &target, bool isTransform) const noexcept
  {
    const auto *layer = const_cast<FragmentLayers &>(*this).OwnLayerOf(target);
    return layer && (!isTransform || (layer->Animated && !layer->Rect.IsEmpty()));
  }

  bool FragmentLayers::StartAnimation(const css::Styleable &target, double timeOffset,
                                      const GraphicsLayerAnimation &animation,
                                      const BlendingKeyframes &keyframes) noexcept
  {
    auto *layer = OwnLayerOf(target);
    if (!layer)
    {
      return false;
    }
    auto starts = false;
    const auto size = layer->Animated ? layer->Animated->Transform.ReferenceSize : SizeF();
    for (const auto &list : LayerKeyframesOf(keyframes, size))
    {
      starts = layer->Layer->AddAnimation(list, animation, keyframes.AcceleratedAnimationName(), timeOffset)
               || starts;
    }
    layer->RunsAnimations = layer->RunsAnimations || starts;
    return starts;
  }

  void FragmentLayers::PauseAnimation(const css::Styleable &target, double timeOffset,
                                      const utf8_string &name) noexcept
  {
    if (auto *layer = OwnLayerOf(target))
    {
      layer->Layer->PauseAnimation(name, timeOffset);
    }
  }

  void FragmentLayers::RemoveAnimation(const css::Styleable &target, const utf8_string &name) noexcept
  {
    if (auto *layer = OwnLayerOf(target))
    {
      layer->Layer->RemoveAnimation(name, null);
    }
  }

  TransformationMatrix FragmentLayers::TransformMatrixForProperty(const GraphicsLayer &layer,
                                                                  AnimatedProperty property) const noexcept
  {
    const auto *piece = FindLayer(_layers, Span<const painting::FragmentPiece> {}, layer).first;
    if (!piece || !piece->Animated)
    {
      return {};
    }
    const auto &properties = piece->Animated->Properties;
    const auto it = properties.find(property);
    return it != properties.end() ? it->second : TransformationMatrix {};
  }

  void FragmentLayers::PaintContents(const GraphicsLayer &layer, GraphicsContext &context, const RectF &clip,
                                     EnumSet<GraphicsLayerPaintBehavior>) noexcept
  {
    const auto *painted = FindLayer(_layers, Span<const painting::FragmentPiece> {}, layer).first;
    if (!painted)
    {
      return;
    }
    if (const auto *scroller = painted->IsScrollbars ? painted->Box.get() : nullptr)
    {
      // Which needs nothing else to be found.
      GraphicsContextStateSaver scrollbarStateSaver(context);
      context.Clip(clip);
      context.Translate(-static_cast<float>(painted->Rect.X()), -static_cast<float>(painted->Rect.Y()));
      _view.PaintLayeredScrollbars(context, *scroller, painted->ScrollerBox);
      return;
    }
    auto inView = clip;
    inView.MoveBy(PointF(painted->Rect.Location()));
    inView = painted->ToView.MapRect(inView);
    // Between pixels, as it may be turned.
    constexpr auto Slack = .01f;
    const auto frame = SizeF(_view.FrameRect().Size());
    const auto isRecordedIn = [&](const Recording *recording)
    {
      if (!recording || recording->DeviceScaleFactor != DeviceScaleFactor()
          || (recording->SkipsPage && painted->IsInPage))
      {
        return false;
      }
      // It was thought to show all that it does.
      const auto *piece =
        FindLayer(_layers, Span<const painting::FragmentPiece>(recording->Pieces), layer).second;
      if (piece && piece->IsKept)
      {
        return false;
      }
      // One in perspective is recorded whole.
      if (!painted->IsFlat || (!recording->Rect && !painted->IsInPage && !painted->IsInScroller))
      {
        return true;
      }
      auto recorded = recording->Rect.value_or(painting::FragmentPieceRecorder::AroundView(frame));
      recorded.Inflate(Slack);
      return recorded.Contains(inView);
    };
    if (!isRecordedIn(_recording ? &*_recording : nullptr))
    {
      if (_recording)
      {
        _otherRecordings.push_back(krys::move(*_recording));
        _recording = null;
      }
      if (const auto other = std::ranges::find_if(_otherRecordings, [&](const Recording &recording)
                                                  { return isRecordedIn(&recording); });
          other != _otherRecordings.end())
      {
        _recording = krys::move(*other);
        _otherRecordings.erase(other);
      }
    }
    if (!_recording)
    {
      // It's shown more than has changed. In the page, what's beside that is likely to be next.
      auto rect = Maybe<RectF> {};
      if (painted->IsInPage || painted->IsInScroller)
      {
        rect = inView;
        if (!painted->IsInScroller)
        {
          const auto aroundView = painting::FragmentPieceRecorder::AroundView(frame);
          rect->Unite(RectF(aroundView.X(), inView.Y(), aroundView.Width(), inView.Height()));
        }
      }
      Record(rect);
      AddNoted();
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
    if (painted->Mask.get() == &layer)
    {
      if (piece->Effects && piece->Effects->Mask)
      {
        context.DrawDisplayList(*piece->Effects->Mask);
      }
      return;
    }
    // Its other tiles show the rest, if there's more.
    const auto isWhole =
      inView.Contains(_recording->Rect.value_or(painted->ToView.MapRect(RectF(painted->Rect))));
    for (const auto &contents : piece->Contents)
    {
      if (!isWhole)
      {
        contents->FindReaches();
      }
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
