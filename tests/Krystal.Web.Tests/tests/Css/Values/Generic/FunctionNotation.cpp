#include "Krystal.Web/Css/Values/Generic/FunctionNotation.hpp"
#include "catch2/catch_test_macros.hpp"

namespace krys::web::css::tests
{
  TEST_CASE("FunctionNotation", "[CSS][Generic]")
  {
    using Function = FunctionNotation<KeywordId::Calc, int>;
    STATIC_CHECK(TreatAsTupleLike<Function>);
    STATIC_CHECK(std::tuple_size_v<Function> == 1);
    STATIC_CHECK(Function::Name == KeywordId::Calc);

    Function function {5};
    CHECK(*function == 5);
    CHECK(get<0>(function) == 5);
    const int &parameters = function;
    CHECK(parameters == 5);
    CHECK(function == Function {5});
    CHECK_FALSE(function == Function {6});
  }
}
