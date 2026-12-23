#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/CSS/ResolverTestUtils.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/CSS/Images/Used/ObjectFit.hpp"
#include "Krystal.Web/Graphics/Images/ImageNaturalDimensions.hpp"

namespace krys::web::css::tests
{
  namespace
  {
    /// @brief Where a replaced element styled by @p style shows something with the natural dimensions @p
    /// natural in its content box, 100x60 at (10,20).
    KRYS_NODISCARD RectF UsedObjectRect(utf8_stringview style, const ImageNaturalDimensions &natural)
    {
      auto markup = utf8_string(u8"<img id=a style=\"");
      markup += style;
      markup += u8"\">";
      ResolverFixture fixture {krys::move(markup)};
      return used::ObjectFitRect(*fixture.Resolve(fixture.ById(u8"a")).Style, RectF(10, 20, 100, 60),
                                 natural);
    }
  }

  TEST_CASE("ObjectFit: the used size of the object", "[CSS][Images][ObjectFit][css-images-3:the-object-fit]")
  {
    SECTION("smaller than the box")
    {
      auto natural = ImageNaturalDimensions {.Width = 40.f, .Height = 20.f, .Ratio = {40, 20}};
      CHECK(UsedObjectRect(u8"", natural) == RectF(10, 20, 100, 60));
      CHECK(UsedObjectRect(u8"object-fit: fill", natural) == RectF(10, 20, 100, 60));
      CHECK(UsedObjectRect(u8"object-fit: contain", natural) == RectF(10, 25, 100, 50));
      CHECK(UsedObjectRect(u8"object-fit: cover", natural) == RectF(0, 20, 120, 60));
      CHECK(UsedObjectRect(u8"object-fit: none", natural) == RectF(40, 40, 40, 20));
      CHECK(UsedObjectRect(u8"object-fit: scale-down", natural) == RectF(40, 40, 40, 20));
    }

    SECTION("larger than the box")
    {
      auto natural = ImageNaturalDimensions {.Width = 200.f, .Height = 100.f, .Ratio = {200, 100}};
      CHECK(UsedObjectRect(u8"object-fit: none", natural) == RectF(-40, 0, 200, 100));
      CHECK(UsedObjectRect(u8"object-fit: scale-down", natural) == RectF(10, 25, 100, 50));
    }

    SECTION("larger than the box in one axis")
    {
      auto natural = ImageNaturalDimensions {.Width = 40.f, .Height = 80.f, .Ratio = {40, 80}};
      CHECK(UsedObjectRect(u8"object-fit: none", natural) == RectF(40, 10, 40, 80));
      CHECK(UsedObjectRect(u8"object-fit: scale-down", natural) == RectF(45, 20, 30, 60));
    }

    SECTION("with only a ratio")
    {
      auto natural = ImageNaturalDimensions {.Ratio = {1, 1}};
      CHECK(UsedObjectRect(u8"object-fit: contain", natural) == RectF(30, 20, 60, 60));
      CHECK(UsedObjectRect(u8"object-fit: cover", natural) == RectF(10, 0, 100, 100));
      CHECK(UsedObjectRect(u8"object-fit: none", natural) == RectF(30, 20, 60, 60));
      CHECK(UsedObjectRect(u8"object-fit: scale-down", natural) == RectF(30, 20, 60, 60));
    }

    SECTION("with only a width")
    {
      auto natural = ImageNaturalDimensions {.Width = 40.f};
      CHECK(UsedObjectRect(u8"object-fit: contain", natural) == RectF(10, 20, 100, 60));
      CHECK(UsedObjectRect(u8"object-fit: cover", natural) == RectF(10, 20, 100, 60));
      CHECK(UsedObjectRect(u8"object-fit: none", natural) == RectF(40, 20, 40, 60));
      CHECK(UsedObjectRect(u8"object-fit: scale-down", natural) == RectF(40, 20, 40, 60));
      CHECK(UsedObjectRect(u8"object-fit: scale-down", {.Width = 140.f}) == RectF(10, 20, 100, 60));
    }

    SECTION("without natural dimensions")
    {
      for (auto style :
           {u8"object-fit: contain", u8"object-fit: cover", u8"object-fit: none", u8"object-fit: scale-down"})
      {
        CHECK(UsedObjectRect(style, {}) == RectF(10, 20, 100, 60));
      }
    }
  }

  TEST_CASE("ObjectFit: the used position of the object",
            "[CSS][Images][ObjectFit][css-images-3:the-object-position]")
  {
    auto natural = ImageNaturalDimensions {.Width = 40.f, .Height = 20.f, .Ratio = {40, 20}};
    CHECK(UsedObjectRect(u8"object-fit: contain; object-position: 0 100%", natural)
          == RectF(10, 30, 100, 50));
    CHECK(UsedObjectRect(u8"object-fit: cover; object-position: 25% 0", natural) == RectF(5, 20, 120, 60));
    CHECK(UsedObjectRect(u8"object-fit: none; object-position: right 5px bottom 10px", natural)
          == RectF(65, 50, 40, 20));
    CHECK(UsedObjectRect(u8"object-fit: none; object-position: 3px 4px", natural) == RectF(13, 24, 40, 20));
    CHECK(UsedObjectRect(u8"object-fit: none; object-position: 3px 4px; zoom: 2", natural)
          == RectF(16, 28, 40, 20));
    // Where it fills the box, there's no room for a percentage to be of.
    CHECK(UsedObjectRect(u8"object-position: 100% 0", natural) == RectF(10, 20, 100, 60));
    CHECK(UsedObjectRect(u8"object-position: 3px 4px", natural) == RectF(13, 24, 100, 60));
  }
}
