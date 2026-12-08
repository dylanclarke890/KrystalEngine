#include "Krystal.Web/Css/Values/Generic/SharedFixedList.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include <algorithm>

namespace krys::web::css::tests
{
  TEST_CASE("SharedFixedList", "[CSS][Generic]")
  {
    using SharedList = CommaSeparated<SharedFixedList<int>>;
    STATIC_CHECK(RangeLike<SharedList>);

    SharedList list {1, 2, 3};
    CHECK(list.front() == 1);
    CHECK(list.back() == 3);
    CHECK(std::ranges::equal(list, List<int> {1, 2, 3}));
    CHECK(list == SharedList {1, 2, 3});

    SharedList copy = list;
    CHECK(&copy[0] == &list[0]);
  }
}
