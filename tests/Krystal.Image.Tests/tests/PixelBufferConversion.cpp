#include "Krystal.Image/PixelBufferConversion.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Core/Containers/Array.hpp"
#include "Krystal.Maths/Geometry/Size.hpp"

namespace krys::img::tests
{
  namespace
  {
    using Pixel = Array<uint8, 4>;

    KRYS_NODISCARD PixelBufferFormat Format(AlphaPremultiplication alpha, PixelFormat format) noexcept
    {
      return {alpha, format, DestinationColourSpace::SRGB};
    }

    /// @brief @p pixel converted from @p from to @p to.
    KRYS_NODISCARD Pixel Convert(const Pixel &pixel, const PixelBufferFormat &from,
                                 const PixelBufferFormat &to) noexcept
    {
      Pixel converted {};
      ConvertImagePixels({from, 4u, {pixel.data(), 4u}}, {to, 4u, {converted.data(), 4u}}, SizeI(1, 1));
      return converted;
    }
  }

  TEST_CASE("PixelBufferConversion: converting between colour spaces", "[PixelBufferConversion]")
  {
    auto format = [](AlphaPremultiplication alpha, PixelFormat pixelFormat, DestinationColourSpace colorSpace)
    {
      return PixelBufferFormat {alpha, pixelFormat, colorSpace};
    };
    const auto srgb =
      format(AlphaPremultiplication::Unpremultiplied, PixelFormat::RGBA8, DestinationColourSpace::SRGB);
    const auto p3 =
      format(AlphaPremultiplication::Unpremultiplied, PixelFormat::RGBA8, DestinationColourSpace::DisplayP3);
    const auto linear =
      format(AlphaPremultiplication::Unpremultiplied, PixelFormat::RGBA8, DestinationColourSpace::LinearSRGB);

    // sRGB's red is inside Display P3's gamut; Display P3's red is outside sRGB's, so it's clipped.
    CHECK(Convert({255, 0, 0, 255}, srgb, p3) == Pixel {234, 51, 35, 255});
    CHECK(Convert({255, 0, 0, 255}, p3, srgb) == Pixel {255, 0, 0, 255});
    CHECK(Convert({234, 51, 35, 255}, p3, srgb) == Pixel {255, 0, 0, 255});
    // Mid grey is about a fifth of white's light.
    CHECK(Convert({128, 128, 128, 255}, srgb, linear) == Pixel {55, 55, 55, 255});
    CHECK(Convert({55, 55, 55, 255}, linear, srgb) == Pixel {128, 128, 128, 255});

    // Colours are converted unpremultiplied, whatever the alpha formats and channel orders.
    const auto premultipliedBGRAP3 =
      format(AlphaPremultiplication::Premultiplied, PixelFormat::BGRA8, DestinationColourSpace::DisplayP3);
    CHECK(Convert({255, 0, 0, 128}, srgb, premultipliedBGRAP3) == Pixel {18, 26, 117, 128});
    CHECK(Convert({0, 0, 128, 128}, premultipliedBGRAP3, srgb) == Pixel {255, 0, 0, 128});
    CHECK(Convert({255, 0, 0, 0}, srgb, premultipliedBGRAP3) == Pixel {0, 0, 0, 0});
  }

  TEST_CASE("PixelBufferConversion: premultiplying, unpremultiplying and swapping channels",
            "[PixelBufferConversion]")
  {
    const auto unpremultipliedRGBA = Format(AlphaPremultiplication::Unpremultiplied, PixelFormat::RGBA8);
    const auto premultipliedRGBA = Format(AlphaPremultiplication::Premultiplied, PixelFormat::RGBA8);
    const auto premultipliedBGRA = Format(AlphaPremultiplication::Premultiplied, PixelFormat::BGRA8);
    const auto unpremultipliedBGRA = Format(AlphaPremultiplication::Unpremultiplied, PixelFormat::BGRA8);

    // Premultiplying rounds up; unpremultiplying rounds down.
    CHECK(Convert({200, 100, 50, 128}, unpremultipliedRGBA, premultipliedRGBA) == Pixel {101, 51, 26, 128});
    CHECK(Convert({101, 51, 26, 128}, premultipliedRGBA, unpremultipliedRGBA) == Pixel {201, 101, 51, 128});
    // Opaque and transparent pixels are kept, except that a premultiplied transparent pixel is zero.
    CHECK(Convert({10, 20, 30, 255}, unpremultipliedRGBA, premultipliedRGBA) == Pixel {10, 20, 30, 255});
    CHECK(Convert({5, 6, 7, 0}, premultipliedRGBA, premultipliedRGBA) == Pixel {5, 6, 7, 0});
    CHECK(Convert({5, 6, 7, 0}, unpremultipliedRGBA, premultipliedBGRA) == Pixel {0, 0, 0, 0});
    CHECK(Convert({5, 6, 7, 0}, unpremultipliedRGBA, unpremultipliedRGBA) == Pixel {5, 6, 7, 0});

    // Red and blue swap between RGBA and BGRA.
    CHECK(Convert({10, 20, 30, 255}, premultipliedRGBA, premultipliedBGRA) == Pixel {30, 20, 10, 255});
    CHECK(Convert({10, 20, 30, 40}, unpremultipliedRGBA, unpremultipliedBGRA) == Pixel {30, 20, 10, 40});
    CHECK(Convert({200, 100, 50, 128}, unpremultipliedRGBA, premultipliedBGRA) == Pixel {26, 51, 101, 128});
    CHECK(Convert({26, 51, 101, 128}, premultipliedBGRA, unpremultipliedRGBA) == Pixel {201, 101, 51, 128});

    // Rows of different strides.
    const uint8 source[] {1, 2, 3, 4, 9, 9, 9, 9, 5, 6, 7, 8, 9, 9, 9, 9};
    uint8 destination[8] {};
    ConvertImagePixels({unpremultipliedRGBA, 8u, source}, {unpremultipliedRGBA, 4u, destination},
                       SizeI(1, 2));
    CHECK(destination[0] == 1);
    CHECK(destination[4] == 5);
    CHECK(destination[7] == 8);

    uint8 copied[8] {};
    CopyRows(8u, source, 4u, copied, 2u, 4u);
    CHECK(copied[3] == 4);
    CHECK(copied[4] == 5);
  }
}
