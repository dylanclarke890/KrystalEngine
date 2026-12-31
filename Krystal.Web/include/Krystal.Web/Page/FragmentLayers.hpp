#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/EnumSet.hpp"
#include "Krystal.Core/Containers/HashMap.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Containers/Span.hpp"
#include "Krystal.Core/Macros.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Memory/UniquePtr.hpp"
#include "Krystal.Core/Memory/WeakPtr.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"
#include "Krystal.Web/CSS/Resolution/Styleable.hpp"
#include "Krystal.Web/DOM/Nodes/Node.hpp"
#include "Krystal.Web/Graphics/Layers/GraphicsLayer.hpp"
#include "Krystal.Web/Graphics/Layers/GraphicsLayerClient.hpp"
#include "Krystal.Web/Painting/Layers/FragmentPieces.hpp"

namespace krys::web
{
  class BlendingKeyframes;
  class ChangedArea;
  class FrameView;
  class GraphicsContext;
  class GraphicsLayerFactory;
  class HTMLCanvasElement;

  /// @brief The graphics layers that a view's fragments are painted into, which keep what they show from
  /// frame to frame: one for each piece of what's painted, over each other in the root one.
  /// @see painting::FragmentPieceRecorder
  class FragmentLayers final : public GraphicsLayerClient
  {
    KRYS_NON_COPY_MOVABLE(FragmentLayers);

  private:
    /// @brief How a box's own transform can be animated, and what each of its properties is without.
    struct AnimatedLayer
    {
      painting::AnimatedPieceTransform Transform;
      HashMap<AnimatedProperty, TransformationMatrix> Properties;
    };

    struct PieceLayer
    {
      /// @brief The node whose box has the piece, if it's one's, which it's kept for.
      WeakPtr<Node> Box;
      bool HasBox {false};
      /// @brief Whether there's such a node: a `::backdrop` has none.
      bool HasNode {false};
      /// @brief Whether it shows its canvas's pixels.
      bool HasCanvas {false};
      /// @brief Whether it's in the page that a layer scrolls, or that itself.
      bool IsInPage {false};
      bool IsPage {false};
      /// @brief Whether it stays where it is in the view when that's moved.
      bool StaysInView {false};
      /// @brief Whether it's a sticky box, and if so, how far it's moved.
      bool IsSticky {false};
      SizeF StuckBy;
      /// @brief Whether it's what's in a scroll container that a layer scrolls, or in that.
      bool IsScroller {false};
      bool IsInScroller {false};
      SizeF ScrolledBy;
      /// @brief Whether it's a scroll container's scrollbars, and where that's border box is.
      bool IsScrollbars {false};
      LayoutRect ScrollerBox;
      /// @brief The node of the innermost box that's to have its own that it's in, or whose it is, if any.
      WeakPtr<Node> Owner;
      bool HasOwner {false};
      /// @brief Its piece's, from when that was found.
      Maybe<RectF> Bounds;
      /// @brief What it's over, if it's no box's, which it's kept for.
      painting::PieceUnderneath Over;
      /// @brief What's put in the layer it's in: the outermost of those that clip it, or its own.
      RefPtr<GraphicsLayer> Outermost;
      /// @brief Where it is in the space it's painted in, and from that to the view's.
      RectI Rect;
      TransformationMatrix ToView;
      /// @brief Whether that's where it shows: it isn't known in 3D.
      bool IsFlat {true};
      /// @brief From that to what its container's painted in, if it has effects.
      Maybe<TransformationMatrix> ToContainer;
      RefPtr<GraphicsLayer> Layer;
      /// @brief What masks that, if anything does.
      RefPtr<GraphicsLayer> Mask;
      /// @brief How the box's own transform can be animated, if it is: few are.
      UniquePtr<AnimatedLayer> Animated;
      /// @brief What the box is for, if the layer shows its effects, whose animations it may run.
      Maybe<css::WeakStyleable> Target;
      /// @brief Whether it's had animations to run by itself.
      bool RunsAnimations {false};
      /// @brief What has that in its parent's perspective, if it's animated, and holds only it.
      RefPtr<GraphicsLayer> Perspective;
      /// @brief What clips that, from the outermost in: each holds only the next.
      List<RefPtr<GraphicsLayer>> Clips;
      /// @brief Those in it, over what's painted into it.
      List<PieceLayer> Children;
    };

    /// @brief What layers are put in.
    struct Container
    {
      RectI Rect;
      /// @brief From the space that it shows them in, which is flat unless it preserves 3D.
      TransformationMatrix ToView;
      bool IsFlat {true};
      bool IsInPage {false};
      bool IsInScroller {false};
      Node *Owner {nullptr};
      bool HasOwner {false};
    };

    /// @brief What's painted in @p Rect of the view, in the device's pixels. A layer is painted a tile at a
    /// time, and finding what the fragments paint takes in all of the page however little of it that is, so
    /// it's found for all the tiles and layers at once.
    struct Recording
    {
      /// @brief Null if it's everything, wherever it is.
      Maybe<RectF> Rect;
      float DeviceScaleFactor {1};
      List<painting::FragmentPiece> Pieces;
      List<painting::PlacedInPiece> Placed;
      /// @brief The backdrops that are painted, and where.
      List<painting::PlacedInPiece> Backdrops;
      /// @brief Whether what's in the page that a layer scrolls was left out.
      bool SkipsPage {false};
      /// @brief What stays where it is as the layers that it's painted in scroll.
      List<painting::PlacedInPiece> Staying;
      /// @brief Whether anything is blended that pieces can't.
      bool BlendsAcross {false};
    };

    FrameView &_view;
    /// @brief The view's, which only holds the others.
    RefPtr<GraphicsLayer> _root;
    /// @brief From the one under all the others up.
    List<PieceLayer> _layers;
    /// @brief What's been painted since the last update.
    Maybe<Recording> _recording;
    /// @brief Others of the same update, of other parts of the view.
    List<Recording> _otherRecordings;
    /// @brief Which layers the boxes on the page were in when it was last painted.
    List<painting::PlacedInPiece> _placed;
    List<css::WeakStyleable> _unanimated;
    /// @brief The pieces whose layers stay as they are, while the rest are being updated.
    painting::KeptPieces _kept;
    /// @brief The backdrops that layers were painted with, which show what's under them. Some may be gone, if
    /// not all has been painted since.
    List<painting::PlacedInPiece> _backdrops;
    /// @brief What scrolling changes in the layers that do, in the same way.
    List<painting::PlacedInPiece> _staying;
    /// @brief Whether something in the page is blended that layers in it can't, so that it has none.
    bool _keepsBlendedWhole {false};
    /// @brief How far the page was scrolled at the last update.
    ScrollPosition _lastScroll;
    /// @brief Whether what's changed out of the view hasn't been recorded, which may be in other layers.
    bool _hasChangedOutOfView {false};
    /// @brief Where in the view a layer scrolls the page, if one does.
    Maybe<RectF> _pageInView;

  public:
    /// @brief The layers of @p view, which outlives them, made by the host's @p factory.
    FragmentLayers(FrameView &view, GraphicsLayerFactory &factory) noexcept;

    ~FragmentLayers() noexcept override;

    /// @brief Has them paint what's changed since the last time.
    /// @return The root one, in the view's coordinates, for the host to draw.
    GraphicsLayer &Update() noexcept;

    /// @brief Shows what's been drawn on @p canvas, if a layer shows its pixels.
    /// @return Whether one does, so that nothing's to be painted for it.
    KRYS_NODISCARD bool ShowDrawn(const HTMLCanvasElement &canvas) noexcept;

    /// @brief Takes the elements whose layers ran animations and have gone since the last time: the page has
    /// their styles from when those took over.
    KRYS_NODISCARD List<css::WeakStyleable> TakeUnanimated() noexcept;

    /// @brief Whether there's a layer that can run animations of the box of @p target, and of its transform
    /// if
    /// @p isTransform.
    KRYS_NODISCARD bool CanAnimate(const css::Styleable &target, bool isTransform) const noexcept;

    /// @brief Has the layer of the box of @p target run @p animation of @p keyframes, @p timeOffset seconds
    /// into it.
    /// @return Whether it does.
    bool StartAnimation(const css::Styleable &target, double timeOffset,
                        const GraphicsLayerAnimation &animation, const BlendingKeyframes &keyframes) noexcept;

    void PauseAnimation(const css::Styleable &target, double timeOffset, const utf8_string &name) noexcept;

    void RemoveAnimation(const css::Styleable &target, const utf8_string &name) noexcept;

#pragma region The client of the graphics layers

    void PaintContents(const GraphicsLayer &layer, GraphicsContext &context, const RectF &clip,
                       EnumSet<GraphicsLayerPaintBehavior> behaviour) noexcept override;

    KRYS_NODISCARD float DeviceScaleFactor() const noexcept override;

    KRYS_NODISCARD bool IsTrackingRepaints() const noexcept override;

    KRYS_NODISCARD TransformationMatrix TransformMatrixForProperty(
      const GraphicsLayer &layer, AnimatedProperty property) const noexcept override;

#pragma endregion

  private:
    /// @brief The layer of the box of @p target itself, or null.
    KRYS_NODISCARD PieceLayer *OwnLayerOf(const css::Styleable &target) noexcept;

    /// @brief Finds what the fragments paint in @p rect of the view, or everywhere.
    void Record(const Maybe<RectF> &rect, bool skipsPage = false) noexcept;

    /// @brief Takes the backdrops and what stays in the recording into those that layers are painted with.
    void AddNoted() noexcept;

    /// @brief The layers by what they're in, found once they're first asked for.
    class LayersAround;

    /// @brief Finds where @p backdrop is in the view, or null if that isn't known.
    KRYS_NODISCARD Maybe<Region> AreaOf(LayersAround &around,
                                        const painting::PlacedInPiece &backdrop) const noexcept;

    /// @brief Has the backdrops painted again that what's in @p changed of the view may be under, or that
    /// those are; or all of them if @p isAnywhere.
    /// @return Where those are in the view.
    KRYS_NODISCARD Region RepaintBackdrops(LayersAround &around, Region changed,
                                           bool isAnywhere) const noexcept;

    /// @brief Has the layers painted again that @p changed says are to be.
    /// @return Where those are in the view.
    KRYS_NODISCARD Region RepaintLayers(const ChangedArea &changed) const noexcept;

    /// @brief Records what's in @p changedRect of the view and in @p repainted, if that goes past it.
    void RecordWith(const Region &repainted, RectF &changedRect) noexcept;

    /// @brief Finds the pieces that needn't be found again: those that nothing in has @p changed, nor what
    /// their layers do.
    void FindKept(const ChangedArea &changed, bool hasScrolled) noexcept;

    /// @brief Updates only the layers that what's @p changed is in, in @p changedRect of the view, once those
    /// that were scrolled have been moved.
    /// @return Whether that's all there is to do. If not, all of them are to be found again.
    KRYS_NODISCARD bool UpdateChangedLayers(const ChangedArea &changed, RectF changedRect,
                                            bool hasScrolled) noexcept;

    struct PlacedOtherwise
    {
      painting::PlacedInPiece Placed;
      /// @brief Whether it's only listed before or after. It may be painted then all the same, in any of the
      /// layers around it, as only what's painted once there are layers is.
      bool IsUnmatched {false};
    };

    /// @brief Finds what's painted that's been added, taken away, put in another piece or under or over what
    /// it wasn't since the page was last painted, so that it's to be painted again where it was and where it
    /// is.
    KRYS_NODISCARD List<PlacedOtherwise> FindPlacedOtherwise() const noexcept;

    /// @brief Finds where @p node 's box paints in the view, whose layer is new or is gone, or null if that
    /// isn't known: with @p changed, the parts of it that have, as it's painted in what's around that or was.
    KRYS_NODISCARD Maybe<Region> AreaAroundOwn(const Node &node, const Region &changed) const noexcept;

    /// @brief Visits the layers of what's painted around the box's own that @p own is.
    static void VisitAround(LayersAround &around, const painting::PlacedInPiece &own,
                            const auto &visit) noexcept;

    /// @brief Has what shows @p otherwise painted again, where that is in its layer.
    /// @return Where that is in the view.
    KRYS_NODISCARD Region RepaintPlaced(LayersAround &around,
                                        const PlacedOtherwise &otherwise) const noexcept;

    /// @brief Whether the layers that those of @p pieces that are kept are in are where they were.
    KRYS_NODISCARD bool KeptStayInPlace(const List<PieceLayer> &layers,
                                        Span<const painting::FragmentPiece> pieces) const noexcept;

    /// @brief Records all of it, and gives the pieces of that their layers.
    void RecordAll() noexcept;

    /// @brief Moves the layers of the page, if @p hasPageMoved, and of the scroll containers that @p changed
    /// says were scrolled, and those that that sticks, to where they are now.
    /// @return Whether all of those have layers.
    KRYS_NODISCARD bool MoveScrolled(const ChangedArea &changed, bool hasPageMoved) noexcept;

    /// @brief Whether @p pieces, found with some of them kept, are those that @p layers were given for, in
    /// the same places.
    KRYS_NODISCARD bool AreLayersOf(const List<PieceLayer> &layers,
                                    Span<const painting::FragmentPiece> pieces) const noexcept;

    /// @brief Moves the page's layer to where it's scrolled, and what stays in the view back by as much.
    /// @return Whether it has one.
    KRYS_NODISCARD bool MovePage() noexcept;

    /// @brief Moves @p layer, and what's in it, by @p distance in the space of the layer it's in.
    static void MoveLayer(PieceLayer &layer, const SizeF &distance) noexcept;

    /// @brief Moves the layers of sticky boxes to where they are now that what they're in is scrolled.
    void MoveSticky() noexcept;

    /// @brief Moves the layers that scroll what's in @p scrollers to where that's scrolled to.
    /// @return Whether there are layers for them all.
    KRYS_NODISCARD bool MoveScrollers(const List<WeakPtr<Node>> &scrollers) noexcept;

    /// @brief Gives each of @p pieces, which are in @p container, its layer: the one of @p layers it had, if
    /// it has the same box, or is as many pieces that are no box's up.
    /// @return Those to put in the container's.
    KRYS_NODISCARD List<Ref<GraphicsLayer>> MatchLayers(Span<const painting::FragmentPiece> pieces,
                                                        List<PieceLayer> &layers,
                                                        const Container &container) noexcept;

    /// @brief Gives @p piece a layer that masks it, or takes it away.
    void MaskLayer(PieceLayer &piece, bool isMasked) noexcept;

    /// @brief Puts the layer of @p piece in one that has it in @p perspective, which is at @p position; or in
    /// none without.
    void PutInPerspective(PieceLayer &piece, const Maybe<TransformationMatrix> &perspective,
                          PointF position) noexcept;

    /// @brief Puts @p piece, which is in a layer that shows @p container, in layers that clip it to @p
    /// shapes.
    /// @return The outermost, or its own if there are none.
    KRYS_NODISCARD Ref<GraphicsLayer> ClipLayer(PieceLayer &piece, Span<const RoundedRect> shapes,
                                                const RectI &container) noexcept;

    /// @brief Takes the layers of @p piece away, and those in it.
    void RemoveLayers(PieceLayer &piece) noexcept;

    /// @brief Has what shows @p region of the view in @p piece painted again, where that's shown by @p
    /// toView.
    static void SetNeedsDisplayIn(const PieceLayer &piece, const TransformationMatrix &toView,
                                  const Region &region) noexcept;
  };
}
