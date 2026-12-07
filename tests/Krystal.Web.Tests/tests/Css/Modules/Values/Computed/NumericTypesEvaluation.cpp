#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesEvaluation.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesBlending.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/PrimitiveNumericOrKeywordConversions.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/ToLengthConversionData.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"

namespace krys::web::style::tests
{
  using namespace css::literals;

  namespace
  {
    using PercentageFloat = css::computed::Percentage<css::All, float>;

    css::computed::LengthPercentage<> CalcLengthPercentage(double length, double percentage)
    {
      return css::computed::LengthPercentage<>::Calc {css::computed::calc::Add(
        css::computed::calc::CreateDimension(length), css::computed::calc::CreatePercentage(percentage))};
    }
  }

  TEST_CASE("Style evaluation: leaf types", "[Style][NumericTypesEvaluation]")
  {
    CHECK(Evaluate<float>(css::computed::Length<> {12.0f}, ZoomNeeded {}) == 12.0f);
    CHECK(Evaluate<float>(css::computed::Length<> {12.0f}, 100.0f, ZoomNeeded {}) == 12.0f);
    CHECK(Evaluate<float>(css::computed::Length<css::AllUnzoomed> {12.0f}, ZoomFactor {2.0f, 1.0f}) == 24.0f);
    CHECK(Evaluate<float>(css::computed::Percentage<> {50}) == 0.5f);
    CHECK(Evaluate<float>(css::computed::Percentage<> {50}, 200.0f) == 100.0f);
    CHECK(Evaluate<double>(css::computed::Number<> {2.5}) == 2.5);
    CHECK(Evaluate<double>(css::computed::Angle<> {90}, 1.0) == 90.0);
    CHECK(
      Evaluate<double>(css::computed::NumberOrPercentageResolvedToNumber<> {css::computed::Percentage<> {50}})
      == 0.5);
    CHECK(Evaluate<LayoutUnit>(css::computed::Percentage<> {50}, LayoutUnit(10)) == LayoutUnit(5));
  }

  TEST_CASE("Style evaluation: length-percentage", "[Style][NumericTypesEvaluation]")
  {
    CHECK(Evaluate<float>(css::computed::LengthPercentage<> {css::computed::Length<> {4.0f}}, 100.0f,
                          ZoomNeeded {})
          == 4.0f);
    CHECK(Evaluate<float>(css::computed::LengthPercentage<> {PercentageFloat {25.0f}}, 200.0f, ZoomNeeded {})
          == 50.0f);
    CHECK(Evaluate<float>(CalcLengthPercentage(10, 50), 100.0f, ZoomNeeded {}) == 60.0f);
    CHECK(
      Evaluate<float>(
        css::computed::LengthPercentage<css::AllUnzoomed> {css::computed::Length<css::AllUnzoomed> {4.0f}},
        100.0f, ZoomFactor {2.0f, 1.0f})
      == 8.0f);
    CHECK(Evaluate<LayoutUnit>(css::computed::LengthPercentage<> {PercentageFloat {50.0f}}, LayoutUnit(20),
                               ZoomNeeded {})
          == LayoutUnit(10));
  }

  TEST_CASE("Style evaluation: points and sizes", "[Style][NumericTypesEvaluation]")
  {
    const css::computed::LengthPercentageSpaceSeparatedPointAll point {
      css::computed::LengthPercentage<> {css::computed::Length<> {5.0f}},
      css::computed::LengthPercentage<> {PercentageFloat {50.0f}}};
    CHECK(Evaluate<PointF>(point, SizeF {100.0f, 40.0f}, ZoomNeeded {}) == PointF {5.0f, 20.0f});
    CHECK(Evaluate<LayoutPoint>(point, LayoutSize {100, 40}, ZoomNeeded {}) == LayoutPoint {5, 20});

    const css::computed::LengthPercentageSpaceSeparatedSizeAll size {
      css::computed::LengthPercentage<> {PercentageFloat {25.0f}},
      css::computed::LengthPercentage<> {css::computed::Length<> {3.0f}}};
    CHECK(Evaluate<SizeF>(size, SizeF {100.0f, 40.0f}, ZoomNeeded {}) == SizeF {25.0f, 3.0f});
    CHECK(Evaluate<LayoutSize>(size, LayoutSize {100, 40}, ZoomNeeded {}) == LayoutSize {25, 3});

    const css::computed::LengthPercentageMinimallySerialisingSpaceSeparatedSizeAll minimal {
      css::computed::LengthPercentage<> {PercentageFloat {25.0f}},
      css::computed::LengthPercentage<> {PercentageFloat {25.0f}}};
    CHECK(Evaluate<SizeF>(minimal, SizeF {100.0f, 40.0f}, ZoomNeeded {}) == SizeF {25.0f, 10.0f});
  }

  TEST_CASE("Style evaluation: reflection", "[Style][NumericTypesEvaluation]")
  {
    CHECK(Reflect(css::computed::LengthPercentage<> {css::computed::Length<> {0.0f}})
          == css::computed::LengthPercentage<> {100_css_percentage});
    CHECK(Reflect(css::computed::LengthPercentage<> {PercentageFloat {30.0f}})
          == css::computed::LengthPercentage<> {70_css_percentage});

    auto reflectedLength = Reflect(css::computed::LengthPercentage<> {css::computed::Length<> {10.0f}});
    REQUIRE(reflectedLength.HoldsAlternative<css::computed::LengthPercentage<>::Calc>());
    CHECK(Evaluate<float>(reflectedLength, 200.0f, ZoomNeeded {}) == 190.0f);

    auto reflectedCalc = Reflect(CalcLengthPercentage(10, 10));
    CHECK(Evaluate<float>(reflectedCalc, 100.0f, ZoomNeeded {}) == 80.0f);

    // Sums.
    const css::computed::LengthPercentage<> zero {css::computed::Length<> {0.0f}};
    const css::computed::LengthPercentage<css::NonNegative> nonNegativeZero {
      css::computed::Length<css::NonNegative> {0.0f}};
    auto bothZero = ReflectSum(zero, nonNegativeZero);
    STATIC_CHECK((SameType<decltype(bothZero), css::computed::LengthPercentage<css::All>>));
    CHECK(bothZero == css::computed::LengthPercentage<> {100_css_percentage});

    CHECK(ReflectSum(zero, css::computed::LengthPercentage<> {PercentageFloat {20.0f}})
          == css::computed::LengthPercentage<> {80_css_percentage});
    CHECK(ReflectSum(css::computed::LengthPercentage<> {PercentageFloat {20.0f}}, zero)
          == css::computed::LengthPercentage<> {80_css_percentage});
    CHECK(ReflectSum(css::computed::LengthPercentage<> {PercentageFloat {20.0f}},
                     css::computed::LengthPercentage<> {PercentageFloat {30.0f}})
          == css::computed::LengthPercentage<> {50_css_percentage});

    auto mixed = ReflectSum(css::computed::LengthPercentage<> {css::computed::Length<> {10.0f}},
                            css::computed::LengthPercentage<> {PercentageFloat {30.0f}});
    REQUIRE(mixed.HoldsAlternative<css::computed::LengthPercentage<>::Calc>());
    CHECK(Evaluate<float>(mixed, 100.0f, ZoomNeeded {}) == 60.0f);

    auto onlyB = ReflectSum(zero, css::computed::LengthPercentage<> {css::computed::Length<> {10.0f}});
    CHECK(Evaluate<float>(onlyB, 100.0f, ZoomNeeded {}) == 90.0f);
  }

  TEST_CASE("Style blending: numerics", "[Style][NumericTypesBlending]")
  {
    const BlendingContext quarter(0.25);
    CHECK(Blend(css::computed::Number<> {0}, css::computed::Number<> {4}, quarter)
          == css::computed::Number<> {1});
    CHECK(Blend(css::computed::Number<css::NonNegative> {0}, css::computed::Number<css::NonNegative> {4},
                BlendingContext(-1.0))
          == css::computed::Number<css::NonNegative> {0});
    CHECK(Blend(css::computed::Length<> {0.0f}, css::computed::Length<> {8.0f}, quarter)
          == css::computed::Length<> {2.0f});
    CHECK(Blend(css::computed::Integer<> {0}, css::computed::Integer<> {4}, BlendingContext(0.5))
          == css::computed::Integer<> {2});
    CHECK(Blend(css::computed::Number<> {1}, css::computed::Number<> {4}, BlendingContext(0))
          == css::computed::Number<> {1});
    CHECK(Blend(css::computed::Number<> {1}, css::computed::Number<> {4}, BlendingContext(1))
          == css::computed::Number<> {4});

    const css::computed::NumberOrPercentageResolvedToNumber<> from {css::computed::Number<> {0}};
    const css::computed::NumberOrPercentageResolvedToNumber<> to {css::computed::Percentage<> {100}};
    CHECK(Blend(from, to, BlendingContext(0.5)) == 0.5);
    CHECK(CanBlend(from, to));
  }

  TEST_CASE("Style blending: length-percentage", "[Style][NumericTypesBlending]")
  {
    const BlendingContext half(0.5);
    const css::computed::LengthPercentage<> length0 {css::computed::Length<> {0.0f}};
    const css::computed::LengthPercentage<> length10 {css::computed::Length<> {10.0f}};
    const css::computed::LengthPercentage<> percentage0 {PercentageFloat {0.0f}};
    const css::computed::LengthPercentage<> percentage40 {PercentageFloat {40.0f}};

    // Same alternative.
    CHECK(Blend(length0, length10, half)
          == css::computed::LengthPercentage<> {css::computed::Length<> {5.0f}});
    CHECK(Blend(percentage0, percentage40, half)
          == css::computed::LengthPercentage<> {PercentageFloat {20.0f}});
    CHECK_FALSE(RequiresInterpolationForAccumulativeIteration(length0, length10));
    CHECK(RequiresInterpolationForAccumulativeIteration(length0, percentage40));

    // Zero to zero of a different kind.
    CHECK(Blend(percentage0, length0, half) == css::computed::LengthPercentage<> {0_css_px});

    // From a zero to the other kind blends just the other kind.
    CHECK(Blend(length0, percentage40, half) == css::computed::LengthPercentage<> {PercentageFloat {20.0f}});
    CHECK(Blend(percentage40, length0, half) == css::computed::LengthPercentage<> {PercentageFloat {20.0f}});

    // Mixed non-zero values become calc.
    auto mixed = Blend(length10, percentage40, half);
    REQUIRE(mixed.HoldsAlternative<css::computed::LengthPercentage<>::Calc>());
    CHECK(Evaluate<float>(mixed, 100.0f, ZoomNeeded {}) == 25.0f);

    // Accumulation adds instead.
    auto added = Blend(length10, percentage40, BlendingContext(0.5, false, CompositeOperation::Add));
    REQUIRE(added.HoldsAlternative<css::computed::LengthPercentage<>::Calc>());
    CHECK(Evaluate<float>(added, 100.0f, ZoomNeeded {}) == 50.0f);
  }

  TEST_CASE("Style PrimitiveNumericOrKeyword conversions", "[Style][PrimitiveNumericOrKeyword]")
  {
    using CSSOrAuto =
      css::specified::PrimitiveNumericOrKeyword<css::specified::LengthPercentage<>, css::keywords::Auto>;
    using StyleOrAuto =
      css::computed::PrimitiveNumericOrKeyword<css::computed::LengthPercentage<>, css::keywords::Auto>;
    STATIC_CHECK((SameType<StyleType<CSSOrAuto>, StyleOrAuto>));
    STATIC_CHECK((SameType<CSSType<StyleOrAuto>, CSSOrAuto>));

    auto length = ConvertToStyle(CSSOrAuto {4_css_px}, css::NoConversionDataRequiredTag {});
    CHECK(length.HoldsAlternative<css::computed::Length<>>());
    auto keyword = ConvertToStyle(CSSOrAuto {css::keywords::Auto {}}, css::ToLengthConversionData {});
    CHECK(keyword.HoldsAlternative<css::keywords::Auto>());
  }
}
