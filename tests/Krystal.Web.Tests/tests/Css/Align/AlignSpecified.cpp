#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ConsumerTestUtils.hpp"
#include "Krystal.Web/Css/Align/Specified/AlignContent.hpp"
#include "Krystal.Web/Css/Align/Specified/AlignItems.hpp"
#include "Krystal.Web/Css/Align/Specified/AlignSelf.hpp"
#include "Krystal.Web/Css/Align/Specified/GapGutter.hpp"
#include "Krystal.Web/Css/Align/Specified/JustifyContent.hpp"
#include "Krystal.Web/Css/Align/Specified/JustifyItems.hpp"
#include "Krystal.Web/Css/Align/Specified/JustifySelf.hpp"
#include "Krystal.Web/Css/Values/Parsing/NumberParsing.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include <string>

namespace krys::web::css::tests
{
  namespace
  {
    template <typename T>
    KRYS_NODISCARD std::string AlignmentToText(utf8_stringview css)
    {
      return ConsumeToText(css, [](TokenRange &tokens, PropertyParserState &state)
                           { return Parse<T>(tokens, state); });
    }
  }

  TEST_CASE("align-content: parsing", "[CSS][Align]")
  {
    CHECK(AlignmentToText<specified::AlignContent>(u8"center") == "center");
    CHECK(AlignmentToText<specified::AlignContent>(u8"space-between") == "space-between");
    CHECK(AlignmentToText<specified::AlignContent>(u8"safe center") == "safe center");
    CHECK(AlignmentToText<specified::AlignContent>(u8"unsafe flex-end") == "unsafe flex-end");
    CHECK(AlignmentToText<specified::AlignContent>(u8"baseline") == "baseline");
    CHECK(AlignmentToText<specified::AlignContent>(u8"first baseline") == "baseline");
    CHECK(AlignmentToText<specified::AlignContent>(u8"last baseline") == "last baseline");

    CHECK(AlignmentToText<specified::AlignContent>(u8"normal") == "normal");
    CHECK(AlignmentToText<specified::AlignContent>(u8"safe") == "<null>");
    CHECK(AlignmentToText<specified::AlignContent>(u8"safe normal") == "<null>");
    CHECK(AlignmentToText<specified::AlignContent>(u8"safe baseline") == "<null>");
    CHECK(AlignmentToText<specified::AlignContent>(u8"unsafe space-around") == "<null>");
    CHECK(AlignmentToText<specified::AlignContent>(u8"left") == "<null>");
    CHECK(AlignmentToText<specified::AlignContent>(u8"safe left") == "<null>");
    CHECK(AlignmentToText<specified::AlignContent>(u8"first") == "<null>");
    CHECK(AlignmentToText<specified::AlignContent>(u8"baseline first") == "<partial>");
  }

  TEST_CASE("justify-content: parsing", "[CSS][Align]")
  {
    CHECK(AlignmentToText<specified::JustifyContent>(u8"left") == "left");
    CHECK(AlignmentToText<specified::JustifyContent>(u8"unsafe right") == "unsafe right");
    CHECK(AlignmentToText<specified::JustifyContent>(u8"stretch") == "stretch");
    CHECK(AlignmentToText<specified::JustifyContent>(u8"baseline") == "<null>");
  }

  TEST_CASE("align-self and align-items: parsing", "[CSS][Align]")
  {
    CHECK(AlignmentToText<specified::AlignSelf>(u8"auto") == "auto");
    CHECK(AlignmentToText<specified::AlignSelf>(u8"self-end") == "self-end");
    CHECK(AlignmentToText<specified::AlignSelf>(u8"safe self-start") == "safe self-start");
    CHECK(AlignmentToText<specified::AlignSelf>(u8"left") == "<null>");

    CHECK(AlignmentToText<specified::AlignItems>(u8"auto") == "<null>");
    CHECK(AlignmentToText<specified::AlignItems>(u8"normal") == "normal");
    CHECK(AlignmentToText<specified::AlignItems>(u8"last baseline") == "last baseline");

    CHECK(AlignmentToText<specified::AlignSelf>(u8"anchor-center") == "anchor-center");
    CHECK(AlignmentToText<specified::AlignItems>(u8"safe anchor-center") == "safe anchor-center");
  }

  TEST_CASE("justify-self and justify-items: parsing", "[CSS][Align]")
  {
    CHECK(AlignmentToText<specified::JustifySelf>(u8"left") == "left");
    CHECK(AlignmentToText<specified::JustifySelf>(u8"unsafe right") == "unsafe right");
    CHECK(AlignmentToText<specified::JustifySelf>(u8"auto") == "auto");

    CHECK(AlignmentToText<specified::JustifyItems>(u8"legacy") == "legacy");
    CHECK(AlignmentToText<specified::JustifyItems>(u8"legacy left") == "legacy left");
    CHECK(AlignmentToText<specified::JustifyItems>(u8"center legacy") == "legacy center");
    CHECK(AlignmentToText<specified::JustifyItems>(u8"center") == "center");
    CHECK(AlignmentToText<specified::JustifyItems>(u8"safe center") == "safe center");
    CHECK(AlignmentToText<specified::JustifyItems>(u8"right") == "right");
    CHECK(AlignmentToText<specified::JustifyItems>(u8"self-start") == "self-start");
    CHECK(AlignmentToText<specified::JustifyItems>(u8"auto") == "<null>");
    CHECK(AlignmentToText<specified::JustifyItems>(u8"legacy start") == "<partial>");
  }

  TEST_CASE("row-gap and column-gap: parsing", "[CSS][Align]")
  {
    CHECK(AlignmentToText<specified::GapGutter>(u8"normal") == "normal");
    CHECK(AlignmentToText<specified::GapGutter>(u8"10px") == "10px");
    CHECK(AlignmentToText<specified::GapGutter>(u8"5%") == "5%");
    CHECK(AlignmentToText<specified::GapGutter>(u8"-1px") == "<null>");
    CHECK(AlignmentToText<specified::GapGutter>(u8"auto") == "<null>");
  }
}
