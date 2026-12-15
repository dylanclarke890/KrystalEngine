#include "Krystal.Web/Css/Values/Computed/Numbers/LengthPercentage.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web/Css/Values/Computed/Calc/Tree.hpp"
#include "Krystal.Web/Css/Values/Computed/Calc/Value.hpp"
#include "Krystal.Web/Css/Values/Computed/Numbers/LengthPercentageBlending.hpp"
#include "Krystal.Web/Css/Values/Computed/Numbers/NumberEvaluation.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"
#include <algorithm>

namespace krys::web::css::tests
{
  struct TestSize
      : css::computed::LengthPercentageOrKeyword<css::All, css::keywords::Auto, css::keywords::MinContent>
  {
    using Base::Base;
  };

  struct QuirkyTestSize : css::computed::LengthPercentageOrKeywordBase<css::All, true, css::keywords::Auto>
  {
    using Base::Base;
  };
}

namespace krys::web::css
{
  template <>
  struct traits::Shape<css::tests::TestSize> : traits::VariantShape
  {
  };

  template <>
  struct traits::Shape<css::tests::QuirkyTestSize> : traits::VariantShape
  {
  };
}

namespace krys::web::css::tests
{
  using namespace css::literals;

  namespace
  {
    using PercentageFloat = css::computed::Percentage<css::All, float>;

    TestSize::Calc CalcOf(double length, double percentage)
    {
      return TestSize::Calc {css::computed::calc::Add(css::computed::calc::CreateDimension(length),
                                                      css::computed::calc::CreatePercentage(percentage))};
    }
  }

  TEST_CASE("Style LengthPercentageOrKeyword", "[Style][LengthPercentage]")
  {
    STATIC_CHECK(css::computed::LengthPercentageOrKeywordDerived<TestSize>);
    STATIC_CHECK_FALSE(css::computed::LengthPercentageOrKeywordDerived<css::computed::LengthPercentage<>>);
    STATIC_CHECK(css::computed::LengthPercentageValue<css::computed::LengthPercentage<>>);

    // Computed styles have many of these.
    STATIC_CHECK(sizeof(TestSize) == 8uz);
    STATIC_CHECK(sizeof(QuirkyTestSize) == 8uz);
    STATIC_CHECK(sizeof(css::computed::LengthPercentage<>) == 8uz);

    TestSize autoSize {css::keywords::Auto {}};
    CHECK(autoSize.HoldsAlternative<css::keywords::Auto>());
    CHECK_FALSE(autoSize.IsSpecified());
    CHECK(autoSize.IsPossiblyZero());
    CHECK_FALSE(autoSize.IsKnownZero());
    CHECK(autoSize.SwitchOn([](css::keywords::Auto) { return 1; }, [](const auto &) { return 0; }) == 1);

    TestSize minContent {css::keywords::MinContent {}};
    CHECK(minContent.HoldsAlternative<css::keywords::MinContent>());
    CHECK_FALSE(minContent.HasSameType(autoSize));

    TestSize fixed {10_css_px};
    CHECK(fixed.IsFixed());
    CHECK(fixed.IsPossiblyPositive());
    CHECK(fixed.TryFixed() == css::computed::Length<> {10.0f});
    CHECK_FALSE(fixed.TryPercentage());
    CHECK(fixed.HoldsAlternative<css::computed::LengthPercentage<>>());
    CHECK(fixed.TryLengthPercentage() == css::computed::LengthPercentage<> {css::computed::Length<> {10.0f}});

    TestSize percent {50_css_percentage};
    CHECK(percent.IsPercent());
    CHECK(percent.IsPercentOrCalculated());
    CHECK(percent.TryPercentage() == PercentageFloat {50.0f});

    TestSize calculated {CalcOf(10, 50)};
    CHECK(calculated.IsCalculated());
    CHECK_FALSE(calculated.IsKnownZero());
    CHECK(calculated.IsPossiblyZero());
    CHECK(calculated == TestSize {CalcOf(10, 50)});

    TestSize fromSpecified {css::computed::LengthPercentage<> {PercentageFloat {25.0f}}};
    CHECK(fromSpecified.IsPercent());
  }

  TEST_CASE("Style LengthPercentageOrKeyword copies and moves", "[Style][LengthPercentage]")
  {
    auto value = css::computed::calc::Value::Create(
      css::NumericKind::LengthPercentage, css::All,
      css::computed::calc::Tree {.Root =
                                   css::computed::calc::Add(css::computed::calc::CreateDimension(10),
                                                            css::computed::calc::CreatePercentage(50))});
    {
      // The calculation is shared, and kept until the last copy goes.
      TestSize calculated {TestSize::Calc {*value}};
      CHECK(value->GetRefCount() == 2u);
      TestSize copy = calculated;
      CHECK(value->GetRefCount() == 3u);
      TestSize moved = krys::move(copy);
      CHECK(value->GetRefCount() == 3u);
      CHECK(moved == calculated);
      copy = moved;
      CHECK(copy == calculated);
      copy = TestSize {4_css_px};
      CHECK(copy == TestSize {4_css_px});
      CHECK(value->GetRefCount() == 3u);
      CHECK(moved.TryLengthPercentage() == css::computed::LengthPercentage<> {TestSize::Calc {*value}});
    }
    CHECK(value->HasOneRef());
  }

  TEST_CASE("Style LengthPercentageOrKeyword quirks", "[Style][LengthPercentage]")
  {
    const QuirkyTestSize fixed {10_css_px};
    const QuirkyTestSize quirky {css::computed::Length<> {10.0f}, true};
    CHECK(quirky.HasQuirk());
    CHECK_FALSE(fixed.HasQuirk());
    CHECK_FALSE(QuirkyTestSize {css::computed::Length<> {10.0f}, false}.HasQuirk());
    CHECK_FALSE(quirky == fixed);

    // It's a length in every other way.
    CHECK(quirky.IsFixed());
    CHECK(quirky.IsSpecified());
    CHECK(quirky.HasSameType(fixed));
    CHECK(quirky.TryFixed() == css::computed::Length<> {10.0f});
    CHECK(quirky.IsPossiblyPositive());
    CHECK(css::ToUsed<float>(quirky, 100.0f, ZoomFactor {1.0f, 1.0f}) == 10.0f);

    // Only the ends of an animation keep it.
    const QuirkyTestSize quirky20 {css::computed::Length<> {20.0f}, true};
    CHECK(css::Blend(quirky, quirky20, BlendingContext(0)) == quirky);
    CHECK(css::Blend(quirky, quirky20, BlendingContext(0.5)) == QuirkyTestSize {15_css_px});
    CHECK(css::Blend(quirky, quirky20, BlendingContext(1)) == quirky20);
  }

  TEST_CASE("Style LengthPercentageOrKeyword evaluation", "[Style][LengthPercentage]")
  {
    CHECK(css::ToUsed<float>(TestSize {10_css_px}, 100.0f, ZoomFactor {1.0f, 1.0f}) == 10.0f);
    CHECK(css::ToUsed<float>(TestSize {50_css_percentage}, 100.0f, ZoomFactor {1.0f, 1.0f}) == 50.0f);
    CHECK(
      css::ToUsed<float>(TestSize {CalcOf(10, 50)}, [] { return 100.0f; }, ZoomFactor {1.0f, 1.0f}) == 60.0f);
    CHECK(css::ToUsed<float>(TestSize {css::keywords::Auto {}}, 100.0f, ZoomFactor {1.0f, 1.0f}) == 100.0f);
    CHECK(css::ToUsed<LayoutUnit>(TestSize {50_css_percentage}, LayoutUnit(20), ZoomFactor {1.0f, 1.0f})
          == LayoutUnit(10));

    // Percentages are exact to the layout unit, with keywords or without. The first is too small if 70 is
    // divided by 100 before it's multiplied, and the second too big in float.
    auto check = [](int32 reference, css::computed::Percentage<css::All, float> percentage, int32 expected)
    {
      const auto length = LayoutUnit::FromRawValue(reference);
      CHECK(css::ToUsed<LayoutUnit>(TestSize {percentage}, length, ZoomFactor {1.0f, 1.0f}).RawValue()
            == expected);
      CHECK(css::ToUsed<LayoutUnit>(css::computed::LengthPercentage<> {percentage}, length,
                                    ZoomFactor {1.0f, 1.0f})
              .RawValue()
            == expected);
      CHECK(css::ToUsed<LayoutUnit>(percentage, length).RawValue() == expected);
    };
    check(360, 70.0f, 252);
    check(8'500, 66.6f, 5'660);

    // The length percentages are of is only worked out if it's needed.
    auto calls = 0;
    auto getReference = [&]
    {
      ++calls;
      return 100.0f;
    };
    CHECK(css::ToUsed<float>(TestSize {10_css_px}, getReference, ZoomFactor {1.0f, 1.0f}) == 10.0f);
    CHECK(calls == 0);
    CHECK(css::ToUsed<float>(TestSize {50_css_percentage}, getReference, ZoomFactor {1.0f, 1.0f}) == 50.0f);
    CHECK(calls == 1);

    CHECK(css::ToUsedKeywordsAsZero<LayoutUnit>(TestSize {css::keywords::Auto {}}, LayoutUnit(100),
                                                ZoomFactor {1.0f, 1.0f})
          == LayoutUnit(0));
    CHECK(css::ToUsedKeywordsAsZero<LayoutUnit>(TestSize {50_css_percentage}, LayoutUnit(100),
                                                ZoomFactor {1.0f, 1.0f})
          == LayoutUnit(50));
  }

  TEST_CASE("Style LengthPercentageOrKeyword blending", "[Style][LengthPercentage]")
  {
    const BlendingContext half(0.5);
    const TestSize autoSize {css::keywords::Auto {}};
    const TestSize fixed0 {0_css_px};
    const TestSize fixed10 {10_css_px};
    const TestSize percent40 {40_css_percentage};

    CHECK(css::CanBlend(fixed0, fixed10));
    CHECK(css::CanBlend(fixed10, percent40));
    CHECK_FALSE(css::CanBlend(autoSize, fixed10));
    CHECK(css::RequiresInterpolationForAccumulativeIteration(fixed10, percent40));
    CHECK_FALSE(css::RequiresInterpolationForAccumulativeIteration(fixed0, fixed10));

    // Keywords swap discretely.
    CHECK(css::Blend(autoSize, fixed10, BlendingContext(0.25)) == autoSize);
    CHECK(css::Blend(autoSize, fixed10, BlendingContext(0.75)) == fixed10);

    CHECK(css::Blend(fixed0, fixed10, half) == TestSize {5_css_px});
    CHECK(css::Blend(TestSize {0_css_percentage}, percent40, half) == TestSize {20_css_percentage});

    // From a zero length to a percentage blends just the percentage.
    CHECK(css::Blend(fixed0, percent40, half) == TestSize {20_css_percentage});

    auto mixed = css::Blend(fixed10, percent40, half);
    REQUIRE(mixed.IsCalculated());
    CHECK(css::ToUsed<float>(mixed, 100.0f, ZoomFactor {1.0f, 1.0f}) == 25.0f);

    auto added = css::Blend(fixed10, percent40, BlendingContext(0.5, false, CompositeOperation::Add));
    REQUIRE(added.IsCalculated());
    CHECK(css::ToUsed<float>(added, 100.0f, ZoomFactor {1.0f, 1.0f}) == 50.0f);
  }

  TEST_CASE("Style LengthPercentage blending", "[Style][LengthPercentage]")
  {
    using LengthPercentage = css::computed::LengthPercentage<>;

    // From nothing to nothing of another type is the percentage, with keywords or without.
    const BlendingContext half(0.5);
    CHECK(css::Blend(LengthPercentage {0_css_px}, LengthPercentage {0_css_percentage}, half)
          == LengthPercentage {0_css_percentage});
    CHECK(css::Blend(LengthPercentage {0_css_percentage}, LengthPercentage {0_css_px}, half)
          == LengthPercentage {0_css_percentage});
    CHECK(css::Blend(TestSize {0_css_px}, TestSize {0_css_percentage}, half) == TestSize {0_css_percentage});

    // Blending a blended calculation over and over doesn't make it ever deeper.
    const LengthPercentage to {CalcOf(10, 50)};
    LengthPercentage value {CalcOf(20, 10)};
    auto deepest = 0uz;
    for (auto i = 0; i < 400; ++i)
    {
      value = css::Blend(value, to, half);
      value.SwitchOn(
        [&](const LengthPercentage::Calc &calc)
        {
          deepest =
            std::max<size_t>(deepest, css::computed::calc::ComputeDepth(calc.Calculation().GetTree()));
        },
        [](const auto &) {});
    }
    CHECK(deepest > 100uz);
    CHECK(deepest < 140uz);
  }
}
