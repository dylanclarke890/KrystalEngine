#include "Krystal.Web/Css/Values/Specified/NumericLiteral.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web/Css/Values/Modifiers/NumericRange.hpp"
#include "Krystal.Web/Css/Values/Specified/Concepts.hpp"
#include <cmath>
#include <limits>

namespace krys::web::css::tests
{
  TEST_CASE("NumericRange(constants)", "[CSS][Primitives][NumericRange]")
  {
    STATIC_CHECK(All.Min == -NumericRange::Inf);
    STATIC_CHECK(All.Max == NumericRange::Inf);
    STATIC_CHECK(NonNegative == NumericRange {0, NumericRange::Inf});
    STATIC_CHECK(Positive.Min == 1);
    STATIC_CHECK(ClosedUnitRangeClampUpper.ClampOptions == NumericRangeClampOptions::ClampUpper);
    STATIC_CHECK(NonNegativeUnzoomed.ZoomOptions == NumericRangeZoomOptions::Unzoomed);
    STATIC_CHECK(ClosedUnitRange != ClosedUnitRangeClampBoth);
  }

  TEST_CASE("NumericRange(ClampToRange)", "[CSS][Primitives][NumericRange]")
  {
    STATIC_CHECK(ClampToRange<ClosedUnitRange, float>(1.5) == 1.0f);
    STATIC_CHECK(ClampToRange<ClosedUnitRange, float>(-0.5) == 0.0f);
    STATIC_CHECK(ClampToRange<ClosedUnitRange, double>(0.25) == 0.25);
    STATIC_CHECK(ClampToRange<All, float>(1e300) == std::numeric_limits<float>::max());
    STATIC_CHECK(ClampToRange<NonNegative, float>(5.0, 1.0f, 2.0f) == 2.0f);

    STATIC_CHECK(ClampToRange<Positive, int32>(0) == 1);
    STATIC_CHECK(ClampToRange<Positive, int32>(0.5) == 1);
    STATIC_CHECK(ClampToRange<All, int32>(5) == 5);
    STATIC_CHECK(ClampToRange<ClosedPercentageRange, int32>(150) == 100);
    STATIC_CHECK(ClampToRange<NonNegative, uint32>(-5.0) == 0u);
    STATIC_CHECK(ClampToRange<ClosedPercentageRange, uint32>(500.0) == 100u);
  }

  TEST_CASE("NumericLiteral(dimensions)", "[CSS][Primitives][NumericLiteral]")
  {
    using namespace css::literals;

    constexpr LengthLiteral<> length {LengthUnit::Em, 2};
    STATIC_CHECK(length.Unit == LengthUnit::Em);
    STATIC_CHECK(length.Value == 2.0);
    STATIC_CHECK(LengthLiteral<>::Kind == NumericKind::Length);
    STATIC_CHECK(LengthLiteral<>::Range == All);
    STATIC_CHECK(ResolutionLiteral<>::Range == NonNegative);

    constexpr LengthLiteral<> fromConstant {10_css_px};
    STATIC_CHECK(fromConstant == LengthLiteral<> {LengthUnit::Px, 10});
    STATIC_CHECK(fromConstant == 10_css_px);
    STATIC_CHECK_FALSE(fromConstant == 10_css_em);

    STATIC_CHECK(IsNumericLiteral<LengthLiteral<>>);
    STATIC_CHECK(IsNumericLiteral<AnglePercentageLiteral<ClosedUnitRange>>);
    STATIC_CHECK_FALSE(IsNumericLiteral<double>);
  }

  TEST_CASE("NumericLiteral(composites)", "[CSS][Primitives][NumericLiteral]")
  {
    using namespace css::literals;

    constexpr LengthPercentageLiteral<> percentage {PercentageUnit::Percentage, 50};
    STATIC_CHECK(percentage.Unit == LengthPercentageUnit::Percentage);
    STATIC_CHECK(percentage.Value == 50.0);

    constexpr LengthPercentageLiteral<> fromLiteral {LengthLiteral<> {LengthUnit::Rem, 3}};
    STATIC_CHECK(fromLiteral.Unit == LengthPercentageUnit::Rem);
    STATIC_CHECK(fromLiteral == LengthLiteral<> {LengthUnit::Rem, 3});

    constexpr AnglePercentageLiteral<> fromNestedConstant {90_css_deg};
    STATIC_CHECK(fromNestedConstant.Unit == AnglePercentageUnit::Deg);
    STATIC_CHECK(fromNestedConstant == 90_css_deg);
    STATIC_CHECK(AnglePercentageLiteral<> {25_css_percentage} == 25_css_percentage);

    STATIC_CHECK(LengthPercentageLiteral<>::Kind == NumericKind::LengthPercentage);
  }

  TEST_CASE("NumericLiteral(single unit)", "[CSS][Primitives][NumericLiteral]")
  {
    using namespace css::literals;

    constexpr NumberLiteral<> number {2.5};
    STATIC_CHECK(number.Value == 2.5);
    STATIC_CHECK(NumberLiteral<>::Unit == NumberUnit::Number);
    STATIC_CHECK(number == 2.5_css_number);

    constexpr IntegerLiteral<> integer {7};
    STATIC_CHECK(integer.Value == 7.0);

    STATIC_CHECK(PercentageLiteral<> {PercentageUnit::Percentage, 10} == PercentageLiteral<> {10});
    STATIC_CHECK(FlexLiteral<> {1_css_fr}.Value == 1.0);
  }

  TEST_CASE("PrimitiveKeyword", "[CSS][Primitives][Keyword]")
  {
    STATIC_CHECK(css::specified::PrimitiveKeyword<keywords::Auto>);
    STATIC_CHECK_FALSE(css::specified::PrimitiveKeyword<int>);
  }
}
