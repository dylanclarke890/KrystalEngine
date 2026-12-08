#include "Krystal.Web/Css/Values/Generic/SeparatedRectEdges.hpp"
#include "catch2/catch_test_macros.hpp"

namespace krys::web::css::tests
{
  TEST_CASE("SeparatedRectEdges", "[CSS][Generic]")
  {
    STATIC_CHECK(std::tuple_size_v<SpaceSeparatedRectEdges<int>> == 4);
    STATIC_CHECK(SerialisationSeparator<SpaceSeparatedRectEdges<int>> == ValueSeparator::Space);
    STATIC_CHECK(SerialisationSeparator<CommaSeparatedRectEdges<int>> == ValueSeparator::Comma);
    STATIC_CHECK_FALSE(SerialisationCoalescing<SpaceSeparatedRectEdges<int>>);
    STATIC_CHECK(SerialisationCoalescing<MinimallySerialisingSpaceSeparatedRectEdges<int>>);

    SpaceSeparatedRectEdges<int> edges {1, 2, 3, 4};
    CHECK(get<0>(edges) == 1);
    CHECK(get<1>(edges) == 2);
    CHECK(get<2>(edges) == 3);
    CHECK(get<3>(edges) == 4);
    CHECK(edges == SpaceSeparatedRectEdges<int> {1, 2, 3, 4});

    CommaSeparatedRectEdges<int> all {9};
    CHECK(get<0>(all) == 9);
    CHECK(get<3>(all) == 9);
  }
}
