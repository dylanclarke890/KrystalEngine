#include "Krystal.Web/CSS/Values/Generic/ListOrNone.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"
#include <algorithm>

namespace krys::web::css::tests
{
  struct ListOrNoneTestDerived : ListOrNone<SmallList<int, 0>>
  {
    using ListOrNone::ListOrNone;
  };

  TEST_CASE("ListOrNone", "[CSS][Generic]")
  {
    using Type = ListOrNone<SpaceSeparated<SmallList<int, 0>>>;
    STATIC_CHECK(VariantLike<Type>);
    STATIC_CHECK(VariantLike<ListOrNoneTestDerived>);
    auto sizeOrNone = [](const Type &value)
    {
      return value.SwitchOn([](keywords::None) { return -1; },
                            [](const SpaceSeparated<SmallList<int, 0>> &list)
                            { return static_cast<int>(list.size()); });
    };

    Type none {keywords::None {}};
    CHECK(none.IsNone());
    CHECK_FALSE(none.IsList());
    CHECK(none.size() == 0);
    CHECK(sizeOrNone(none) == -1);

    Type list {SpaceSeparated<SmallList<int, 0>> {1, 2}};
    CHECK(list.IsList());
    CHECK(list.size() == 2);
    CHECK(list[0] == 1);
    CHECK(list.front() == 1);
    CHECK(list.back() == 2);
    CHECK(std::ranges::equal(list, List<int> {1, 2}));
    CHECK(sizeOrNone(list) == 2);
  }
}
