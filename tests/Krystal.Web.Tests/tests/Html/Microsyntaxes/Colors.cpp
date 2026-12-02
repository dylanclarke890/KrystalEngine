#include "Krystal.Web/Html/Microsyntaxes/Colors.hpp"
#include "catch2/catch_test_macros.hpp"

namespace krys::web::html::tests
{
  namespace
  {
    KRYS_NODISCARD Maybe<SRGBA<uint8>> LegacyColor(DOMStringView value) noexcept
    {
      return Colors::ParseLegacyColorValue(value);
    }
  }

  TEST_CASE("Colors::ParseLegacyColorValue: named colours, #rgb, then thirds of the hex digits",
            "[HTML][PresentationalHints][html:rules-for-parsing-a-legacy-colour-value]")
  {
    CHECK_FALSE(LegacyColor(u8""));
    CHECK_FALSE(LegacyColor(u8"transparent"));
    CHECK_FALSE(LegacyColor(u8" TransParent "));
    // Not a named colour (WebKit's table had it), so its hex digits: a000a0.
    CHECK(LegacyColor(u8"alpha") == SRGBA<uint8> {0xA0, 0x00, 0xA0});
    CHECK(LegacyColor(u8"   ") == SRGBA<uint8> {0, 0, 0});
    CHECK(LegacyColor(u8"red") == SRGBA<uint8> {255, 0, 0});
    CHECK(LegacyColor(u8" ReD\t") == SRGBA<uint8> {255, 0, 0});
    CHECK(LegacyColor(u8"#abc") == SRGBA<uint8> {0xAA, 0xBB, 0xCC});
    CHECK(LegacyColor(u8"#00ff00") == SRGBA<uint8> {0, 255, 0});
    // Only named colours are keywords.
    CHECK(LegacyColor(u8"currentcolor") == SRGBA<uint8> {0xC0, 0xE0, 0});
    // The legacy rules: non-hex digits become 0, components are taken from thirds of the string.
    CHECK(LegacyColor(u8"chucknorris") == SRGBA<uint8> {0xC0, 0, 0});
    CHECK(LegacyColor(u8"sick") == SRGBA<uint8> {0, 0xC0, 0});
    CHECK(LegacyColor(u8"#1") == SRGBA<uint8> {0x01, 0, 0});
    CHECK(LegacyColor(u8"#") == SRGBA<uint8> {0, 0, 0});
    CHECK(LegacyColor(u8"abcd") == SRGBA<uint8> {0xAB, 0xCD, 0});
    // Components longer than eight digits keep their last eight, then leading zeros all three share go.
    CHECK(LegacyColor(u8"1234567890ab1234567890ab1234567890ab") == SRGBA<uint8> {0x56, 0x56, 0x56});
    CHECK(LegacyColor(u8"000120003400056") == SRGBA<uint8> {0x12, 0x34, 0x56});
    // A non-ASCII code point is one digit, or two outside the BMP.
    CHECK(LegacyColor(u8"éff") == SRGBA<uint8> {0, 0x0F, 0x0F});
    CHECK(LegacyColor(u8"\U0001F600ff") == SRGBA<uint8> {0, 0xFF, 0});
  }

  TEST_CASE("Colors::ParseLegacyColorValue: 128 digits follow a leading #",
            "[HTML][PresentationalHints][html:rules-for-parsing-a-legacy-colour-value]")
  {
    // The specification truncates to 128 code points before removing the "#", which would leave out the "f".
    DOMString value = u8"#";
    value.append(127, u8'0');
    value += u8'f';
    CHECK(LegacyColor(value) == SRGBA<uint8> {0, 0, 0xF0});
  }
}
