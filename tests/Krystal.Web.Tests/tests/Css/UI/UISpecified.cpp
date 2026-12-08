#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ConsumerTestUtils.hpp"
#include "Krystal.Web/Css/UI/Specified/Cursor.hpp"

namespace krys::web::css::tests
{
  TEST_CASE("cursor keywords: parsing", "[CSS][Properties][Consumers]")
  {
    CHECK(ParseToText<specified::Cursor>(u8"auto") == "auto");
    CHECK(ParseToText<specified::Cursor>(u8"pointer") == "pointer");
    CHECK(ParseToText<specified::Cursor>(u8"none") == "none");
    CHECK(ParseToText<specified::Cursor>(u8"copy") == "copy");
    CHECK(ParseToText<specified::Cursor>(u8"zoom-in") == "zoom-in");
    CHECK(ParseToText<specified::Cursor>(u8"zoom-out") == "zoom-out");
    CHECK(ParseToText<specified::Cursor>(u8"-webkit-zoom-out") == "<null>");
    CHECK(ParseToText<specified::Cursor>(u8"inherit") == "<null>");
    CHECK(ParseToText<specified::Cursor>(u8"10px") == "<null>");

    // `hand` is a quirks-mode alias for `pointer`.
    CHECK(ParseToText<specified::Cursor>(u8"hand") == "<null>");
    CHECK(ParseToText<specified::Cursor>(u8"hand", ContextWithBaseUrl(ParserMode::HTMLQuirks)) == "<null>");
  }

  TEST_CASE("cursor images: parsing", "[CSS][Properties][Consumers]")
  {
    auto context = ContextWithBaseUrl();

    CHECK(ParseToText<specified::Cursor>(u8"url(a.png), auto", context) == "url(\"a.png\"), auto");
    CHECK(ParseToText<specified::Cursor>(u8"url(a.png) 1 2, pointer", context)
          == "url(\"a.png\") 1 2, pointer");
    CHECK(ParseToText<specified::Cursor>(u8"url(a.png), image-set(url(b.png) 2x) 3 4, wait", context)
          == "url(\"a.png\"), image-set(url(\"b.png\") 2x) 3 4, wait");

    // The keyword is required, and comes last.
    CHECK(ParseToText<specified::Cursor>(u8"url(a.png)", context) == "<null>");
    CHECK(ParseToText<specified::Cursor>(u8"url(a.png) auto", context) == "<null>");
    CHECK(ParseToText<specified::Cursor>(u8"auto, url(a.png)", context) == "<partial>");

    // The hot spot needs both coordinates.
    CHECK(ParseToText<specified::Cursor>(u8"url(a.png) 1, auto", context) == "<null>");

    // Only URLs and image-set() are allowed.
    CHECK(ParseToText<specified::Cursor>(u8"linear-gradient(red, blue), auto", context) == "<null>");
  }
}
