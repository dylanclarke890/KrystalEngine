#include "Krystal.Web/Css/Modules/Values/Internals/SideValues.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ValueTestUtils.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/SerialisationContext.hpp"

namespace krys::web::css::tests
{
  TEST_CASE("SideValues: serialising the fewest sides", "[CSS][Values][SideValues]")
  {
    SECTION("Four equal sides are one value")
    {
      CHECK(SerialiseSides(u8"1px", u8"1px", u8"1px", u8"1px") == u8"1px");
    }

    SECTION("Equal top and bottom, and equal right and left, are two values")
    {
      CHECK(SerialiseSides(u8"1px", u8"2px", u8"1px", u8"2px") == u8"1px 2px");
    }

    SECTION("Equal right and left are three values")
    {
      CHECK(SerialiseSides(u8"1px", u8"2px", u8"3px", u8"2px") == u8"1px 2px 3px");
      // The right side is kept even when it's the top's, as the bottom differs.
      CHECK(SerialiseSides(u8"1px", u8"1px", u8"2px", u8"1px") == u8"1px 1px 2px");
    }

    SECTION("A left side that isn't the right side's keeps all four")
    {
      CHECK(SerialiseSides(u8"1px", u8"2px", u8"3px", u8"4px") == u8"1px 2px 3px 4px");
      CHECK(SerialiseSides(u8"1px", u8"1px", u8"1px", u8"2px") == u8"1px 1px 1px 2px");
      CHECK(SerialiseSides(u8"1px", u8"2px", u8"1px", u8"3px") == u8"1px 2px 1px 3px");
    }
  }
}
