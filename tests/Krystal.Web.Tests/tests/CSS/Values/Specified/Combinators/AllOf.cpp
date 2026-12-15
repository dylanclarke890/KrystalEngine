#include "Krystal.Web/CSS/Values/Specified/Combinators/AllOf.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/CSS/ConsumerTestUtils.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::tests
{
  TEST_CASE("AllOf: parsing and serialisation", "[CSS][Values][Combinators]")
  {
    using LegacyLike = specified::AllOf<keywords::Legacy, specified::OneOf<keywords::Left, keywords::Right>>;

    CHECK(ParseToText<LegacyLike>(u8"legacy left") == "legacy left");
    // In any order, and serialised in the grammar's.
    CHECK(ParseToText<LegacyLike>(u8"right legacy") == "legacy right");
    // All of them.
    CHECK(ParseToText<LegacyLike>(u8"legacy") == "<null>");
    CHECK(ParseToText<LegacyLike>(u8"left") == "<null>");
    CHECK(ParseToText<LegacyLike>(u8"legacy legacy") == "<null>");
    CHECK(ParseToText<LegacyLike>(u8"legacy left right") == "<partial>");

    LegacyLike value {keywords::Legacy {}, keywords::Right {}};
    CHECK(HoldsAlternative<keywords::Right>(value.Get<specified::OneOf<keywords::Left, keywords::Right>>()));
  }
}
