#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/EnumSet.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Containers/Span.hpp"
#include "Krystal.Core/Macros.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Memory/WeakPtr.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"
#include "Krystal.Web/DOM/Nodes/Node.hpp"
#include "Krystal.Web/Graphics/Layers/GraphicsLayer.hpp"
#include "Krystal.Web/Graphics/Layers/GraphicsLayerClient.hpp"
#include "Krystal.Web/Painting/Layers/FragmentPieces.hpp"

namespace krys::web
{
  class FrameView;
  class GraphicsContext;
  class GraphicsLayerFactory;

  /// @brief The graphics layers that a view's fragments are painted into, which keep what they show from
  /// frame to frame: one for each piece of what's painted, over each other in the root one.
  /// @see painting::FragmentPieceRecorder
  class FragmentLayers final : public GraphicsLayerClient
  {
    KRYS_NON_COPY_MOVABLE(FragmentLayers);

  private:
    struct PieceLayer
    {
      /// @brief The node whose box has the piece for its own, if it's one's, which it's kept for.
      WeakPtr<Node> Owner;
      bool HasOwner {false};
      /// @brief Where it is in the view, or in the space it's painted in if it has effects.
      RectI Rect;
      Maybe<AffineTransform> ToView;
      RefPtr<GraphicsLayer> Layer;
      /// @brief What clips that, from the outermost in: each holds only the next.
      List<RefPtr<GraphicsLayer>> Clips;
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
    };

    FrameView &_view;
    /// @brief The view's, which only holds the others.
    RefPtr<GraphicsLayer> _root;
    /// @brief From the one under all the others up.
    List<PieceLayer> _layers;
    /// @brief What's been painted since the last update.
    Maybe<Recording> _recording;
    /// @brief Which layers the boxes on the page were in when it was last painted.
    List<painting::PlacedInPiece> _placed;

  public:
    /// @brief The layers of @p view, which outlives them, made by the host's @p factory.
    FragmentLayers(FrameView &view, GraphicsLayerFactory &factory) noexcept;

    ~FragmentLayers() noexcept override;

    /// @brief Has them paint what's changed since the last time.
    /// @return The root one, in the view's coordinates, for the host to draw.
    GraphicsLayer &Update() noexcept;

#pragma region The client of the graphics layers

    void PaintContents(const GraphicsLayer &layer, GraphicsContext &context, const RectF &clip,
                       EnumSet<GraphicsLayerPaintBehavior> behaviour) noexcept override;

    KRYS_NODISCARD float DeviceScaleFactor() const noexcept override;

#pragma endregion

  private:
    /// @brief Finds what the fragments paint in @p rect of the view, or everywhere.
    void Record(const Maybe<RectF> &rect) noexcept;

    /// @brief Gives each piece that's been recorded its layer: the one it had, if it has the same owner, or
    /// is as many pieces that have none up.
    void MatchLayers() noexcept;

    /// @brief Puts @p piece in layers that clip it to @p shapes.
    /// @return The outermost, or its own if there are none.
    KRYS_NODISCARD Ref<GraphicsLayer> ClipLayer(PieceLayer &piece, Span<const RoundedRect> shapes) noexcept;

    /// @brief Takes the layers of @p piece away.
    static void RemoveLayers(PieceLayer &piece) noexcept;

    /// @brief Has what shows @p region of the view in @p piece painted again.
    static void SetNeedsDisplayIn(const PieceLayer &piece, const Region &region) noexcept;
  };
}
