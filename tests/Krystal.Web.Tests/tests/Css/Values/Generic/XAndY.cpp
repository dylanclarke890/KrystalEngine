#include "Krystal.Web/Css/Values/Generic/XAndY.hpp"
#include "catch2/catch_test_macros.hpp"

namespace krys::web::css::tests
{
  TEST_CASE("XAndY", "[CSS][Generic]")
  {
    STATIC_CHECK(TupleLike<XAndY<int>>);
    STATIC_CHECK(std::tuple_size_v<XAndY<int>> == 2);

    XAndY<int> value {1, 2};
    CHECK(value.x() == 1);
    CHECK(value.y() == 2);
    CHECK(get<1>(value) == 2);
    CHECK(value == XAndY<int> {1, 2});
  }
}
