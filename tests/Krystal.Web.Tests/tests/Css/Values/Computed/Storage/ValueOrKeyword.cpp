#include "Krystal.Web/Css/Values/Computed/Storage/ValueOrKeyword.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"

namespace krys::web::css::tests
{
  namespace
  {
    struct NegativeIsEmptyTraits
    {
      static bool IsEmptyValue(int value) noexcept
      {
        return value < 0;
      }

      static int EmptyValue() noexcept
      {
        return -1;
      }
    };

    struct TestIntOrAuto : computed::ValueOrKeyword<int, keywords::Auto, NegativeIsEmptyTraits>
    {
      // NOLINTNEXTLINE(cppcoreguidelines-rvalue-reference-param-not-moved): the base moves it.
      using Base::Base;
    };
  }

  TEST_CASE("ValueOrKeyword", "[CSS][Generic]")
  {
    auto valueOrMinusOne = [](const TestIntOrAuto &value)
    {
      return value.SwitchOn([](keywords::Auto) { return -1; }, [](int x) { return x; });
    };

    TestIntOrAuto keyword {keywords::Auto {}};
    CHECK(keyword.IsKeyword());
    CHECK_FALSE(keyword.IsValue());
    CHECK_FALSE(keyword.TryValue().has_value());
    CHECK(keyword.HoldsAlternative<keywords::Auto>());
    CHECK(valueOrMinusOne(keyword) == -1);

    TestIntOrAuto value {5};
    CHECK(value.IsValue());
    CHECK(value.TryValue() == 5);
    CHECK(value.HoldsAlternative<int>());
    CHECK(valueOrMinusOne(value) == 5);
  }
}
