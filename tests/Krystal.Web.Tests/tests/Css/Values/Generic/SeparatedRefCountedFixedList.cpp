#include "Krystal.Web/Css/Values/Generic/SeparatedRefCountedFixedList.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include <algorithm>

namespace krys::web::css::tests
{
  TEST_CASE("SeparatedRefCountedFixedList", "[CSS][Generic]")
  {
    using SharedList = CommaSeparatedRefCountedFixedList<int>;
    STATIC_CHECK(SerialisationSeparator<SharedList> == ValueSeparator::Comma);
    STATIC_CHECK(SerialisationSeparator<SpaceSeparatedRefCountedFixedList<int>> == ValueSeparator::Space);

    SharedList list {1, 2, 3};
    CHECK(list.front() == 1);
    CHECK(list.back() == 3);
    CHECK(std::ranges::equal(list, List<int> {1, 2, 3}));
    CHECK(list == SharedList {1, 2, 3});

    SharedList copy = list;
    CHECK(&copy[0] == &list[0]);
  }
}
