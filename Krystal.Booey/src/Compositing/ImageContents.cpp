#include "Krystal.Booey/Compositing/ImageContents.hpp"
#include "Krystal.Booey/Compositing/TextureMapper.hpp"
#include "Krystal.Web/Graphics/Images/Image.hpp"
#include "Krystal.Web/Graphics/Images/ImageObserver.hpp"

namespace krys::boo
{
  ImageContents::ImageContents(web::Image &image) noexcept : _image(ShareRef(image))
  {
  }

  void ImageContents::SetImage(web::Image &image) noexcept
  {
    _image = ShareRef(image);
  }

  void ImageContents::Upload(TextureMapper &textureMapper) noexcept
  {
    auto image = krys::move(_image);
    const SizeI size = ExpandedSizeI(image->Size());

    // A grid of tiles as large as textures can be: usually one.
    if (size != _size)
    {
      _size = size;
      _tiles.clear();
      const SizeI tileSize = textureMapper.MaxTextureSize();
      for (int32 y = 0; y < size.Height(); y += tileSize.Height())
      {
        for (int32 x = 0; x < size.Width(); x += tileSize.Width())
        {
          _tiles.push_back(
            {.Rect = Intersection(RectI(x, y, tileSize.Width(), tileSize.Height()), RectI(PointI(), size)),
             .Texture = nullptr,
             .Dirty = {}});
        }
      }
    }

    EnumSet<BitmapTexture::Flags> flags;
    if (!image->CurrentFrameKnownToBeOpaque())
    {
      flags.Add(BitmapTexture::Flags::SupportsAlpha);
    }
    for (auto &tile : _tiles)
    {
      if (!tile.Texture)
      {
        tile.Texture = BitmapTexture::Create(textureMapper.Device(), tile.Rect.Size(), flags);
      }
      else if (tile.Texture->GetFlags() != flags)
      {
        tile.Texture->Reset(tile.Rect.Size(), flags);
      }
      textureMapper.UpdateContents(*tile.Texture, *image, RectI(PointI(), tile.Rect.Size()),
                                   tile.Rect.Location());
    }

    if (auto observer = image->GetImageObserver())
    {
      observer->DidDraw(*image);
    }
  }

  void ImageContents::Draw(TextureMapper &textureMapper, const RectF &rect,
                           const TransformationMatrix &transform, float opacity) noexcept
  {
    if (_image)
    {
      Upload(textureMapper);
    }
    DrawLayerTiles(textureMapper, _tiles, SizeF(_size), rect, transform, opacity);
  }

  void ImageContents::DrawDebugBorder(TextureMapper &textureMapper, const Colour &colour, float width,
                                      const RectF &rect, const TransformationMatrix &transform) noexcept
  {
    DrawLayerTileBorders(textureMapper, _tiles, SizeF(_size), rect, transform, colour, width);
  }
}
