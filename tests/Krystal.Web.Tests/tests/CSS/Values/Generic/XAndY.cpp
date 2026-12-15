#include "Krystal.Web/CSS/Values/Generic/XAndY.hpp"
#include "catch2/catch_test_macros.hpp"

namespace krys::web::css::tests
{
  TEST_CASE("XAndY", "[CSS][Generic]")
  {
    STATIC_CHECK(TupleLike<XAndY<int>>);
    STATIC_CHECK(PartCount<XAndY<int>> == 2);

    XAndY<int> value {1, 2};
    CHECK(value.x() == 1);
    CHECK(value.y() == 2);
    CHECK(GetPart<1>(value) == 2);
    CHECK(value == XAndY<int> {1, 2});
  }
}
