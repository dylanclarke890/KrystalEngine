#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ConsumerTestUtils.hpp"
#include "Krystal.Web/Css/Box/Specified/MarginEdge.hpp"
#include "Krystal.Web/Css/Box/Specified/MarginTrim.hpp"
#include "Krystal.Web/Css/Position/Specified/InsetEdge.hpp"

namespace krys::web::css::tests
{
  TEST_CASE("margin-trim: parsing", "[CSS][Properties][Consumers]")
  {
    CHECK(ParseToText<specified::MarginTrim>(u8"none") == "none");
    CHECK(ParseToText<specified::MarginTrim>(u8"block") == "block");
    CHECK(ParseToText<specified::MarginTrim>(u8"inline block") == "block inline");
    CHECK(ParseToText<specified::MarginTrim>(u8"block-start") == "block-start");
    CHECK(ParseToText<specified::MarginTrim>(u8"inline-end block-start") == "block-start inline-end");

    // Pairs and the full set collapse to the shorter forms.
    CHECK(ParseToText<specified::MarginTrim>(u8"block-end block-start") == "block");
    CHECK(ParseToText<specified::MarginTrim>(u8"inline-start inline-end") == "inline");
    CHECK(ParseToText<specified::MarginTrim>(u8"block-start inline-start block-end inline-end")
          == "block inline");

    // A repeated keyword isn't consumed, so the declaration is invalid.
    CHECK(ParseToText<specified::MarginTrim>(u8"block block") == "<partial>");
    CHECK(ParseToText<specified::MarginTrim>(u8"block-start block-start") == "<partial>");
    CHECK(ParseToText<specified::MarginTrim>(u8"block block-start") == "<partial>");
  }

  TEST_CASE("margin and inset edges: anchor functions", "[CSS][Properties]")
  {
    CHECK(ParseToText<specified::MarginEdge>(u8"auto") == "auto");
    CHECK(ParseToText<specified::MarginEdge>(u8"-5px") == "-5px");
    CHECK(ParseToText<specified::MarginEdge>(u8"anchor-size(width)") == "anchor-size(width)");
    CHECK(ParseToText<specified::MarginEdge>(u8"anchor(top)") == "<null>");

    CHECK(ParseToText<specified::InsetEdge>(u8"anchor-size(width)") == "anchor-size(width)");
    CHECK(ParseToText<specified::InsetEdge>(u8"anchor(top)") == "anchor(top)");
  }
}
