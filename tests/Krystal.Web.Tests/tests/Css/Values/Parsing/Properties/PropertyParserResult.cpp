#include "Krystal.Web/Css/Values/Parsing/Properties/PropertyParserResult.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ValueTestUtils.hpp"
#include "Krystal.Web/Css/Values/Keywords/GlobalKeyword.hpp"

namespace krys::web::css::tests
{
  TEST_CASE("PropertyParserResult", "[CSS][Properties][PropertyParserResult]")
  {
    ParserContext context(ParserMode::HTMLStandard);
    PropertyParserState state {.Context = context, .CurrentProperty = PropertyId::Margin};
    ParsedPropertyList properties;
    PropertyParserResult result {.ParsedProperties = properties, .State = state};

    SECTION("Add")
    {
      state.Important = IsImportant::Yes;
      result.Add(PropertyId::MarginLeft, GlobalKeyword::Inherit);
      REQUIRE(properties.size() == 1uz);
      CHECK(properties[0].Id() == PropertyId::MarginLeft);
      CHECK(CssText(properties[0]) == "inherit");
      CHECK(properties[0].IsImportant());
      CHECK_FALSE(properties[0].IsImplicit());
      CHECK(properties[0].IsSetFromShorthand());
      CHECK(properties[0].ShorthandId() == PropertyId::Margin);
    }

    SECTION("A declaration of another longhand is added as one of the longhand given")
    {
      result.Add(PropertyId::MarginLeft, Property(PropertyId::MarginTop, GlobalKeyword::Inherit),
                 IsImplicit::Yes);
      REQUIRE(properties.size() == 1uz);
      CHECK(properties[0].Id() == PropertyId::MarginLeft);
      CHECK(properties[0].IsImplicit());
      CHECK_FALSE(properties[0].IsImplicitInitial());
    }

    SECTION("A null value is the implicit initial value")
    {
      result.Add(PropertyId::MarginTop, null);
      REQUIRE(properties.size() == 1uz);
      CHECK(properties[0].IsImplicit());
      CHECK(properties[0].IsImplicitInitial());
    }

    SECTION("AddToAllLonghands")
    {
      result.AddToAllLonghands(GlobalKeyword::Inherit);
      REQUIRE(properties.size() == 4uz);
      CHECK(properties[0].Id() == PropertyId::MarginTop);
      CHECK(properties[3].Id() == PropertyId::MarginLeft);
      for (auto &property : properties)
      {
        CHECK(property.ShorthandId() == PropertyId::Margin);
        CHECK_FALSE(property.IsImplicit());
      }
      CHECK(properties[0].HasSameValueAs(properties[3]));
    }

    SECTION("AddLonghandsOf")
    {
      state.CurrentProperty = PropertyId::Border;
      result.AddLonghandsOf(PropertyId::BorderWidth, null);
      REQUIRE(properties.size() == 4uz);
      for (auto &property : properties)
      {
        CHECK(property.ShorthandId() == PropertyId::BorderWidth);
        CHECK(property.IsImplicitInitial());
      }
    }
  }
}
