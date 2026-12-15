#include "Krystal.Web/CSS/Values/Identifiers/String.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/CSS/ConsumerTestUtils.hpp"

namespace krys::web::css::tests
{
  TEST_CASE("<string>: parsing", "[CSS][Generic]")
  {
    CHECK(ParseToText<CSSOMString>(u8"\"foo\"") == "\"foo\"");
    CHECK(ParseToText<CSSOMString>(u8"'bar'") == "\"bar\"");
    CHECK(ParseToText<CSSOMString>(u8"''") == "\"\"");
    CHECK(ParseToText<CSSOMString>(u8"'foo' 'bar'") == "<partial>");
    CHECK(ParseToText<CSSOMString>(u8"foo") == "<null>");

    CHECK(ParseToText<CSSOMStringAtom>(u8"'bar'") == "\"bar\"");
    CHECK(ParseToText<CSSOMStringAtom>(u8"foo") == "<null>");
  }
}
