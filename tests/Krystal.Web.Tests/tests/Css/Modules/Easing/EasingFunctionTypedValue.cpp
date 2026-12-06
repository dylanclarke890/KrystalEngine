#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ValueTestUtils.hpp"
#include "Krystal.Web/Css/Modules/Easing/Specified/EasingFunction.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesSerialisation.hpp"

namespace krys::web::css::tests
{
  namespace
  {
    using TypedEasingFunction = TypedValue<css::specified::EasingFunction>;

    KRYS_NODISCARD css::specified::EasingFunction
      TypedEasingSteps(css::specified::StepsEasingParameters parameters) noexcept
    {
      return css::specified::EasingFunction {
        css::specified::StepsEasingFunction {.Parameters = krys::move(parameters)}};
    }
  }

  TEST_CASE_METHOD(ValueFixture, "TypedValue<EasingFunction>::Create", "[CSS][Values][TypedValue]")
  {
    css::specified::EasingFunction easing {keywords::EaseIn {}};
    auto value = TypedEasingFunction::Create(easing);
    CHECK(Is<TypedEasingFunction>(*value));
    CHECK(value->Get() == easing);
  }

  TEST_CASE_METHOD(ValueFixture, "TypedValue<EasingFunction> serialisation", "[CSS][Values][TypedValue]")
  {
    using P = css::specified::StepsEasingParameters;
    CHECK(CssText(*TypedEasingFunction::Create(css::specified::EasingFunction {keywords::EaseIn {}}))
          == "ease-in");
    CHECK(CssText(*TypedEasingFunction::Create(TypedEasingSteps({P::JumpStart {4_css_integer}})))
          == "steps(4, jump-start)");
    CHECK(CssText(*TypedEasingFunction::Create(TypedEasingSteps({P::JumpEnd {4_css_integer}})))
          == "steps(4)");
  }

  TEST_CASE_METHOD(ValueFixture, "TypedValue<EasingFunction> equality", "[CSS][Values][TypedValue]")
  {
    using P = css::specified::StepsEasingParameters;
    auto a = TypedEasingFunction::Create(TypedEasingSteps({P::JumpStart {4_css_integer}}));
    CHECK(*a == *TypedEasingFunction::Create(TypedEasingSteps({P::JumpStart {4_css_integer}})));
    CHECK_FALSE(*a == *TypedEasingFunction::Create(TypedEasingSteps({P::JumpStart {2_css_integer}})));
    CHECK_FALSE(*a == *TypedEasingFunction::Create(TypedEasingSteps({P::JumpBoth {4_css_integer}})));
    CHECK_FALSE(*a == *TypedEasingFunction::Create(css::specified::EasingFunction {keywords::EaseIn {}}));
  }

  TEST_CASE_METHOD(ValueFixture, "TypedValue<EasingFunction> has no children", "[CSS][Values][TypedValue]")
  {
    using P = css::specified::StepsEasingParameters;
    CHECK(Children(*TypedEasingFunction::Create(TypedEasingSteps({P::JumpStart {4_css_integer}}))).empty());
  }
}
