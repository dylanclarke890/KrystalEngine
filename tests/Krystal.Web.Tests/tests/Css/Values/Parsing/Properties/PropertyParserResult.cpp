#include "Krystal.Web/Css/Values/Parsing/Properties/PropertyParserResult.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ValueTestUtils.hpp"

namespace krys::web::css::tests
{
  TEST_CASE("PropertyParserResult", "[CSS][Properties][PropertyParserResult]")
  {
    ParserContext context(ParserMode::HTMLStandard);
    PropertyParserState state {.Context = context};
    ParsedPropertyList properties;
    PropertyParserResult result {.ParsedProperties = properties};

    SECTION("AddProperty(Property)")
    {
      result.AddProperty(Property(PropertyId::Color, GlobalKeyword::Inherit));
      REQUIRE(properties.size() == 1uz);
      CHECK(properties[0].Id() == PropertyId::Color);
    }

    SECTION("Longhand")
    {
      result.AddProperty(state, PropertyId::Color, PropertyId::Invalid,
                         Property(PropertyId::Color, GlobalKeyword::Inherit), IsImportant::Yes);
      REQUIRE(properties.size() == 1uz);
      CHECK(properties[0].IsImportant());
      CHECK_FALSE(properties[0].IsSetFromShorthand());
      CHECK_FALSE(properties[0].IsImplicit());
      CHECK(CssText(properties[0]) == "inherit");
    }

    SECTION("From an ambiguous shorthand")
    {
      result.AddProperty(state, PropertyId::MarginTop, PropertyId::Margin,
                         Property(PropertyId::MarginTop, GlobalKeyword::Inherit), IsImportant::No);
      REQUIRE(properties.size() == 1uz);
      CHECK(properties[0].IsSetFromShorthand());
      CHECK(properties[0].ShorthandId() == PropertyId::Margin);
    }

    SECTION("A null value is the implicit initial value")
    {
      result.AddProperty(state, PropertyId::MarginTop, PropertyId::Margin, Maybe<Property> {},
                         IsImportant::No);
      REQUIRE(properties.size() == 1uz);
      CHECK(properties[0].IsImplicit());
      CHECK(properties[0].IsImplicitInitial());
    }

    SECTION("AddPropertyForCurrentShorthand")
    {
      state.CurrentProperty = PropertyId::Margin;
      state.Important = IsImportant::Yes;
      result.AddPropertyForCurrentShorthand(state, PropertyId::MarginLeft, GlobalKeyword::Inherit);
      REQUIRE(properties.size() == 1uz);
      CHECK(properties[0].IsImportant());
      CHECK(properties[0].ShorthandId() == PropertyId::Margin);
    }

    SECTION("AddPropertyForAllLonghandsOfShorthand")
    {
      result.AddPropertyForAllLonghandsOfShorthand(state, PropertyId::Margin, GlobalKeyword::Inherit,
                                                   IsImportant::No);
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

    SECTION("AddPropertyForAllLonghandsOfShorthand with a null value")
    {
      result.AddPropertyForAllLonghandsOfShorthand(state, PropertyId::Margin, Maybe<Property> {},
                                                   IsImportant::No);
      REQUIRE(properties.size() == 4uz);
      for (auto &property : properties)
      {
        CHECK(property.IsImplicit());
        CHECK(property.IsImplicitInitial());
      }
    }

    SECTION("AddPropertyForAllLonghandsOfCurrentShorthand")
    {
      state.CurrentProperty = PropertyId::Margin;
      result.AddPropertyForAllLonghandsOfCurrentShorthand(state, GlobalKeyword::Inherit, IsImplicit::Yes);
      REQUIRE(properties.size() == 4uz);
      CHECK(properties[2].Id() == PropertyId::MarginBottom);
      CHECK(properties[2].IsImplicit());
    }
  }
}
