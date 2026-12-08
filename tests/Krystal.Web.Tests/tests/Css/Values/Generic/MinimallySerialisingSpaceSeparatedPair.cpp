#include "Krystal.Web/Css/Values/Generic/MinimallySerialisingSpaceSeparatedPair.hpp"
#include "catch2/catch_test_macros.hpp"

namespace krys::web::css::tests
{
  TEST_CASE("MinimallySerialisingSpaceSeparatedPair", "[CSS][Generic]")
  {
    using Pair = MinimallySerialisingSpaceSeparatedPair<int>;
    STATIC_CHECK(SerialisationSeparator<Pair> == ValueSeparator::Space);
    STATIC_CHECK(SerialisationCoalescing<Pair>);

    Pair pair {1, 2};
    CHECK(pair.first() == 1);
    CHECK(pair.second() == 2);
    CHECK(get<1>(pair) == 2);
  }
}
