#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Maths/Geometry/AffineTransform.hpp"
#include "Krystal.Maths/Geometry/Size.hpp"

namespace krys
{
  /// @brief How an image tile is laid out over what a pattern paints.
  struct PatternTiling
  {
    /// @brief Maps pattern space into the draw's coordinates. In pattern space, a tile is `TileSize` and
    /// tiles repeat every `TileSize` + `Spacing` from the origin, in both directions.
    AffineTransform PatternSpace {};
    SizeF TileSize {};
    /// @brief The transparent gap after each tile.
    SizeF Spacing {};
    /// @brief Whether the tile repeats along each axis; otherwise filtering clamps to the tile's edges, for a
    /// tile that fills what it paints without repeating.
    bool RepeatX {true};
    bool RepeatY {true};

    KRYS_NODISCARD bool operator==(const PatternTiling &) const noexcept = default;
  };
}
