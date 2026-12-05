#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Style/BuilderTestUtils.hpp"
#include "Krystal.Web/Css/Modules/Box/Computed/Margin.hpp"
#include "Krystal.Web/Css/Modules/Box/Computed/MarginTrim.hpp"
#include "Krystal.Web/Css/Modules/Box/Computed/Padding.hpp"
#include "Krystal.Web/Css/Modules/Position/Computed/Inset.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValueMappings.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordSerialisation.hpp"
#include "Krystal.Web/Style/Values/Primitives/LengthWrapperCSSValueConversion.hpp"
#include "Krystal.Web/Style/Values/Primitives/NumericTypesSerialisation.hpp"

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
    // `none` isn't one of the converted keywords, so it's invalid at computed-value time and computes to the
    // initial `none`.
    CHECK(Convert<css::computed::MarginTrim>(PropertyId::MarginTrim, u8"none").IsNone());
    CHECK(IsInvalid());
    Reset();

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

  TEST_CASE_METHOD(BuilderFixture, "Style Padding and Inset", "[Style][Values][Box]")
  {
    CHECK(Convert<css::computed::PaddingEdge>(PropertyId::PaddingLeft, u8"3px")
          == css::computed::PaddingEdge {3_css_px});
    CHECK(Convert<css::computed::PaddingEdge>(PropertyId::PaddingLeft, u8"10%")
          == css::computed::PaddingEdge {10_css_percentage});
    CHECK(Convert<InsetEdge>(PropertyId::Top, u8"auto").IsAuto());
    CHECK(Convert<InsetEdge>(PropertyId::Top, u8"-1em") == InsetEdge {-16_css_px});
    CHECK(Serialised(InsetBox {InsetEdge {css::keywords::Auto {}}, InsetEdge {1_css_px},
                               InsetEdge {css::keywords::Auto {}}, InsetEdge {1_css_px}})
          == "auto 1px");
  }
}
