#include "Krystal.Booey/NativeImageTextures.hpp"
#include "Krystal.Booey/TextureImage.hpp"
#include "Krystal.Colour/ColourTypes.hpp"
#include "Krystal.Colour/ColourUtilities.hpp"
#include "Krystal.Gfx/Device.hpp"
#include "Krystal.Image/Bitmap.hpp"
#include "Krystal.Web/Graphics/Images/NativeImage.hpp"

namespace krys::boo
{
  namespace
  {
    /// @brief Each device's textures, while anything keeps them.
    KRYS_NODISCARD HashMap<gfx::Device *, NativeImageTextures *> &TexturesByDevice() noexcept
    {
      static HashMap<gfx::Device *, NativeImageTextures *> textures;
      return textures;
    }
  }

  Ref<NativeImageTextures> NativeImageTextures::ForDevice(gfx::Device &device) noexcept
  {
    auto &textures = TexturesByDevice();
    if (const auto found = textures.find(&device); found != textures.end())
    {
      return ShareRef(*found->second);
    }
    auto created = AdoptRef(*new NativeImageTextures(device));
    textures[&device] = created.get();
    return created;
  }

  NativeImageTextures::NativeImageTextures(gfx::Device &device) noexcept : _device(device)
  {
  }

  NativeImageTextures::~NativeImageTextures() noexcept
  {
    TexturesByDevice().erase(&_device);
    for (const auto &[identifier, texture] : _textures)
    {
      _device.Destroy(texture);
    }
    for (const auto &retired : _retired)
    {
      _device.Destroy(retired.Texture);
    }
  }

  gfx::TextureHandle NativeImageTextures::Texture(web::NativeImage &image) noexcept
  {
    // Krystal.Booey makes every image the host holds.
    if (auto *external = image.External())
    {
      return static_cast<TextureImage &>(*external).Handle();
    }

    const auto identifier = image.GetRenderingResourceIdentifier().ToUInt64();
    if (const auto found = _textures.find(identifier); found != _textures.end())
    {
      return found->second;
    }

    const auto *bitmap = image.Bitmap();
    if (!bitmap || bitmap->Size().IsEmpty())
    {
      return {};
    }
    const auto width = static_cast<uint32>(bitmap->Size().Width());
    const auto height = static_cast<uint32>(bitmap->Size().Height());
    auto texture = _device.CreateTexture({.Format = gfx::TextureFormat::BGRA8Unorm,
                                          .Width = width,
                                          .Height = height,
                                          .Usage = gfx::TextureUsage::Sampled,
                                          .DebugName = u8"UI.NativeImage"});
    if (!texture)
    {
      return {};
    }

    // ARGB in a 32-bit value is BGRA in memory. The renderer blends premultiplied colours.
    auto pixels = bitmap->Pixels();
    List<uint32> premultiplied;
    if (bitmap->Alpha() == AlphaPremultiplication::Unpremultiplied)
    {
      premultiplied.reserve(pixels.size());
      for (const auto pixel : pixels)
      {
        premultiplied.push_back(
          packed_colour::ARGB {PremultipliedFlooring(AsSRGBA(packed_colour::ARGB {pixel}))}.Value);
      }
      pixels = premultiplied;
    }
    _device.WriteTexture(*texture, gfx::TextureRegion::Whole2D(width, height),
                         {reinterpret_cast<const byte *>(pixels.data()), pixels.size_bytes()});
    _textures[identifier] = *texture;
    image.AddObserver(*this);
    return *texture;
  }

  void NativeImageTextures::ReleaseRenderingResource(web::RenderingResourceIdentifier identifier) noexcept
  {
    const auto found = _textures.find(identifier.ToUInt64());
    if (found == _textures.end())
    {
      return;
    }
    // Commands recorded in this frame may draw it until they're submitted.
    _retired.push_back({.Texture = found->second, .Frame = _device.FrameNumber()});
    _textures.erase(found);
  }

  void NativeImageTextures::DestroyRetiredTextures() noexcept
  {
    // Commands recorded in a frame are submitted by the time the next one begins.
    const auto frame = _device.FrameNumber();
    std::erase_if(_retired,
                  [&](const RetiredTexture &retired)
                  {
                    if (retired.Frame >= frame)
                    {
                      return false;
                    }
                    _device.Destroy(retired.Texture);
                    return true;
                  });
  }
}
