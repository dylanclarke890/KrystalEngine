#include "Krystal.Web/Css/Modules/AnchorPosition/AnchorPositionParsing.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ConsumerTestUtils.hpp"
#include "Krystal.Web/Css/Modules/AnchorPosition/Specified/PositionArea.hpp"

namespace krys::web::css::parse_property::tests
{
  using css::tests::ConsumeToText;
  using css::tests::CssText;

  TEST_CASE("parse_property(ConsumePositionArea)", "[CSS][Properties][Consumers]")
  {
    CHECK(ConsumeToText(u8"none", ConsumePositionArea) == "none");
    CHECK(ConsumeToText(u8"top", ConsumePositionArea) == "top");
    CHECK(ConsumeToText(u8"left top", ConsumePositionArea) == "left top");

    // The X/block keyword goes first; span-all next to an explicit keyword is dropped.
    CHECK(ConsumeToText(u8"top left", ConsumePositionArea) == "left top");
    CHECK(ConsumeToText(u8"inline-end block-start", ConsumePositionArea) == "block-start inline-end");
    CHECK(ConsumeToText(u8"span-all top", ConsumePositionArea) == "top");
    CHECK(ConsumeToText(u8"start span-end", ConsumePositionArea) == "start span-end");
    CHECK(ConsumeToText(u8"center center", ConsumePositionArea) == "center");

    CHECK(ConsumeToText(u8"left right", ConsumePositionArea) == "<null>");
    CHECK(ConsumeToText(u8"top start", ConsumePositionArea) == "<null>");
    CHECK(ConsumeToText(u8"foo", ConsumePositionArea) == "<null>");
    CHECK(ConsumeToText(u8"5", ConsumePositionArea) == "<null>");
  }

  TEST_CASE("parse_property(MinimalPositionAreaKeywords)", "[CSS][Properties][Consumers]")
  {
    auto text = [](ValueId dimension1, ValueId dimension2, PositionAreaValueType context) -> std::string
    {
      auto keywords = MinimalPositionAreaKeywords(dimension1, dimension2, context);
      REQUIRE(keywords);
      return CssText(*TypedValue<specified::PositionArea>::Create(specified::PositionArea {*keywords}));
    };

    CHECK(text(ValueId::BlockStart, ValueId::InlineEnd, PositionAreaValueType::Specified)
          == "block-start inline-end");

    // Computed values drop the explicit axis when both keywords are logical.
    CHECK(text(ValueId::InlineEnd, ValueId::BlockStart, PositionAreaValueType::Computed) == "start end");
    CHECK(text(ValueId::Center, ValueId::SpanSelfInlineStart, PositionAreaValueType::Computed)
          == "center span-self-start");

    // Physical keywords keep their axis.
    CHECK(text(ValueId::Top, ValueId::Left, PositionAreaValueType::Computed) == "left top");

    CHECK_FALSE(MinimalPositionAreaKeywords(ValueId::Auto, ValueId::Top, PositionAreaValueType::Specified));
  }
}
