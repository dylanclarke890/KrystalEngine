#include "Krystal.Web/Graphics/Images/NativeImage.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Colour/Colour.hpp"
#include "Krystal.Image/Bitmap.hpp"
#include "Krystal.Web/Graphics/Images/ExternalImage.hpp"
#include "Krystal.Web/Graphics/RenderingResourceObserver.hpp"

namespace krys::web::tests
{
  namespace
  {
    /// @brief Counts the resources released, and the last.
    class NativeImageTestObserver final : public RefCounted<NativeImageTestObserver>,
                                          public RenderingResourceObserver
    {
    public:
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

      uint32 Released {0u};
      RenderingResourceIdentifier Last;

      void ReleaseRenderingResource(RenderingResourceIdentifier identifier) noexcept override
      {
        ++Released;
        Last = identifier;
      }
    };

    class NativeImageTestExternal final : public ExternalImage
    {
    };
  }

  TEST_CASE("NativeImage: of a bitmap", "[Graphics][NativeImage]")
  {
    auto bitmap =
      img::Bitmap::Create({2, 1}, {0xFF'FF'00'00u, 0xFF'00'FF'00u}, AlphaPremultiplication::Unpremultiplied);
    auto image = NativeImage::Create(bitmap);
    REQUIRE(image);
    CHECK(image->Bitmap() == bitmap.get());
    CHECK_FALSE(image->External());
    CHECK(image->Size() == SizeI(2, 1));
    CHECK(image->Alpha() == AlphaPremultiplication::Unpremultiplied);

    CHECK_FALSE(NativeImage::Create(RefPtr<const img::Bitmap>()));
  }

  TEST_CASE("NativeImage: of an image the host holds", "[Graphics][NativeImage]")
  {
    Ref<ExternalImage> external = AdoptRef(*new NativeImageTestExternal());
    auto image = NativeImage::Create(external, {4, 3}, AlphaPremultiplication::Unpremultiplied);
    CHECK(image->External() == external.get());
    CHECK_FALSE(image->Bitmap());
    CHECK(image->Size() == SizeI(4, 3));
    CHECK(image->Alpha() == AlphaPremultiplication::Unpremultiplied);
    CHECK_FALSE(image->SinglePixelSolidColor());
  }

  TEST_CASE("NativeImage: a single pixel's colour", "[Graphics][NativeImage]")
  {
    SECTION("Premultiplied pixels are unpremultiplied")
    {
      auto image = NativeImage::Create(
        img::Bitmap::Create({1, 1}, {0x80'80'00'00u}, AlphaPremultiplication::Premultiplied));
      auto colour = image->SinglePixelSolidColor();
      REQUIRE(colour);
      CHECK(colour->ToColourTypeLossy<SRGBA<uint8>>() == SRGBA<uint8> {255, 0, 0, 128});
    }

    SECTION("Only for 1x1 images")
    {
      auto image = NativeImage::Create(img::Bitmap::Create({2, 1}, AlphaPremultiplication::Premultiplied));
      CHECK_FALSE(image->SinglePixelSolidColor());
    }
  }

  TEST_CASE("NativeImage: tells its observers when it's destroyed", "[Graphics][NativeImage]")
  {
    auto observerRef = AdoptRef(*new NativeImageTestObserver());
    auto &observer = *observerRef;
    RenderingResourceIdentifier identifier;
    {
      auto image = NativeImage::Create(img::Bitmap::Create({1, 1}, AlphaPremultiplication::Premultiplied));
      identifier = image->GetRenderingResourceIdentifier();
      image->AddObserver(observer);
      image->AddObserver(observer);
      CHECK(observer.Released == 0u);
    }
    CHECK(observer.Released == 1u);
    CHECK(observer.Last == identifier);

    SECTION("An observer that's gone isn't told")
    {
      auto image = NativeImage::Create(img::Bitmap::Create({1, 1}, AlphaPremultiplication::Premultiplied));
      {
        auto gone = AdoptRef(*new NativeImageTestObserver());
        image->AddObserver(*gone);
      }
      image = nullptr;
      CHECK(observer.Released == 1u);
    }
  }
}
