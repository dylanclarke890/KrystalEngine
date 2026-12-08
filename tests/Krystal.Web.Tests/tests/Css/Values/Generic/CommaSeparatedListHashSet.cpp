#include "Krystal.Web/Css/Values/Generic/CommaSeparatedListHashSet.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include <algorithm>
#include <ranges>

namespace krys::web::css::tests
{
  TEST_CASE("CommaSeparatedListHashSet", "[CSS][Generic]")
  {
    STATIC_CHECK(SerialisationSeparator<CommaSeparatedListHashSet<int>> == ValueSeparator::Comma);

    CommaSeparatedListHashSet<int> set {3, 1, 3, 2};
    CHECK(set.size() == 3);
    CHECK(set.contains(1));
    CHECK_FALSE(set.contains(4));
    CHECK(std::ranges::equal(set, List<int> {3, 1, 2}));
    CHECK(CommaSeparatedListHashSet<int> {}.empty());

    CommaSeparatedListHashSet<int> fromRange(std::from_range, List<int> {1, 2, 1});
    CHECK(std::ranges::equal(fromRange, List<int> {1, 2}));
  }
}
