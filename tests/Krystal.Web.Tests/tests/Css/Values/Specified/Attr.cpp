#include "Krystal.Web/Css/Values/Specified/Attr.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ConsumerTestUtils.hpp"

namespace krys::web::css::tests
{
  TEST_CASE("attr(): parsing", "[CSS][Properties][Consumers]")
  {
    using specified::AttrFunction;
    CHECK(ParseToText<AttrFunction>(u8"attr(data-x)") == "attr(data-x)");
    CHECK(ParseToText<AttrFunction>(u8"attr(Data-X)") == "attr(Data-X)");
    CHECK(ParseToText<AttrFunction>(u8"attr(title, \"none\")") == "attr(title, \"none\")");
    CHECK(ParseToText<AttrFunction>(u8"attr(title,)") == "attr(title)");

    // An empty fallback is the same as none.
    CHECK(ParseToText<AttrFunction>(u8"attr(title, \"\")") == "attr(title)");

    CHECK(ParseToText<AttrFunction>(u8"attr()") == "<null>");
    CHECK(ParseToText<AttrFunction>(u8"attr(5)") == "<null>");
    CHECK(ParseToText<AttrFunction>(u8"attr(a b)") == "<null>");
    CHECK(ParseToText<AttrFunction>(u8"attr(a \"b\")") == "<null>");
    CHECK(ParseToText<AttrFunction>(u8"attr(a, b)") == "<null>");
    CHECK(ParseToText<AttrFunction>(u8"attr(a, \"b\" c)") == "<null>");

    // HTML documents' attribute names are lowercase.
    ParserContext context {ParserMode::HTMLStandard};
    context.IsHTMLDocument = true;
    CHECK(ParseToText<AttrFunction>(u8"attr(Data-X)", context) == "attr(data-x)");
  }
}
