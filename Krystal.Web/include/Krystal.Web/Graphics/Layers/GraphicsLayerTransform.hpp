#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Maths/Geometry/TransformationMatrix.hpp"

namespace krys::web
{
  class GraphicsLayer;

  /// @brief The transforms that place a graphics layer and its children: from their coordinates to those
  /// its parent places its children in (the root's coordinates, all the way up).
  struct GraphicsLayerTransform
  {
    /// @brief From the layer's coordinates.
    TransformationMatrix Layer;
    /// @brief From its children's coordinates: the layer's own with its children transform, flattened to
    /// 2D unless it preserves 3D.
    TransformationMatrix Children;

    /// @brief @p layer's transforms, given its parent's transform for its children (the identity for the
    /// root): it's moved to its position (less its bounds origin), and its transform applied about its
    /// anchor point.
    KRYS_NODISCARD static GraphicsLayerTransform For(const GraphicsLayer &layer,
                                                     const TransformationMatrix &parentChildren) noexcept;

    /// @brief @p layer's transforms with @p transform in place of its own, such as its transform where an
    /// animation has it.
    KRYS_NODISCARD static GraphicsLayerTransform For(const GraphicsLayer &layer,
                                                     const TransformationMatrix &parentChildren,
                                                     const TransformationMatrix &transform) noexcept;
  };
}
