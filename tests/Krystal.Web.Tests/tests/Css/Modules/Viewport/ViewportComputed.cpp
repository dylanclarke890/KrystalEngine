#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Style/BuilderTestUtils.hpp"
#include "Krystal.Web/Css/Modules/Viewport/Computed/Zoom.hpp"

namespace krys::web::style::tests
{
  using namespace css::literals;

  TEST_CASE("Style Zoom", "[Style][Values][Viewport]")
  {
    CHECK(css::computed::Zoom {1.5f} == 1.5f);
    CHECK(css::computed::Zoom {0.f}.IsZero());
    CHECK(css::computed::Zoom {50_css_percentage} == 0.5f);
  }
}
