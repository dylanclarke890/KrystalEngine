#pragma once

#include "Krystal.Booey/Compositing/LayerContents.hpp"
#include "Krystal.Booey/Compositing/LayerTile.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Memory/RefCounted.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"

namespace krys::web
{
  class Image;
}

namespace krys::boo
{
  /// @brief An image shown as a layer's contents. It's uploaded the first time it's drawn, in as few tiles
  /// as textures can be large, and drawn from them, at its own size, however it's scaled.
  class ImageContents final : public LayerContents, public RefCounted<ImageContents>
  {
  private:
    /// @brief The image, until it's uploaded.
    RefPtr<web::Image> _image;
    SizeI _size;
    List<LayerTile> _tiles;

  public:
    KRYS_NODISCARD static Ref<ImageContents> Create(web::Image &image) noexcept
    {
      return AdoptRef(*new ImageContents(image));
    }

    /// @brief Shows @p image instead, uploading it when it's next drawn.
    void SetImage(web::Image &image) noexcept;

    void Draw(TextureMapper &textureMapper, const RectF &rect, const TransformationMatrix &transform,
              float opacity) noexcept override;

    void DrawDebugBorder(TextureMapper &textureMapper, const Colour &colour, float width, const RectF &rect,
                         const TransformationMatrix &transform) noexcept override;

  private:
    explicit ImageContents(web::Image &image) noexcept;

    void Upload(TextureMapper &textureMapper) noexcept;
  };
}
