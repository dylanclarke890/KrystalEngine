#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/BuilderTestUtils.hpp"
#include "Krystal.Web.Tests/Css/StylePropertiesTestUtils.hpp"
#include "Krystal.Web/Css/Modules/Box/Computed/Margin.hpp"
#include "Krystal.Web/Css/Modules/Box/Computed/MarginTrim.hpp"
#include "Krystal.Web/Css/Modules/Box/Computed/Padding.hpp"
#include "Krystal.Web/Css/Modules/Position/Computed/Inset.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/LengthWrapperCSSValueConversion.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValueMappings.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordSerialisation.hpp"

namespace krys::web::style::tests
{
  using css::PropertyId;
  using namespace css::literals;

  TEST_CASE_METHOD(BuilderFixture, "Style Margin", "[Style][Values][Box]")
  {
    SECTION("Keywords, lengths and percentages")
    {
      CHECK(Convert<css::computed::MarginEdge>(PropertyId::MarginTop, u8"auto").IsAuto());
      CHECK(Convert<css::computed::MarginEdge>(PropertyId::MarginTop, u8"10px")
            == css::computed::MarginEdge {10_css_px});
      CHECK(Convert<css::computed::MarginEdge>(PropertyId::MarginTop, u8"2em")
            == css::computed::MarginEdge {32_css_px});
      CHECK(Convert<css::computed::MarginEdge>(PropertyId::MarginTop, u8"25%")
            == css::computed::MarginEdge {25_css_percentage});
      CHECK(Convert<css::computed::MarginEdge>(PropertyId::MarginTop, u8"-4px")
            == css::computed::MarginEdge {-4_css_px});
      CHECK(Convert<css::computed::MarginEdge>(PropertyId::MarginTop, u8"calc(10% + 1px)").IsCalculated());
      CHECK_FALSE(IsInvalid());
    }

    SECTION("Serialisation")
    {
      CHECK(Serialised(css::computed::MarginEdge {css::keywords::Auto {}}) == "auto");
      CHECK(Serialised(css::computed::MarginEdge {10_css_px}) == "10px");
      CHECK(Serialised(css::computed::MarginBox {
              css::computed::MarginEdge {1_css_px}, css::computed::MarginEdge {1_css_px},
              css::computed::MarginEdge {1_css_px}, css::computed::MarginEdge {1_css_px}})
            == "1px");
    }

    SECTION("Quirky ems keep their quirk")
    {
      auto quirky = ConvertCSSValueToStyle<css::computed::MarginEdge>(
        *State, *css::PrimitiveValue::Create(1, css::UnitType::QuirkyEm));
      CHECK(quirky.HasQuirk());

      // The same from the user agent style sheet's syntax, which parses into a typed value.
      auto declarations = css::tests::ParseDeclarations(
        u8"margin-top: 1__qem; margin-bottom: 1em; margin-left: auto", css::ParserMode::UASheet);
      auto convert = [&](PropertyId property)
      {
        auto value = declarations->GetPropertyCSSValue(property);
        REQUIRE(value);
        CHECK(value->Type() == css::ValueType::Typed);
        return ConvertCSSValueToStyle<css::computed::MarginEdge>(*State, *value);
      };
      auto typedQuirky = convert(PropertyId::MarginTop);
      CHECK(typedQuirky == quirky);
      CHECK(typedQuirky.HasQuirk());
      CHECK_FALSE(convert(PropertyId::MarginBottom).HasQuirk());
      CHECK(convert(PropertyId::MarginLeft).IsAuto());
    }

    SECTION("Typed and primitive lengths compute alike")
    {
      for (auto [number, unit, text] :
           {std::tuple {12.0, css::UnitType::px, u8"12px"}, std::tuple {2.0, css::UnitType::em, u8"2em"},
            std::tuple {30.0, css::UnitType::Percentage, u8"30%"},
            std::tuple {1e12, css::UnitType::px, u8"1000000000000px"},
            std::tuple {-1e12, css::UnitType::px, u8"-1000000000000px"}})
      {
        auto primitive = css::PrimitiveValue::Create(number, unit);
        CHECK(Convert<css::computed::MarginEdge>(PropertyId::MarginTop, text)
              == ConvertCSSValueToStyle<css::computed::MarginEdge>(*State, *primitive));
        CHECK(Convert<css::computed::InsetEdge>(PropertyId::Top, text)
              == ConvertCSSValueToStyle<css::computed::InsetEdge>(*State, *primitive));
      }
    }

    SECTION("A non-primitive value is invalid at computed-value time")
    {
      CHECK(
        ConvertCSSValueToStyle<css::computed::MarginEdge>(*State, *css::ValueList::CreateSpaceSeparated({}))
          .IsAuto());
      CHECK(IsInvalid());
    }
  }

  TEST_CASE_METHOD(BuilderFixture, "Style css::computed::MarginTrim", "[Style][Values][Box]")
  {
    CHECK(Convert<css::computed::MarginTrim>(PropertyId::MarginTrim, u8"none").IsNone());
    CHECK_FALSE(IsInvalid());

    auto block = Convert<css::computed::MarginTrim>(PropertyId::MarginTrim, u8"block");
    CHECK(block.ContainsAll(
      {css::computed::MarginTrimSide::BlockStart, css::computed::MarginTrimSide::BlockEnd}));
    CHECK_FALSE(block.ContainsAny(
      {css::computed::MarginTrimSide::InlineStart, css::computed::MarginTrimSide::InlineEnd}));
    CHECK(Serialised(block) == "block");

    auto sides = Convert<css::computed::MarginTrim>(PropertyId::MarginTrim, u8"inline-start block-end");
    CHECK(sides.ContainsOnly(
      {css::computed::MarginTrimSide::InlineStart, css::computed::MarginTrimSide::BlockEnd}));
    CHECK(Serialised(sides) == "inline-start block-end");

    CHECK(Serialised(css::computed::MarginTrim {
            css::computed::MarginTrimSide::BlockStart, css::computed::MarginTrimSide::BlockEnd,
            css::computed::MarginTrimSide::InlineStart, css::computed::MarginTrimSide::InlineEnd})
          == "block inline");
    CHECK(Serialised(css::computed::MarginTrim {css::keywords::None {}}) == "none");
    CHECK_FALSE(IsInvalid());
  }

  TEST_CASE_METHOD(BuilderFixture, "Style Padding", "[Style][Values][Box]")
  {
    CHECK(Convert<css::computed::PaddingEdge>(PropertyId::PaddingLeft, u8"3px")
          == css::computed::PaddingEdge {3_css_px});
    CHECK(Convert<css::computed::PaddingEdge>(PropertyId::PaddingLeft, u8"10%")
          == css::computed::PaddingEdge {10_css_percentage});
  }
}
