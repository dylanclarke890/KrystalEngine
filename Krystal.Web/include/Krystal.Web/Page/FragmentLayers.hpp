#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/EnumSet.hpp"
#include "Krystal.Core/Macros.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"
#include "Krystal.Web/Graphics/Layers/GraphicsLayer.hpp"
#include "Krystal.Web/Graphics/Layers/GraphicsLayerClient.hpp"

namespace krys::web
{
  class DisplayList;
  class FrameView;
  class GraphicsContext;
  class GraphicsLayerFactory;

  /// @brief The graphics layers that a view's fragments are painted into, which keep what they show from
  /// frame to frame.
  // FIXME: More than one, for what moves or changes by itself.
  class FragmentLayers final : public GraphicsLayerClient
  {
    KRYS_NON_COPY_MOVABLE(FragmentLayers);

  private:
    FrameView &_view;
    RefPtr<GraphicsLayer> _root;

    /// @brief What's painted in @p Rect of the view, in the device's pixels. A layer is painted a tile at a
    /// time, and finding what the fragments paint takes in all of the page however little of it that is, so
    /// it's found for all the tiles at once.
    struct Recording
    {
      RectF Rect;
      float DeviceScaleFactor {1};
      Ref<const DisplayList> Contents;
    };

    /// @brief What's been painted since the last update.
    Maybe<Recording> _recording;

    /// @brief What of the view that found had changed.
    RectF _changedRect;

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
  };
}
