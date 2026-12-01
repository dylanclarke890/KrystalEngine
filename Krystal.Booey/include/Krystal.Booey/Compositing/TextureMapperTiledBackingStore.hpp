/*
 Copyright (C) 2013 Nokia Corporation and/or its subsidiary(-ies)

 This library is free software; you can redistribute it and/or
 modify it under the terms of the GNU Library General Public
 License as published by the Free Software Foundation; either
 version 2 of the License, or (at your option) any later version.

 This library is distributed in the hope that it will be useful,
 but WITHOUT ANY WARRANTY; without even the implied warranty of
 MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 Library General Public License for more details.

 You should have received a copy of the GNU Library General Public License
 along with this library; see the file COPYING.LIB.  If not, write to
 the Free Software Foundation, Inc., 51 Franklin Street, Fifth Floor,
 Boston, MA 02110-1301, USA.
 */

#pragma once

#include "Krystal.Booey/Compositing/TextureMapperBackingStore.hpp"
#include "Krystal.Booey/Compositing/TextureMapperTile.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Memory/RefCounted.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"
#include "Krystal.Maths/Geometry/Size.hpp"

namespace krys::web
{
  class GraphicsLayer;
  class Image;
}

namespace krys::boo
{
  /// @brief A layer's contents in tiles. An image's tiles cover all of it; a layer's cover what's visible of
  /// it and a margin around that, and are painted where they're dirty.
  class TextureMapperTiledBackingStore final : public RefCounted<TextureMapperTiledBackingStore>,
                                               public TextureMapperBackingStore
  {
  private:
    List<TextureMapperTile> _tiles;
    SizeF _size;
    RefPtr<web::Image> _image;
    float _contentsScale {1};
    bool _isScaleDirty {false};

    // A layer's tiles: their size, the rect they cover, and the rect beyond which they're dropped (in the
    // backing store's coordinates).
    SizeI _tileSize;
    RectI _visibleRect;
    RectI _coverRect;
    RectI _keepRect;

  public:
    KRYS_NODISCARD static Ref<TextureMapperTiledBackingStore> Create() noexcept
    {
      return AdoptRef(*new TextureMapperTiledBackingStore);
    }

    ~TextureMapperTiledBackingStore() noexcept override = default;

    void PaintToTextureMapper(TextureMapper &textureMapper, const RectF &targetRect,
                              const TransformationMatrix &transform, float opacity) noexcept override;

    void DrawBorder(TextureMapper &textureMapper, const web::Color &borderColor, float borderWidth,
                    const RectF &targetRect, const TransformationMatrix &transform) noexcept override;

    void DrawRepaintCounter(TextureMapper &textureMapper, int32 repaintCount, const web::Color &borderColor,
                            const RectF &targetRect, const TransformationMatrix &transform) noexcept override;

    void UpdateContentsScale(float scale) noexcept;

    void UpdateContents(TextureMapper &textureMapper, web::Image *image, const SizeF &totalSize,
                        const RectI &dirtyRect) noexcept;

    /// @brief Covers `visibleRect` (in the layer's coordinates) and a margin around it with tiles for a
    /// viewport of `viewportSize`, and paints what's dirty of them: `dirtyRect` (scaled), and new tiles.
    void UpdateContents(TextureMapper &textureMapper, const web::GraphicsLayer &sourceLayer,
                        const SizeF &totalSize, const RectI &dirtyRect, const RectI &visibleRect,
                        const SizeI &viewportSize) noexcept;

    void SetContentsToImage(web::Image *image) noexcept;

    KRYS_NODISCARD const List<TextureMapperTile> &Tiles() const noexcept
    {
      return _tiles;
    }

  private:
    TextureMapperTiledBackingStore() noexcept = default;

    void CreateOrDestroyTilesIfNeeded(const SizeF &backingStoreSize, const SizeI &tileSize,
                                      bool hasAlpha) noexcept;

    void CreateOrDestroyCoveringTiles(const SizeF &backingStoreSize, const RectI &visibleRect,
                                      const SizeI &viewportSize, int32 maxTextureSize) noexcept;

    void UpdateContentsFromImageIfNeeded(TextureMapper &textureMapper) noexcept;

    KRYS_NODISCARD TransformationMatrix AdjustedTransformForRect(const RectF &targetRect) noexcept;

    KRYS_NODISCARD static SizeI ComputeTileSize(const SizeI &viewportSize, int32 maxTextureSize,
                                                const RectI &contentsRect) noexcept;

    KRYS_NODISCARD Pair<RectI, RectI> ComputeCoverAndKeepRect(const RectI &contentsRect) const noexcept;

    KRYS_NODISCARD RectI TileRectForPosition(const PointI &position,
                                             const RectI &contentsRect) const noexcept;

    KRYS_NODISCARD PointI TilePositionForPoint(const PointI &point) const noexcept;

    KRYS_NODISCARD RectF Rect() const noexcept
    {
      RectF rect(PointF(), _size);
      rect.Scale(_contentsScale);
      return rect;
    }
  };
}
