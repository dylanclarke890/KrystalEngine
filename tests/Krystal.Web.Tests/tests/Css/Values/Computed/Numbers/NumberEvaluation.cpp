#include "Krystal.Web/Css/Values/Computed/Numbers/NumberEvaluation.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web/Css/Values/Computed/Numbers/NumberBlending.hpp"
#include "Krystal.Web/Css/Values/Computed/PointAndSizeEvaluation.hpp"
#include "Krystal.Web/Css/Values/Generic/WidthAndHeight.hpp"
#include "Krystal.Web/Css/Values/Generic/XAndY.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Coalescing.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Traits/ToLengthConversionData.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"

namespace krys::web::css::tests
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

  TEST_CASE("Style evaluation: leaf types", "[Style][NumberEvaluation]")
  {
    CHECK(css::ToUsed<float>(css::computed::Length<> {12.0f}, ZoomFactor {1.0f, 1.0f}) == 12.0f);
    CHECK(css::ToUsed<float>(css::computed::Length<> {12.0f}, 100.0f, ZoomFactor {1.0f, 1.0f}) == 12.0f);
    CHECK(css::ToUsed<float>(css::computed::Length<css::All> {12.0f}, ZoomFactor {2.0f, 1.0f}) == 24.0f);
    CHECK(css::ToUsed<float>(css::computed::Percentage<> {50}) == 0.5f);
    CHECK(css::ToUsed<float>(css::computed::Percentage<> {50}, 200.0f) == 100.0f);
    CHECK(css::ToUsed<double>(css::computed::Number<> {2.5}) == 2.5);
    CHECK(css::ToUsed<double>(css::computed::Angle<> {90}, 1.0) == 90.0);
    CHECK(css::ToUsed<double>(
            css::computed::NumberOrPercentageResolvedToNumber<> {css::computed::Percentage<> {50}})
          == 0.5);
    CHECK(css::ToUsed<LayoutUnit>(css::computed::Percentage<> {50}, LayoutUnit(10)) == LayoutUnit(5));
  }

  TEST_CASE("Style evaluation: length-percentage", "[Style][NumberEvaluation]")
  {
    CHECK(css::ToUsed<float>(css::computed::LengthPercentage<> {css::computed::Length<> {4.0f}}, 100.0f,
                             ZoomFactor {1.0f, 1.0f})
          == 4.0f);
    CHECK(css::ToUsed<float>(css::computed::LengthPercentage<> {PercentageFloat {25.0f}}, 200.0f,
                             ZoomFactor {1.0f, 1.0f})
          == 50.0f);
    CHECK(css::ToUsed<float>(CalcLengthPercentage(10, 50), 100.0f, ZoomFactor {1.0f, 1.0f}) == 60.0f);
    CHECK(
      css::ToUsed<float>(css::computed::LengthPercentage<css::All> {css::computed::Length<css::All> {4.0f}},
                         100.0f, ZoomFactor {2.0f, 1.0f})
      == 8.0f);
    CHECK(css::ToUsed<LayoutUnit>(css::computed::LengthPercentage<> {PercentageFloat {50.0f}}, LayoutUnit(20),
                                  ZoomFactor {1.0f, 1.0f})
          == LayoutUnit(10));
  }

  TEST_CASE("Style evaluation: points and sizes", "[Style][NumberEvaluation]")
  {
    const css::SpaceSeparated<css::XAndY<css::computed::LengthPercentage<>>> point {
      css::computed::LengthPercentage<> {css::computed::Length<> {5.0f}},
      css::computed::LengthPercentage<> {PercentageFloat {50.0f}}};
    CHECK(css::ToUsed<PointF>(point, SizeF {100.0f, 40.0f}, ZoomFactor {1.0f, 1.0f}) == PointF {5.0f, 20.0f});
    CHECK(css::ToUsed<LayoutPoint>(point, LayoutSize {100, 40}, ZoomFactor {1.0f, 1.0f})
          == LayoutPoint {5, 20});

    const css::SpaceSeparated<css::WidthAndHeight<css::computed::LengthPercentage<>>> size {
      css::computed::LengthPercentage<> {PercentageFloat {25.0f}},
      css::computed::LengthPercentage<> {css::computed::Length<> {3.0f}}};
    CHECK(css::ToUsed<SizeF>(size, SizeF {100.0f, 40.0f}, ZoomFactor {1.0f, 1.0f}) == SizeF {25.0f, 3.0f});
    CHECK(css::ToUsed<LayoutSize>(size, LayoutSize {100, 40}, ZoomFactor {1.0f, 1.0f}) == LayoutSize {25, 3});

    const css::SpaceSeparated<css::Coalescing<css::WidthAndHeight<css::computed::LengthPercentage<>>>>
      minimal {css::computed::LengthPercentage<> {PercentageFloat {25.0f}},
               css::computed::LengthPercentage<> {PercentageFloat {25.0f}}};
    CHECK(css::ToUsed<SizeF>(minimal, SizeF {100.0f, 40.0f}, ZoomFactor {1.0f, 1.0f})
          == SizeF {25.0f, 10.0f});
  }

  TEST_CASE("Style evaluation: reflection", "[Style][NumberEvaluation]")
  {
    CHECK(Reflect(css::computed::LengthPercentage<> {css::computed::Length<> {0.0f}})
          == css::computed::LengthPercentage<> {100_css_percentage});
    CHECK(Reflect(css::computed::LengthPercentage<> {PercentageFloat {30.0f}})
          == css::computed::LengthPercentage<> {70_css_percentage});

    auto reflectedLength = Reflect(css::computed::LengthPercentage<> {css::computed::Length<> {10.0f}});
    REQUIRE(reflectedLength.HoldsAlternative<css::computed::LengthPercentage<>::Calc>());
    CHECK(css::ToUsed<float>(reflectedLength, 200.0f, ZoomFactor {1.0f, 1.0f}) == 190.0f);

    auto reflectedCalc = Reflect(CalcLengthPercentage(10, 10));
    CHECK(css::ToUsed<float>(reflectedCalc, 100.0f, ZoomFactor {1.0f, 1.0f}) == 80.0f);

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
    CHECK(css::ToUsed<float>(mixed, 100.0f, ZoomFactor {1.0f, 1.0f}) == 60.0f);

    auto onlyB = ReflectSum(zero, css::computed::LengthPercentage<> {css::computed::Length<> {10.0f}});
    CHECK(css::ToUsed<float>(onlyB, 100.0f, ZoomFactor {1.0f, 1.0f}) == 90.0f);
  }

  TEST_CASE("Style blending: numerics", "[Style][NumberBlending]")
  {
    const BlendingContext quarter(0.25);
    CHECK(css::Blend(css::computed::Number<> {0}, css::computed::Number<> {4}, quarter)
          == css::computed::Number<> {1});
    CHECK(css::Blend(css::computed::Number<css::NonNegative> {0}, css::computed::Number<css::NonNegative> {4},
                     BlendingContext(-1.0))
          == css::computed::Number<css::NonNegative> {0});
    CHECK(css::Blend(css::computed::Length<> {0.0f}, css::computed::Length<> {8.0f}, quarter)
          == css::computed::Length<> {2.0f});
    CHECK(css::Blend(css::computed::Integer<> {0}, css::computed::Integer<> {4}, BlendingContext(0.5))
          == css::computed::Integer<> {2});
    CHECK(css::Blend(css::computed::Number<> {1}, css::computed::Number<> {4}, BlendingContext(0))
          == css::computed::Number<> {1});
    CHECK(css::Blend(css::computed::Number<> {1}, css::computed::Number<> {4}, BlendingContext(1))
          == css::computed::Number<> {4});

    const css::computed::NumberOrPercentageResolvedToNumber<> from {css::computed::Number<> {0}};
    const css::computed::NumberOrPercentageResolvedToNumber<> to {css::computed::Percentage<> {100}};
    CHECK(css::Blend(from, to, BlendingContext(0.5)) == 0.5);
    CHECK(css::CanBlend(from, to));
  }

  TEST_CASE("Style blending: length-percentage", "[Style][NumberBlending]")
  {
    const BlendingContext half(0.5);
    const css::computed::LengthPercentage<> length0 {css::computed::Length<> {0.0f}};
    const css::computed::LengthPercentage<> length10 {css::computed::Length<> {10.0f}};
    const css::computed::LengthPercentage<> percentage0 {PercentageFloat {0.0f}};
    const css::computed::LengthPercentage<> percentage40 {PercentageFloat {40.0f}};

    // Same alternative.
    CHECK(css::Blend(length0, length10, half)
          == css::computed::LengthPercentage<> {css::computed::Length<> {5.0f}});
    CHECK(css::Blend(percentage0, percentage40, half)
          == css::computed::LengthPercentage<> {PercentageFloat {20.0f}});
    CHECK_FALSE(css::RequiresInterpolationForAccumulativeIteration(length0, length10));
    CHECK(css::RequiresInterpolationForAccumulativeIteration(length0, percentage40));

    // Zero to zero of a different kind.
    CHECK(css::Blend(percentage0, length0, half) == css::computed::LengthPercentage<> {0_css_percentage});

    // From a zero to the other kind blends just the other kind.
    CHECK(css::Blend(length0, percentage40, half)
          == css::computed::LengthPercentage<> {PercentageFloat {20.0f}});
    CHECK(css::Blend(percentage40, length0, half)
          == css::computed::LengthPercentage<> {PercentageFloat {20.0f}});

    // Mixed non-zero values become calc.
    auto mixed = css::Blend(length10, percentage40, half);
    REQUIRE(mixed.HoldsAlternative<css::computed::LengthPercentage<>::Calc>());
    CHECK(css::ToUsed<float>(mixed, 100.0f, ZoomFactor {1.0f, 1.0f}) == 25.0f);

    // Accumulation adds instead.
    auto added = css::Blend(length10, percentage40, BlendingContext(0.5, false, CompositeOperation::Add));
    REQUIRE(added.HoldsAlternative<css::computed::LengthPercentage<>::Calc>());
    CHECK(css::ToUsed<float>(added, 100.0f, ZoomFactor {1.0f, 1.0f}) == 50.0f);
  }

  TEST_CASE("Style evaluation through wrappers", "[Style][Types]")
  {
    CHECK(css::ToUsed<double>(
            Variant<css::computed::Number<>, css::computed::Percentage<>> {css::computed::Number<> {2}})
          == 2.0);
    CHECK(css::ToUsed<double>(
            Variant<css::computed::Number<>, css::computed::Percentage<>> {css::computed::Percentage<> {50}},
            10.0)
          == 5.0);
  }
}
