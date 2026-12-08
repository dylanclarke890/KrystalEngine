#include "Krystal.Web/Css/Values/Generic/SpaceSeparatedTuple.hpp"
#include "catch2/catch_test_macros.hpp"

namespace krys::web::css::tests
{
  TEST_CASE("SpaceSeparatedTuple", "[CSS][Generic]")
  {
    STATIC_CHECK(TreatAsTupleLike<SpaceSeparatedTuple<int, float>>);
    STATIC_CHECK(std::tuple_size_v<SpaceSeparatedTuple<int, float, double>> == 3);
    STATIC_CHECK(SerialisationSeparator<SpaceSeparatedTuple<int, float>> == ValueSeparator::Space);

    SpaceSeparatedTuple<int, float> tuple {1, 2.5f};
    CHECK(get<0>(tuple) == 1);
    CHECK(get<1>(tuple) == 2.5f);
    CHECK(tuple == SpaceSeparatedTuple<int, float> {1, 2.5f});
  }
}
