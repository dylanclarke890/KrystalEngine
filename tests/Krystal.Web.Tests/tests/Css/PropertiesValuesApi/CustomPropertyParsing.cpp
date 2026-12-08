#include "Krystal.Web/Css/PropertiesValuesApi/CustomPropertyParsing.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/BuilderTestUtils.hpp"
#include "Krystal.Web.Tests/Css/ConsumerTestUtils.hpp"
#include "Krystal.Web/Css/PropertiesValuesApi/CustomPropertySyntax.hpp"
#include "Krystal.Web/Css/Values/Internals/ComputedStyleDependencies.hpp"
#include "Krystal.Web/Css/Values/Keywords/GlobalKeyword.hpp"
#include "Krystal.Web/Css/Variables/Computed/CustomProperty.hpp"

namespace krys::web::css::tests
{
  TEST_CASE("Custom property syntax matching", "[CSS][PropertiesValuesApi][CustomPropertyParsing]")
  {
    ParserContext context {ParserMode::HTMLStandard};
    auto isValid = [&](utf8_stringview syntax, utf8_stringview css)
    {
      auto parsed = CustomPropertySyntax::Parse(syntax);
      REQUIRE(parsed);
      Tokens tokens {css};
      return IsValidCustomPropertyValue(*parsed, tokens.Tokenizer.Tokens(), context);
    };

    CHECK(isValid(u8"*", u8"anything at all"));
    CHECK(isValid(u8"<length>", u8"10px"));
    CHECK(isValid(u8"<length>", u8" 10px"));
    CHECK_FALSE(isValid(u8"<length>", u8"red"));
    CHECK(isValid(u8"<length> | <color>", u8"red"));
    CHECK(isValid(u8"<color>#", u8"red, blue"));
    CHECK(isValid(u8"<integer>+", u8"1 2 3"));
    CHECK_FALSE(isValid(u8"<integer>+", u8"1, 2"));
    CHECK(isValid(u8"foo | bar", u8"bar"));
    CHECK_FALSE(isValid(u8"foo | bar", u8"baz"));
    CHECK(isValid(u8"<custom-ident>", u8"baz"));

    auto dependencies = [&](utf8_stringview css)
    {
      auto parsed = CustomPropertySyntax::Parse(u8"<length>");
      REQUIRE(parsed);
      Tokens tokens {css};
      return CollectCustomPropertyValueDependencies(*parsed, tokens.Tokenizer.Tokens(), context);
    };

    CHECK(dependencies(u8"10px").IsComputationallyIndependent());
    CHECK(dependencies(u8"1em").Properties == List<PropertyId> {PropertyId::FontSize});
    CHECK(dependencies(u8"1rem").RootProperties == List<PropertyId> {PropertyId::FontSize});
    CHECK(dependencies(u8"1vw").ViewportDimensions);
  }

  TEST_CASE_METHOD(style::tests::BuilderFixture, "Typed custom property values",
                   "[CSS][PropertiesValuesApi][CustomPropertyParsing]")
  {
    const auto context = ParseContext();
    const CSSOMStringAtom name {u8"--x"};

    auto serialised = [&](const css::computed::CustomProperty &property)
    {
      auto text = property.PropertyValueSerialisation(Style);
      return ToNarrow(text);
    };

    auto parseValue = [&](utf8_stringview syntax, utf8_stringview css)
    {
      auto parsed = CustomPropertySyntax::Parse(syntax);
      REQUIRE(parsed);
      Tokens tokens {css};
      return ParseCustomPropertyValue(name, *parsed, tokens.Tokenizer.Tokens(), *State, context);
    };

    auto parseInitialValue = [&](utf8_stringview syntax, utf8_stringview css)
    {
      auto parsed = CustomPropertySyntax::Parse(syntax);
      REQUIRE(parsed);
      Tokens tokens {css};
      return ParseCustomPropertyInitialValue(name, *parsed, tokens.Tokenizer.Tokens(), *State, context);
    };

    SECTION("Values are computed")
    {
      auto value = parseValue(u8"<length>", u8" 1em");
      REQUIRE(value);
      const auto &property = *std::get<Ref<const css::computed::CustomProperty>>(*value);
      CHECK(property.GetName() == name);
      CHECK(property.IsValue());
      CHECK(serialised(property) == "16px");

      value = parseValue(u8"<length> | <color>", u8"red");
      REQUIRE(value);
      CHECK(serialised(*std::get<Ref<const css::computed::CustomProperty>>(*value)) == "rgb(255, 0, 0)");

      value = parseValue(u8"<custom-ident>", u8"foo");
      REQUIRE(value);
      CHECK(serialised(*std::get<Ref<const css::computed::CustomProperty>>(*value)) == "foo");
    }

    SECTION("Lists")
    {
      auto value = parseValue(u8"<integer>+", u8"1 2 3");
      REQUIRE(value);
      const auto &property = *std::get<Ref<const css::computed::CustomProperty>>(*value);
      CHECK(property.IsValueList());
      CHECK(serialised(property) == "1 2 3");

      value = parseValue(u8"<percentage>#", u8"10%, 20%");
      REQUIRE(value);
      CHECK(serialised(*std::get<Ref<const css::computed::CustomProperty>>(*value)) == "10%, 20%");
    }

    SECTION("The universal syntax keeps the tokens")
    {
      auto value = parseValue(u8"*", u8"anything { at all }");
      REQUIRE(value);
      const auto &property = *std::get<Ref<const css::computed::CustomProperty>>(*value);
      CHECK(property.IsVariableData());
      CHECK(serialised(property) == "anything { at all }");
    }

    SECTION("Global keywords")
    {
      auto value = parseValue(u8"<length>", u8"inherit");
      REQUIRE(value);
      CHECK(std::get<GlobalKeyword>(*value) == GlobalKeyword::Inherit);
    }

    SECTION("Values that don't match the syntax")
    {
      CHECK_FALSE(parseValue(u8"<length>", u8"red"));
      CHECK_FALSE(parseValue(u8"<length>", u8"10px 10px"));
    }

    SECTION("Initial values")
    {
      auto initial = parseInitialValue(u8"<length>", u8"10px");
      REQUIRE(initial);
      CHECK(serialised(*initial) == "10px");

      // Keywords aren't initial values.
      CHECK_FALSE(parseInitialValue(u8"<length>", u8"initial"));
      CHECK_FALSE(parseInitialValue(u8"<length>", u8"red"));
    }

    SECTION("Universal initial values")
    {
      auto initial = parseInitialValue(u8"*", u8"foo bar");
      REQUIRE(initial);
      CHECK(initial->IsVariableData());
      CHECK(serialised(*initial) == "foo bar");

      CHECK_FALSE(parseInitialValue(u8"*", u8"var(--y)"));
      CHECK_FALSE(parseInitialValue(u8"*", u8"inherit"));
    }
  }
}
