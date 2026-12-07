#include "Krystal.Web/Css/Modules/Box/BoxParsing.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ConsumerTestUtils.hpp"
#include "Krystal.Web/Css/Modules/Box/Specified/MarginTrim.hpp"

namespace krys::web::css::parse_property::tests
{
  using css::tests::ConsumeToText;

  TEST_CASE("parse_property(ConsumeMarginTrim)", "[CSS][Properties][Consumers]")
  {
    CHECK(ConsumeToText(u8"none", ConsumeMarginTrim) == "none");
    CHECK(ConsumeToText(u8"block", ConsumeMarginTrim) == "block");
    CHECK(ConsumeToText(u8"inline block", ConsumeMarginTrim) == "block inline");
    CHECK(ConsumeToText(u8"block-start", ConsumeMarginTrim) == "block-start");
    CHECK(ConsumeToText(u8"inline-end block-start", ConsumeMarginTrim) == "block-start inline-end");

    // Pairs and the full set collapse to the shorter forms.
    CHECK(ConsumeToText(u8"block-end block-start", ConsumeMarginTrim) == "block");
    CHECK(ConsumeToText(u8"inline-start inline-end", ConsumeMarginTrim) == "inline");
    CHECK(ConsumeToText(u8"block-start inline-start block-end inline-end", ConsumeMarginTrim)
          == "block inline");

    // A repeated keyword isn't consumed, so the declaration is invalid.
    CHECK(ConsumeToText(u8"block block", ConsumeMarginTrim) == "<partial>");
    CHECK(ConsumeToText(u8"block-start block-start", ConsumeMarginTrim) == "<partial>");
    CHECK(ConsumeToText(u8"block block-start", ConsumeMarginTrim) == "<partial>");
  }
}
