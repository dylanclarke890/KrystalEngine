#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/CSS/ConsumerTestUtils.hpp"
#include "Krystal.Web/CSS/Content/Specified/Content.hpp"
#include "Krystal.Web/CSS/Content/Specified/Quotes.hpp"

namespace krys::web::css::tests
{
  TEST_CASE("quotes: parsing", "[CSS][Properties][Consumers]")
  {
    CHECK(ParseToText<specified::Quotes>(u8"none") == "none");
    CHECK(ParseToText<specified::Quotes>(u8"auto") == "auto");
    CHECK(ParseToText<specified::Quotes>(u8"\"a\" \"b\"") == "\"a\" \"b\"");
    CHECK(ParseToText<specified::Quotes>(u8"\"a\" \"b\" \"c\" \"d\"") == "\"a\" \"b\" \"c\" \"d\"");

    // Quotes come in pairs.
    CHECK(ParseToText<specified::Quotes>(u8"\"a\"") == "<null>");
  }

  TEST_CASE("content: parsing", "[CSS][Properties][Consumers]")
  {
    ParserContext context {ParserMode::HTMLStandard, net::Url(u8"https://example.com/dir/")};

    CHECK(ParseToText<specified::Content>(u8"normal") == "normal");
    CHECK(ParseToText<specified::Content>(u8"none") == "none");
    CHECK(ParseToText<specified::Content>(u8"\"a\"") == "\"a\"");
    CHECK(ParseToText<specified::Content>(u8"counter(x)") == "counter(x)");
    CHECK(ParseToText<specified::Content>(u8"counter(none)") == "<null>");
    CHECK(ParseToText<specified::Content>(u8"counters(none, \".\")") == "<null>");
    CHECK(ParseToText<specified::Content>(u8"counters(x, \".\", upper-roman)")
          == "counters(x, \".\", upper-roman)");
    CHECK(ParseToText<specified::Content>(u8"counters(x, \"\\\"\")") == "counters(x, \"\\\"\")");
    CHECK(ParseToText<specified::Content>(u8"attr(title)") == "attr(title)");

    // The default counter style is omitted.
    CHECK(ParseToText<specified::Content>(u8"counter(x, Decimal)") == "counter(x)");
    CHECK(ParseToText<specified::Content>(u8"counters(x, \".\", decimal)") == "counters(x, \".\")");
    CHECK(ParseToText<specified::Content>(u8"open-quote \"a\"") == "open-quote \"a\"");
    CHECK(ParseToText<specified::Content>(u8"url(a.png)", context) == "url(\"a.png\")");

    // Alternative text after `/`.
    CHECK(ParseToText<specified::Content>(u8"\"a\" / \"alt\"") == "\"a\" / \"alt\"");
    CHECK(ParseToText<specified::Content>(u8"\"a\" / \"b\" attr(title)") == "\"a\" / \"b\" attr(title)");
    CHECK(ParseToText<specified::Content>(u8"\"a\" / ") == "<null>");
    CHECK(ParseToText<specified::Content>(u8"\"a\" / open-quote") == "<null>");

    CHECK(ParseToText<specified::Content>(u8"none \"a\"") == "<partial>");
    CHECK(ParseToText<specified::Content>(u8"counter(x, none)") == "<null>");
  }
}
