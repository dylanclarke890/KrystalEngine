#include "Krystal.Web/Css/Values/Generic/CommaSeparatedTuple.hpp"
#include "catch2/catch_test_macros.hpp"

namespace krys::web::css::tests
{
  TEST_CASE("CommaSeparatedTuple", "[CSS][Generic]")
  {
    STATIC_CHECK(TreatAsTupleLike<CommaSeparatedTuple<int, float>>);
    STATIC_CHECK(std::tuple_size_v<CommaSeparatedTuple<int, float, double>> == 3);
    STATIC_CHECK(SerialisationSeparator<CommaSeparatedTuple<int, float>> == ValueSeparator::Comma);

    CommaSeparatedTuple<int, float> tuple {1, 2.5f};
    CHECK(get<0>(tuple) == 1);
    CHECK(get<1>(tuple) == 2.5f);
    CHECK(tuple == CommaSeparatedTuple<int, float> {1, 2.5f});
  }
}
