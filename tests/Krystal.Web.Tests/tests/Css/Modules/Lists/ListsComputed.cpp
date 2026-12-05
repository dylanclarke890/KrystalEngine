#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Style/BuilderTestUtils.hpp"
#include "Krystal.Web/Css/Modules/Lists/Computed/ListStyleType.hpp"
#include "Krystal.Web/Style/Values/CSSValueConversion.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordCSSValueConversion.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordCSSValueCreation.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordSerialisation.hpp"

namespace krys::web::style::tests
{
  using css::PropertyId;

  TEST_CASE_METHOD(BuilderFixture, "Style list-style-type", "[Style][Values][Lists]")
  {
    auto disc = Convert<css::computed::ListStyleType>(PropertyId::ListStyleType, u8"disc");
    CHECK(disc.IsCounterStyle());
    CHECK(disc.IsDisc());
    CHECK(disc == css::computed::ListStyleType {css::keywords::Disc {}});
    CHECK(Convert<css::computed::ListStyleType>(PropertyId::ListStyleType, u8"none").IsNone());

    auto custom = Convert<css::computed::ListStyleType>(PropertyId::ListStyleType, u8"my-style");
    REQUIRE(custom.TryCounterStyle());
    CHECK(*custom.TryCounterStyle() == u8"my-style");

    auto string = Convert<css::computed::ListStyleType>(PropertyId::ListStyleType, u8"\"-\"");
    CHECK(string.TryString() == u8"-");
    CHECK(Created(string) == "\"-\"");
    CHECK(Created(disc) == "disc");
    CHECK(Created(css::computed::ListStyleType {css::keywords::None {}}) == "none");
  }
}
