#include "Krystal.Web/Css/Values/Computed/Numbers/LengthPercentageReflection.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web/Css/Values/Used/Numbers/Number.hpp"

namespace krys::web::css::tests
{
  using namespace css::literals;

  namespace
  {
    using ReflectionPercentage = css::computed::Percentage<css::All, float>;

    css::computed::LengthPercentage<> ReflectionCalc(double length, double percentage)
    {
      return css::computed::LengthPercentage<>::Calc {css::computed::calc::Add(
        css::computed::calc::CreateDimension(length), css::computed::calc::CreatePercentage(percentage))};
    }
  }

  TEST_CASE("LengthPercentage reflection", "[CSS][Computed]")
  {
    CHECK(Reflect(css::computed::LengthPercentage<> {css::computed::Length<> {0.0f}})
          == css::computed::LengthPercentage<> {100_css_percentage});
    CHECK(Reflect(css::computed::LengthPercentage<> {ReflectionPercentage {30.0f}})
          == css::computed::LengthPercentage<> {70_css_percentage});

    auto reflectedLength = Reflect(css::computed::LengthPercentage<> {css::computed::Length<> {10.0f}});
    REQUIRE(reflectedLength.HoldsAlternative<css::computed::LengthPercentage<>::Calc>());
    CHECK(css::ToUsed<float>(reflectedLength, 200.0f, ZoomFactor {1.0f, 1.0f}) == 190.0f);

    auto reflectedCalc = Reflect(ReflectionCalc(10, 10));
    CHECK(css::ToUsed<float>(reflectedCalc, 100.0f, ZoomFactor {1.0f, 1.0f}) == 80.0f);

    // Sums.
    const css::computed::LengthPercentage<> zero {css::computed::Length<> {0.0f}};
    const css::computed::LengthPercentage<css::NonNegative> nonNegativeZero {
      css::computed::Length<css::NonNegative> {0.0f}};
    auto bothZero = ReflectSum(zero, nonNegativeZero);
    STATIC_CHECK((SameType<decltype(bothZero), css::computed::LengthPercentage<css::All>>));
    CHECK(bothZero == css::computed::LengthPercentage<> {100_css_percentage});

    CHECK(ReflectSum(zero, css::computed::LengthPercentage<> {ReflectionPercentage {20.0f}})
          == css::computed::LengthPercentage<> {80_css_percentage});
    CHECK(ReflectSum(css::computed::LengthPercentage<> {ReflectionPercentage {20.0f}}, zero)
          == css::computed::LengthPercentage<> {80_css_percentage});
    CHECK(ReflectSum(css::computed::LengthPercentage<> {ReflectionPercentage {20.0f}},
                     css::computed::LengthPercentage<> {ReflectionPercentage {30.0f}})
          == css::computed::LengthPercentage<> {50_css_percentage});

    auto mixed = ReflectSum(css::computed::LengthPercentage<> {css::computed::Length<> {10.0f}},
                            css::computed::LengthPercentage<> {ReflectionPercentage {30.0f}});
    REQUIRE(mixed.HoldsAlternative<css::computed::LengthPercentage<>::Calc>());
    CHECK(css::ToUsed<float>(mixed, 100.0f, ZoomFactor {1.0f, 1.0f}) == 60.0f);

    auto onlyB = ReflectSum(zero, css::computed::LengthPercentage<> {css::computed::Length<> {10.0f}});
    CHECK(css::ToUsed<float>(onlyB, 100.0f, ZoomFactor {1.0f, 1.0f}) == 90.0f);
  }
}
