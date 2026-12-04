#include "Krystal.Maths/TimingFunction.hpp"
#include "catch2/catch_approx.hpp"
#include "catch2/catch_test_macros.hpp"

namespace krys::tests
{
  TEST_CASE("TimingFunction: the identity by default", "[Maths][TimingFunction]")
  {
    TimingFunction identity;
    CHECK(identity.Is<LinearTimingFunction>());
    CHECK(identity.TransformProgress(0.4, 1) == 0.4);
    CHECK(identity == TimingFunction {LinearTimingFunction {}});
  }

  TEST_CASE("TimingFunction: linear points", "[Maths][TimingFunction]")
  {
    TimingFunction function {LinearTimingFunction {{{0, 0}, {1, 0.5}, {1, 1}}}};
    CHECK(function.TransformProgress(0.25, 1) == 0.5);
    CHECK(function.TransformProgress(0.75, 1) == 1);
    // The first segment extends before the first point.
    CHECK(function.TransformProgress(-1, 1) == -2);
    REQUIRE(function.TryGet<LinearTimingFunction>());
    CHECK(function.TryGet<LinearTimingFunction>()->Points.size() == 3u);
    CHECK_FALSE(function.TryGet<StepsTimingFunction>());

    // Two points at the same progress jump to the second one's value.
    TimingFunction step {LinearTimingFunction {{{0, 0}, {0, 0.5}, {1, 0.5}, {1, 1}}}};
    CHECK(step.TransformProgress(0.5, 1) == 1);
    CHECK(function != step);
  }

  TEST_CASE("TimingFunction: cubic Bézier curves", "[Maths][TimingFunction]")
  {
    TimingFunction ease {CubicBezierTimingFunction::Ease()};
    CHECK(ease.TransformProgress(0.5, 1) == Catch::Approx(0.8024033877).epsilon(1e-3));
    CHECK(TimingFunction {CubicBezierTimingFunction::EaseIn()}.TransformProgress(0.5, 1) < 0.5);
    CHECK(TimingFunction {CubicBezierTimingFunction::EaseOut()}.TransformProgress(0.5, 1) > 0.5);
    CHECK(TimingFunction {CubicBezierTimingFunction::EaseInOut()}.TransformProgress(0.5, 1)
          == Catch::Approx(0.5));

    // Control points on the diagonal give the identity, whatever they are.
    CHECK(CubicBezierTimingFunction {0, 0, 1, 1}.IsLinear());
    CHECK(CubicBezierTimingFunction {0.3, 0.3, 0.6, 0.6}.IsLinear());
    CHECK(TimingFunction {CubicBezierTimingFunction {0.3, 0.3, 0.6, 0.6}}.TransformProgress(0.3, 1) == 0.3);
    CHECK_FALSE(CubicBezierTimingFunction::Ease().IsLinear());

    CHECK(TimingFunction {CubicBezierTimingFunction {0.1, 0.2, 0.3, 0.4}}
          != TimingFunction {CubicBezierTimingFunction {0.1, 0.2, 0.3, 0.5}});
  }

  TEST_CASE("TimingFunction: steps", "[Maths][TimingFunction]")
  {
    auto steps = [](StepPosition position)
    {
      return TimingFunction {StepsTimingFunction {4, position}};
    };
    CHECK(steps(StepPosition::End).TransformProgress(0.3, 1) == 0.25);
    CHECK(steps(StepPosition::JumpStart).TransformProgress(0.3, 1) == 0.5);
    CHECK(steps(StepPosition::JumpNone).TransformProgress(0.3, 1) == Catch::Approx(1.0 / 3));
    CHECK(steps(StepPosition::JumpBoth).TransformProgress(0.3, 1) == 0.4);
    CHECK(steps(StepPosition::End).TransformProgress(1, 1) == 1);
    // Before the animation starts, a jump exactly on a step boundary isn't taken yet.
    CHECK(steps(StepPosition::End).TransformProgress(0.5, 1, TimingFunction::Before::Yes) == 0.25);
    CHECK(steps(StepPosition::Start).TransformProgress(-0.1, 1) == 0);

    // One step, jumping at the end, by default.
    CHECK(StepsTimingFunction {} == StepsTimingFunction {1, StepPosition::End});
    CHECK(steps(StepPosition::Start) != steps(StepPosition::End));
  }

  TEST_CASE("TimingFunction: springs run over the duration", "[Maths][TimingFunction]")
  {
    TimingFunction spring {SpringTimingFunction {1, 100, 10, 0}};
    CHECK(spring.TransformProgress(0, 1) == Catch::Approx(0));
    CHECK(spring.TransformProgress(1, 1) == Catch::Approx(1).margin(0.01));
    // The same progress is further along a longer animation.
    CHECK(spring.TransformProgress(0.05, 2) > spring.TransformProgress(0.05, 1));
    CHECK(spring != TimingFunction {SpringTimingFunction {1, 100, 11, 0}});
  }

  TEST_CASE("TimingFunction: copies are independent", "[Maths][TimingFunction]")
  {
    TimingFunction original {LinearTimingFunction {{{0, 0}, {1, 1}}}};
    auto copy = original;
    copy = TimingFunction {CubicBezierTimingFunction::Ease()};
    CHECK(original.Is<LinearTimingFunction>());
    CHECK(copy.Is<CubicBezierTimingFunction>());
  }
}
