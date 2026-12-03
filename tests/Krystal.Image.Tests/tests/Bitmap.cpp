#include "Krystal.Image/Bitmap.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Image/ImageOrientation.hpp"

namespace krys::img::tests
{
  namespace
  {
    constexpr uint32 A = 0xFF'FF'00'00u;
    constexpr uint32 B = 0xFF'00'FF'00u;
    constexpr uint32 C = 0xFF'00'00'FFu;

    KRYS_NODISCARD List<uint32> PixelsOf(const Bitmap &bitmap) noexcept
    {
      return List<uint32>(bitmap.Pixels().begin(), bitmap.Pixels().end());
    }
  }

  TEST_CASE("Bitmap: a new bitmap is transparent black", "[Bitmap]")
  {
    auto bitmap = Bitmap::Create({2, 3}, AlphaPremultiplication::Unpremultiplied);
    CHECK(bitmap->Size() == SizeI(2, 3));
    CHECK(bitmap->Alpha() == AlphaPremultiplication::Unpremultiplied);
    CHECK(PixelsOf(*bitmap) == List<uint32>(6u, 0u));
  }

  TEST_CASE("Bitmap: pixels are row after row", "[Bitmap]")
  {
    auto bitmap = Bitmap::Create({2, 2}, {A, B, C, 0u}, AlphaPremultiplication::Premultiplied);
    CHECK(bitmap->PixelAt(1, 0) == B);
    CHECK(bitmap->PixelAt(0, 1) == C);
  }

  TEST_CASE("OrientedBitmap: lays the pixels out as they're drawn", "[Bitmap]")
  {
    // A B C
    auto row = Bitmap::Create({3, 1}, {A, B, C}, AlphaPremultiplication::Premultiplied);

    SECTION("None keeps them")
    {
      auto oriented = OrientedBitmap(*row, ImageOrientation::Orientation::None);
      CHECK(oriented->Size() == SizeI(3, 1));
      CHECK(PixelsOf(*oriented) == List<uint32> {A, B, C});
    }

    SECTION("A mirror reverses them")
    {
      auto oriented = OrientedBitmap(*row, ImageOrientation::Orientation::OriginTopRight);
      CHECK(PixelsOf(*oriented) == List<uint32> {C, B, A});
    }

    SECTION("A quarter turn clockwise transposes them")
    {
      auto oriented = OrientedBitmap(*row, ImageOrientation::Orientation::OriginRightTop);
      CHECK(oriented->Size() == SizeI(1, 3));
      CHECK(PixelsOf(*oriented) == List<uint32> {A, B, C});
    }

    SECTION("A quarter turn anticlockwise transposes them the other way")
    {
      auto oriented = OrientedBitmap(*row, ImageOrientation::Orientation::OriginLeftBottom);
      CHECK(oriented->Size() == SizeI(1, 3));
      CHECK(PixelsOf(*oriented) == List<uint32> {C, B, A});
    }

    SECTION("Keeps the alpha")
    {
      auto straight = Bitmap::Create({1, 1}, {A}, AlphaPremultiplication::Unpremultiplied);
      CHECK(OrientedBitmap(*straight, ImageOrientation::Orientation::OriginBottomRight)->Alpha()
            == AlphaPremultiplication::Unpremultiplied);
    }
  }

  TEST_CASE("ScaledBitmap: each pixel averages the area it covers", "[Bitmap]")
  {
    SECTION("Premultiplied colours average as they are")
    {
      auto bitmap = Bitmap::Create({2, 2}, {0xFF'00'00'00u, 0xFF'FF'FF'FFu, 0u, 0u},
                                   AlphaPremultiplication::Premultiplied);
      auto scaled = ScaledBitmap(*bitmap, {1, 1});
      CHECK(scaled->Size() == SizeI(1, 1));
      CHECK(PixelsOf(*scaled) == List<uint32> {0x80'40'40'40u});
    }

    SECTION("Unpremultiplied colours are weighted by their alpha")
    {
      auto bitmap =
        Bitmap::Create({2, 1}, {0xFF'FF'00'00u, 0x00'00'00'FFu}, AlphaPremultiplication::Unpremultiplied);
      auto scaled = ScaledBitmap(*bitmap, {1, 1});
      CHECK(PixelsOf(*scaled) == List<uint32> {0x80'FF'00'00u});
      CHECK(scaled->Alpha() == AlphaPremultiplication::Unpremultiplied);
    }

    SECTION("Scaling up repeats the pixels")
    {
      auto bitmap = Bitmap::Create({2, 1}, {A, B}, AlphaPremultiplication::Premultiplied);
      auto scaled = ScaledBitmap(*bitmap, {4, 1});
      CHECK(PixelsOf(*scaled) == List<uint32> {A, A, B, B});
    }
  }
}
