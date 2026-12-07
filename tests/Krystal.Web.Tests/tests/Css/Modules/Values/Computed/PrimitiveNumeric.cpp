#include "Krystal.Web/Css/Modules/Values/Computed/PrimitiveNumeric.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Core/Types/Markable.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/Calc/Tree.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/Calc/Value.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypes.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/PrimitiveNumericOrKeyword.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/ValueId.hpp"

namespace krys::web::style::tests
{
  using namespace css::literals;

  namespace
  {
    template <typename T>
    T CalcOf(double dimension, double percentage)
    {
      return T {css::computed::calc::Add(css::computed::calc::CreateDimension(dimension),
                                         css::computed::calc::CreatePercentage(percentage))};
    }
  }

  TEST_CASE("Style PrimitiveNumeric: non-composite values", "[Style][PrimitiveNumeric]")
  {
    constexpr css::computed::Number<> number {2.5};
    STATIC_CHECK(number.Value == 2.5);
    STATIC_CHECK(number == 2.5);
    STATIC_CHECK(css::computed::Number<> {3_css_number}.Value == 3.0);
    STATIC_CHECK(css::computed::Number<> {3_css_integer}.Value == 3.0);
    STATIC_CHECK(css::computed::Integer<> {3.7_css_number}.Value == 3);
    STATIC_CHECK(css::computed::Number<>::Unit == css::NumberUnit::Number);

    STATIC_CHECK(css::computed::Number<> {0}.IsZero());
    STATIC_CHECK(css::computed::Number<> {0}.IsKnownZero());
    STATIC_CHECK(css::computed::Number<> {1}.IsPositive());
    STATIC_CHECK(css::computed::Number<> {-1}.IsNegative());
    STATIC_CHECK(css::computed::Number<> {0}.IsPositiveOrZero());
    STATIC_CHECK(css::computed::Number<> {0}.IsNegativeOrZero());
    STATIC_CHECK(css::computed::Number<> {1} < css::computed::Number<> {2});
    STATIC_CHECK(css::HasIsZero<css::computed::Number<>>);
    STATIC_CHECK_FALSE(css::HasIsZero<css::computed::Number<css::Range {1, 2}>>);

    STATIC_CHECK(css::computed::Numeric<css::computed::Number<>>);
    STATIC_CHECK(css::computed::NonCompositeNumeric<css::computed::Angle<>>);
    STATIC_CHECK(css::computed::DimensionPercentageNumeric<css::computed::LengthPercentage<>>);
    STATIC_CHECK(css::computed::IsPercentage<css::computed::Percentage<>>);
    STATIC_CHECK_FALSE(css::computed::IsPercentage<css::computed::Number<>>);
  }

  TEST_CASE("Style PrimitiveNumeric: lengths and zoom", "[Style][PrimitiveNumeric]")
  {
    constexpr css::computed::Length<> zoomed {10.0f};
    STATIC_CHECK(zoomed.ResolveZoom(ZoomNeeded {}) == 10.0f);
    STATIC_CHECK(zoomed.UnresolvedValue() == 10.0f);
    STATIC_CHECK(css::computed::Length<> {5_css_px}.UnresolvedValue() == 5.0f);

    constexpr css::computed::Length<css::AllUnzoomed> unzoomed {10.0f};
    STATIC_CHECK(unzoomed.ResolveZoom(ZoomFactor {2.0f, 1.0f}) == 20.0f);
    STATIC_CHECK(unzoomed.UnresolvedValue() == 10.0f);
    STATIC_CHECK(css::computed::Length<> {0.0f}.IsZero());
  }

  TEST_CASE("Style PrimitiveNumeric: markable", "[Style][PrimitiveNumeric]")
  {
    Markable<css::computed::Number<>> empty;
    CHECK_FALSE(empty);
    empty = css::computed::Number<> {1.0};
    CHECK(empty);
    CHECK(empty->Value == 1.0);

    // Integers with a non-negative minimum use -1 as the empty value.
    Markable<css::computed::Integer<css::NonNegative>> integer;
    CHECK_FALSE(integer);
    integer = css::computed::Integer<css::NonNegative> {0};
    CHECK(integer);

    Markable<css::computed::Length<>> length;
    CHECK_FALSE(length);
    length = css::computed::Length<> {0.0f};
    CHECK(length);
  }

  TEST_CASE("Style PrimitiveNumeric: dimension-percentage", "[Style][PrimitiveNumeric]")
  {
    STATIC_CHECK(sizeof(css::computed::LengthPercentage<>) == sizeof(uint64));

    css::computed::LengthPercentage<> length {css::computed::Length<> {4.0f}};
    CHECK(length.HoldsAlternative<css::computed::Length<>>());
    CHECK(get<css::computed::Length<>>(length) == css::computed::Length<> {4.0f});
    CHECK(length.IsKnownZero() == false);
    CHECK(css::computed::LengthPercentage<> {css::computed::Length<> {0.0f}}.IsKnownZero());

    css::computed::LengthPercentage<> percentage {50_css_percentage};
    CHECK(percentage.HoldsAlternative<css::computed::Percentage<css::All, float>>());
    CHECK(percentage.SwitchOn([](const css::computed::Length<> &) { return 0; },
                              [](const css::computed::Percentage<css::All, float> &) { return 1; },
                              [](const css::computed::UnevaluatedCalc<css::specified::LengthPercentage<>> &)
                              { return 2; })
          == 1);
    CHECK(css::computed::LengthPercentage<> {10_css_px}
          == length.SwitchOn([](const auto &) { return css::computed::LengthPercentage<> {10_css_px}; }));

    auto calc = CalcOf<css::computed::LengthPercentage<>::Calc>(1.0, 50.0);
    css::computed::LengthPercentage<> withCalc {calc};
    CHECK(withCalc.HoldsAlternative<css::computed::LengthPercentage<>::Calc>());
    CHECK_FALSE(withCalc.IsKnownZero());
    CHECK(withCalc
          == css::computed::LengthPercentage<> {CalcOf<css::computed::LengthPercentage<>::Calc>(1.0, 50.0)});
    CHECK_FALSE(withCalc == length);

    // Copies share the calculation; moves leave the source valueless.
    css::computed::LengthPercentage<> copy = withCalc;
    CHECK(copy == withCalc);
    css::computed::LengthPercentage<> moved = krys::move(copy);
    CHECK(moved == withCalc);
    copy = length;
    CHECK(copy == length);
  }

  TEST_CASE("Style NumberOrPercentage", "[Style][PrimitiveNumeric]")
  {
    css::computed::NumberOrPercentage<> number {css::computed::Number<> {2.0}};
    CHECK(number.SwitchOn([](const css::computed::Number<> &) { return true; },
                          [](const css::computed::Percentage<> &) { return false; }));
    css::computed::NumberOrPercentage<> percentage {
      Variant<css::computed::Number<>, css::computed::Percentage<>> {css::computed::Percentage<> {50.0}}};
    CHECK(percentage.SwitchOn([](const css::computed::Number<> &) { return false; },
                              [](const css::computed::Percentage<> &) { return true; }));
    CHECK_FALSE(number == percentage);

    Markable<css::computed::NumberOrPercentage<>> markable;
    CHECK_FALSE(markable);
    markable = number;
    CHECK(markable);

    constexpr css::computed::NumberOrPercentageResolvedToNumber<> resolved {
      css::computed::Percentage<> {50.0}};
    STATIC_CHECK(resolved == 0.5);
    STATIC_CHECK(css::computed::NumberOrPercentageResolvedToNumber<> {25_css_percentage} == 0.25);
    STATIC_CHECK(css::computed::NumberOrPercentageResolvedToNumber<> {2_css_number} == 2.0);
    STATIC_CHECK(css::computed::NumberOrPercentageResolvedToNumber<> {0.0}.IsZero());
  }

  TEST_CASE("Style PrimitiveNumericOrKeyword", "[Style][PrimitiveNumeric]")
  {
    using LengthPercentageOrAuto =
      css::computed::PrimitiveNumericOrKeyword<css::computed::LengthPercentage<>, css::keywords::Auto>;
    // A numeric with dimension and percentage alternatives shares one index with the keywords.
    STATIC_CHECK((SameType<LengthPercentageOrAuto::Representation,
                           CompactVariant<css::computed::Length<>, css::computed::Percentage<css::All, float>,
                                          css::computed::UnevaluatedCalc<css::specified::LengthPercentage<>>,
                                          css::keywords::Auto>>));

    LengthPercentageOrAuto length {css::computed::LengthPercentage<> {css::computed::Length<> {0.0f}}};
    CHECK(length.HoldsAlternative<css::computed::Length<>>());
    CHECK(length.IsZero());

    LengthPercentageOrAuto percentage {
      css::computed::LengthPercentage<> {css::computed::Percentage<css::All, float> {50.0f}}};
    CHECK(percentage.HoldsAlternative<css::computed::Percentage<css::All, float>>());
    CHECK_FALSE(percentage.IsZero());

    LengthPercentageOrAuto keyword {css::keywords::Auto {}};
    CHECK(keyword.HoldsAlternative<css::keywords::Auto>());
    CHECK_FALSE(keyword.IsZero());
    CHECK_FALSE(keyword == length);
    CHECK(length
          == LengthPercentageOrAuto {css::computed::LengthPercentage<> {css::computed::Length<> {0.0f}}});
  }
}
