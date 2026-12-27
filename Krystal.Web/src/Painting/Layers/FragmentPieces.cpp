#include "Krystal.Web/Painting/Layers/FragmentPieces.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutBox.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/WillChange/Computed/WillChange.hpp"
#include "Krystal.Web/Graphics/DisplayLists/DisplayList.hpp"
#include "Krystal.Web/Graphics/DisplayLists/DisplayListRecorder.hpp"

namespace krys::web::painting
{
  bool IsOwnFragmentPiece(const layout::Box &box) noexcept
  {
    return !box.IsDocumentBox() && box.Style().WillChange().CanTriggerCompositing();
  }

  FragmentPieceRecorder::FragmentPieceRecorder(DisplayListRecorder &recorder) noexcept : _recorder(recorder)
  {
    _pieces.emplace_back();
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
    Flush();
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
