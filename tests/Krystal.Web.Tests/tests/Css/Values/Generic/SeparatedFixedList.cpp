#include "Krystal.Web/Css/Values/Generic/SeparatedFixedList.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include <algorithm>
#include <ranges>

namespace krys::web::css::tests
{
  TEST_CASE("SeparatedFixedList", "[CSS][Generic]")
  {
    STATIC_CHECK(SerialisationSeparator<SpaceSeparatedFixedList<int>> == ValueSeparator::Space);
    STATIC_CHECK(SerialisationSeparator<CommaSeparatedFixedList<int>> == ValueSeparator::Comma);

    SpaceSeparatedFixedList<int> list {1, 2, 3};
    CHECK(list.size() == 3);
    CHECK_FALSE(list.empty());
    CHECK(list.front() == 1);
    CHECK(list.back() == 3);
    CHECK(list[1] == 2);
    CHECK(std::ranges::equal(list, List<int> {1, 2, 3}));

    CommaSeparatedFixedList<int> fromRange(
      std::from_range, List<int> {1, 2} | std::views::transform([](int x) { return x * 10; }));
    CHECK(std::ranges::equal(fromRange, List<int> {10, 20}));
  }
}
