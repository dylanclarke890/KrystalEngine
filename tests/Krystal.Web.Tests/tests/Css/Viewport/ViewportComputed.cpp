#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/BuilderTestUtils.hpp"
#include "Krystal.Web.Tests/Css/ResolverTestUtils.hpp"
#include "Krystal.Web.Tests/Rendering/RenderTestUtils.hpp"
#include "Krystal.Web/Css/Viewport/Computed/Zoom.hpp"

namespace krys::web::style::tests
{
  using namespace css::literals;

  TEST_CASE("Style Zoom", "[Style][Values][Viewport]")
  {
    CHECK(css::computed::Zoom {1.5f} == 1.5f);
    CHECK(css::computed::Zoom {0.f}.IsZero());
    CHECK(css::computed::Zoom {50_css_percentage} == 0.5f);
  }

  TEST_CASE("Zoom: only the lengths in calc() are zoomed", "[Style][Values][Viewport]")
  {
    ResolverFixture fixture {u8"<!DOCTYPE html><body style='margin: 0'>"
                             u8"<div id=a style='zoom: 2; width: calc(2 * min(50%, 10px))'></div>"};
    CHECK(web::tests::LaidOutBoxOf(fixture, u8"a").Width() == 40_lu);
  }
}
