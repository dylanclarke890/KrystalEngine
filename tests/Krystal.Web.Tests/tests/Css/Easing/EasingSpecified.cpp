#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ConsumerTestUtils.hpp"
#include "Krystal.Web.Tests/Css/ValueTestUtils.hpp"
#include "Krystal.Web/Css/Easing/Specified/EasingFunction.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Specified/NumberSerialisation.hpp"

namespace krys::web::css::tests
{
  namespace
  {
    CSSOMString SerialiseEasing(const css::specified::EasingFunction &value)
    {
      return Serialise(value);
    }
  }

  namespace
  {
    css::specified::EasingFunction Steps(css::specified::StepsEasingParameters parameters)
    {
      return css::specified::EasingFunction {
        css::specified::StepsEasingFunction {.Parameters = krys::move(parameters)}};
    }

    css::specified::EasingFunction CubicBezier(const css::specified::Number<ClosedUnitRange> &x1,
                                               const css::specified::Number<> &y1,
                                               const css::specified::Number<ClosedUnitRange> &x2,
                                               const css::specified::Number<> &y2)
    {
      return css::specified::EasingFunction {css::specified::CubicBezierEasingFunction {
        .Parameters = {.Value = {css::specified::CubicBezierEasingParameters::Coordinate {x1, y1},
                                 css::specified::CubicBezierEasingParameters::Coordinate {x2, y2}}}}};
    }

    css::specified::EasingFunction Linear()
    {
      using Stop = css::specified::LinearEasingParameters::Stop;
      return css::specified::EasingFunction {
        css::specified::LinearEasingFunction {.Parameters = {.Stops = {
                                                               Stop {.Output = 0_css_number, .Input = {}},
                                                               Stop {.Output = 0.5_css_number,
                                                                     .Input =
                                                                       Stop::Length {
                                                                         .Input = 50_css_percentage,
                                                                         .Extra = {},
                                                                       }},
                                                               Stop {.Output = 1_css_number,
                                                                     .Input =
                                                                       Stop::Length {
                                                                         .Input = 80_css_percentage,
                                                                         .Extra = 90_css_percentage,
                                                                       }},
                                                             }}}};
    }
  }

  TEST_CASE("EasingFunction(Serialise keywords)", "[CSS][Easing][EasingFunction]")
  {
    CHECK(SerialiseEasing({keywords::Linear {}}) == u8"linear");
    CHECK(SerialiseEasing({keywords::Ease {}}) == u8"ease");
    CHECK(SerialiseEasing({keywords::EaseIn {}}) == u8"ease-in");
    CHECK(SerialiseEasing({keywords::EaseOut {}}) == u8"ease-out");
    CHECK(SerialiseEasing({keywords::EaseInOut {}}) == u8"ease-in-out");
    CHECK(SerialiseEasing({keywords::StepStart {}}) == u8"step-start");
    CHECK(SerialiseEasing({keywords::StepEnd {}}) == u8"step-end");
  }

  TEST_CASE("EasingFunction(Serialise functions)", "[CSS][Easing][EasingFunction]")
  {
    CHECK(SerialiseEasing(CubicBezier(0.25_css_number, 0.1_css_number, 0.25_css_number, 1_css_number))
          == u8"cubic-bezier(0.25, 0.1, 0.25, 1)");
    CHECK(SerialiseEasing(Linear()) == u8"linear(0, 0.5 50%, 1 80% 90%)");
  }

  TEST_CASE("EasingFunction(Serialise steps)", "[CSS][Easing][EasingFunction]")
  {
    using P = css::specified::StepsEasingParameters;

    CHECK(SerialiseEasing(Steps({P::JumpStart {4_css_integer}})) == u8"steps(4, jump-start)");
    CHECK(SerialiseEasing(Steps({P::JumpBoth {4_css_integer}})) == u8"steps(4, jump-both)");
    CHECK(SerialiseEasing(Steps({P::Start {4_css_integer}})) == u8"steps(4, start)");
    CHECK(SerialiseEasing(Steps({P::JumpNone {2_css_integer}})) == u8"steps(2, jump-none)");

    // `jump-end` and `end` are the default, so the keyword is omitted.
    CHECK(SerialiseEasing(Steps({P::JumpEnd {4_css_integer}})) == u8"steps(4)");
    CHECK(SerialiseEasing(Steps({P::End {4_css_integer}})) == u8"steps(4)");
  }

  TEST_CASE("EasingFunction(Equality)", "[CSS][Easing][EasingFunction]")
  {
    using P = css::specified::StepsEasingParameters;

    CHECK(Linear() == Linear());
    CHECK(css::specified::EasingFunction {keywords::Ease {}}
          == css::specified::EasingFunction {keywords::Ease {}});
    CHECK(css::specified::EasingFunction {keywords::Ease {}}
          != css::specified::EasingFunction {keywords::EaseIn {}});

    // `end` and `jump-end` serialise the same, but are different values.
    CHECK(Steps({P::End {4_css_integer}}) != Steps({P::JumpEnd {4_css_integer}}));
    CHECK(Steps({P::End {4_css_integer}}) != Steps({P::End {5_css_integer}}));

    CHECK(CubicBezier(0.25_css_number, 0.1_css_number, 0.25_css_number, 1_css_number)
          != CubicBezier(0.25_css_number, 0.1_css_number, 0.25_css_number, 0.5_css_number));
  }

  TEST_CASE("EasingFunction(SwitchOn)", "[CSS][Easing][EasingFunction]")
  {
    auto isSteps = [](const css::specified::EasingFunction &function)
    {
      return function.SwitchOn([](const css::specified::StepsEasingFunction &) { return true; },
                               [](const auto &) { return false; });
    };

    CHECK(isSteps(Steps({css::specified::StepsEasingParameters::Start {1_css_integer}})));
    CHECK_FALSE(isSteps({keywords::StepStart {}}));
  }

  TEST_CASE("EasingFunction(Dependencies)", "[CSS][Easing][EasingFunction]")
  {
    CHECK(CollectDependencies(Linear()).Properties.empty());
  }
}

namespace krys::web::css::tests
{
  TEST_CASE("easing-function keywords: parsing", "[CSS][Properties][Consumers]")
  {
    CHECK(ParseToText<specified::EasingFunction>(u8"linear") == "linear");
    CHECK(ParseToText<specified::EasingFunction>(u8"ease") == "ease");
    CHECK(ParseToText<specified::EasingFunction>(u8"ease-in") == "ease-in");
    CHECK(ParseToText<specified::EasingFunction>(u8"ease-out") == "ease-out");
    CHECK(ParseToText<specified::EasingFunction>(u8"ease-in-out") == "ease-in-out");

    // step-start/step-end become steps().
    CHECK(ParseToText<specified::EasingFunction>(u8"step-start") == "steps(1, start)");
    CHECK(ParseToText<specified::EasingFunction>(u8"step-end") == "steps(1)");

    CHECK(ParseToText<specified::EasingFunction>(u8"auto") == "<null>");
    CHECK(ParseToText<specified::EasingFunction>(u8"5") == "<null>");
  }

  TEST_CASE("easing-function steps: parsing", "[CSS][Properties][Consumers]")
  {
    CHECK(ParseToText<specified::EasingFunction>(u8"steps(3)") == "steps(3)");
    CHECK(ParseToText<specified::EasingFunction>(u8"steps(3, end)") == "steps(3)");
    CHECK(ParseToText<specified::EasingFunction>(u8"steps(3, jump-end)") == "steps(3)");
    CHECK(ParseToText<specified::EasingFunction>(u8"steps(3, start)") == "steps(3, start)");
    CHECK(ParseToText<specified::EasingFunction>(u8"steps(3, jump-start)") == "steps(3, jump-start)");
    CHECK(ParseToText<specified::EasingFunction>(u8"steps(3, jump-both)") == "steps(3, jump-both)");
    CHECK(ParseToText<specified::EasingFunction>(u8"steps(2, jump-none)") == "steps(2, jump-none)");
    CHECK(ParseToText<specified::EasingFunction>(u8"steps(calc(1 + 2))") == "steps(calc(3))");

    // jump-none needs at least two steps; the others at least one.
    CHECK(ParseToText<specified::EasingFunction>(u8"steps(1, jump-none)") == "<null>");
    CHECK(ParseToText<specified::EasingFunction>(u8"steps(1, jump-start)") == "steps(1, jump-start)");
    CHECK(ParseToText<specified::EasingFunction>(u8"steps(0)") == "<null>");
    CHECK(ParseToText<specified::EasingFunction>(u8"steps(1.5)") == "<null>");
    CHECK(ParseToText<specified::EasingFunction>(u8"steps(3, middle)") == "<null>");
    CHECK(ParseToText<specified::EasingFunction>(u8"steps(3,)") == "<null>");
    CHECK(ParseToText<specified::EasingFunction>(u8"steps(3, end, end)") == "<null>");
  }

  TEST_CASE("easing-function cubic-bezier: parsing", "[CSS][Properties][Consumers]")
  {
    CHECK(ParseToText<specified::EasingFunction>(u8"cubic-bezier(0.1, 0.7, 1, 0.1)")
          == "cubic-bezier(0.1, 0.7, 1, 0.1)");
    CHECK(ParseToText<specified::EasingFunction>(u8"cubic-bezier(0, -2, 1, 3)")
          == "cubic-bezier(0, -2, 1, 3)");

    // The x coordinates must be in [0,1].
    CHECK(ParseToText<specified::EasingFunction>(u8"cubic-bezier(1.1, 0, 0, 0)") == "<null>");
    CHECK(ParseToText<specified::EasingFunction>(u8"cubic-bezier(0, 0, -0.1, 0)") == "<null>");
    CHECK(ParseToText<specified::EasingFunction>(u8"cubic-bezier(0, 0, 1)") == "<null>");
    CHECK(ParseToText<specified::EasingFunction>(u8"cubic-bezier(0 0 1 1)") == "<null>");
    CHECK(ParseToText<specified::EasingFunction>(u8"cubic-bezier(0, 0, 1, 1, 0)") == "<null>");
  }

  TEST_CASE("easing-function linear: parsing", "[CSS][Properties][Consumers]")
  {
    CHECK(ParseToText<specified::EasingFunction>(u8"linear(0, 1)") == "linear(0, 1)");
    CHECK(ParseToText<specified::EasingFunction>(u8"linear(0, 0.5 25% 75%, 1)")
          == "linear(0, 0.5 25% 75%, 1)");
    CHECK(ParseToText<specified::EasingFunction>(u8"linear(0 0%, 1 100%)") == "linear(0 0%, 1 100%)");

    // At least two stops, each with a number first.
    CHECK(ParseToText<specified::EasingFunction>(u8"linear(0)") == "<null>");
    CHECK(ParseToText<specified::EasingFunction>(u8"linear()") == "<null>");
    CHECK(ParseToText<specified::EasingFunction>(u8"linear(0, 50% 1)") == "<null>");
    CHECK(ParseToText<specified::EasingFunction>(u8"linear(0, 1 10% 20% 30%)") == "<null>");
    CHECK(ParseToText<specified::EasingFunction>(u8"linear(0, 1,)") == "<null>");
  }

  TEST_CASE("easing-function: parsing", "[CSS][Properties][Consumers]")
  {
    ParserContext context {ParserMode::HTMLStandard};
    PropertyParserState state {.Context = context};

    Tokens tokens {u8"ease  steps(2, start) cubic-bezier(2, 0, 0, 0)"};
    auto range = tokens.Tokenizer.Tokens();

    auto ease = Parse<specified::EasingFunction>(range, state);
    REQUIRE(ease);
    CHECK(*ease == css::specified::EasingFunction {keywords::Ease {}});

    auto steps = Parse<specified::EasingFunction>(range, state);
    REQUIRE(steps);
    CHECK(*steps
          == css::specified::EasingFunction {css::specified::StepsEasingFunction {
            .Parameters = {css::specified::StepsEasingParameters::Start {
              css::specified::Integer<NumericRange {1, NumericRange::Inf}> {2}}}}});

    // A failed function leaves the range untouched.
    CHECK_FALSE(Parse<specified::EasingFunction>(range, state));
    CHECK(range.Peek().FunctionId() == KeywordId::CubicBezier);
  }
}
