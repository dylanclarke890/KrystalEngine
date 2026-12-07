#include "Krystal.Web/Style/Values/CSSValueConversion.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/BuilderTestUtils.hpp"
#include "Krystal.Web/Css/Modules/Sizing/Computed/PreferredSize.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/LengthWrapperCSSValueConversion.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/LengthWrapperDeprecatedCSSValueConversion.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesCSSValueConversion.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesCSSValueCreation.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/Ratio.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValue.hpp"
#include "Krystal.Web/Css/Values/ValueList.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordCSSValueConversion.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordCSSValueCreation.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordSerialisation.hpp"

namespace krys::web::style::tests
{
  struct ConversionTestSize
      : css::computed::LengthWrapperBase<css::computed::LengthPercentage<css::NonNegative>,
                                         css::keywords::Auto, css::keywords::MinContent>
  {
    using Base::Base;
  };
}

namespace krys::web::css
{
  template <>
  constexpr inline bool TreatAsVariantLike<style::tests::ConversionTestSize> = true;
}

namespace krys::web::style::tests
{
  using css::PropertyId;
  using css::UnitType;
  using css::ValueId;
  using namespace css::literals;

  TEST_CASE_METHOD(BuilderFixture, "CSSValueConversion: strings and identifiers",
                   "[Style][CSSValueConversion]")
  {
    SECTION("Strings")
    {
      CHECK(ConvertCSSValueToStyle<CSSOMString>(*State, *css::PrimitiveValue::Create(CSSOMString {u8"abc"}))
            == u8"abc");
      CHECK(
        ConvertCSSValueToStyle<CSSOMStringAtom>(*State, *css::PrimitiveValue::Create(CSSOMString {u8"abc"}))
        == u8"abc");
      CHECK_FALSE(IsInvalid());
    }

    SECTION("A string from a non-string is invalid at computed-value time")
    {
      CHECK(ConvertCSSValueToStyle<CSSOMString>(*State, *css::PrimitiveValue::Create(ValueId::Auto)).empty());
      CHECK(IsInvalid());
    }

    SECTION("A string from a non-primitive value is invalid at computed-value time")
    {
      CHECK(ConvertCSSValueToStyle<CSSOMString>(*State, *css::ValueList::CreateSpaceSeparated({})).empty());
      CHECK(IsInvalid());
    }

    SECTION("Custom identifiers")
    {
      CHECK(ConvertCSSValueToStyle<css::CustomIdentifier>(
              *State, *css::PrimitiveValue::CreateCustomIdent(CSSOMString {u8"foo"}))
              .Value
            == u8"foo");
      CHECK_FALSE(IsInvalid());

      CHECK(ConvertCSSValueToStyle<css::CustomIdentifier>(*State, *css::PrimitiveValue::Create(ValueId::Auto))
              .Value
            == CSSOMStringAtom::Empty());
      CHECK(IsInvalid());
    }

    SECTION("Property identifiers")
    {
      CHECK(ConvertCSSValueToStyle<css::PropertyIdentifier>(*State,
                                                            *css::PrimitiveValue::Create(PropertyId::Color))
              .Value
            == PropertyId::Color);
      CHECK_FALSE(IsInvalid());

      CHECK(
        ConvertCSSValueToStyle<css::PropertyIdentifier>(*State, *css::PrimitiveValue::Create(ValueId::Auto))
          .Value
        == PropertyId::Invalid);
      CHECK(IsInvalid());
    }
  }

  TEST_CASE_METHOD(BuilderFixture, "CSSValueConversion: keywords", "[Style][CSSValueConversion]")
  {
    SECTION("Enums convert from their keyword")
    {
      CHECK(Convert<css::computed::Visibility>(PropertyId::Visibility, u8"hidden")
            == css::computed::Visibility::Hidden);
      CHECK(Convert<css::computed::BorderStyle>(PropertyId::BorderTopStyle, u8"dashed")
            == css::computed::BorderStyle::Dashed);
      CHECK(Convert<css::computed::Display>(PropertyId::Display, u8"inline-block")
            == css::computed::Display::InlineBlock);
    }

    SECTION("Creation and serialisation, with and without a value representation")
    {
      CHECK(Created(css::computed::Visibility::Collapse) == "collapse");
      CHECK(Serialised(css::computed::Visibility::Collapse) == "collapse");
      CHECK(Created(css::computed::BorderStyle::Groove) == "groove");
      CHECK(Serialised(css::computed::BorderStyle::Groove) == "groove");
      CHECK(Created(css::computed::Appearance::MenulistButton) == "menulist-button");
    }

    SECTION("Lists of keywords")
    {
      auto list = css::ValueList::CreateSpaceSeparated(css::PrimitiveValue::Create(ValueId::Hidden),
                                                       css::PrimitiveValue::Create(ValueId::Visible));
      auto values =
        ConvertCSSValueToStyle<css::SpaceSeparatedFixedList<css::computed::Visibility>>(*State, *list);
      REQUIRE(values.size() == 2);
      CHECK(values[0] == css::computed::Visibility::Hidden);
      CHECK(values[1] == css::computed::Visibility::Visible);

      // A single value is a list of one.
      auto single = ConvertCSSValueToStyle<css::SpaceSeparatedFixedList<css::computed::Visibility>>(
        *State, *css::PrimitiveValue::Create(ValueId::Collapse));
      REQUIRE(single.size() == 1);
      CHECK(single[0] == css::computed::Visibility::Collapse);

      // A comma-separated list isn't a space-separated one.
      auto commaList = css::ValueList::CreateCommaSeparated({css::PrimitiveValue::Create(ValueId::Hidden)});
      auto commas =
        ConvertCSSValueToStyle<css::CommaSeparatedFixedList<css::computed::Visibility>>(*State, *commaList);
      REQUIRE(commas.size() == 1);
      CHECK(commas[0] == css::computed::Visibility::Hidden);
    }
  }

  TEST_CASE_METHOD(BuilderFixture, "CSSValueConversion: numbers", "[Style][CSSValueConversion]")
  {
    SECTION("Integers")
    {
      CHECK(Convert<css::computed::Integer<>>(PropertyId::Order, u8"7").Value == 7);
      CHECK(Convert<css::computed::Integer<>>(PropertyId::Order, u8"-2").Value == -2);
      CHECK(Convert<css::computed::Integer<>>(PropertyId::Order, u8"calc(2 * 3)").Value == 6);
    }

    SECTION("Numbers, clamped to their range")
    {
      CHECK(Convert<css::computed::Number<>>(PropertyId::ShapeImageThreshold, u8"1.5").Value == 1.5);
      CHECK(ConvertCSSValueToStyle<css::computed::Number<css::NonNegative>>(*State,
                                                                            *css::PrimitiveValue::Create(-3))
              .Value
            == 0);
    }

    SECTION("Percentages")
    {
      CHECK(ConvertCSSValueToStyle<css::computed::Percentage<>>(
              *State, *css::PrimitiveValue::Create(25, UnitType::Percentage))
              .Value
            == 25);
    }

    SECTION("Angles")
    {
      CHECK(ConvertCSSValueToStyle<css::computed::Angle<>>(*State,
                                                           *css::PrimitiveValue::Create(0.25, UnitType::turn))
              .Value
            == 90);
    }

    SECTION("Lengths resolve against the style's font")
    {
      CHECK(Convert<css::computed::Length<>>(PropertyId::OutlineOffset, u8"2em").UnresolvedValue() == 32);
      CHECK(Convert<css::computed::Length<>>(PropertyId::OutlineOffset, u8"1in").UnresolvedValue() == 96);
    }

    SECTION("Viewport units mark the style")
    {
      CHECK_FALSE(Style.UsesViewportUnits());
      std::ignore = Convert<css::computed::Length<>>(PropertyId::OutlineOffset, u8"10vw");
      CHECK(Style.UsesViewportUnits());
    }

    SECTION("Times, resolutions and flex")
    {
      CHECK(
        ConvertCSSValueToStyle<css::computed::Time<>>(*State, *css::PrimitiveValue::Create(500, UnitType::ms))
          .Value
        == 0.5);
      CHECK(ConvertCSSValueToStyle<css::computed::Resolution<>>(*State,
                                                                *css::PrimitiveValue::Create(2, UnitType::x))
              .Value
            == 2);
      CHECK(
        ConvertCSSValueToStyle<css::computed::Flex<>>(*State, *css::PrimitiveValue::Create(3, UnitType::fr))
          .Value
        == 3);
    }

    SECTION("Length-percentages")
    {
      // `text-indent` parses into typed values, and this is the conversion from primitive ones.
      auto convert = [&](utf8_stringview text)
      {
        Ref<css::PrimitiveValue> primitive = Parse(PropertyId::TextIndent, text)->AsPrimitive();
        return ConvertCSSValueToStyle<css::computed::LengthPercentage<>>(*State, *primitive);
      };

      auto length = convert(u8"3px");
      REQUIRE(length.HoldsAlternative<css::computed::LengthPercentage<>::Dimension>());
      CHECK(Serialised(length) == "3px");

      auto percentage = convert(u8"25%");
      REQUIRE(percentage.HoldsAlternative<css::computed::LengthPercentage<>::Percentage>());
      CHECK(Serialised(percentage) == "25%");

      auto calc = convert(u8"calc(10px + 5%)");
      REQUIRE(calc.HoldsAlternative<css::computed::LengthPercentage<>::Calc>());
      CHECK(Serialised(calc) == "calc(5% + 10px)");
    }

    SECTION("Number-or-percentages")
    {
      auto number = ConvertCSSValueToStyle<css::computed::NumberOrPercentage<>>(
        *State, *css::PrimitiveValue::Create(0.5));
      CHECK(Serialised(number) == "0.5");
      auto percentage = ConvertCSSValueToStyle<css::computed::NumberOrPercentage<>>(
        *State, *css::PrimitiveValue::Create(50, UnitType::Percentage));
      CHECK(Serialised(percentage) == "50%");
      auto resolved = ConvertCSSValueToStyle<css::computed::NumberOrPercentageResolvedToNumber<>>(
        *State, *css::PrimitiveValue::Create(50, UnitType::Percentage));
      CHECK(Serialised(resolved) == "0.5");
    }

    SECTION("A non-primitive value is invalid at computed-value time")
    {
      CHECK(ConvertCSSValueToStyle<css::computed::Length<>>(*State, *css::ValueList::CreateSpaceSeparated({}))
              .UnresolvedValue()
            == 0);
      CHECK(IsInvalid());
    }

    SECTION("Creation")
    {
      CHECK(Created(css::computed::Length<> {32}) == "32px");
      CHECK(Created(css::computed::Number<> {1.5}) == "1.5");
      CHECK(Created(css::computed::Percentage<> {20}) == "20%");
      CHECK(Created(css::computed::Ratio {16, 9}) == "16 / 9");
    }
  }

  TEST_CASE_METHOD(BuilderFixture, "CSSValueConversion: length wrappers", "[Style][CSSValueConversion]")
  {
    using css::computed::PreferredSize;

    // For the deprecated conversion, which is from primitive values.
    auto parsePrimitive = [](utf8_stringview text) -> Ref<css::PrimitiveValue>
    {
      auto value = Parse(PropertyId::Width, text);
      if (value->IsValueId())
      {
        return css::PrimitiveValue::Create(value->ValueId());
      }
      Ref<css::PrimitiveValue> number = value->AsPrimitive();
      return number;
    };
    auto convert = [&](utf8_stringview text)
    {
      ResetState();
      return Convert<PreferredSize>(PropertyId::Width, text);
    };

    SECTION("Keywords")
    {
      CHECK(convert(u8"auto").HoldsAlternative<css::keywords::Auto>());
      CHECK(convert(u8"min-content").HoldsAlternative<css::keywords::MinContent>());
      CHECK_FALSE(IsInvalid());
    }

    SECTION("Another type of value is invalid at computed-value time")
    {
      CHECK(ConvertCSSValueToStyle<PreferredSize>(*State, *css::PrimitiveValue::Create(10, UnitType::px))
            == PreferredSize {0_css_px});
      CHECK(IsInvalid());
    }

    SECTION("Lengths, percentages and calc")
    {
      auto fixed = convert(u8"2em");
      REQUIRE(fixed.IsFixed());
      CHECK(fixed.TryFixed().value().UnresolvedValue() == 32);
      CHECK(convert(u8"50%").IsPercent());
      CHECK(convert(u8"calc(50% - 10px)").IsCalculated());
    }

    SECTION("Deprecated conversion without a renderer")
    {
      RefPtr<web::Element> element;
      auto px = DeprecatedCSSValueConversion<ConversionTestSize> {}(element, *parsePrimitive(u8"10px"));
      REQUIRE(px);
      CHECK(px->TryFixed()->UnresolvedValue() == 10);
      CHECK(DeprecatedCSSValueConversion<ConversionTestSize> {}(element, *parsePrimitive(u8"50%"))
              .value()
              .IsPercent());
      CHECK_FALSE(DeprecatedCSSValueConversion<ConversionTestSize> {}(element, *parsePrimitive(u8"2em")));
      CHECK_FALSE(
        DeprecatedCSSValueConversion<ConversionTestSize> {}(element, *parsePrimitive(u8"calc(1px + 2%)")));
      CHECK(DeprecatedCSSValueConversion<ConversionTestSize> {}(element, *parsePrimitive(u8"auto"))
              .value()
              .HoldsAlternative<css::keywords::Auto>());
    }
  }
}
