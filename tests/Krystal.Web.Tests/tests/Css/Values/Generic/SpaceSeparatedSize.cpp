#include "Krystal.Web/Css/Values/Generic/SpaceSeparatedSize.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Core/Concepts.hpp"

namespace krys::web::css::tests
{
  TEST_CASE("SpaceSeparatedSize", "[CSS][Generic]")
  {
    STATIC_CHECK(TreatAsTupleLike<SpaceSeparatedSize<int>>);
    STATIC_CHECK(std::tuple_size_v<SpaceSeparatedSize<int>> == 2);
    STATIC_CHECK(SerialisationSeparator<SpaceSeparatedSize<int>> == ValueSeparator::Space);
    STATIC_CHECK_FALSE(SerialisationCoalescing<SpaceSeparatedSize<int>>);
    STATIC_CHECK_FALSE(ConstructibleFrom<SpaceSeparatedSize<int>, int>);

    SpaceSeparatedSize<int> size {1, 2};
    CHECK(size.Width() == 1);
    CHECK(size.Height() == 2);
    CHECK(get<1>(size) == 2);
  }

  TEST_CASE("MinimallySerialisingSpaceSeparatedSize", "[CSS][Generic]")
  {
    using Minimal = MinimallySerialisingSpaceSeparatedSize<int>;
    STATIC_CHECK(std::tuple_size_v<Minimal> == 2);
    STATIC_CHECK(SerialisationSeparator<Minimal> == ValueSeparator::Space);
    STATIC_CHECK(SerialisationCoalescing<Minimal>);

    Minimal both {5};
    CHECK(both.Width() == 5);
    CHECK(both.Height() == 5);
    CHECK(both == Minimal {5, 5});
  }
}
