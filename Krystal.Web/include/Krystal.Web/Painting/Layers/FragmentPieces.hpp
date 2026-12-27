#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Macros.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Pair.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutRect.hpp"

namespace krys::web
{
  class DisplayList;
  class DisplayListRecorder;
  class GraphicsContext;
}

namespace krys::web::layout
{
  class Box;
}

namespace krys::web::painting
{
  /// @brief Part of what a fragment tree paints, which goes over the pieces before it: a box that may move or
  /// change by itself, or what's around those.
  struct FragmentPiece
  {
    /// @brief The box, if it's one's own.
    const layout::Box *Box {nullptr};

    /// @brief A rectangle around it, in the recorder's own coordinates, or null if it's everywhere, as the
    /// first is.
    Maybe<RectF> Bounds;

    /// @brief What's drawn of it, in order, each by itself.
    List<Ref<const DisplayList>> Contents;
  };

  /// @brief Whether @p box, painted as a layer, is a piece of its own.
  // FIXME: Animations, 3D transforms, canvases and filters.
  KRYS_NODISCARD bool IsOwnFragmentPiece(const layout::Box &box) noexcept;

  /// @brief The node of a box painted once there's a piece that's a box's own, only to tell it from others
  /// by, and the piece it's in.
  using PlacedInPiece = Pair<const void *, size_t>;

  /// @brief Cuts what's painted into a recorder into pieces. What's painted after a box with one of its own
  /// goes over that, but only if it overlaps it: otherwise it's in a piece before.
  /// @note The pieces there are don't depend on what's clipped away of them.
  class FragmentPieceRecorder
  {
    KRYS_NON_COPY_MOVABLE(FragmentPieceRecorder);

  private:
    DisplayListRecorder &_recorder;
    List<FragmentPiece> _pieces;
    size_t _current {0};
    List<PlacedInPiece> _placed;
    /// @brief Whether a box's own has ended, and nothing has said yet where what's next is.
    bool _isAfterOwn {false};

  public:
    explicit FragmentPieceRecorder(DisplayListRecorder &recorder) noexcept;

    /// @brief Whether it's @p context that's cut, rather than something drawn into that later.
    KRYS_NODISCARD bool Records(const GraphicsContext &context) const noexcept;

    /// @brief Whether any box has had its own, so that where what's painted next is matters.
    KRYS_NODISCARD bool HasOwn() const noexcept
    {
      return _pieces.size() > 1;
    }

    /// @brief What's painted next is @p box, in @p bounds, until LeaveOwn.
    void EnterOwn(const layout::Box &box, const LayoutRect &bounds) noexcept;

    void LeaveOwn() noexcept;

    /// @brief What's painted next is @p box, if it's given, in @p bounds, in the context's current
    /// coordinates, or anywhere.
    void EnterShared(const Maybe<LayoutRect> &bounds = null, const layout::Box *box = nullptr) noexcept;

    /// @brief Which piece each box that's said to be painted is in, in order. Where one's in another than it
    /// was, both show something else, though nothing about it has changed.
    KRYS_NODISCARD List<PlacedInPiece> TakePlaced() noexcept
    {
      return krys::move(_placed);
    }

    KRYS_NODISCARD List<FragmentPiece> Take() noexcept;

  private:
    /// @brief Puts what's been painted in the piece that it's in.
    void Flush() noexcept;

    KRYS_NODISCARD RectF ToRecorder(const LayoutRect &rect) const noexcept;
  };
}
