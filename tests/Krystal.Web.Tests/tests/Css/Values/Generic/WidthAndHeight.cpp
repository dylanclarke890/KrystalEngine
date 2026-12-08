#include "Krystal.Web/Css/Values/Generic/WidthAndHeight.hpp"
#include "catch2/catch_test_macros.hpp"

namespace krys::web::css::tests
{
  TEST_CASE("WidthAndHeight", "[CSS][Generic]")
  {
    STATIC_CHECK(TupleLike<WidthAndHeight<int>>);
    STATIC_CHECK(std::tuple_size_v<WidthAndHeight<int>> == 2);

    WidthAndHeight<int> value {1, 2};
    CHECK(value.Width() == 1);
    CHECK(value.Height() == 2);
    CHECK(get<1>(value) == 2);
    CHECK(value == WidthAndHeight<int> {1, 2});
  }
}
