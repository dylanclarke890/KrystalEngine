#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/BuilderTestUtils.hpp"
#include "Krystal.Web/Css/Modules/Easing/Computed/EasingFunction.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesCSSValueConversion.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Style/Values/CSSValueConversion.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordCSSValueConversion.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordSerialisation.hpp"

namespace krys::web::style::tests
{
  using css::PropertyId;
  using namespace css::literals;

  TEST_CASE("Style easing functions", "[Style][Values][Easing]")
  {
    using css::computed::CubicBezierKeyword;
    using css::computed::EasingFunction;

    SECTION("A keyword keeps its name and gives its curve")
    {
      auto easeIn = EasingFunction::FromKeyword(CubicBezierKeyword::EaseIn);
      CHECK(easeIn.Keyword == CubicBezierKeyword::EaseIn);
      CHECK(easeIn.Value == TimingFunction {CubicBezierTimingFunction::EaseIn()});
    }

    SECTION("A keyword's curve serialises as the keyword")
    {
      CHECK(CssText(TimingFunction {CubicBezierTimingFunction::EaseOut()}) == u8"ease-out");
    }
  }

  TEST_CASE_METHOD(BuilderFixture, "Style EasingFunction", "[Style][Values][Easing]")
  {
    auto easeIn =
      ConvertFirstItem<css::computed::EasingFunction>(PropertyId::AnimationTimingFunction, u8"ease-in");
    CHECK(easeIn.Value == TimingFunction {CubicBezierTimingFunction::EaseIn()});
    CHECK(easeIn.Keyword == css::computed::CubicBezierKeyword::EaseIn);
    CHECK(Serialised(easeIn) == "ease-in");

    auto custom = ConvertFirstItem<css::computed::EasingFunction>(PropertyId::AnimationTimingFunction,
                                                                  u8"cubic-bezier(0.1, 0.2, 0.3, 2)");
    REQUIRE(custom.Value.TryGet<CubicBezierTimingFunction>());
    CHECK(*custom.Value.TryGet<CubicBezierTimingFunction>() == CubicBezierTimingFunction {0.1, 0.2, 0.3, 2});
    CHECK_FALSE(custom.Keyword);
    // A keyword's curve written out serialises as the curve, not the keyword.
    auto easeCurve = ConvertFirstItem<css::computed::EasingFunction>(PropertyId::AnimationTimingFunction,
                                                                     u8"cubic-bezier(0.25, 0.1, 0.25, 1)");
    CHECK(Serialised(easeCurve) == "cubic-bezier(0.25, 0.1, 0.25, 1)");
    CHECK(easeCurve != css::computed::EasingFunction::FromKeyword(css::computed::CubicBezierKeyword::Ease));
    CHECK(Serialised(custom) == "cubic-bezier(0.1, 0.2, 0.3, 2)");

    auto steps = ConvertFirstItem<css::computed::EasingFunction>(PropertyId::AnimationTimingFunction,
                                                                 u8"steps(3, jump-start)");
    CHECK(steps.Value == TimingFunction {StepsTimingFunction {3, StepPosition::JumpStart}});
    CHECK(Serialised(steps) == "steps(3, jump-start)");
    CHECK(Serialised(ConvertFirstItem<css::computed::EasingFunction>(PropertyId::AnimationTimingFunction,
                                                                     u8"steps(2, end)"))
          == "steps(2)");
    auto stepStart =
      ConvertFirstItem<css::computed::EasingFunction>(PropertyId::AnimationTimingFunction, u8"step-start");
    CHECK(stepStart.Value == TimingFunction {StepsTimingFunction {1, StepPosition::Start}});

    // Points without an input are spread evenly between their neighbours.
    auto linear = ConvertFirstItem<css::computed::EasingFunction>(PropertyId::AnimationTimingFunction,
                                                                  u8"linear(0, 0.25, 1 75%, 1)");
    REQUIRE(linear.Value.TryGet<LinearTimingFunction>());
    const auto &points = linear.Value.TryGet<LinearTimingFunction>()->Points;
    REQUIRE(points.size() == 4);
    CHECK(points[1].Progress == 0.375);
    CHECK(points[2].Progress == 0.75);
    CHECK(points[3].Progress == 1);
    CHECK(Serialised(linear) == "linear(0 0%, 0.25 37.5%, 1 75%, 1 100%)");
    CHECK(Serialised(
            ConvertFirstItem<css::computed::EasingFunction>(PropertyId::AnimationTimingFunction, u8"linear"))
          == "linear");

    auto spring = ConvertFirstItem<css::computed::EasingFunction>(PropertyId::AnimationTimingFunction,
                                                                  u8"spring(1 100 10 0)");
    CHECK(spring.Value == TimingFunction {SpringTimingFunction {1, 100, 10, 0}});
    CHECK(Serialised(spring) == "spring(1 100 10 0)");

    CHECK(
      easeIn
      == ConvertFirstItem<css::computed::EasingFunction>(PropertyId::AnimationTimingFunction, u8"ease-in"));
    CHECK_FALSE(easeIn == custom);

    auto deprecated =
      CreateTimingFunctionDeprecated(*Parse(PropertyId::AnimationTimingFunction, u8"steps(4)"));
    REQUIRE(deprecated);
    CHECK(*deprecated == TimingFunction {StepsTimingFunction {4, StepPosition::End}});
    CHECK_FALSE(CreateTimingFunctionDeprecated(*Parse(PropertyId::AnimationName, u8"spin")));
  }

  TEST_CASE("Style easing CSS text", "[Style][Values][Easing]")
  {
    auto text = [](const TimingFunction &function)
    {
      auto cssText = CssText(function);
      return std::string {cssText.begin(), cssText.end()};
    };
    CHECK(text({}) == "linear");
    CHECK(text(LinearTimingFunction {{{0, 0}, {1, 0.5}, {1, 1}}}) == "linear(0 0%, 1 50%, 1 100%)");
    // A curve with a keyword's control points is that keyword, however it was given.
    CHECK(text(CubicBezierTimingFunction::Ease()) == "ease");
    CHECK(text(CubicBezierTimingFunction::EaseIn()) == "ease-in");
    CHECK(text(CubicBezierTimingFunction::EaseOut()) == "ease-out");
    CHECK(text(CubicBezierTimingFunction::EaseInOut()) == "ease-in-out");
    CHECK(text(CubicBezierTimingFunction {0.1, 0.2, 0.3, 0.4}) == "cubic-bezier(0.1, 0.2, 0.3, 0.4)");
    // Jumping at the end is the default, so it's left out.
    CHECK(text(StepsTimingFunction {3, StepPosition::End}) == "steps(3)");
    CHECK(text(StepsTimingFunction {3, StepPosition::JumpEnd}) == "steps(3)");
    CHECK(text(StepsTimingFunction {3, StepPosition::JumpStart}) == "steps(3, jump-start)");
    CHECK(text(StepsTimingFunction {3, StepPosition::Start}) == "steps(3, start)");
    CHECK(text(SpringTimingFunction {1, 100, 10, 0}) == "spring(1 100 10 0)");
  }
}
