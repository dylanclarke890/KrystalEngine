#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/BuilderTestUtils.hpp"
#include "Krystal.Web.Tests/Css/ResolverTestUtils.hpp"
#include "Krystal.Web.Tests/Rendering/RenderTestUtils.hpp"
#include "Krystal.Web/Css/Viewport/Computed/Zoom.hpp"

namespace krys::web::css::tests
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

  TEST_CASE("Zoom: computed lengths are without the zoom, and used ones have it", "[Style][Values][Viewport]")
  {
    ResolverFixture fixture {
      u8"<!DOCTYPE html><body style='margin: 0'>"
      u8"<div id=a style='zoom: 2; width: 10px; padding-left: 5px; font-size: 10px'>"
      u8"<div id=b style='width: 2em'></div><div id=c style='width: 50%'></div></div>"};
    auto &a = web::tests::LaidOutBoxOf(fixture, u8"a");
    CHECK(a.Style().Width().TryFixed()->UnresolvedValue() == 10);
    CHECK(a.Width() == 30_lu);

    // An em is the computed font size, which is without the zoom too.
    auto &b = web::tests::BoxOf(fixture, u8"b");
    CHECK(b.Style().GetFontDescription().UnzoomedComputedSize() == 10);
    CHECK(b.Style().GetFontDescription().ComputedSize == 20);
    CHECK(b.Style().Width().TryFixed()->UnresolvedValue() == 20);
    CHECK(b.Width() == 40_lu);

    // A percentage is of the containing block's used size, which has the zoom already.
    CHECK(web::tests::BoxOf(fixture, u8"c").Width() == 10_lu);
  }

  TEST_CASE("Zoom: an inherited length is used at the inheriting element's zoom", "[Style][Values][Viewport]")
  {
    ResolverFixture fixture {u8"<!DOCTYPE html><body style='margin: 0'>"
                             u8"<div id=a style='line-height: 20px'><div id=b style='zoom: 2'></div></div>"};
    auto &a = web::tests::LaidOutBoxOf(fixture, u8"a");
    auto &b = web::tests::BoxOf(fixture, u8"b");
    CHECK(a.Style().ComputedLineHeight() == 20);
    CHECK(b.Style().LineHeight().TryFixed()->UnresolvedValue() == 20);
    CHECK(b.Style().ComputedLineHeight() == 40);
  }
}
