#include "Krystal.Web/Css/AnchorPosition/AnchorPositionParsing.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ConsumerTestUtils.hpp"
#include "Krystal.Web/Css/AnchorPosition/Specified/PositionArea.hpp"

namespace krys::web::css::parse_property::tests
{
  using css::tests::CssText;
  using css::tests::ParseToText;

  TEST_CASE("position-area: parsing", "[CSS][Properties][Consumers]")
  {
    CHECK(ParseToText<specified::PositionArea>(u8"none") == "none");
    CHECK(ParseToText<specified::PositionArea>(u8"top") == "top");
    CHECK(ParseToText<specified::PositionArea>(u8"left top") == "left top");

    // The X/block keyword goes first; span-all next to an explicit keyword is dropped.
    CHECK(ParseToText<specified::PositionArea>(u8"top left") == "left top");
    CHECK(ParseToText<specified::PositionArea>(u8"inline-end block-start") == "block-start inline-end");
    CHECK(ParseToText<specified::PositionArea>(u8"span-all top") == "top");
    CHECK(ParseToText<specified::PositionArea>(u8"start span-end") == "start span-end");
    CHECK(ParseToText<specified::PositionArea>(u8"center center") == "center");

    CHECK(ParseToText<specified::PositionArea>(u8"left right") == "<null>");
    CHECK(ParseToText<specified::PositionArea>(u8"top start") == "<null>");
    CHECK(ParseToText<specified::PositionArea>(u8"foo") == "<null>");
    CHECK(ParseToText<specified::PositionArea>(u8"5") == "<null>");
  }

  TEST_CASE("MinimalPositionAreaKeywords", "[CSS][Properties][Consumers]")
  {
    auto text = [](ValueId dimension1, ValueId dimension2,
                   specified::PositionAreaValueType context) -> std::string
    {
      auto keywords = specified::MinimalPositionAreaKeywords(dimension1, dimension2, context);
      REQUIRE(keywords);
      return CssText(Property(PropertyId::PositionArea, specified::PositionArea {*keywords}));
    };

    CHECK(text(ValueId::BlockStart, ValueId::InlineEnd, specified::PositionAreaValueType::Specified)
          == "block-start inline-end");

    // Computed values drop the explicit axis when both keywords are logical.
    CHECK(text(ValueId::InlineEnd, ValueId::BlockStart, specified::PositionAreaValueType::Computed)
          == "start end");
    CHECK(text(ValueId::Center, ValueId::SpanSelfInlineStart, specified::PositionAreaValueType::Computed)
          == "center span-self-start");

    // Physical keywords keep their axis.
    CHECK(text(ValueId::Top, ValueId::Left, specified::PositionAreaValueType::Computed) == "left top");

    CHECK_FALSE(specified::MinimalPositionAreaKeywords(ValueId::Auto, ValueId::Top,
                                                       specified::PositionAreaValueType::Specified));
  }
}
