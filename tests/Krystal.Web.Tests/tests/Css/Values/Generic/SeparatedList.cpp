#include "Krystal.Web/Css/Values/Generic/SeparatedList.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include <algorithm>
#include <ranges>

namespace krys::web::css::tests
{
  TEST_CASE("SeparatedList", "[CSS][Generic]")
  {
    STATIC_CHECK(TreatAsRangeLike<SpaceSeparatedList<int>>);
    STATIC_CHECK(SerialisationSeparatorString<SpaceSeparatedList<int>> == u8" ");
    STATIC_CHECK(SerialisationSeparatorString<CommaSeparatedList<int>> == u8", ");

    SpaceSeparatedList<int> list {1, 2, 3};
    CHECK(list.size() == 3);
    CHECK_FALSE(list.empty());
    CHECK(list[1] == 2);
    CHECK(std::ranges::equal(list, List<int> {1, 2, 3}));
    CHECK(List<int>(list.rbegin(), list.rend()) == List<int> {3, 2, 1});
    CHECK(list == SpaceSeparatedList<int> {1, 2, 3});
    CHECK(SpaceSeparatedList<int> {}.empty());

    CommaSeparatedList<int> fromRange(std::from_range,
                                      List<int> {4, 5} | std::views::transform([](int x) { return x + 1; }));
    CHECK(std::ranges::equal(fromRange, List<int> {5, 6}));
  }
}
