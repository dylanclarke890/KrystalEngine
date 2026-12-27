#include "Krystal.Web/Painting/Layers/FragmentPieces.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutBox.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/WillChange/Computed/WillChange.hpp"
#include "Krystal.Web/Graphics/DisplayLists/DisplayList.hpp"
#include "Krystal.Web/Graphics/DisplayLists/DisplayListRecorder.hpp"
#include <algorithm>
#include <cmath>
#include <iterator>
#include <ranges>

namespace krys::web::painting
{
  bool IsOwnFragmentPiece(const layout::Box &box) noexcept
  {
    return !box.IsDocumentBox() && box.Style().WillChange().CanTriggerCompositing();
  }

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
    EnterOwn(box, bounds);
    const GraphicsContext &context = _recorder;
    effects.ToContainer = AffineTransform().Scale(1 / static_cast<double>(_deviceScaleFactor))
                          * context.GetTransform() * effects.ToContainer;
    const auto toView = context.GetTransform();
    for (auto &clip : effects.Clips)
    {
      clip.Move(SizeF(static_cast<float>(toView.E()), static_cast<float>(toView.F()))
                * (1 / _deviceScaleFactor));
    }
    auto part = effects.Contents;
    // All of it if it's shrunk to nothing, as it's shown again without being painted.
    auto ownPart = Maybe<RectF> {};
    if (const auto fromContainer = _part ? effects.ToContainer.Inverse() : null)
    {
      ownPart = fromContainer->MapRect(*_part);
      part.Intersect(*ownPart);
    }
    auto clip = effects.Contents;
    clip.Scale(_deviceScaleFactor);
    _ownRecorder = CreateUnique<DisplayListRecorder>(GraphicsContextState {}, clip, AffineTransform {});
    _ownRecorder->Scale(_deviceScaleFactor);
    _ownRecorder->Clip(part);
    _ownPieces = CreateUnique<FragmentPieceRecorder>(*_ownRecorder, ownPart, _deviceScaleFactor);
    _pieces.back().Effects = krys::move(effects);
    return *_ownRecorder;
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
    auto painted = _recorder.SplitDisplayList();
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
    _pieces.push_back({.Box = &box, .Bounds = ToRecorder(bounds), .Contents = {}});
    _placed.push_back({box.GeneratingNode(), _current});
  }

  void FragmentPieceRecorder::LeaveOwn() noexcept
  {
    if (_ownRecorder)
    {
      auto inIt = _ownPieces->Take();
      auto &piece = _pieces[_current];
      piece.Contents = krys::move(inIt.front().Contents);
      std::ranges::move(inIt | std::views::drop(1), std::back_inserter(piece.Children));
      std::ranges::move(_ownPieces->TakePlaced(), std::back_inserter(_placed));
      _ownPieces = nullptr;
      _ownRecorder = nullptr;
    }
    else
    {
      Flush();
    }
    _isAfterOwn = true;
  }

  void FragmentPieceRecorder::EnterShared(const Maybe<LayoutRect> &bounds, const layout::Box *box) noexcept
  {
    if (!_isAfterOwn)
    {
      Flush();
    }
    _isAfterOwn = false;
    const auto rect = bounds ? Maybe<RectF>(ToRecorder(*bounds)) : null;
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
    if (index == _pieces.size())
    {
      _pieces.push_back({.Box = nullptr, .Bounds = rect, .Contents = {}});
    }
    else if (index)
    {
      auto &piece = _pieces[index];
      if (rect && piece.Bounds)
      {
        piece.Bounds->Unite(*rect);
      }
      else
      {
        piece.Bounds = null;
      }
    }
    _current = index;
    _placed.push_back({box ? box->GeneratingNode() : nullptr, index});
  }

  List<FragmentPiece> FragmentPieceRecorder::Take() noexcept
  {
    Flush();
    return krys::move(_pieces);
  }
}
