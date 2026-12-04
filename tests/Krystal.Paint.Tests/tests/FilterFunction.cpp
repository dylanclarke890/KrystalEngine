#include "Krystal.Paint/FilterFunction.hpp"
#include "catch2/catch_approx.hpp"
#include "catch2/catch_test_macros.hpp"

namespace krys::tests
{
  TEST_CASE("FilterFunction: identities", "[Paint][FilterFunction]")
  {
    using Kind = FilterFunction::Kind;
    CHECK(IsIdentity(FilterFunction::ColourFunction(Kind::Grayscale, 0)));
    CHECK_FALSE(IsIdentity(FilterFunction::ColourFunction(Kind::Grayscale, 0.5)));
    CHECK(IsIdentity(FilterFunction::ColourFunction(Kind::Saturate, 1)));
    CHECK_FALSE(IsIdentity(FilterFunction::ColourFunction(Kind::Saturate, 0)));
    CHECK(IsIdentity(FilterFunction::ColourFunction(Kind::Invert, 0)));
    CHECK(IsIdentity(FilterFunction::ColourFunction(Kind::Brightness, 1)));
    CHECK(IsIdentity(FilterFunction::Blur(0)));
    CHECK_FALSE(IsIdentity(FilterFunction::Blur(1)));
    CHECK(IsIdentity(FilterFunction::DropShadow({}, 0, Colour::black)));
    CHECK_FALSE(IsIdentity(FilterFunction::DropShadow({1, 0}, 0, Colour::black)));
    CHECK(IdentityAmount(Kind::Opacity) == 1);
    CHECK(IdentityAmount(Kind::HueRotate) == 0);
  }

  TEST_CASE("FilterFunction: what it does to pixels", "[Paint][FilterFunction]")
  {
    using Kind = FilterFunction::Kind;
    CHECK(AffectsOpacity(FilterFunction::ColourFunction(Kind::Opacity, 0.5)));
    CHECK_FALSE(AffectsOpacity(FilterFunction::ColourFunction(Kind::Sepia, 0.5)));
    CHECK(MovesPixels(FilterFunction::Blur(2)));
    CHECK(MovesPixels(FilterFunction::DropShadow({1, 1}, 1, Colour::black)));
    CHECK_FALSE(MovesPixels(FilterFunction::ColourFunction(Kind::Invert, 1)));
  }

  TEST_CASE("FilterFunction: layer filters", "[Paint][FilterFunction]")
  {
    using Kind = FilterFunction::Kind;
    SECTION("colour functions are colour matrices")
    {
      auto filter = ToLayerFilter(FilterFunction::ColourFunction(Kind::Opacity, 0.25));
      REQUIRE(filter.Type == LayerFilter::Kind::ColourMatrix);
      CHECK(filter.Matrix[18] == Catch::Approx(0.25f));
      CHECK(filter.Matrix[0] == 1.f);
    }

    SECTION("a blur's radius is twice its standard deviation, scaled")
    {
      auto filter = ToLayerFilter(FilterFunction::Blur(2), 1.5f, FilterEdgeMode::Duplicate);
      REQUIRE(filter.Type == LayerFilter::Kind::Blur);
      CHECK(filter.BlurRadius == SizeF {6, 6});
      CHECK(filter.BlurEdgeMode == FilterEdgeMode::Duplicate);
    }

    SECTION("a shadow's offset and blur are scaled")
    {
      auto filter =
        ToLayerFilter(FilterFunction::DropShadow({3, 4}, 2, Colour(SRGBA<uint8> {0, 0, 255})), 2.f);
      REQUIRE(filter.Type == LayerFilter::Kind::DropShadow);
      CHECK(filter.Shadow.Offset == SizeF {6, 8});
      CHECK(filter.Shadow.BlurRadius == SizeF {8, 8});
      CHECK(filter.Shadow.Colour == SRGBA<uint8> {0, 0, 255});
    }
  }
}
