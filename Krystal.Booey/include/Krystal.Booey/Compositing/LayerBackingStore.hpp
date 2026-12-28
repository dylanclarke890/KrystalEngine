#pragma once

#include "Krystal.Booey/Compositing/LayerTile.hpp"
#include "Krystal.Core/Containers/List.hpp"

namespace krys::web
{
  class GraphicsLayer;
}

namespace krys::boo
{
  /// @brief What a layer paints, kept in tiles at the layer's scale (its page scale and device scale).
  /// Only the tiles over what's visible of the layer, and a margin around it of half the visible size each
  /// way, are kept; the rest are dropped once they're a tile beyond that, and made again when they're
  /// needed.
  class LayerBackingStore
  {
  private:
    /// @brief The layer's size at its scale, and the pixels that covers.
    SizeF _scaledSize;
    SizeI _size;
    float _scale {1};
    SizeI _tileSize;
    List<LayerTile> _tiles;

  public:
    /// @brief How large a tile is at most, each way, before it's cut to the layer and to what textures can
    /// hold.
    constexpr static int32 MaxTileSize = 512;

    /// @brief Brings the tiles up to date for @p layer, of @p size and drawn at @p scale: tiles over
    /// @p visibleRect and its margin, painted where any of @p dirtyRects is (both in the layer's coordinates)
    /// or they're new. Only what's visible is, and the rest once it is, unless @p paintsMargin, for what's
    /// around it to show in it, as when it's blurred.
    void Update(TextureMapper &textureMapper, const web::GraphicsLayer &layer, const SizeF &size, float scale,
                Span<const RectF> dirtyRects, const RectI &visibleRect, bool paintsMargin) noexcept;

    /// @brief Draws the tiles over @p rect (the layer's bounds).
    void Draw(TextureMapper &textureMapper, const RectF &rect, const TransformationMatrix &transform,
              float opacity) const noexcept;

    void DrawDebugBorders(TextureMapper &textureMapper, const RectF &rect,
                          const TransformationMatrix &transform, const Colour &colour,
                          float width) const noexcept;

    void DrawRepaintCount(TextureMapper &textureMapper, const RectF &rect,
                          const TransformationMatrix &transform, int32 count,
                          const Colour &colour) const noexcept;

    KRYS_NODISCARD const List<LayerTile> &Tiles() const noexcept
    {
      return _tiles;
    }

  private:
    /// @brief Fits the tiles to @p visibleRect (in the layer's pixels): drops those beyond its margin,
    /// refits those the layer's new size cuts, and adds those it lacks.
    /// @return What they cover: those further away are kept, but aren't painted until they're in it.
    KRYS_NODISCARD RectI Cover(const RectI &visibleRect) noexcept;

    KRYS_NODISCARD RectI TileRect(int32 column, int32 row) const noexcept;
  };
}
