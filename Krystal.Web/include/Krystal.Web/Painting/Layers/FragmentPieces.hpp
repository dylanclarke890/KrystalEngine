#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/HashMap.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Containers/Span.hpp"
#include "Krystal.Core/Macros.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Memory/UniquePtr.hpp"
#include "Krystal.Core/Types/Func.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Pair.hpp"
#include "Krystal.Maths/Geometry/Point3.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"
#include "Krystal.Maths/Geometry/RoundedRect.hpp"
#include "Krystal.Maths/Geometry/TransformationMatrix.hpp"
#include "Krystal.Paint/FilterFunction.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutRect.hpp"

namespace krys::web
{
  class DisplayList;
  class DisplayListRecorder;
  class GraphicsContext;
  class HTMLCanvasElement;
  class Node;
}

namespace krys::web::css
{
  class ComputedStyle;
}

namespace krys::web::layout
{
  class Box;
}

namespace krys::web::painting
{
  /// @brief A box's own transform, for a layer that animates it.
  struct AnimatedPieceTransform
  {
    /// @brief Where the space that it's painted in is in its container's if it isn't transformed.
    PointF Location;

    /// @brief What it's transformed about, in the space it's painted in.
    Point3F Origin;

    /// @brief What it's transformed by about that when nothing's animated.
    TransformationMatrix Matrix;

    /// @brief The size of its transform reference box.
    SizeF ReferenceSize;

    /// @brief The perspective that its parent has it in, in its container's space, if any.
    Maybe<TransformationMatrix> Perspective {};
  };

  /// @brief How the layer of a box's own shows what's painted in it, which is painted without: changing these
  /// paints nothing.
  struct FragmentPieceEffects
  {
    /// @brief From the space it's painted in to that of the piece it's in, or the view's.
    TransformationMatrix ToContainer;

    float Opacity {1};

    /// @brief How it's blended into what's under it in the nearest that isolates that.
    BlendMode Blend {BlendMode::Normal};

    /// @brief Whether it's what the blended pieces in it are blended in, if there are any.
    bool IsolatesBlending {false};

    /// @brief Whether what's in it with a layer is in its 3D space, rather than flattened into it.
    bool Preserves3D {false};

    bool HidesBackface {false};

    /// @brief What it's filtered by before it fades.
    List<krys::FilterFunction> Filters;

    /// @brief What it filters what's under it by, and where, in the space it's painted in.
    List<krys::FilterFunction> BackdropFilters;
    RoundedRect BackdropRect {};

    /// @brief Whether that's only what's under it in this, for what's in this.
    bool IsBackdropRoot {false};

    /// @brief Whether it's in perspective or animated, so that what of the view is in it isn't known.
    bool IsInPerspective {false};

    /// @brief A rectangle around all of it, in the space it's painted in.
    RectF Contents;

    /// @brief What clips it from around it, in the latter.
    SmallList<RoundedRect, 2> Clips;

    /// @brief If its transform is animated, what that is but for the animation.
    Maybe<AnimatedPieceTransform> Animated {};

    /// @brief What of it and of what's in it shows, by how opaque this is there, or null if all does.
    RefPtr<const DisplayList> Mask {};
  };

  /// @brief What a piece that's no box's own is over: the box whose own is just under it, and how many that
  /// has under that.
  struct PieceUnderneath
  {
    const void *Node {nullptr};
    size_t Before {0};

    friend bool operator==(const PieceUnderneath &, const PieceUnderneath &) = default;
  };

  /// @brief Part of what a fragment tree paints, which goes over the pieces before it: a box that may move or
  /// change by itself, or what's around those.
  struct FragmentPiece
  {
    /// @brief The box, if it's one's own.
    const layout::Box *Box {nullptr};

    /// @brief A rectangle around it, in the recorder's own coordinates, or null if it's everywhere, as the
    /// first is.
    Maybe<RectF> Bounds;

    /// @brief What it's over, if it's no box's own.
    PieceUnderneath Over;

    /// @brief What its layer does, if it's a box's own that no layer around it clips or transforms.
    /// On the heap, as they're most of it, and it's moved as others are added.
    UniquePtr<FragmentPieceEffects> Effects;

    /// @brief The canvas whose pixels it shows, where its effects' contents are, if it's that.
    HTMLCanvasElement *Canvas {nullptr};
    RoundedRect CanvasClip {};
    bool IsPixelated {false};

    /// @brief Whether it's all of the page, which its layer scrolls.
    bool IsPage {false};

    /// @brief Whether it stays where it is in the view when the page's layer is moved.
    bool StaysInView {false};

    /// @brief Whether it's a sticky box, which scrolling what it's in moves.
    bool IsSticky {false};
    SizeF StuckBy;

    /// @brief Whether it's all that's in a scroll container, which its layer scrolls.
    bool IsScroller {false};

    /// @brief How far that moves it from where it is unscrolled.
    SizeF ScrolledBy;

    /// @brief Whether it's a scroll container's scrollbars, and if so, where its border box is, in the space
    /// that they're painted in.
    bool IsScrollbars {false};
    LayoutRect ScrollerBox;

    /// @brief Whether it was only counted, as its layer stays as it is.
    bool IsKept {false};

    /// @brief What's drawn of it, in order, each by itself: in the space of its effects if it has some.
    SmallList<Ref<const DisplayList>, 1> Contents;

    /// @brief If it has effects, the pieces of what's painted in it, over that.
    List<FragmentPiece> Children;
  };

  /// @brief Whether @p box, painted as a layer, is a piece of its own.
  KRYS_NODISCARD bool IsOwnFragmentPiece(const layout::Box &box) noexcept;

  /// @brief Whether an animation changes any of @p box 's transform properties.
  KRYS_NODISCARD bool IsTransformAnimated(const layout::Box &box) noexcept;

  /// @brief What a layer filters what's painted of a box with @p style by, or null if that's painted: a
  /// filter that refers to a `<filter>`, or is in a mask or clip path.
  KRYS_NODISCARD Maybe<List<krys::FilterFunction>> LayerFiltersOf(const css::ComputedStyle &style) noexcept;

  /// @brief What a layer filters what's under a box with @p style by, or null if that's painted: if it's in a
  /// mask or clip path.
  KRYS_NODISCARD Maybe<List<krys::FilterFunction>>
    LayerBackdropFiltersOf(const css::ComputedStyle &style) noexcept;

  /// @brief Which piece a box that's painted is in. The nodes may be gone, and are only compared.
  struct PlacedInPiece
  {
    /// @brief The box's, or null for what's painted between boxes.
    const void *Node {nullptr};
    /// @brief That of the box whose own the piece is in, if it's in one's.
    const void *Container {nullptr};
    /// @brief Whether that's the piece of what's in it as a scroll container.
    bool IsInScroller {false};
    size_t Index {0};
    bool IsOwn {false};
    PieceUnderneath Over;
    /// @brief A rectangle around it, as FragmentPiece::Bounds, unless it's its own.
    Maybe<RectF> Bounds;

    /// @brief Whether @p other is the same thing, though maybe in another piece.
    KRYS_NODISCARD bool IsSame(const PlacedInPiece &other) const noexcept
    {
      return Node == other.Node && IsOwn == other.IsOwn && Container == other.Container
             && IsInScroller == other.IsInScroller;
    }

    /// @brief Whether @p other is in the same piece, though there may be more or fewer under that.
    KRYS_NODISCARD bool IsInSamePiece(const PlacedInPiece &other) const noexcept
    {
      return Container == other.Container && IsOwn == other.IsOwn && Over == other.Over
             && ((IsOwn ? Node : Over.Node) || Index == other.Index);
    }
  };

  /// @brief Cuts what's painted into a recorder into pieces. What's painted after a box with one of its own
  /// goes over that, but only if it overlaps it: otherwise it's in a piece before.
  /// @note The pieces there are don't depend on what's clipped away of them.
  /// @brief The boxes whose own pieces needn't be found again, as their layers stay as they are, with each
  /// one's FragmentPiece::Bounds, which say what's painted next is over it.
  using KeptPieces = HashMap<const Node *, Maybe<RectF>>;

  class FragmentPieceRecorder
  {
    KRYS_NON_COPY_MOVABLE(FragmentPieceRecorder);

  private:
    DisplayListRecorder &_recorder;
    /// @brief What of the view is recorded, or null if it's everything, wherever it is.
    Maybe<RectF> _part;
    float _deviceScaleFactor;
    /// @brief Recorders that boxes' own were recorded into, for the next ones: those in them use the
    /// outermost's.
    SmallList<UniquePtr<DisplayListRecorder>, 4> _spareRecorders;
    SmallList<UniquePtr<DisplayListRecorder>, 4> *_spares {&_spareRecorders};
    /// @brief What a box's own with effects is recorded into.
    UniquePtr<DisplayListRecorder> _ownRecorder;
    /// @brief What cuts that.
    UniquePtr<FragmentPieceRecorder> _ownPieces;
    List<FragmentPiece> _pieces;
    size_t _current {0};
    /// @brief A rectangle around all the pieces but the first, or null if one of them is everywhere.
    Maybe<RectF> _aroundPieces {RectF {}};
    /// @brief How many pieces the box of each node has, and the last box's before its last.
    HashMap<const void *, size_t> _ownCounts;
    size_t _beforeLastOwn {0};
    /// @brief Whether what it cuts is in a 3D space with what's around that, rather than flattened.
    bool _isIn3D {false};
    /// @brief Which is painted into again after a scroll container's.
    size_t _aroundScroller {0};
    List<const layout::Box *> _scrollers;
    /// @brief Whether it cuts what's painted into the view, rather than a box's own.
    bool _isOutermost {true};
    /// @brief The node of the box whose own it cuts, if it does.
    const void *_container {nullptr};
    bool _isInScroller {false};
    /// @brief A rectangle around the box's own that it cuts, and what of that shows.
    RectF _contents;
    RefPtr<const DisplayList> _mask;
    List<PlacedInPiece> _placed;
    bool _skipsPage {false};
    /// @brief The pieces that are only counted.
    const KeptPieces *_kept {nullptr};
    /// @brief Whether a box's own has ended, and nothing has said yet where what's next is.
    bool _isAfterOwn {false};
    List<PlacedInPiece> _backdrops;
    List<PlacedInPiece> _staying;
    bool _blendsAcross {false};
    bool _keepsBlendedWhole {false};

  public:
    FragmentPieceRecorder(DisplayListRecorder &recorder, const Maybe<RectF> &part,
                          float deviceScaleFactor) noexcept;

    ~FragmentPieceRecorder() noexcept;

    /// @brief Whether it's @p context that's cut, rather than something drawn into that later.
    KRYS_NODISCARD bool Records(const GraphicsContext &context) const noexcept;

    /// @brief Leaves what's in the page that a layer scrolls out, for where only what's beside it is needed.
    void SkipPage() noexcept
    {
      _skipsPage = true;
    }

    KRYS_NODISCARD bool SkipsPage() const noexcept
    {
      return _skipsPage;
    }

    /// @brief Has the pieces of @p kept only counted, which don't have others in them: neither what's in them
    /// nor what their layers do is found.
    void Keep(const KeptPieces &kept) noexcept
    {
      _kept = &kept;
    }

    /// @brief Counts the piece of @p box if it's kept, so that nothing of it is to be painted.
    /// @return Whether it is.
    KRYS_NODISCARD bool SkipKept(const layout::Box &box) noexcept;

    /// @brief What of the view is recorded of a page that a layer scrolls when it's everything: what's in it,
    /// and just around it.
    KRYS_NODISCARD static RectF AroundView(const SizeF &view) noexcept;

    /// @brief Notes that the backdrop of @p box is painted, rather than its layer's: in @p bounds, or null if
    /// that's in something drawn as a whole. It shows what's under it, whichever layers that's in.
    void AddBackdrop(const layout::Box &box, const Maybe<LayoutRect> &bounds) noexcept;

    KRYS_NODISCARD List<PlacedInPiece> TakeBackdrops() noexcept
    {
      return krys::move(_backdrops);
    }

    /// @brief Notes that something that scrolling moves otherwise than what it's in is painted in that,
    /// rather than in a layer that stays: @p box, or a fixed background if it's null. It's in @p bounds, or
    /// if that's null, in something drawn as a whole.
    void AddStaying(const layout::Box *box, const Maybe<LayoutRect> &bounds) noexcept;

    KRYS_NODISCARD List<PlacedInPiece> TakeStaying() noexcept
    {
      return krys::move(_staying);
    }

    /// @brief Whether anything is blended that isn't in the same piece as all that's under it, nor has a
    /// layer that can blend it.
    KRYS_NODISCARD bool &BlendsAcross() noexcept
    {
      return _blendsAcross;
    }

    /// @brief Has what isolates blending painted whole, with no pieces in it.
    void KeepBlendedWhole() noexcept
    {
      _keepsBlendedWhole = true;
    }

    KRYS_NODISCARD bool KeepsBlendedWhole() const noexcept
    {
      return _keepsBlendedWhole;
    }

    /// @brief Has the box that EnterOwn was last given stay where it is in the view: it may be anywhere on
    /// the page, so all that's painted after it is over it.
    void StayInView() noexcept
    {
      _pieces.back().StaysInView = true;
      SetBounds(_pieces.back(), null);
    }

    /// @brief The same if a layer animates where it is.
    void MoveAnywhere() noexcept
    {
      SetBounds(_pieces.back(), null);
    }

    /// @brief The same if it's sticky or follows its anchor, and moved by @p stuckBy: if it stays in the view
    /// too, from where it's on the page.
    void Stick(const SizeF &stuckBy) noexcept
    {
      _pieces.back().IsSticky = true;
      _pieces.back().StuckBy = stuckBy;
      SetBounds(_pieces.back(), null);
    }

    /// @brief Whether any box has had its own, so that where what's painted next is matters.
    KRYS_NODISCARD bool HasOwn() const noexcept
    {
      return _pieces.size() > 1;
    }

    /// @brief Whether what's painted next, in @p bounds, may be over a box's own, so that not all that's
    /// under it is painted into the same piece.
    KRYS_NODISCARD bool IsOverOwn(const LayoutRect &bounds) const noexcept;

    /// @brief What's painted next is @p box, in @p bounds, until LeaveOwn.
    void EnterOwn(const layout::Box &box, const LayoutRect &bounds) noexcept;

    /// @brief What's painted next is @p box, in @p bounds, until LeaveOwn, but its layer has @p effects,
    /// which are given from where it's painted to the context's current coordinates.
    /// @return What to paint it into, without them, which OwnPieces cuts.
    KRYS_NODISCARD GraphicsContext &EnterOwn(const layout::Box &box, const LayoutRect &bounds,
                                             FragmentPieceEffects effects) noexcept;

    /// @brief The same, but if @p holdsPieces isn't set, nothing else that has its own is in it.
    /// @return Null if nothing's to be painted, as none of it is in the part that's recorded.
    KRYS_NODISCARD GraphicsContext *EnterOwnIfPainted(const layout::Box &box, const LayoutRect &bounds,
                                                      FragmentPieceEffects effects,
                                                      bool holdsPieces) noexcept;

    /// @brief The same for the page, whose root element's box @p box is: all of it is only what's around the
    /// view, as it may be long.
    KRYS_NODISCARD GraphicsContext &EnterPage(const layout::Box &box, const LayoutRect &bounds,
                                              FragmentPieceEffects effects) noexcept;

    /// @brief The same for what's in a scroll container, whose box @p box is, in the view of @p viewSize:
    /// only what's around that if it's all of it. Nothing painted in the same flow overlaps it.
    KRYS_NODISCARD GraphicsContext &EnterScroller(const layout::Box &box, const LayoutRect &bounds,
                                                  const SizeF &scrolledBy, const SizeF &viewSize,
                                                  FragmentPieceEffects effects) noexcept;

    /// @brief The same for its scrollbars, whose border box is @p borderBox, once what's in it is painted.
    KRYS_NODISCARD GraphicsContext &EnterScrollbars(const layout::Box &box, const LayoutRect &borderBox,
                                                    FragmentPieceEffects effects) noexcept;

    /// @brief What's painted next goes on in what was before EnterScroller, or EnterScrollbars.
    void LeaveScroller() noexcept;

    /// @brief The boxes of the scroll containers that have been.
    KRYS_NODISCARD const List<const layout::Box *> &Scrollers() const noexcept
    {
      return _scrollers;
    }

    KRYS_NODISCARD bool IsOutermost() const noexcept
    {
      return _isOutermost;
    }

    /// @brief Whether what's painted is in a box's own that's painted with what its layer would do, so that
    /// no layers can be in it.
    KRYS_NODISCARD bool IsInWholeOwn() const noexcept
    {
      return _pieces[_current].Box && !_isAfterOwn;
    }

    KRYS_NODISCARD FragmentPieceRecorder &OwnPieces() const noexcept
    {
      return *_ownPieces;
    }

    void LeaveOwn() noexcept;

    /// @brief Has only what @p paint paints over, given a rectangle around it, show of the box's own that it
    /// cuts, with all that's in that.
    void Mask(const Func<void(GraphicsContext &, const RectF &)> &paint) noexcept;

    /// @brief Puts the pixels of @p canvas, in @p rect clipped to @p clip, in a piece of their own for @p
    /// box: over what's been painted, and the rest of the flow that they're in, which goes on under them.
    /// @p around clips it from around it.
    void AddCanvas(const layout::Box &box, HTMLCanvasElement &canvas, const RectF &rect,
                   const RoundedRect &clip, bool isPixelated, SmallList<RoundedRect, 2> around) noexcept;

    /// @brief Whether what's painted at the context's current coordinates is only moved in the view, by whole
    /// device pixels.
    KRYS_NODISCARD bool IsOnlyMoved() const noexcept;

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
    /// @brief From the context's current coordinates to the space that the pieces are in.
    KRYS_NODISCARD TransformationMatrix ToPieces() const noexcept;

    /// @brief Adds the piece of the box of @p node.
    FragmentPiece &AddOwn(const void *node, FragmentPiece piece) noexcept;

    /// @brief Says where @p piece is, which isn't the first.
    void SetBounds(FragmentPiece &piece, const Maybe<RectF> &bounds) noexcept;

    /// @brief Puts what's been painted in the piece that it's in.
    void Flush() noexcept;

    /// @brief Adds @p painted, if anything is, to the piece that's current.
    void AddPainted(const RefPtr<const DisplayList> &painted) noexcept;

    KRYS_NODISCARD RectF ToRecorder(const LayoutRect &rect) const noexcept;

    /// @brief Which piece what's painted next in @p rect goes in, or how many there are if it's a new one.
    KRYS_NODISCARD size_t PieceUnder(const Maybe<RectF> &rect) const noexcept;
  };
}
