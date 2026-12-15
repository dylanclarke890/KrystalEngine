#include "Krystal.Web/CSS/Values/Computed/FunctionNotation.hpp"
#include "catch2/catch_test_macros.hpp"

namespace krys::web::css::tests
{
  TEST_CASE("FunctionNotation", "[CSS][Generic]")
  {
    using Function = computed::FunctionNotation<KeywordId::Calc, int>;
    STATIC_CHECK(TupleLike<Function>);
    STATIC_CHECK(PartCount<Function> == 1uz);
    STATIC_CHECK(Function::Name == KeywordId::Calc);

    Function function {5};
    CHECK(*function == 5);
    CHECK(GetPart<0>(function) == 5);
    const int &parameters = function;
    CHECK(parameters == 5);
    CHECK(function == Function {5});
    CHECK_FALSE(function == Function {6});
  }
}
