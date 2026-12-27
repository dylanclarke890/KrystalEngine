#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/EnumSet.hpp"
#include "Krystal.Core/Macros.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"
#include "Krystal.Web/Graphics/Layers/GraphicsLayer.hpp"
#include "Krystal.Web/Graphics/Layers/GraphicsLayerClient.hpp"

namespace krys::web
{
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
