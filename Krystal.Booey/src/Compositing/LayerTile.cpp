#include "Krystal.Booey/Compositing/LayerTile.hpp"
#include "Krystal.Booey/Compositing/LayerContents.hpp"
#include "Krystal.Booey/Compositing/TextureMapper.hpp"

namespace krys::boo
{
  namespace
  {
    /// @brief From the pixels of something @p size large to @p rect, then on by @p transform.
    KRYS_NODISCARD TransformationMatrix TileSpace(const SizeF &size, const RectF &rect,
                                                  const TransformationMatrix &transform) noexcept
    {
      return transform * TransformationMatrix::RectToRect(RectF(PointF(), size), rect);
    }
  }

  void LayerContents::DrawDebugBorder(TextureMapper &textureMapper, const Colour &colour, float width,
                                      const RectF &rect, const TransformationMatrix &transform) noexcept
  {
    textureMapper.DrawBorder(colour, width, rect, transform);
  }

  void DrawLayerTiles(TextureMapper &textureMapper, Span<const LayerTile> tiles, const SizeF &size,
                      const RectF &rect, const TransformationMatrix &transform, float opacity) noexcept
  {
    const auto space = TileSpace(size, rect, transform);
    for (const auto &tile : tiles)
    {
      if (tile.Texture)
      {
        textureMapper.DrawTexture(*tile.Texture, RectF(tile.Rect), space, opacity);
      }
    }
  }

  void DrawLayerTileBorders(TextureMapper &textureMapper, Span<const LayerTile> tiles, const SizeF &size,
                            const RectF &rect, const TransformationMatrix &transform, const Colour &colour,
                            float width) noexcept
  {
    const auto space = TileSpace(size, rect, transform);
    for (const auto &tile : tiles)
    {
      textureMapper.DrawBorder(colour, width, RectF(tile.Rect), space);
    }
  }

  void DrawLayerTileCounts(TextureMapper &textureMapper, Span<const LayerTile> tiles, const SizeF &size,
                           const RectF &rect, const TransformationMatrix &transform, int32 count,
                           const Colour &colour) noexcept
  {
    const auto space = TileSpace(size, rect, transform);
    for (const auto &tile : tiles)
    {
      textureMapper.DrawNumber(count, colour, PointF(tile.Rect.Location()), space);
    }
  }
}
