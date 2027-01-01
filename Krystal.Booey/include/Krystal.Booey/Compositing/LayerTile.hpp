#pragma once

#include "Krystal.Booey/Compositing/BitmapTexture.hpp"
#include "Krystal.Colour/Colour.hpp"
#include "Krystal.Core/Containers/Span.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"
#include "Krystal.Maths/Geometry/Region.hpp"
#include "Krystal.Maths/Geometry/TransformationMatrix.hpp"

namespace krys::boo
{
  class TextureMapper;

  /// @brief A part of what a layer draws, in a texture of its own: textures have a maximum size, and a large
  /// layer keeps only the parts near what's visible.
  struct LayerTile
  {
    /// @brief Where it is, in the pixels of what it's part of.
    RectI Rect;
    RefPtr<BitmapTexture> Texture;
    /// @brief What of it needs painting again, in the same pixels.
    Region Dirty;
  };

  /// @brief Draws @p tiles, the parts of something @p size pixels large, stretched over @p rect.
  void DrawLayerTiles(TextureMapper &textureMapper, Span<const LayerTile> tiles, const SizeF &size,
                      const RectF &rect, const TransformationMatrix &transform, float opacity) noexcept;

  /// @brief Outlines each of @p tiles, laid out as `DrawLayerTiles` draws them.
  void DrawLayerTileBorders(TextureMapper &textureMapper, Span<const LayerTile> tiles, const SizeF &size,
                            const RectF &rect, const TransformationMatrix &transform, const Colour &colour,
                            float width) noexcept;

  /// @brief Writes @p count in the top-left corner of each of @p tiles, laid out as `DrawLayerTiles` draws
  /// them.
  void DrawLayerTileCounts(TextureMapper &textureMapper, Span<const LayerTile> tiles, const SizeF &size,
                           const RectF &rect, const TransformationMatrix &transform, int32 count,
                           const Colour &colour) noexcept;
}
