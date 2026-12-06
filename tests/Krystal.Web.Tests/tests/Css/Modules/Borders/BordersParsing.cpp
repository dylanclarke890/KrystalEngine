#include "Krystal.Web/Css/Modules/Borders/BordersParsing.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ConsumerTestUtils.hpp"
#include "Krystal.Web/Css/Modules/Borders/Specified/BorderImage.hpp"

namespace krys::web::css::parse_property::tests
{
  using css::tests::ConsumeToText;

  TEST_CASE("parse_property(ConsumeBorderImageSlice)", "[CSS][Properties][Consumers]")
  {
    auto slice = [](TokenRange &tokens, PropertyParserState &state)
    {
      return ConsumeBorderImageSlice(tokens, state);
    };

    CHECK(ConsumeToText(u8"10", slice) == "10");
    CHECK(ConsumeToText(u8"10% 20", slice) == "10% 20");
    CHECK(ConsumeToText(u8"1 2 3 4 fill", slice) == "1 2 3 4 fill");
    CHECK(ConsumeToText(u8"fill 5", slice) == "5 fill");

    CHECK(ConsumeToText(u8"-1", slice) == "<null>");
    CHECK(ConsumeToText(u8"1 2 3 4 5", slice) == "<partial>");
  }

  TEST_CASE("parse_property(ConsumeBorderImageWidth)", "[CSS][Properties][Consumers]")
  {
    auto width = [](TokenRange &tokens, PropertyParserState &state)
    {
      return ConsumeBorderImageWidth(tokens, state);
    };

    CHECK(ConsumeToText(u8"1", width) == "1");
    CHECK(ConsumeToText(u8"auto", width) == "auto");
    CHECK(ConsumeToText(u8"10px 20%", width) == "10px 20%");
    CHECK(ConsumeToText(u8"1 2 3 4", width) == "1 2 3 4");
    CHECK(ConsumeToText(u8"-1px", width) == "<null>");
  }

  TEST_CASE("parse_property(ConsumeBorderImageOutset)", "[CSS][Properties][Consumers]")
  {
    auto outset = [](TokenRange &tokens, PropertyParserState &state)
    {
      return ConsumeBorderImageOutset(tokens, state);
    };

    CHECK(ConsumeToText(u8"0", outset) == "0");
    CHECK(ConsumeToText(u8"1px 2", outset) == "1px 2");
    CHECK(ConsumeToText(u8"1 2 1 2", outset) == "1 2");
    CHECK(ConsumeToText(u8"1 2 3 4", outset) == "1 2 3 4");
    CHECK(ConsumeToText(u8"10%", outset) == "<null>");
    CHECK(ConsumeToText(u8"-1px", outset) == "<null>");
  }

  TEST_CASE("parse_property(ConsumeBorderImageRepeat)", "[CSS][Properties][Consumers]")
  {
    auto repeat = [](TokenRange &tokens, PropertyParserState &state)
    {
      return ConsumeBorderImageRepeat(tokens, state);
    };

    CHECK(ConsumeToText(u8"round", repeat) == "round");
    CHECK(ConsumeToText(u8"round space", repeat) == "round space");
    CHECK(ConsumeToText(u8"stretch stretch", repeat) == "stretch");
    CHECK(ConsumeToText(u8"auto", repeat) == "<null>");
    CHECK(ConsumeToText(u8"round space repeat", repeat) == "<partial>");
  }

  TEST_CASE("parse_property(ConsumeBorderImageComponents)", "[CSS][Properties][Consumers]")
  {
    auto components = [](TokenRange &tokens, PropertyParserState &state) -> RefPtr<Value>
    {
      auto result = ConsumeBorderImageComponents(tokens, state);
      if (!result)
      {
        return nullptr;
      }

      return TypedValue<specified::BorderImage>::Create(krys::move(*result));
    };

    CHECK(ConsumeToText(u8"url(a.png) 10 round", components) == "url(\"a.png\") 10 round");
    CHECK(ConsumeToText(u8"url(a.png) 10 / 2px / 1px stretch", components)
          == "url(\"a.png\") 10 / 2px / 1px stretch");
    CHECK(ConsumeToText(u8"repeat space", components) == "repeat space");
    CHECK(ConsumeToText(u8"10 10", components) == "10");
    // An outset without a width keeps the empty width between its slashes.
    CHECK(ConsumeToText(u8"10 / / 2px", components) == "10 / / 2px");
    CHECK(ConsumeToText(u8"none", components) == "none");

    CHECK(ConsumeToText(u8"url(a.png) url(b.png)", components) == "<null>");
  }

  TEST_CASE("parse_property(ConsumeBoxShadow)", "[CSS][Properties][Consumers]")
  {
    CHECK(ConsumeToText(u8"none", ConsumeBoxShadow) == "none");
    CHECK(ConsumeToText(u8"1px 2px", ConsumeBoxShadow) == "1px 2px");
    CHECK(ConsumeToText(u8"1px 2px 3px 4px red inset", ConsumeBoxShadow) == "red 1px 2px 3px 4px inset");
    CHECK(ConsumeToText(u8"inset red 1px 2px", ConsumeBoxShadow) == "red 1px 2px inset");
    CHECK(ConsumeToText(u8"1px 2px, 3px 4px blue", ConsumeBoxShadow) == "1px 2px, blue 3px 4px");

    CHECK(ConsumeToText(u8"1px", ConsumeBoxShadow) == "<null>");
    CHECK(ConsumeToText(u8"1px 2px -3px", ConsumeBoxShadow) == "<null>");
    CHECK(ConsumeToText(u8"red red 1px 2px", ConsumeBoxShadow) == "<null>");
  }
}
