#include "Krystal.Web/CSS/Values/Specified/Combinators/AnyOf.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/CSS/ConsumerTestUtils.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"

namespace krys::web::css::tests
{
  TEST_CASE("AnyOf: parsing and serialisation", "[CSS][Values][Combinators]")
  {
    using Sides = specified::AnyOf<keywords::Left, keywords::Top, keywords::Right>;

    CHECK(ParseToText<Sides>(u8"top") == "top");
    // In any order, and serialised in the grammar's.
    CHECK(ParseToText<Sides>(u8"right left") == "left right");
    CHECK(ParseToText<Sides>(u8"top right left") == "left top right");
    // At least one, each at most once.
    CHECK(ParseToText<Sides>(u8"bottom") == "<null>");
    CHECK(ParseToText<Sides>(u8"left left") == "<partial>");

    Sides value {keywords::Left {}, null, null};
    CHECK(value.Get<keywords::Left>().has_value());
    CHECK_FALSE(value.Get<keywords::Top>().has_value());
  }
}
