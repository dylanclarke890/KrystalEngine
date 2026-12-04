#include "Krystal.Web/Graphics/TextRuns/TabSize.hpp"
#include "catch2/catch_test_macros.hpp"

namespace krys::web::tests
{
  TEST_CASE("TabSize: tab stops a number of spaces or pixels apart", "[Graphics][TabSize]")
  {
    CHECK(TabSize::Spaces(4).WidthInPixels(10) == 40);
    CHECK(TabSize::Pixels(30).WidthInPixels(10) == 30);
    CHECK(TabSize::Spaces(4) != TabSize::Pixels(4));
  }
}
