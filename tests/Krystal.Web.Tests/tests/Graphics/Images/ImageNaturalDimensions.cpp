#include "Krystal.Web/Graphics/Images/ImageNaturalDimensions.hpp"
#include "catch2/catch_test_macros.hpp"

namespace krys::web::tests
{
  TEST_CASE("ImageNaturalDimensions: the default sizing algorithm",
            "[Graphics][ImageNaturalDimensions][css-images-3:default-sizing]")
  {
    constexpr auto defaultSize = SizeF(300, 150);

    SECTION("with both dimensions")
    {
      auto natural = ImageNaturalDimensions {.Width = 40.f, .Height = 10.f, .Ratio = {40, 10}};
      CHECK(natural.SizeFor(60.f, 5.f, defaultSize) == SizeF(60, 5));
      CHECK(natural.SizeFor(60.f, null, defaultSize) == SizeF(60, 15));
      CHECK(natural.SizeFor(null, 60.f, defaultSize) == SizeF(240, 60));
      CHECK(natural.SizeFor(null, null, defaultSize) == SizeF(40, 10));
    }

    SECTION("with only a ratio")
    {
      auto natural = ImageNaturalDimensions {.Ratio = {10, 10}};
      CHECK(natural.SizeFor(60.f, 5.f, defaultSize) == SizeF(60, 5));
      CHECK(natural.SizeFor(60.f, null, defaultSize) == SizeF(60, 60));
      CHECK(natural.SizeFor(null, 60.f, defaultSize) == SizeF(60, 60));
      // As large as fits in the default size.
      CHECK(natural.SizeFor(null, null, defaultSize) == SizeF(150, 150));
    }

    SECTION("with one dimension")
    {
      auto wide = ImageNaturalDimensions {.Width = 40.f};
      CHECK(wide.SizeFor(60.f, null, defaultSize) == SizeF(60, 150));
      CHECK(wide.SizeFor(null, 60.f, defaultSize) == SizeF(40, 60));
      CHECK(wide.SizeFor(null, null, defaultSize) == SizeF(40, 150));
      auto tall = ImageNaturalDimensions {.Height = 10.f};
      CHECK(tall.SizeFor(60.f, null, defaultSize) == SizeF(60, 10));
      CHECK(tall.SizeFor(null, 60.f, defaultSize) == SizeF(300, 60));
      CHECK(tall.SizeFor(null, null, defaultSize) == SizeF(300, 10));
    }

    SECTION("with one dimension and a ratio")
    {
      auto natural = ImageNaturalDimensions {.Width = 40.f, .Ratio = {2, 1}};
      CHECK(natural.SizeFor(60.f, null, defaultSize) == SizeF(60, 30));
      CHECK(natural.SizeFor(null, 60.f, defaultSize) == SizeF(120, 60));
      CHECK(natural.SizeFor(null, null, defaultSize) == SizeF(40, 20));
    }

    SECTION("with none")
    {
      auto natural = ImageNaturalDimensions {};
      CHECK(natural.SizeFor(60.f, null, defaultSize) == SizeF(60, 150));
      CHECK(natural.SizeFor(null, 60.f, defaultSize) == SizeF(300, 60));
      CHECK(natural.SizeFor(null, null, defaultSize) == defaultSize);
      // A ratio needs both its sides.
      natural.Ratio = {0, 10};
      CHECK(natural.SizeFor(60.f, null, defaultSize) == SizeF(60, 150));
    }
  }

  TEST_CASE("ImageNaturalDimensions: contain and cover constraints",
            "[Graphics][ImageNaturalDimensions][css-images-3:cover-contain]")
  {
    auto wide = ImageNaturalDimensions {.Width = 40.f, .Height = 20.f, .Ratio = {40, 20}};
    CHECK(wide.ContainedIn({100, 100}) == SizeF(100, 50));
    CHECK(wide.Covering({100, 100}) == SizeF(200, 100));
    CHECK(wide.ContainedIn({100, 10}) == SizeF(20, 10));
    CHECK(wide.Covering({100, 10}) == SizeF(100, 50));
    CHECK(wide.ContainedIn({100, 50}) == SizeF(100, 50));
    CHECK(wide.Covering({100, 50}) == SizeF(100, 50));
    // Without a ratio, it's the area.
    CHECK(ImageNaturalDimensions {.Width = 40.f}.ContainedIn({100, 10}) == SizeF(100, 10));
    CHECK(ImageNaturalDimensions {.Width = 40.f}.Covering({100, 10}) == SizeF(100, 10));
  }

  TEST_CASE("ImageNaturalDimensions: scaling", "[Graphics][ImageNaturalDimensions]")
  {
    auto natural = ImageNaturalDimensions {.Width = 40.f, .Ratio = {2, 1}};
    CHECK(natural.ScaledBy(2) == ImageNaturalDimensions {.Width = 80.f, .Ratio = {2, 1}});
    CHECK(ImageNaturalDimensions {.Height = 40.f}.ScaledBy(.5f) == ImageNaturalDimensions {.Height = 20.f});
  }
}
