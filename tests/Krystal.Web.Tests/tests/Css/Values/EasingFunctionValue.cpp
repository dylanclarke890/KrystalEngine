#include "Krystal.Web/Css/Values/EasingFunctionValue.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ValueTestUtils.hpp"
#include "Krystal.Web/Css/Modules/Easing/Specified/EasingFunction.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesSerialisation.hpp"

namespace krys::web::css::tests
{
  namespace
  {
    KRYS_NODISCARD css::specified::EasingFunction
      Steps(css::specified::StepsEasingParameters parameters) noexcept
    {
      return css::specified::EasingFunction {
        css::specified::StepsEasingFunction {.Parameters = krys::move(parameters)}};
    }
  }

  TEST_CASE_METHOD(ValueFixture, "EasingFunctionValue::Create", "[CSS][Values][EasingFunctionValue]")
  {
    css::specified::EasingFunction easing {keywords::EaseIn {}};
    auto value = EasingFunctionValue::Create(easing);
    CHECK(Is<EasingFunctionValue>(*value));
    CHECK(value->GetEasingFunction() == easing);
  }

  TEST_CASE_METHOD(ValueFixture, "EasingFunctionValue serialisation", "[CSS][Values][EasingFunctionValue]")
  {
    using P = css::specified::StepsEasingParameters;
    CHECK(CssText(*EasingFunctionValue::Create(css::specified::EasingFunction {keywords::EaseIn {}}))
          == "ease-in");
    CHECK(CssText(*EasingFunctionValue::Create(Steps({P::JumpStart {4_css_integer}})))
          == "steps(4, jump-start)");
    CHECK(CssText(*EasingFunctionValue::Create(Steps({P::JumpEnd {4_css_integer}}))) == "steps(4)");
  }

  TEST_CASE_METHOD(ValueFixture, "EasingFunctionValue equality", "[CSS][Values][EasingFunctionValue]")
  {
    using P = css::specified::StepsEasingParameters;
    auto a = EasingFunctionValue::Create(Steps({P::JumpStart {4_css_integer}}));
    CHECK(*a == *EasingFunctionValue::Create(Steps({P::JumpStart {4_css_integer}})));
    CHECK_FALSE(*a == *EasingFunctionValue::Create(Steps({P::JumpStart {2_css_integer}})));
    CHECK_FALSE(*a == *EasingFunctionValue::Create(Steps({P::JumpBoth {4_css_integer}})));
    CHECK_FALSE(*a == *EasingFunctionValue::Create(css::specified::EasingFunction {keywords::EaseIn {}}));
  }

  TEST_CASE_METHOD(ValueFixture, "EasingFunctionValue has no children", "[CSS][Values][EasingFunctionValue]")
  {
    using P = css::specified::StepsEasingParameters;
    CHECK(Children(*EasingFunctionValue::Create(Steps({P::JumpStart {4_css_integer}}))).empty());
  }
}
