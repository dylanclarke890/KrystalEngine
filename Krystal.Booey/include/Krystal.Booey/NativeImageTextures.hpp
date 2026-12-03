#pragma once

#include "Krystal.Core/Containers/HashMap.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Macros.hpp"
#include "Krystal.Core/Memory/RefCounted.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Gfx/Handles.hpp"
#include "Krystal.Web/Graphics/RenderingResourceObserver.hpp"

namespace krys::gfx
{
  class Device;
}

namespace krys::web
{
  class NativeImage;
}

namespace krys::boo
{
  /// @brief The textures of the native images drawn on a device, shared by everything that draws with it: an
  /// image of pixels in memory is uploaded the first time it's drawn, and its texture is destroyed once the
  /// image is gone and the frames that may have drawn it have been submitted.
  /// @note An image the host holds (an engine texture, or a canvas snapshot) is drawn as it is; whoever made
  /// it owns its texture.
  class NativeImageTextures final : public RefCounted<NativeImageTextures>,
                                    public web::RenderingResourceObserver
  {
    KRYS_NON_COPY_MOVABLE(NativeImageTextures);

  private:
    /// @brief The texture of an image that's gone, and the frame it went in.
    struct RetiredTexture
    {
      gfx::TextureHandle Texture;
      uint64 Frame;
    };

    gfx::Device &_device;
    /// @brief The uploaded images' textures, by rendering resource identifier.
    HashMap<uint64, gfx::TextureHandle> _textures;
    List<RetiredTexture> _retired;

  public:
    /// @brief The textures of the images drawn on @p device, made while anything keeps them.
    KRYS_NODISCARD static Ref<NativeImageTextures> ForDevice(gfx::Device &device) noexcept;

    ~NativeImageTextures() noexcept override;

    /// @brief The texture to draw @p image with: its pixels, premultiplied, uploaded on first use, or the
    /// texture the host holds (premultiplied or not, as the image says); invalid if there isn't one.
    KRYS_NODISCARD gfx::TextureHandle Texture(web::NativeImage &image) noexcept;

    /// @brief Destroys the textures of the images that are gone, once the frames that may have drawn them
    /// have been submitted.
    void DestroyRetiredTextures() noexcept;

    void ReleaseRenderingResource(web::RenderingResourceIdentifier identifier) noexcept override;

    void AddRef() const noexcept final
    {
      RefCounted::AddRef();
    }

    void SubRef() const noexcept final
    {
      RefCounted::SubRef();
    }

    KRYS_NODISCARD uint32 GetRefCount() const noexcept final
    {
      return RefCounted::GetRefCount();
    }

  private:
    explicit NativeImageTextures(gfx::Device &device) noexcept;
  };
}
