#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/CSS/ConsumerTestUtils.hpp"
#include "Krystal.Web/CSS/Align/Specified/AlignContent.hpp"
#include "Krystal.Web/CSS/Align/Specified/AlignItems.hpp"
#include "Krystal.Web/CSS/Align/Specified/AlignSelf.hpp"
#include "Krystal.Web/CSS/Align/Specified/JustifyContent.hpp"
#include "Krystal.Web/CSS/Align/Specified/JustifyItems.hpp"
#include "Krystal.Web/CSS/Align/Specified/JustifySelf.hpp"
#include "Krystal.Web/CSS/Values/Parsing/NumberParsing.hpp"
#include "Krystal.Web/CSS/Values/Traits/Parse.hpp"
#include <string>

namespace krys::web::css::tests
{
  TEST_CASE("align-content: parsing", "[CSS][Align]")
  {
    CHECK(ParseToText<specified::AlignContent>(u8"center") == "center");
    CHECK(ParseToText<specified::AlignContent>(u8"space-between") == "space-between");
    CHECK(ParseToText<specified::AlignContent>(u8"safe center") == "safe center");
    CHECK(ParseToText<specified::AlignContent>(u8"flow-start") == "flow-start");
    CHECK(ParseToText<specified::AlignContent>(u8"unsafe flow-end") == "unsafe flow-end");
    // flex-start and flex-end, the legacy value aliases of flow-start and flow-end, are kept as written.
    CHECK(ParseToText<specified::AlignContent>(u8"flex-start") == "flex-start");
    CHECK(ParseToText<specified::AlignContent>(u8"unsafe flex-end") == "unsafe flex-end");
    CHECK(ParseToText<specified::AlignContent>(u8"baseline") == "baseline");
    CHECK(ParseToText<specified::AlignContent>(u8"first baseline") == "baseline");
    CHECK(ParseToText<specified::AlignContent>(u8"last baseline") == "last baseline");

    CHECK(ParseToText<specified::AlignContent>(u8"normal") == "normal");
    CHECK(ParseToText<specified::AlignContent>(u8"safe") == "<null>");
    CHECK(ParseToText<specified::AlignContent>(u8"safe normal") == "<null>");
    CHECK(ParseToText<specified::AlignContent>(u8"safe baseline") == "<null>");
    CHECK(ParseToText<specified::AlignContent>(u8"unsafe space-around") == "<null>");
    CHECK(ParseToText<specified::AlignContent>(u8"left") == "<null>");
    CHECK(ParseToText<specified::AlignContent>(u8"safe left") == "<null>");
    CHECK(ParseToText<specified::AlignContent>(u8"first") == "<null>");
    CHECK(ParseToText<specified::AlignContent>(u8"baseline first") == "<partial>");
  }

  TEST_CASE("justify-content: parsing", "[CSS][Align]")
  {
    CHECK(ParseToText<specified::JustifyContent>(u8"left") == "left");
    CHECK(ParseToText<specified::JustifyContent>(u8"unsafe right") == "unsafe right");
    CHECK(ParseToText<specified::JustifyContent>(u8"safe flow-end") == "safe flow-end");
    CHECK(ParseToText<specified::JustifyContent>(u8"stretch") == "stretch");
    CHECK(ParseToText<specified::JustifyContent>(u8"baseline") == "<null>");
  }

  TEST_CASE("align-self and align-items: parsing", "[CSS][Align]")
  {
    CHECK(ParseToText<specified::AlignSelf>(u8"auto") == "auto");
    CHECK(ParseToText<specified::AlignSelf>(u8"self-end") == "self-end");
    CHECK(ParseToText<specified::AlignSelf>(u8"safe self-start") == "safe self-start");
    CHECK(ParseToText<specified::AlignSelf>(u8"left") == "<null>");

    CHECK(ParseToText<specified::AlignItems>(u8"auto") == "<null>");
    CHECK(ParseToText<specified::AlignItems>(u8"normal") == "normal");
    CHECK(ParseToText<specified::AlignItems>(u8"last baseline") == "last baseline");

    CHECK(ParseToText<specified::AlignSelf>(u8"flex-end") == "flex-end");
    CHECK(ParseToText<specified::AlignSelf>(u8"safe normal") == "safe normal");
    CHECK(ParseToText<specified::AlignItems>(u8"safe normal") == "<null>");

    // anchor-center is a value of the -self properties only, and takes no <overflow-position>.
    CHECK(ParseToText<specified::AlignSelf>(u8"anchor-center") == "anchor-center");
    CHECK(ParseToText<specified::AlignSelf>(u8"safe anchor-center") == "<null>");
    CHECK(ParseToText<specified::AlignItems>(u8"anchor-center") == "<null>");
  }

  TEST_CASE("justify-self and justify-items: parsing", "[CSS][Align]")
  {
    CHECK(ParseToText<specified::JustifySelf>(u8"left") == "left");
    CHECK(ParseToText<specified::JustifySelf>(u8"unsafe right") == "unsafe right");
    CHECK(ParseToText<specified::JustifySelf>(u8"auto") == "auto");
    CHECK(ParseToText<specified::JustifySelf>(u8"unsafe normal") == "unsafe normal");
    CHECK(ParseToText<specified::JustifySelf>(u8"anchor-center") == "anchor-center");
    CHECK(ParseToText<specified::JustifyItems>(u8"anchor-center") == "<null>");

    CHECK(ParseToText<specified::JustifyItems>(u8"legacy") == "legacy");
    CHECK(ParseToText<specified::JustifyItems>(u8"legacy left") == "legacy left");
    CHECK(ParseToText<specified::JustifyItems>(u8"center legacy") == "legacy center");
    CHECK(ParseToText<specified::JustifyItems>(u8"center") == "center");
    CHECK(ParseToText<specified::JustifyItems>(u8"safe center") == "safe center");
    CHECK(ParseToText<specified::JustifyItems>(u8"right") == "right");
    CHECK(ParseToText<specified::JustifyItems>(u8"self-start") == "self-start");
    CHECK(ParseToText<specified::JustifyItems>(u8"auto") == "<null>");
    CHECK(ParseToText<specified::JustifyItems>(u8"legacy start") == "<partial>");
  }
}
