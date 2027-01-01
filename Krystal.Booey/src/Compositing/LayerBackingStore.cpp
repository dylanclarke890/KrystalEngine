#include "Krystal.Booey/Compositing/LayerBackingStore.hpp"
#include "Krystal.Booey/Compositing/TextureMapper.hpp"
#include <algorithm>

namespace krys::boo
{
  namespace
  {
    KRYS_NODISCARD RectI ScaledOut(const RectF &rect, float scale) noexcept
    {
      RectF scaled = rect;
      scaled.Scale(scale);
      return EnclosingRectI(scaled);
    }
  }

  RectI LayerBackingStore::TileRect(int32 column, int32 row) const noexcept
  {
    return Intersection(
      RectI(column * _tileSize.Width(), row * _tileSize.Height(), _tileSize.Width(), _tileSize.Height()),
      RectI(PointI(), _size));
  }

  RectI LayerBackingStore::Cover(const RectI &visibleRect) noexcept
  {
    const RectI bounds(PointI(), _size);
    RectI covered = visibleRect;
    covered.InflateX(visibleRect.Width() / 2);
    covered.InflateY(visibleRect.Height() / 2);
    covered.Intersect(bounds);
    RectI kept = covered;
    kept.InflateX(_tileSize.Width());
    kept.InflateY(_tileSize.Height());
    kept.Intersect(bounds);

    // Tiles beyond what's kept go; one the layer's new size cuts (or extends, at its edge) is refitted and
    // painted again.
    std::erase_if(_tiles,
                  [&](LayerTile &tile)
                  {
                    if (!tile.Rect.Intersects(kept))
                    {
                      return true;
                    }
                    const auto fitted =
                      TileRect(tile.Rect.X() / _tileSize.Width(), tile.Rect.Y() / _tileSize.Height());
                    if (fitted.IsEmpty())
                    {
                      return true;
                    }
                    if (fitted != tile.Rect)
                    {
                      tile.Rect = fitted;
                      tile.Dirty = Region(fitted);
                      if (tile.Texture)
                      {
                        tile.Texture->Reset(fitted.Size(), {BitmapTexture::Flags::SupportsAlpha});
                      }
                    }
                    return false;
                  });

    if (covered.IsEmpty())
    {
      return covered;
    }
    const int32 firstColumn = covered.X() / _tileSize.Width();
    const int32 lastColumn = (covered.MaxX() - 1) / _tileSize.Width();
    const int32 firstRow = covered.Y() / _tileSize.Height();
    const int32 lastRow = (covered.MaxY() - 1) / _tileSize.Height();
    for (int32 row = firstRow; row <= lastRow; ++row)
    {
      for (int32 column = firstColumn; column <= lastColumn; ++column)
      {
        const auto rect = TileRect(column, row);
        const bool present =
          std::ranges::any_of(_tiles, [&](const LayerTile &tile) { return tile.Rect == rect; });
        if (!rect.IsEmpty() && !present)
        {
          _tiles.push_back({.Rect = rect, .Texture = nullptr, .Dirty = Region(rect)});
        }
      }
    }
    return covered;
  }

  void LayerBackingStore::Update(TextureMapper &textureMapper, const web::GraphicsLayer &layer,
                                 const SizeF &size, float scale, Span<const RectF> dirtyRects,
                                 const RectI &visibleRect, bool paintsMargin) noexcept
  {
    _scaledSize = size;
    _scaledSize.Scale(scale);
    _size = ExpandedSizeI(_scaledSize);
    if (_size.IsEmpty())
    {
      _tiles.clear();
      return;
    }

    // Square tiles, cut to the layer and to what a texture can hold. A new scale or tile size starts afresh.
    SizeI tileSize(MaxTileSize, MaxTileSize);
    tileSize.ClampToMaximumSize(_size);
    tileSize.ClampToMaximumSize(textureMapper.MaxTextureSize());
    if (scale != _scale || tileSize != _tileSize)
    {
      _tiles.clear();
      _scale = scale;
      _tileSize = tileSize;
    }

    const auto covered = Cover(ScaledOut(RectF(visibleRect), scale));

    auto painted = covered;
    if (!paintsMargin && !visibleRect.IsEmpty())
    {
      painted = ScaledOut(RectF(visibleRect), scale);
      // What's drawn between pixels takes from those beside it.
      painted.Inflate(2);
    }

    for (auto &tile : _tiles)
    {
      for (const auto &dirtyRect : dirtyRects)
      {
        tile.Dirty.Unite(Region(Intersection(tile.Rect, ScaledOut(dirtyRect, scale))));
      }
      auto due = tile.Dirty;
      due.Intersect(Region(painted));
      const auto dueRect = due.Bounds();
      if (dueRect.IsEmpty())
      {
        continue;
      }
      if (!tile.Texture)
      {
        tile.Texture = BitmapTexture::Create(textureMapper.Device(), tile.Rect.Size(),
                                             {BitmapTexture::Flags::SupportsAlpha});
      }
      // Into the tile's texture, from where the dirty part is in the layer's pixels.
      RectI target = dueRect;
      target.Move(-tile.Rect.X(), -tile.Rect.Y());
      textureMapper.UpdateContents(*tile.Texture, layer, target, dueRect.Location(), _scale);
      tile.Dirty.Subtract(Region(dueRect));
    }
  }

  void LayerBackingStore::Draw(TextureMapper &textureMapper, const RectF &rect,
                               const TransformationMatrix &transform, float opacity) const noexcept
  {
    DrawLayerTiles(textureMapper, _tiles, _scaledSize, rect, transform, opacity);
  }

  void LayerBackingStore::DrawDebugBorders(TextureMapper &textureMapper, const RectF &rect,
                                           const TransformationMatrix &transform, const Colour &colour,
                                           float width) const noexcept
  {
    DrawLayerTileBorders(textureMapper, _tiles, _scaledSize, rect, transform, colour, width);
  }

  void LayerBackingStore::DrawRepaintCount(TextureMapper &textureMapper, const RectF &rect,
                                           const TransformationMatrix &transform, int32 count,
                                           const Colour &colour) const noexcept
  {
    DrawLayerTileCounts(textureMapper, _tiles, _scaledSize, rect, transform, count, colour);
  }
}
