#include "Krystal.Web/Graphics/Gradient.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Colour/Colour.hpp"
#include "Krystal.Image/ImageOrientation.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"

namespace krys::web::tests
{
  TEST_CASE("Gradient: stops", "[Graphics][Gradient]")
  {
    // A stop's colour is kept in extended sRGB, so a colour outside sRGB keeps its components.
    const auto red = ToGradientStop(0.5f, Colour::red);
    CHECK(red.Offset == 0.5f);
    CHECK(red.Colour == ExtendedSRGBA<float> {1, 0, 0, 1});
    const auto [r, g, b, a] = ToGradientStop(1, Colour {DisplayP3<float> {1, 0, 0, 0.5f}}).Colour.Resolved();
    CHECK(r > 1.f);
    CHECK(g < 0.f);
    CHECK(a == 0.5f);

    // Stops are kept in the order they're added (the renderer sorts them), and each changes the hash.
    auto gradient = Gradient::Create({.Shape = LinearGradient {{0, 0}, {0, 100}}});
    const auto empty = gradient->Hash();
    gradient->AddColorStop(ToGradientStop(1, Colour::white));
    gradient->AddColorStop(ToGradientStop(0.25f, Colour::black));
    REQUIRE(gradient->Get().Stops.size() == 2u);
    CHECK(gradient->Get().Stops[0].Offset == 1);
    CHECK(gradient->Get().Stops[1].Offset == 0.25f);
    CHECK(gradient->Hash() != empty);
  }

  TEST_CASE("Gradient", "[Graphics][Gradient]")
  {
    auto linear = Gradient::Create({.Shape = LinearGradient {{0, 0}, {0, 100}}});
    CHECK_FALSE(linear->IsZeroSize());

    CHECK(Gradient::Create({.Shape = LinearGradient {{10, 10}, {10, 10}}})->IsZeroSize());
    CHECK(Gradient::Create({.Shape = RadialGradient {{5, 5}, {5, 5}, 2, 2, 1}})->IsZeroSize());
    CHECK_FALSE(Gradient::Create({.Shape = RadialGradient {{5, 5}, {5, 5}, 0, 2, 1}})->IsZeroSize());
    CHECK_FALSE(Gradient::Create({.Shape = ConicGradient {{5, 5}, 0}})->IsZeroSize());

    SECTION("tiled drawing")
    {
      // A vertical gradient only needs a one pixel wide tile.
      SizeF size {100, 100};
      RectF srcRect {10, 10, 50, 50};
      linear->AdjustParametersForTiledDrawing(size, srcRect, {});
      CHECK(size == SizeF {1, 100});
      CHECK(srcRect == RectF {0, 10, 1, 50});

      // ... unless the tiles are spaced.
      SizeF spacedSize {100, 100};
      RectF spacedRect {10, 10, 50, 50};
      linear->AdjustParametersForTiledDrawing(spacedSize, spacedRect, {2, 2});
      CHECK(spacedSize == SizeF {100, 100});

      auto horizontal = Gradient::Create({.Shape = LinearGradient {{0, 0}, {100, 0}}});
      SizeF horizontalSize {100, 100};
      RectF horizontalRect {10, 10, 50, 50};
      horizontal->AdjustParametersForTiledDrawing(horizontalSize, horizontalRect, {});
      CHECK(horizontalSize == SizeF {100, 1});
      CHECK(horizontalRect == RectF {10, 0, 50, 1});
    }
  }

  TEST_CASE("ImageOrientation", "[Graphics][img::ImageOrientation]")
  {
    using Orientation = img::ImageOrientation::Orientation;

    CHECK(img::ImageOrientation {} == Orientation::None);
    CHECK(img::ImageOrientation::FromEXIFValue(6) == Orientation::OriginRightTop);
    CHECK(img::ImageOrientation::FromEXIFValue(0) == Orientation::None);
    CHECK(img::ImageOrientation::FromEXIFValue(9) == Orientation::None);

    CHECK(img::ImageOrientation {Orientation::OriginRightTop}.UsesWidthAsHeight());
    CHECK_FALSE(img::ImageOrientation {Orientation::OriginBottomRight}.UsesWidthAsHeight());

    CHECK(img::ImageOrientation {Orientation::OriginTopLeft}.WithFlippedY() == Orientation::OriginBottomLeft);
    CHECK(img::ImageOrientation {Orientation::OriginLeftBottom}.WithFlippedY() == Orientation::OriginLeftTop);

    // 90 degrees clockwise: x' = -y + w, y' = x.
    auto transform = img::ImageOrientation {Orientation::OriginRightTop}.TransformFromDefault({20, 10});
    CHECK(transform.A() == 0);
    CHECK(transform.B() == 1);
    CHECK(transform.C() == -1);
    CHECK(transform.D() == 0);
    CHECK(transform.E() == 20);
    CHECK(transform.F() == 0);
    CHECK(img::ImageOrientation {Orientation::OriginTopLeft}.TransformFromDefault({20, 10}).IsIdentity());
  }
}
