#include "Krystal.Web/Painting/Layers/FragmentPieces.hpp"
#include "Krystal.Core/Concepts.hpp"
#include "Krystal.Core/Utils/SetForScope.hpp"
#include "Krystal.Web/Animation/KeyframeEffectStack.hpp"
#include "Krystal.Web/BoxLayout/Positioned/AnchorScroll.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutBox.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutElementBox.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/FilterEffects/Computed/Filter.hpp"
#include "Krystal.Web/CSS/Masking/Computed/ClipPath.hpp"
#include "Krystal.Web/CSS/Masking/Computed/MaskingQueries.hpp"
#include "Krystal.Web/CSS/Transforms/Computed/Transform.hpp"
#include "Krystal.Web/CSS/Transforms/Used/TransformStyle.hpp"
#include "Krystal.Web/CSS/WillChange/Computed/WillChange.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/Graphics/DisplayLists/DisplayList.hpp"
#include "Krystal.Web/Graphics/DisplayLists/DisplayListRecorder.hpp"
#include "Krystal.Web/Painting/Layers/LayerQueries.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <iterator>
#include <ranges>

namespace krys::web::painting
{
  namespace
  {
    KRYS_NODISCARD bool Has3DTransform(const css::ComputedStyle &style) noexcept
    {
      return style.Transform().Has3DOperation() || style.Translate().Is3DOperation()
             || style.Rotate().Is3DOperation() || style.Scale().Is3DOperation();
    }
  }

  namespace
  {
    /// @brief Whether an animation of @p box changes any of @p properties.
    KRYS_NODISCARD bool Animates(const layout::Box &box, Span<const css::PropertyId> properties) noexcept
    {
      const auto styleable = StyleableOf(box);
      const auto *effects = styleable ? styleable->GetKeyframeEffectStack() : nullptr;
      return effects
             && std::ranges::any_of(properties, [&](css::PropertyId property)
                                    { return effects->IsCurrentlyAffectingProperty(property); });
    }

    /// @brief Whether an animation of @p box changes what a layer of its own does from frame to frame.
    KRYS_NODISCARD bool AnimatesOwnPiece(const layout::Box &box) noexcept
    {
      using enum css::PropertyId;
      return EstablishesStackingContext(box)
             && (Animates(box, std::array {Opacity, Filter, BackdropFilter}) || IsTransformAnimated(box));
    }
  }

  namespace
  {
    /// @brief Whether any of @p pieces, or of those in them that aren't isolated, is blended by its layer.
    KRYS_NODISCARD bool HoldsBlended(Span<const FragmentPiece> pieces) noexcept
    {
      return std::ranges::any_of(
        pieces,
        [](const FragmentPiece &piece)
        {
          return piece.Effects
                 && (piece.Effects->Blend != BlendMode::Normal
                     || (!piece.Effects->IsolatesBlending && HoldsBlended(piece.Children)));
        });
    }
  }

  bool IsTransformAnimated(const layout::Box &box) noexcept
  {
    using enum css::PropertyId;
    return Animates(box, std::array {Transform, Translate, Rotate, Scale});
  }

  bool IsOwnFragmentPiece(const layout::Box &box) noexcept
  {
    if (box.IsDocumentBox() || box.IsInlineBox())
    {
      return false;
    }
    const auto &style = box.Style();
    // A box that isn't turned faces away with one that it's in the 3D space of.
    return IsFixedToViewport(box) || layout::IsMovedByScrolling(box)
           || style.WillChange().CanTriggerCompositing() || Has3DTransform(style) || !style.Filter().IsNone()
           || !style.BackdropFilter().IsNone()
           || (style.BackfaceVisibility() == css::computed::BackfaceVisibility::Hidden
               && css::used::Preserves3D(box.Parent().Style()))
           || AnimatesOwnPiece(box);
  }

  Maybe<List<krys::FilterFunction>> LayerFiltersOf(const css::ComputedStyle &style) noexcept
  {
    if (style.Filter().IsNone())
    {
      return List<krys::FilterFunction> {};
    }
    if (css::computed::HasMask(style) || !style.ClipPath().IsNone())
    {
      return null;
    }
    return css::ToFilterFunctions(style.Filter(), style);
  }

  Maybe<List<krys::FilterFunction>> LayerBackdropFiltersOf(const css::ComputedStyle &style) noexcept
  {
    if (style.BackdropFilter().IsNone())
    {
      return List<krys::FilterFunction> {};
    }
    if (css::computed::HasMask(style) || !style.ClipPath().IsNone())
    {
      return null;
    }
    // FIXME: SVG filters, which aren't painted either.
    return css::ToFilterFunctions(style.BackdropFilter(), style).value_or(List<krys::FilterFunction> {});
  }

  namespace
  {
    /// @brief A rectangle around where @p transform puts @p rect, or null if some of that is behind the eye.
    KRYS_NODISCARD Maybe<RectF> PlaceOf(const RectF &rect, const TransformationMatrix &transform) noexcept
    {
      constexpr auto MinW = 1e-3;
      for (const auto x : {rect.X(), rect.MaxX()})
      {
        for (const auto y : {rect.Y(), rect.MaxY()})
        {
          if (x * transform.M14() + y * transform.M24() + transform.M44() < MinW)
          {
            return null;
          }
        }
      }
      return transform.MapRect(rect);
    }
  }

  // They're moved, rather than copied, as there are more of them.
  static_assert(NoThrowMoveConstructible<FragmentPiece>);

  FragmentPieceRecorder::FragmentPieceRecorder(DisplayListRecorder &recorder, const Maybe<RectF> &part,
                                               float deviceScaleFactor) noexcept
      : _recorder(recorder), _part(part), _deviceScaleFactor(deviceScaleFactor)
  {
    _pieces.emplace_back();
  }

  FragmentPieceRecorder::~FragmentPieceRecorder() noexcept = default;

  bool FragmentPieceRecorder::IsOnlyMoved() const noexcept
  {
    const GraphicsContext &context = _recorder;
    const auto transform = context.GetTransform();
    const auto scale = static_cast<double>(_deviceScaleFactor);
    return transform.A() == scale && transform.D() == scale && !transform.B() && !transform.C()
           && transform.E() == std::round(transform.E()) && transform.F() == std::round(transform.F());
  }

  GraphicsContext &FragmentPieceRecorder::EnterOwn(const layout::Box &box, const LayoutRect &bounds,
                                                   FragmentPieceEffects effects) noexcept
  {
    return *EnterOwnIfPainted(box, bounds, krys::move(effects), true);
  }

  GraphicsContext *FragmentPieceRecorder::EnterOwnIfPainted(const layout::Box &box, const LayoutRect &bounds,
                                                            FragmentPieceEffects effects,
                                                            bool holdsPieces) noexcept
  {
    EnterOwn(box, bounds);
    const GraphicsContext &context = _recorder;
    const auto toPieces = ToPieces();
    effects.ToContainer = toPieces * effects.ToContainer;
    if (effects.Animated)
    {
      // What effects are in is only ever moved.
      const auto by = SizeF(static_cast<float>(toPieces.M41()), static_cast<float>(toPieces.M42()));
      effects.Animated->Location.Move(by.Width(), by.Height());
      if (auto &perspective = effects.Animated->Perspective)
      {
        *perspective = toPieces * *perspective
                       * TransformationMatrix(AffineTransform().Translate(-by.Width(), -by.Height()));
      }
    }
    const auto toView = context.GetTransform();
    for (auto &clip : effects.Clips)
    {
      clip.Move(SizeF(static_cast<float>(toView.E()), static_cast<float>(toView.F()))
                * (1 / _deviceScaleFactor));
    }
    auto part = effects.Contents;
    // All of it if it's shrunk to nothing, as it's shown again without being painted; or in perspective.
    auto ownPart = Maybe<RectF> {};
    const auto isFlat = effects.ToContainer.IsAffine() && !effects.IsInPerspective;
    if (!isFlat)
    {
      // It's flattened into what it's in, unless that's in 3D itself, as what's in it is if it's in that.
      // What's animated may be anywhere.
      auto place = _isIn3D || effects.Preserves3D || effects.Animated
                     ? null
                     : PlaceOf(effects.Contents, effects.ToContainer);
      if (place)
      {
        place->Scale(_deviceScaleFactor);
      }
      SetBounds(_pieces.back(), place);
    }
    if (const auto fromContainer = _part && isFlat ? effects.ToContainer.ToAffineTransform().Inverse() : null)
    {
      ownPart = fromContainer->MapRect(*_part);
      part.Intersect(*ownPart);
    }
    if (!holdsPieces && ownPart && part.IsEmpty())
    {
      _pieces.back().Effects = CreateUnique<FragmentPieceEffects>(krys::move(effects));
      return nullptr;
    }
    auto clip = effects.Contents;
    clip.Scale(_deviceScaleFactor);
    if (_spares->empty())
    {
      _ownRecorder = CreateUnique<DisplayListRecorder>(GraphicsContextState {}, clip, AffineTransform {});
    }
    else
    {
      _ownRecorder = krys::move(_spares->back());
      _spares->pop_back();
      _ownRecorder->Restart(clip);
    }
    _ownRecorder->Scale(_deviceScaleFactor);
    _ownRecorder->Clip(part);
    _ownPieces = CreateUnique<FragmentPieceRecorder>(*_ownRecorder, ownPart, _deviceScaleFactor);
    _ownPieces->_spares = _spares;
    _ownPieces->_isOutermost = false;
    _ownPieces->_container = box.GeneratingNode();
    _ownPieces->_isIn3D = effects.Preserves3D;
    _ownPieces->_kept = _kept;
    _ownPieces->_contents = effects.Contents;
    _pieces.back().Effects = CreateUnique<FragmentPieceEffects>(krys::move(effects));
    return _ownRecorder.get();
  }

  void FragmentPieceRecorder::AddBackdrop(const layout::Box &box, const Maybe<LayoutRect> &bounds) noexcept
  {
    if (!bounds && std::ranges::contains(_backdrops, box.GeneratingNode(), &PlacedInPiece::Node))
    {
      // It's what's drawn as a whole itself, and where that is has been said.
      return;
    }
    _backdrops.push_back({.Node = box.GeneratingNode(),
                          .Container = _container,
                          .IsInScroller = _isInScroller,
                          .Bounds = bounds ? Maybe<RectF>(ToRecorder(*bounds)) : null});
  }

  void FragmentPieceRecorder::AddStaying(const layout::Box *box, const Maybe<LayoutRect> &bounds) noexcept
  {
    _staying.push_back({.Node = box ? box->GeneratingNode() : nullptr,
                        .Container = _container,
                        .IsInScroller = _isInScroller,
                        .Bounds = bounds ? Maybe<RectF>(ToRecorder(*bounds)) : null});
  }

  bool FragmentPieceRecorder::SkipKept(const layout::Box &box) noexcept
  {
    const auto *node = _kept && !_kept->empty() ? box.GeneratingNode() : nullptr;
    if (!node)
    {
      return false;
    }
    const auto kept = _kept->find(node);
    if (kept == _kept->end())
    {
      return false;
    }
    Flush();
    _current = _pieces.size();
    AddOwn(node, {.Box = &box, .Bounds = kept->second, .IsKept = true});
    _placed.push_back({.Node = node,
                       .Container = _container,
                       .IsInScroller = _isInScroller,
                       .Index = _current,
                       .IsOwn = true});
    _isAfterOwn = true;
    return true;
  }

  TransformationMatrix FragmentPieceRecorder::ToPieces() const noexcept
  {
    const GraphicsContext &context = _recorder;
    return TransformationMatrix(AffineTransform().Scale(1 / static_cast<double>(_deviceScaleFactor))
                                * context.GetTransform());
  }

  void FragmentPieceRecorder::AddCanvas(const layout::Box &box, HTMLCanvasElement &canvas, const RectF &rect,
                                        const RoundedRect &clip, bool isPixelated,
                                        SmallList<RoundedRect, 2> around) noexcept
  {
    Flush();
    auto &piece = AddOwn(box.GeneratingNode(),
                         {.Box = &box, .Bounds = ToRecorder(EnclosingLayoutRect(rect)), .Contents = {}});
    const auto toPieces = ToPieces();
    for (auto &shape : around)
    {
      shape.Move(SizeF(static_cast<float>(toPieces.M41()), static_cast<float>(toPieces.M42())));
    }
    piece.Effects = CreateUnique<FragmentPieceEffects>(
      FragmentPieceEffects {.ToContainer = toPieces, .Contents = rect, .Clips = krys::move(around)});
    piece.Canvas = &canvas;
    piece.CanvasClip = clip;
    piece.IsPixelated = isPixelated;
    _placed.push_back({.Node = box.GeneratingNode(),
                       .Container = _container,
                       .IsInScroller = _isInScroller,
                       .Index = _pieces.size() - 1,
                       .IsOwn = true});
  }

  RectF FragmentPieceRecorder::AroundView(const SizeF &view) noexcept
  {
    // What's between pixels at its edges.
    constexpr auto Margin = 8.f;
    auto rect = RectF({}, view);
    rect.Inflate(Margin);
    return rect;
  }

  GraphicsContext &FragmentPieceRecorder::EnterPage(const layout::Box &box, const LayoutRect &bounds,
                                                    FragmentPieceEffects effects) noexcept
  {
    SetForScope part(_part, _part ? _part : Maybe<RectF>(AroundView(SizeF(bounds.Size()))));
    auto &context = EnterOwn(box, bounds, krys::move(effects));
    _pieces.back().IsPage = true;
    return context;
  }

  GraphicsContext &FragmentPieceRecorder::EnterScroller(const layout::Box &box, const LayoutRect &bounds,
                                                        const SizeF &scrolledBy, const SizeF &viewSize,
                                                        FragmentPieceEffects effects) noexcept
  {
    _aroundScroller = _current;
    SetForScope part(_part, _part || !_isOutermost ? _part : Maybe<RectF>(AroundView(viewSize)));
    auto &context = EnterOwn(box, bounds, krys::move(effects));
    _pieces.back().IsScroller = true;
    _ownPieces->_isInScroller = true;
    _pieces.back().ScrolledBy = scrolledBy;
    _scrollers.push_back(&box);
    return context;
  }

  GraphicsContext &FragmentPieceRecorder::EnterScrollbars(const layout::Box &box, const LayoutRect &borderBox,
                                                          FragmentPieceEffects effects) noexcept
  {
    _aroundScroller = _current;
    auto &context = EnterOwn(box, borderBox, krys::move(effects));
    _pieces.back().IsScrollbars = true;
    _pieces.back().ScrollerBox = borderBox;
    return context;
  }

  void FragmentPieceRecorder::LeaveScroller() noexcept
  {
    LeaveOwn();
    _current = _aroundScroller;
    _isAfterOwn = false;
  }

  bool FragmentPieceRecorder::Records(const GraphicsContext &context) const noexcept
  {
    return &context == &_recorder;
  }

  RectF FragmentPieceRecorder::ToRecorder(const LayoutRect &rect) const noexcept
  {
    const GraphicsContext &context = _recorder;
    return context.GetTransform().MapRect(RectF(rect));
  }

  void FragmentPieceRecorder::Flush() noexcept
  {
    AddPainted(_recorder.SplitDisplayList());
  }

  void FragmentPieceRecorder::AddPainted(const RefPtr<const DisplayList> &painted) noexcept
  {
    if (!painted)
    {
      return;
    }
    // Which piece it's in mustn't depend on whether it's drawn, as only some of the view may be.
    krys_debug_assert(!_isAfterOwn);
    if (_isAfterOwn)
    {
      EnterShared();
    }
    _pieces[_current].Contents.push_back(ShareRef(*painted));
  }

  void FragmentPieceRecorder::EnterOwn(const layout::Box &box, const LayoutRect &bounds) noexcept
  {
    Flush();
    _isAfterOwn = false;
    _current = _pieces.size();
    AddOwn(box.GeneratingNode(), {.Box = &box, .Bounds = ToRecorder(bounds), .Contents = {}});
    _placed.push_back({.Node = box.GeneratingNode(),
                       .Container = _container,
                       .IsInScroller = _isInScroller,
                       .Index = _current,
                       .IsOwn = true});
  }

  namespace
  {
    void AppendTo(List<PlacedInPiece> &placed, List<PlacedInPiece> inOwn) noexcept
    {
      if (placed.empty())
      {
        placed = krys::move(inOwn);
        return;
      }
      placed.insert(placed.end(), inOwn.begin(), inOwn.end());
    }
  }

  void FragmentPieceRecorder::LeaveOwn() noexcept
  {
    if (_ownRecorder)
    {
      auto inIt = _ownPieces->Take();
      auto &piece = _pieces[_current];
      piece.Contents = krys::move(inIt.front().Contents);
      piece.Effects->Mask = krys::move(_ownPieces->_mask);
      inIt.erase(inIt.begin());
      piece.Children = krys::move(inIt);
      piece.Effects->IsolatesBlending = piece.Effects->IsolatesBlending && HoldsBlended(piece.Children);
      AppendTo(_placed, _ownPieces->TakePlaced());
      AppendTo(_backdrops, _ownPieces->TakeBackdrops());
      AppendTo(_staying, _ownPieces->TakeStaying());
      std::ranges::copy(_ownPieces->_scrollers, std::back_inserter(_scrollers));
      if (std::ranges::any_of(piece.Children,
                              [](const FragmentPiece &child) { return child.Box && !child.Bounds; }))
      {
        SetBounds(piece, null);
      }
      _ownPieces = nullptr;
      _spares->push_back(krys::move(_ownRecorder));
    }
    else if (auto &effects = _pieces[_current].Effects)
    {
      // Nothing was painted.
      effects->IsolatesBlending = false;
    }
    else
    {
      Flush();
    }
    _isAfterOwn = true;
  }

  void FragmentPieceRecorder::Mask(const Func<void(GraphicsContext &, const RectF &)> &paint) noexcept
  {
    auto clip = _contents;
    clip.Scale(_deviceScaleFactor);
    DisplayListRecorder recorder(GraphicsContextState {}, clip, AffineTransform {});
    recorder.Scale(_deviceScaleFactor);
    paint(recorder, _contents);
    _mask = recorder.TakeDisplayList();
  }

  size_t FragmentPieceRecorder::PieceUnder(const Maybe<RectF> &rect) const noexcept
  {
    if (rect && _aroundPieces && !_aroundPieces->Intersects(*rect))
    {
      return 0;
    }
    // Over the last that it overlaps, and in that if it's not a box's own.
    auto index = _pieces.size() - 1;
    while (index && rect && _pieces[index].Bounds && !_pieces[index].Bounds->Intersects(*rect))
    {
      --index;
    }
    while (index < _pieces.size() && _pieces[index].Box)
    {
      ++index;
    }
    return index;
  }

  bool FragmentPieceRecorder::IsOverOwn(const LayoutRect &bounds) const noexcept
  {
    return PieceUnder(ToRecorder(bounds)) > 0;
  }

  void FragmentPieceRecorder::EnterShared(const Maybe<LayoutRect> &bounds, const layout::Box *box) noexcept
  {
    if (!_isAfterOwn)
    {
      Flush();
    }
    _isAfterOwn = false;
    const auto rect = bounds ? Maybe<RectF>(ToRecorder(*bounds)) : null;
    const auto index = PieceUnder(rect);
    if (index == _pieces.size())
    {
      // It's over the box's own that's last.
      const auto *lastOwn = _pieces.back().Box->GeneratingNode();
      auto &piece = _pieces.emplace_back();
      piece.Over = {lastOwn, _beforeLastOwn};
      SetBounds(piece, rect);
    }
    else if (index)
    {
      auto &piece = _pieces[index];
      auto around = rect && piece.Bounds ? piece.Bounds : null;
      if (around)
      {
        around->Unite(*rect);
      }
      SetBounds(piece, around);
    }
    _current = index;
    _placed.push_back({.Node = box ? box->GeneratingNode() : nullptr,
                       .Container = _container,
                       .IsInScroller = _isInScroller,
                       .Index = index,
                       .Over = _pieces[index].Over,
                       .Bounds = rect});
  }

  FragmentPiece &FragmentPieceRecorder::AddOwn(const void *node, FragmentPiece piece) noexcept
  {
    _beforeLastOwn = _ownCounts[node]++;
    auto &added = _pieces.emplace_back(krys::move(piece));
    SetBounds(added, Maybe<RectF>(added.Bounds));
    return added;
  }

  void FragmentPieceRecorder::SetBounds(FragmentPiece &piece, const Maybe<RectF> &bounds) noexcept
  {
    piece.Bounds = bounds;
    if (!bounds)
    {
      _aroundPieces = null;
    }
    else if (_aroundPieces)
    {
      _aroundPieces->Unite(*bounds);
    }
  }

  List<FragmentPiece> FragmentPieceRecorder::Take() noexcept
  {
    // A box's own recorder isn't recorded into any more.
    AddPainted(_isOutermost ? _recorder.SplitDisplayList() : _recorder.TakeLastOfDisplayList());
    return krys::move(_pieces);
  }
}
