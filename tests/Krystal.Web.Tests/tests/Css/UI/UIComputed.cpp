#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/BuilderTestUtils.hpp"
#include "Krystal.Web/Css/Color/Computed/ColorOrAuto.hpp"
#include "Krystal.Web/Css/UI/Computed/Cursor.hpp"
#include "Krystal.Web/Css/UI/Computed/OutlineStyle.hpp"
#include "Krystal.Web/Css/UI/Computed/Resize.hpp"
#include "Krystal.Web/Css/Values/Computed/Storage/ValueOrKeywordConversion.hpp"
#include "Krystal.Web/Rendering/Style/StyleCursorImage.hpp"

namespace krys::web::css::tests
{
  using css::PropertyId;

  TEST_CASE_METHOD(BuilderFixture, "Style Cursor", "[Style][Values][UI]")
  {
    auto pointer = Convert<css::computed::Cursor, PropertyId::Cursor>(u8"pointer");
    CHECK(pointer.Predefined == css::computed::CursorType::Pointer);
    CHECK_FALSE(pointer.Images);
    CHECK(Serialised(pointer) == "pointer");

    auto cursor = Convert<css::computed::Cursor, PropertyId::Cursor>(
      u8"url(https://example.com/a.png) 3 4, url(https://example.com/b.png), auto");
    CHECK(cursor.Predefined == css::computed::CursorType::Auto);
    REQUIRE(cursor.Images);
    REQUIRE(cursor.Images->size() == 2);
    CHECK((*cursor.Images)[0].HotSpot == PointI {3, 4});
    // No hot spot.
    CHECK((*cursor.Images)[1].HotSpot == PointI {-1, -1});
    CHECK((*cursor.Images)[0].Image->IsCursorImage());
    // The cursor image keeps the URL it was given, for checking its protocol.
    CHECK_FALSE((*cursor.Images)[0].Image->UsesDataProtocol());
    auto dataCursor =
      Convert<css::computed::Cursor, PropertyId::Cursor>(u8"url(data:image/png;base64,AAAA), auto");
    REQUIRE(dataCursor.Images);
    CHECK((*dataCursor.Images)[0].Image->UsesDataProtocol());
    CHECK(Serialised(cursor)
          == "url(\"https://example.com/a.png\") 3 4, url(\"https://example.com/b.png\"), auto");
  }

  TEST_CASE_METHOD(BuilderFixture, "Style resize", "[Style][Values][UI]")
  {
    CHECK(Convert<css::computed::Resize, PropertyId::Resize>(u8"both") == css::computed::Resize::Both);
    CHECK(Convert<css::computed::Resize, PropertyId::Resize>(u8"block") == css::computed::Resize::Block);
    CHECK(Serialised(css::computed::Resize::Horizontal) == "horizontal");
  }

  TEST_CASE_METHOD(BuilderFixture, "Style accent-color and caret-color", "[Style][Values][UI]")
  {
    CHECK(Convert<css::computed::ColorOrAuto, PropertyId::AccentColor>(u8"auto").IsAuto());
    CHECK(Serialised(Convert<css::computed::ColorOrAuto, PropertyId::AccentColor>(u8"red"))
          == "rgb(255, 0, 0)");
    CHECK(Convert<css::computed::ColorOrAuto, PropertyId::CaretColor>(u8"auto").IsAuto());
    CHECK(Convert<css::computed::ColorOrAuto, PropertyId::CaretColor>(u8"currentcolor").IsColor());
    CHECK(css::computed::ColorOrAuto {css::keywords::Auto {}}.ColorOrCurrentColor().IsCurrentColor());
  }

  TEST_CASE("Outline styles as border styles", "[Rendering][Style]")
  {
    CHECK(ToBorderStyle(css::computed::OutlineStyle::Dashed) == css::computed::BorderStyle::Dashed);
    CHECK(ToBorderStyle(css::computed::OutlineStyle::None) == css::computed::BorderStyle::None);
    // `auto` has no border style.
    CHECK_FALSE(ToBorderStyle(css::computed::OutlineStyle::Auto));
  }
}
