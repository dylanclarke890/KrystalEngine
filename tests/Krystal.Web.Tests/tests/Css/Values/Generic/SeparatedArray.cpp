#include "Krystal.Web/Css/Values/Generic/SeparatedArray.hpp"
#include "catch2/catch_test_macros.hpp"

namespace krys::web::css::tests
{
  TEST_CASE("SeparatedArray", "[CSS][Generic]")
  {
    STATIC_CHECK(TreatAsTupleLike<SpaceSeparatedArray<int, 2>>);
    STATIC_CHECK(std::tuple_size_v<SpaceSeparatedArray<int, 3>> == 3);
    STATIC_CHECK(SerialisationSeparator<SpaceSeparatedArray<int, 3>> == ValueSeparator::Space);
    STATIC_CHECK(SerialisationSeparator<CommaSeparatedArray<int, 3>> == ValueSeparator::Comma);
    STATIC_CHECK_FALSE(SerialisationCoalescing<SpaceSeparatedPair<int>>);

    SpaceSeparatedArray<int, 3> array {1, 2, 3};
    CHECK(get<0>(array) == 1);
    CHECK(get<2>(array) == 3);
    CHECK(array == SpaceSeparatedArray<int, 3> {1, 2, 3});
    CHECK_FALSE(array == SpaceSeparatedArray<int, 3> {1, 2, 4});
    CHECK(get<1>(CommaSeparatedPair<int> {4, 5}) == 5);
  }
}
