#include "Krystal.Web/Css/Tables/Specified/BorderSpacing.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ConsumerTestUtils.hpp"
#include "Krystal.Web/Css/Properties/PropertyParsing.hpp"

namespace krys::web::css::tests
{
  TEST_CASE("border-spacing: parsing", "[CSS][Tables]")
  {
    auto parse = [](TokenRange &range, PropertyParserState &state)
    {
      return PropertyParsing::ParseStylePropertyLonghand(range, PropertyId::BorderSpacing, state);
    };

    CHECK(ConsumeToText(u8"1px", parse) == "1px");
    CHECK(ConsumeToText(u8"1px 2px", parse) == "1px 2px");
    CHECK(ConsumeToText(u8"1px 1px", parse) == "1px");
    CHECK(ConsumeToText(u8"0 calc(1px + 1em)", parse) == "0px calc(1em + 1px)");
    CHECK(ConsumeToText(u8"1px 2px 3px", parse) == "<partial>");
    CHECK(ConsumeToText(u8"-1px", parse) == "<null>");
    CHECK(ConsumeToText(u8"1px -2px", parse) == "<partial>");
    CHECK(ConsumeToText(u8"10%", parse) == "<null>");

    // Unitless lengths are accepted only in quirks mode.
    ParserContext standard {ParserMode::HTMLStandard};
    ParserContext quirks {ParserMode::HTMLQuirks};
    CHECK(ConsumeToText(u8"1 2", parse, standard, PropertyId::BorderSpacing) == "<null>");
    CHECK(ConsumeToText(u8"1 2", parse, quirks, PropertyId::BorderSpacing) == "1px 2px");
  }
}
