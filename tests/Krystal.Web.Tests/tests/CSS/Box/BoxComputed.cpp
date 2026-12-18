#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/CSS/BuilderTestUtils.hpp"
#include "Krystal.Web.Tests/CSS/StylePropertiesTestUtils.hpp"
#include "Krystal.Web/CSS/Box/Computed/GeometryBox.hpp"
#include "Krystal.Web/CSS/Box/Computed/Margin.hpp"
#include "Krystal.Web/CSS/Box/Computed/MarginTrim.hpp"
#include "Krystal.Web/CSS/Box/Computed/Padding.hpp"
#include "Krystal.Web/CSS/Position/Computed/Inset.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/LengthPercentageConversion.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberSerialisation.hpp"
#include "Krystal.Web/CSS/Values/Specified/Url.hpp"

namespace krys::web::css::tests
{
  using css::PropertyId;
  using namespace css::literals;

  TEST_CASE_METHOD(BuilderFixture, "Style Margin", "[Style][Values][Box]")
  {
    SECTION("Keywords, lengths and percentages")
    {
      CHECK(Convert<css::computed::MarginEdge, PropertyId::MarginTop>(u8"auto").IsAuto());
      CHECK(Convert<css::computed::MarginEdge, PropertyId::MarginTop>(u8"10px")
            == css::computed::MarginEdge {10_css_px});
      CHECK(Convert<css::computed::MarginEdge, PropertyId::MarginTop>(u8"2em")
            == css::computed::MarginEdge {32_css_px});
      CHECK(Convert<css::computed::MarginEdge, PropertyId::MarginTop>(u8"25%")
            == css::computed::MarginEdge {25_css_percentage});
      CHECK(Convert<css::computed::MarginEdge, PropertyId::MarginTop>(u8"-4px")
            == css::computed::MarginEdge {-4_css_px});
      CHECK(Convert<css::computed::MarginEdge, PropertyId::MarginTop>(u8"calc(10% + 1px)").IsCalculated());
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
      // From the user agent style sheet's syntax.
      auto declarations = css::tests::ParseDeclarations(
        u8"margin-top: 1__qem; margin-bottom: 1em; margin-left: auto", css::ParserMode::UASheet);
      auto convert = [&](PropertyId property)
      {
        auto value = declarations->GetProperty(property);
        REQUIRE(value);
        CHECK(value->HasSpecified());
        return css::ToComputed<css::computed::MarginEdge>(css::SpecifiedValue<PropertyId::MarginTop>(*value),
                                                          *Context);
      };
      auto quirky = convert(PropertyId::MarginTop);
      CHECK(quirky.HasQuirk());
      CHECK(quirky.TryFixed()->UnresolvedValue() == 16);
      CHECK_FALSE(convert(PropertyId::MarginBottom).HasQuirk());
      CHECK(convert(PropertyId::MarginLeft).IsAuto());
    }

    SECTION("Lengths are kept within the limits")
    {
      for (auto [text, limit] : {std::pair {u8"1000000000000px", MaxValueForCssLength},
                                 std::pair {u8"-1000000000000px", MinValueForCssLength}})
      {
        CHECK(Convert<css::computed::MarginEdge, PropertyId::MarginTop>(text).TryFixed()->UnresolvedValue()
              == static_cast<float>(limit));
        CHECK(Convert<css::computed::InsetEdge, PropertyId::Top>(text).TryFixed()->UnresolvedValue()
              == static_cast<float>(limit));
      }
    }
  }

  TEST_CASE_METHOD(BuilderFixture, "Style css::computed::MarginTrim", "[Style][Values][Box]")
  {
    CHECK(Convert<css::computed::MarginTrim, PropertyId::MarginTrim>(u8"none").IsNone());
    CHECK_FALSE(IsInvalid());

    auto block = Convert<css::computed::MarginTrim, PropertyId::MarginTrim>(u8"block");
    CHECK(block
          == css::computed::MarginTrim {css::computed::MarginTrimSide::BlockStart,
                                        css::computed::MarginTrimSide::BlockEnd});
    CHECK_FALSE(block.ContainsAny(
      {css::computed::MarginTrimSide::InlineStart, css::computed::MarginTrimSide::InlineEnd}));
    CHECK(Serialised(block) == "block");

    auto sides = Convert<css::computed::MarginTrim, PropertyId::MarginTrim>(u8"inline-start block-end");
    CHECK(sides
          == css::computed::MarginTrim {css::computed::MarginTrimSide::InlineStart,
                                        css::computed::MarginTrimSide::BlockEnd});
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
    CHECK(Convert<css::computed::PaddingEdge, PropertyId::PaddingLeft>(u8"3px")
          == css::computed::PaddingEdge {3_css_px});
    CHECK(Convert<css::computed::PaddingEdge, PropertyId::PaddingLeft>(u8"10%")
          == css::computed::PaddingEdge {10_css_percentage});
  }

  TEST_CASE("Geometry boxes named by transform boxes", "[Style][Values][Box]")
  {
    CHECK(computed::ToGeometryBox(computed::TransformBox::FillBox) == computed::GeometryBox::FillBox);
    CHECK(computed::ToGeometryBox(computed::TransformBox::ViewBox) == computed::GeometryBox::ViewBox);
    CHECK(computed::ToGeometryBox(computed::TransformBox::ContentBox) == computed::GeometryBox::ContentBox);
  }
}
