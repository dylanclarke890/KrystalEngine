#include "Krystal.Booey/NativeImageTextures.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Booey/TextureImage.hpp"
#include "Krystal.Gfx.Tests/TestDevice.hpp"
#include "Krystal.Gfx/Device.hpp"
#include "Krystal.Image/Bitmap.hpp"
#include "Krystal.Web/Graphics/Images/NativeImage.hpp"

namespace krys::boo::tests
{
  namespace
  {
    /// @brief An image the host holds, of a texture the test made.
    class NativeImageTexturesTestImage final : public TextureImage
    {
    private:
      gfx::TextureHandle _texture;

    public:
      explicit NativeImageTexturesTestImage(gfx::TextureHandle texture) noexcept : _texture(texture)
      {
      }

      KRYS_NODISCARD gfx::TextureHandle Handle() const noexcept override
      {
        return _texture;
      }
    };

    KRYS_NODISCARD RefPtr<web::NativeImage> NativeImageTexturesTestBitmapImage() noexcept
    {
      auto image = web::NativeImage::Create(img::Bitmap::Create({2, 1}, {0xFF'FF'00'00u, 0x80'00'FF'00u},
                                                                AlphaPremultiplication::Unpremultiplied));
      REQUIRE(image);
      return image;
    }
  }

  TEST_CASE("NativeImageTextures: one cache for each device", "[UI][GPU]")
  {
    auto device = gfx::tests::CreateTestDevice();
    auto other = gfx::tests::CreateTestDevice();
    {
      auto textures = NativeImageTextures::ForDevice(*device);
      CHECK(NativeImageTextures::ForDevice(*device).get() == textures.get());
      CHECK(NativeImageTextures::ForDevice(*other).get() != textures.get());
    }
  }

  TEST_CASE("NativeImageTextures: uploads an image once, and destroys its texture after it goes", "[UI][GPU]")
  {
    auto device = gfx::tests::CreateTestDevice();
    {
      auto textures = NativeImageTextures::ForDevice(*device);
      device->BeginFrame();
      auto image = NativeImageTexturesTestBitmapImage();
      const auto texture = textures->Texture(*image);
      REQUIRE(texture.IsValid());
      CHECK(textures->Texture(*image) == texture);
      auto desc = device->GetTextureDesc(texture);
      REQUIRE(desc);
      CHECK(desc->Width == 2u);
      CHECK(desc->Height == 1u);

      // The frame that drew it may not have been submitted yet.
      image = nullptr;
      textures->DestroyRetiredTextures();
      CHECK(device->GetTextureDesc(texture).has_value());
      device->EndFrame();

      device->BeginFrame();
      textures->DestroyRetiredTextures();
      CHECK_FALSE(device->GetTextureDesc(texture).has_value());
      device->EndFrame();
    }
  }

  TEST_CASE("NativeImageTextures: an image the host holds is drawn with its own texture", "[UI][GPU]")
  {
    auto device = gfx::tests::CreateTestDevice();
    auto texture = device->CreateTexture({.Format = gfx::TextureFormat::RGBA8Unorm,
                                          .Width = 4u,
                                          .Height = 4u,
                                          .Usage = gfx::TextureUsage::Sampled,
                                          .DebugName = u8"Host"});
    REQUIRE(texture.has_value());
    {
      auto textures = NativeImageTextures::ForDevice(*device);
      auto image = web::NativeImage::Create(AdoptRef(*new NativeImageTexturesTestImage(*texture)), {4, 4},
                                            AlphaPremultiplication::Unpremultiplied);
      CHECK(textures->Texture(*image) == *texture);
    }
    // The cache didn't take the host's texture.
    CHECK(device->GetTextureDesc(*texture).has_value());
    device->Destroy(*texture);
  }

  TEST_CASE("NativeImageTextures: destroys what it holds when it goes", "[UI][GPU]")
  {
    auto device = gfx::tests::CreateTestDevice();
    auto image = NativeImageTexturesTestBitmapImage();
    gfx::TextureHandle texture;
    {
      auto textures = NativeImageTextures::ForDevice(*device);
      texture = textures->Texture(*image);
      REQUIRE(texture.IsValid());
    }
    CHECK_FALSE(device->GetTextureDesc(texture).has_value());
  }
}
