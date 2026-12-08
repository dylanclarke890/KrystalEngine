#include "Krystal.Web/Css/Values/Generic/SpaceSeparatedPoint.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Core/Concepts.hpp"

namespace krys::web::css::tests
{
  TEST_CASE("SpaceSeparatedPoint", "[CSS][Generic]")
  {
    STATIC_CHECK(TreatAsTupleLike<SpaceSeparatedPoint<int>>);
    STATIC_CHECK(std::tuple_size_v<SpaceSeparatedPoint<int>> == 2);
    STATIC_CHECK(SerialisationSeparator<SpaceSeparatedPoint<int>> == ValueSeparator::Space);
    STATIC_CHECK_FALSE(SerialisationCoalescing<SpaceSeparatedPoint<int>>);
    STATIC_CHECK_FALSE(ConstructibleFrom<SpaceSeparatedPoint<int>, int>);

    SpaceSeparatedPoint<int> point {1, 2};
    CHECK(point.x() == 1);
    CHECK(point.y() == 2);
    CHECK(get<1>(point) == 2);
  }

  TEST_CASE("MinimallySerialisingSpaceSeparatedPoint", "[CSS][Generic]")
  {
    using Minimal = MinimallySerialisingSpaceSeparatedPoint<int>;
    STATIC_CHECK(std::tuple_size_v<Minimal> == 2);
    STATIC_CHECK(SerialisationSeparator<Minimal> == ValueSeparator::Space);
    STATIC_CHECK(SerialisationCoalescing<Minimal>);

    Minimal both {5};
    CHECK(both.x() == 5);
    CHECK(both.y() == 5);
    CHECK(both == Minimal {5, 5});
  }
}
