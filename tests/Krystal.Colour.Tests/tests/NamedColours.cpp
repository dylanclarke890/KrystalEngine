#include "Krystal.Colour/NamedColours.hpp"
#include "catch2/catch_test_macros.hpp"

namespace krys::tests
{
  TEST_CASE("FindNamedColour", "[Colour][NamedColours]")
  {
    SECTION("Finds CSS's named colours and transparent")
    {
      CHECK(FindNamedColour(u8"aliceblue") == SRGBA<uint8> {0xF0, 0xF8, 0xFF});
      CHECK(FindNamedColour(u8"yellowgreen") == SRGBA<uint8> {0x9A, 0xCD, 0x32});
      CHECK(FindNamedColour(u8"red") == SRGBA<uint8> {255, 0, 0});
      CHECK(FindNamedColour(u8"rebeccapurple") == SRGBA<uint8> {102, 51, 153});
      // Both spellings of grey.
      REQUIRE(FindNamedColour(u8"gray"));
      CHECK(FindNamedColour(u8"gray") == FindNamedColour(u8"grey"));
      CHECK(FindNamedColour(u8"transparent") == SRGBA<uint8> {0, 0, 0, 0});
    }

    SECTION("Is exact and case-sensitive, and knows only CSS's names")
    {
      CHECK_FALSE(FindNamedColour(u8""));
      CHECK_FALSE(FindNamedColour(u8"Red"));
      CHECK_FALSE(FindNamedColour(u8"re"));
      CHECK_FALSE(FindNamedColour(u8"redd"));
      CHECK_FALSE(FindNamedColour(u8"notacolor"));
      CHECK_FALSE(FindNamedColour(u8"zzz"));
      // WebKit's table had a transparent "alpha", which no specification names.
      CHECK_FALSE(FindNamedColour(u8"alpha"));
    }
  }
}
