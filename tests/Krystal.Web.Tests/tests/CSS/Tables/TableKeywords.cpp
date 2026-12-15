#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/CSS/ConsumerTestUtils.hpp"
#include "Krystal.Web/CSS/Properties/PropertyParsing.hpp"
#include "Krystal.Web/CSS/Properties/PropertySpecified.hpp"
#include "Krystal.Web/CSS/Tables/Specified/BorderCollapse.hpp"
#include "Krystal.Web/CSS/Tables/Specified/CaptionSide.hpp"
#include "Krystal.Web/CSS/Tables/Specified/EmptyCells.hpp"
#include "Krystal.Web/CSS/Tables/Specified/TableLayout.hpp"
#include "Krystal.Web/CSS/Values/Traits/Parse.hpp"
#include <string>

namespace krys::web::css::tests
{
  namespace
  {
    /// @brief @p css as a value of @p Id, checking that its type parses to the same.
    template <PropertyId Id>
    KRYS_NODISCARD std::string TableKeywordToText(utf8_stringview css)
    {
      auto text = ConsumeToText(css, [](TokenRange &tokens, PropertyParserState &state)
                                { return PropertyParsing::ParseStylePropertyLonghand(tokens, Id, state); });
      CHECK(ConsumeToText(css, [](TokenRange &tokens, PropertyParserState &state)
                          { return Parse<PropertySpecified<Id>>(tokens, state); })
            == text);
      return text;
    }
  }

  TEST_CASE("Table keywords: parsing", "[CSS][Tables]")
  {
    STATIC_CHECK(SameType<PropertySpecified<PropertyId::CaptionSide>, specified::CaptionSide>);

    CHECK(TableKeywordToText<PropertyId::BorderCollapse>(u8"separate") == "separate");
    CHECK(TableKeywordToText<PropertyId::BorderCollapse>(u8"collapse") == "collapse");
    CHECK(TableKeywordToText<PropertyId::CaptionSide>(u8"top") == "top");
    CHECK(TableKeywordToText<PropertyId::CaptionSide>(u8"BOTTOM") == "bottom");
    CHECK(TableKeywordToText<PropertyId::CaptionSide>(u8"left") == "<null>");
    CHECK(TableKeywordToText<PropertyId::CaptionSide>(u8"top bottom") == "<partial>");
    CHECK(TableKeywordToText<PropertyId::EmptyCells>(u8"show") == "show");
    CHECK(TableKeywordToText<PropertyId::EmptyCells>(u8"hide") == "hide");
    CHECK(TableKeywordToText<PropertyId::TableLayout>(u8"auto") == "auto");
    CHECK(TableKeywordToText<PropertyId::TableLayout>(u8"fixed") == "fixed");

    Property property {PropertyId::CaptionSide, specified::CaptionSide {keywords::Bottom {}}};
    CHECK(property.KeywordId() == KeywordId::Bottom);
    REQUIRE(property.TryGet<specified::CaptionSide>());
    CHECK(*property.TryGet<specified::CaptionSide>() == specified::CaptionSide {keywords::Bottom {}});
    CHECK_FALSE(property.TryGet<specified::EmptyCells>());
  }
}
