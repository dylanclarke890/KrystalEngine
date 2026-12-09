#include "Krystal.Web/Css/Grid/GridParsing.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ConsumerTestUtils.hpp"
#include "Krystal.Web/Css/Grid/Specified/GridAutoFlow.hpp"
#include "Krystal.Web/Css/Grid/Specified/GridLine.hpp"
#include "Krystal.Web/Css/Grid/Specified/GridNamedAreaMap.hpp"
#include "Krystal.Web/Css/Grid/Specified/GridTemplateAreas.hpp"
#include "Krystal.Web/Css/Grid/Specified/GridTemplateList.hpp"
#include "Krystal.Web/Css/Grid/Specified/GridTrackSize.hpp"
#include "Krystal.Web/Css/Grid/Specified/GridTrackSizes.hpp"

namespace krys::web::css::parse_property::tests
{
  using css::tests::ConsumeToText;
  using css::tests::ParseToText;
  using css::tests::Tokens;

  namespace
  {
    Maybe<css::specified::GridNamedAreaMapRow> ConsumeRow(utf8_stringview css)
    {
      Tokens tokens {css};
      auto range = tokens.Tokenizer.Tokens();
      return ConsumeGridTemplateAreasRow(range);
    }
  }

  TEST_CASE("grid-line: parsing", "[CSS][Properties][Consumers]")
  {
    CHECK(ParseToText<specified::GridLine>(u8"auto") == "auto");
    CHECK(ParseToText<specified::GridLine>(u8"foo") == "foo");
    CHECK(ParseToText<specified::GridLine>(u8"3") == "3");
    CHECK(ParseToText<specified::GridLine>(u8"-2 foo") == "-2 foo");
    CHECK(ParseToText<specified::GridLine>(u8"foo -2") == "-2 foo");
    CHECK(ParseToText<specified::GridLine>(u8"span 2") == "span 2");
    CHECK(ParseToText<specified::GridLine>(u8"span foo") == "span foo");
    CHECK(ParseToText<specified::GridLine>(u8"2 span") == "span 2");
    CHECK(ParseToText<specified::GridLine>(u8"foo span") == "span foo");
    // A span of 1 is the default, but only with a name.
    CHECK(ParseToText<specified::GridLine>(u8"span 1 foo") == "span foo");
    CHECK(ParseToText<specified::GridLine>(u8"span 1") == "span 1");
    CHECK(ParseToText<specified::GridLine>(u8"1 foo") == "1 foo");
    CHECK(ParseToText<specified::GridLine>(u8"span foo 2") == "span 2 foo");

    CHECK(ParseToText<specified::GridLine>(u8"0") == "<null>");
    CHECK(ParseToText<specified::GridLine>(u8"span") == "<null>");
    CHECK(ParseToText<specified::GridLine>(u8"span -1") == "<null>");
    CHECK(ParseToText<specified::GridLine>(u8"span 0") == "<null>");
    CHECK(ParseToText<specified::GridLine>(u8"1.5") == "<null>");
    CHECK(ParseToText<specified::GridLine>(u8"span auto") == "<null>");
  }

  TEST_CASE("grid-track-size: parsing", "[CSS][Properties][Consumers]")
  {
    CHECK(ParseToText<specified::GridTrackSize>(u8"auto") == "auto");
    CHECK(ParseToText<specified::GridTrackSize>(u8"min-content") == "min-content");
    CHECK(ParseToText<specified::GridTrackSize>(u8"10px") == "10px");
    CHECK(ParseToText<specified::GridTrackSize>(u8"25%") == "25%");
    CHECK(ParseToText<specified::GridTrackSize>(u8"1fr") == "1fr");
    CHECK(ParseToText<specified::GridTrackSize>(u8"2FR") == "2fr");
    CHECK(ParseToText<specified::GridTrackSize>(u8"minmax(10px, 1fr)") == "minmax(10px, 1fr)");
    CHECK(ParseToText<specified::GridTrackSize>(u8"minmax(auto, max-content)")
          == "minmax(auto, max-content)");
    CHECK(ParseToText<specified::GridTrackSize>(u8"fit-content(100px)") == "fit-content(100px)");

    CHECK(ParseToText<specified::GridTrackSize>(u8"-1fr") == "<null>");
    CHECK(ParseToText<specified::GridTrackSize>(u8"-1px") == "<null>");
    CHECK(ParseToText<specified::GridTrackSize>(u8"minmax(1fr, 10px)") == "<null>");
    CHECK(ParseToText<specified::GridTrackSize>(u8"minmax(10px)") == "<null>");
    CHECK(ParseToText<specified::GridTrackSize>(u8"fit-content(auto)") == "<null>");
    CHECK(ParseToText<specified::GridTrackSize>(u8"none") == "<null>");
  }

  TEST_CASE("grid-lineNames: parsing", "[CSS][Properties][Consumers]")
  {
    CHECK(ParseToText<specified::GridLineNames>(u8"[a b]") == "[a b]");
    CHECK(ParseToText<specified::GridLineNames>(u8"[]") == "[]");
    CHECK(ParseToText<specified::GridLineNames>(u8"[a 5]") == "<null>");
    CHECK(ParseToText<specified::GridLineNames>(u8"[span]") == "<null>");
    CHECK(ParseToText<specified::GridLineNames>(u8"a") == "<null>");
  }

  TEST_CASE("grid-templates-rows-or-columns track lists: parsing", "[CSS][Properties][Consumers]")
  {
    CHECK(ParseToText<specified::GridTemplateList>(u8"10px 1fr") == "10px 1fr");
    CHECK(ParseToText<specified::GridTemplateList>(u8"[a] 10px [b c] 1fr [d]") == "[a] 10px [b c] 1fr [d]");
    CHECK(ParseToText<specified::GridTemplateList>(u8"repeat(2, 10px [a])") == "repeat(2, 10px [a])");
    CHECK(ParseToText<specified::GridTemplateList>(u8"repeat(auto-fill, [a] 10px)")
          == "repeat(auto-fill, [a] 10px)");
    CHECK(ParseToText<specified::GridTemplateList>(u8"repeat(auto-fit, 10px) 20px")
          == "repeat(auto-fit, 10px) 20px");

    // Auto repeat needs fixed sizes everywhere, and only one auto repeat is allowed.
    CHECK(ParseToText<specified::GridTemplateList>(u8"repeat(auto-fill, 1fr)") == "<null>");
    CHECK(ParseToText<specified::GridTemplateList>(u8"repeat(auto-fill, 10px) 1fr") == "<null>");
    CHECK(ParseToText<specified::GridTemplateList>(u8"repeat(auto-fill, minmax(10px, 1fr))")
          == "repeat(auto-fill, minmax(10px, 1fr))");
    CHECK(ParseToText<specified::GridTemplateList>(u8"repeat(auto-fill, 10px) repeat(auto-fit, 10px)")
          == "<null>");

    CHECK(ParseToText<specified::GridTemplateList>(u8"repeat(0, 10px)") == "<null>");
    CHECK(ParseToText<specified::GridTemplateList>(u8"repeat(2)") == "<null>");
    CHECK(ParseToText<specified::GridTemplateList>(u8"repeat(2, [a])") == "<null>");
    CHECK(ParseToText<specified::GridTemplateList>(u8"[a]") == "<null>");

    // Other track list types.
    CHECK(ParseToText<specified::GridTrackSizes>(u8"10px auto") == "10px auto");
    CHECK(ParseToText<specified::GridTrackSizes>(u8"[a] 10px") == "<null>");
    CHECK(ParseToText<specified::GridTrackSizes>(u8"10px [a]") == "<partial>");
    CHECK(ParseToText<specified::GridTrackSizes>(u8"subgrid") == "<null>");
  }

  TEST_CASE("grid-templates-rows-or-columns repeat clamping: parsing", "[CSS][Properties][Consumers]")
  {
    // Integer repetitions are clamped so the total number of tracks stays within the grid's limit.
    CHECK(ParseToText<specified::GridTemplateList>(u8"repeat(99999999, 10px 20px)")
          == "repeat(500000, 10px 20px)");
  }

  TEST_CASE("grid-templates-rows-or-columns subgrid: parsing", "[CSS][Properties][Consumers]")
  {
    CHECK(ParseToText<specified::GridTemplateList>(u8"subgrid") == "subgrid");
    CHECK(ParseToText<specified::GridTemplateList>(u8"subgrid [a] [] [b c]") == "subgrid [a] [] [b c]");
    CHECK(ParseToText<specified::GridTemplateList>(u8"subgrid repeat(2, [a] [b])")
          == "subgrid repeat(2, [a] [b])");
    CHECK(ParseToText<specified::GridTemplateList>(u8"subgrid repeat(auto-fill, [a])")
          == "subgrid repeat(auto-fill, [a])");

    CHECK(ParseToText<specified::GridTemplateList>(u8"subgrid repeat(auto-fill, [a]) repeat(auto-fill, [b])")
          == "<null>");
    CHECK(ParseToText<specified::GridTemplateList>(u8"subgrid repeat(auto-fit, [a])") == "<null>");
    CHECK(ParseToText<specified::GridTemplateList>(u8"subgrid 10px") == "<null>");
  }

  TEST_CASE("grid-templates-rows-or-columns: parsing", "[CSS][Properties][Consumers]")
  {
    CHECK(ParseToText<specified::GridTemplateList>(u8"none") == "none");
    CHECK(ParseToText<specified::GridTemplateList>(u8"100px repeat(2, 1fr)") == "100px repeat(2, 1fr)");
    CHECK(ParseToText<specified::GridTemplateList>(u8"none 10px") == "<partial>");
  }

  TEST_CASE("grid-template-areasRow: parsing", "[CSS][Properties][Consumers]")
  {
    CHECK(ConsumeRow(u8"\"a b\"") == css::specified::GridNamedAreaMapRow {u8"a", u8"b"});
    CHECK(ConsumeRow(u8"\"  head   head \"") == css::specified::GridNamedAreaMapRow {u8"head", u8"head"});

    // Runs of dots are one null cell token.
    CHECK(ConsumeRow(u8"\"a...b\"") == css::specified::GridNamedAreaMapRow {u8"a", u8".", u8"b"});
    CHECK(ConsumeRow(u8"\". .\"") == css::specified::GridNamedAreaMapRow {u8".", u8"."});

    CHECK_FALSE(ConsumeRow(u8"\"a $\""));
    CHECK_FALSE(ConsumeRow(u8"\"   \""));
    CHECK_FALSE(ConsumeRow(u8"a"));
  }

  TEST_CASE("grid-template-areas: parsing", "[CSS][Properties][Consumers]")
  {
    CHECK(ParseToText<specified::GridTemplateAreas>(u8"none") == "none");
    CHECK(ParseToText<specified::GridTemplateAreas>(u8"\"a b\" \"c d\"") == "\"a b\" \"c d\"");
    CHECK(ParseToText<specified::GridTemplateAreas>(u8"\"a a\" \"b .\"") == "\"a a\" \"b .\"");
    CHECK(ParseToText<specified::GridTemplateAreas>(u8"\"a...b\"") == "\"a . b\"");

    // Rows must be the same width and areas rectangular.
    CHECK(ParseToText<specified::GridTemplateAreas>(u8"\"a b\" \"c\"") == "<null>");
    CHECK(ParseToText<specified::GridTemplateAreas>(u8"\"a b\" \"b a\"") == "<null>");
    CHECK(ParseToText<specified::GridTemplateAreas>(u8"\"a b a\"") == "<null>");
    CHECK(ParseToText<specified::GridTemplateAreas>(u8"\"\"") == "<null>");
  }

  TEST_CASE("grid-auto-flow: parsing", "[CSS][Properties][Consumers]")
  {
    CHECK(ParseToText<specified::GridAutoFlow>(u8"row") == "row");
    CHECK(ParseToText<specified::GridAutoFlow>(u8"column") == "column");
    CHECK(ParseToText<specified::GridAutoFlow>(u8"dense") == "dense");
    CHECK(ParseToText<specified::GridAutoFlow>(u8"column dense") == "column dense");
    CHECK(ParseToText<specified::GridAutoFlow>(u8"dense row") == "row dense");
    CHECK(ParseToText<specified::GridAutoFlow>(u8"normal") == "normal");

    CHECK(ParseToText<specified::GridAutoFlow>(u8"auto") == "<null>");
    CHECK(ParseToText<specified::GridAutoFlow>(u8"row column") == "<partial>");
  }
}
