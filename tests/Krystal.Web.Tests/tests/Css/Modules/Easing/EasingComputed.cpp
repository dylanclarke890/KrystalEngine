#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web/Css/Modules/Easing/Computed/EasingFunction.hpp"

namespace krys::web::style::tests
{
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
}
