#include "Krystal.Web/Css/Values/PrimitiveValue.hpp"
#include "catch2/catch_approx.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ValueTestUtils.hpp"
#include "Krystal.Web/Css/Modules/Syntax/ParserContext.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParser.hpp"
#include "Krystal.Web/Css/Values/ToLengthConversionData.hpp"
#include <numbers>

namespace krys::web::css::tests
{
  TEST_CASE_METHOD(ValueFixture, "PrimitiveValue::ResolveAsLength", "[CSS][PrimitiveValue]")
  {
    auto conversionData = ToLengthConversionData {};
    auto pixels = PrimitiveValue::Create(12.5, UnitType::px);
    auto inches = PrimitiveValue::Create(1.0, UnitType::in);

    CHECK(pixels->ResolveAsLength(conversionData) == 12.5);
    CHECK(inches->ResolveAsLength(conversionData) == 96.0);
    CHECK(inches->ResolveAsLength<float>(conversionData) == 96.0f);
    CHECK(inches->ResolveAsLength<LayoutUnit>(conversionData) == LayoutUnit(96.0));
    CHECK(pixels->ResolveAsLength<LayoutUnit>(conversionData) == LayoutUnit(12.5));

    // Integer results round imprecise conversions.
    CHECK(pixels->ResolveAsLength<int32>(conversionData) == 12);
    CHECK(PrimitiveValue::Create(44.99998, UnitType::px)->ResolveAsLength<int32>(conversionData) == 45);

    // Absolute lengths are scaled by zoom.
    CHECK(inches->ResolveAsLength(conversionData.CopyWithAdjustedZoom(2.0f)) == 192.0);
  }

  TEST_CASE_METHOD(ValueFixture, "PrimitiveValue: resolving without an element", "[CSS][PrimitiveValue]")
  {
    const auto &conversionData = ToLengthConversionData::WithoutElement();

    // Font-relative units resolve against the initial font, 16px.
    CHECK(PrimitiveValue::Create(2.0, UnitType::em)->ResolveAsLength(conversionData) == 32.0);
    CHECK(PrimitiveValue::Create(2.0, UnitType::rem)->ResolveAsLength(conversionData) == 32.0);
    CHECK(PrimitiveValue::Create(1.0, UnitType::ex)->ResolveAsLength(conversionData) > 0.0);
    CHECK(PrimitiveValue::Create(1.0, UnitType::ch)->ResolveAsLength(conversionData) > 0.0);
    // There's no viewport.
    CHECK(PrimitiveValue::Create(50.0, UnitType::vw)->ResolveAsLength(conversionData) == 0.0);
    // Other values resolve as with any context.
    CHECK(PrimitiveValue::Create(3.0, UnitType::Integer)->ResolveAsInteger(conversionData) == 3);
    CHECK(PrimitiveValue::Create(25.0, UnitType::Percentage)->ResolveAsPercentage(conversionData) == 25.0);
  }

  TEST_CASE_METHOD(ValueFixture, "PrimitiveValue: hashing", "[CSS][PrimitiveValue]")
  {
    auto hashOf = [](const Ref<PrimitiveValue> &value)
    {
      size_t seed = 0uz;
      CHECK(value->AddHash(seed));
      return seed;
    };

    CHECK(hashOf(PrimitiveValue::Create(2.0, UnitType::px))
          == hashOf(PrimitiveValue::Create(2.0, UnitType::px)));
    CHECK(hashOf(PrimitiveValue::Create(2.0, UnitType::px))
          != hashOf(PrimitiveValue::Create(2.0, UnitType::em)));
    CHECK(hashOf(PrimitiveValue::Create(ValueId::Auto)) == hashOf(PrimitiveValue::Create(ValueId::Auto)));
    CHECK(hashOf(PrimitiveValue::Create(ValueId::Auto)) != hashOf(PrimitiveValue::Create(ValueId::None)));
    CHECK(hashOf(PrimitiveValue::Create(CSSOMString(u8"a")))
          == hashOf(PrimitiveValue::Create(CSSOMString(u8"a"))));
  }

  TEST_CASE_METHOD(ValueFixture, "PrimitiveValue: font relativity", "[CSS][PrimitiveValue]")
  {
    auto parseFontSize = [](utf8_stringview css) -> Ref<PrimitiveValue>
    {
      ParserContext context {ParserMode::HTMLStandard};
      auto value =
        PropertyParser::ParseStylePropertyLonghand(PropertyId::FontSize, CSSOMString(css), context);
      REQUIRE(value);
      auto number = value->AsPrimitive();
      REQUIRE(number);
      return ShareRef(*number);
    };

    SECTION("Written units")
    {
      CHECK(PrimitiveValue::Create(2.0, UnitType::in)->IsFontIndependentLength());
      CHECK_FALSE(PrimitiveValue::Create(2.0, UnitType::vw)->IsFontIndependentLength());
      CHECK(PrimitiveValue::Create(2.0, UnitType::em)->IsParentFontRelativeLength());
      CHECK(PrimitiveValue::Create(2.0, UnitType::Percentage)->IsParentFontRelativeLength());
      CHECK(PrimitiveValue::Create(2.0, UnitType::rem)->IsRootFontRelativeLength());
      CHECK_FALSE(PrimitiveValue::Create(2.0, UnitType::rem)->IsParentFontRelativeLength());
      CHECK(PrimitiveValue::Create(2.0, UnitType::px)->IsPx());
    }

    SECTION("calc() looks at its lengths")
    {
      auto absolute = parseFontSize(u8"calc(1px + 1in)");
      REQUIRE(absolute->IsCalc());
      CHECK(absolute->IsFontIndependentLength());
      CHECK_FALSE(absolute->IsFontRelativeLength());
      CHECK_FALSE(absolute->IsParentFontRelativeLength());
      CHECK_FALSE(absolute->IsPx());

      auto em = parseFontSize(u8"calc(2em + 1px)");
      CHECK_FALSE(em->IsFontIndependentLength());
      CHECK(em->IsFontRelativeLength());
      CHECK(em->IsParentFontRelativeLength());
      CHECK_FALSE(em->IsRootFontRelativeLength());

      auto rem = parseFontSize(u8"calc(2rem + 1px)");
      CHECK(rem->IsFontRelativeLength());
      CHECK(rem->IsRootFontRelativeLength());
      CHECK_FALSE(rem->IsParentFontRelativeLength());

      CHECK(parseFontSize(u8"calc(50% + 1px)")->IsParentFontRelativeLength());
      CHECK_FALSE(parseFontSize(u8"calc(10vw + 1px)")->IsFontIndependentLength());
    }
  }
}
