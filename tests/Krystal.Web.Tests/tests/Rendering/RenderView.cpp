#include "Krystal.Web/Rendering/RenderView.hpp"
#include "catch2/catch_test_macros.hpp"
#include "catch2/generators/catch_generators.hpp"
#include "Krystal.Web.Tests/CSS/ResolverTestUtils.hpp"

namespace krys::web::tests
{
  using css::tests::ResolverFixture;

  TEST_CASE("RenderView: a new view's preferred widths need computing", "[Rendering][RenderView]")
  {
    // With nothing rendered under it, nothing else marks the view.
    ResolverFixture fixture {u8"<html style=display:none>"};
    fixture.Document->UpdateStyleIfNeeded();
    auto *view = fixture.Document->GetRenderView();
    REQUIRE(view);
    REQUIRE_FALSE(view->FirstChild());
    CHECK(view->NeedsPreferredLogicalWidthsUpdate());
  }

  TEST_CASE("RenderView: a view whose root element isn't in flow can be destroyed", "[Rendering][RenderView]")
  {
    // It has a line layout then, which uses the layout state it owns.
    const auto *style = GENERATE(u8"float: left", u8"position: absolute; top: 5px", u8"position: fixed");
    ResolverFixture fixture {utf8_string(u8"<!DOCTYPE html><style>html { ") + style + u8" }</style>x"};
    (void)fixture.Document->UpdateLayout();
    REQUIRE(fixture.Document->GetRenderView()->FirstChild());
  }
}
