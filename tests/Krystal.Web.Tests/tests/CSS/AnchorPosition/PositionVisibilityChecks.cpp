#include "Krystal.Web/CSS/AnchorPosition/PositionVisibilityChecks.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/CSS/AnchorPositionTestUtils.hpp"
#include "Krystal.Web.Tests/CSS/ResolverTestUtils.hpp"
#include "Krystal.Web.Tests/CSS/ValueTestUtils.hpp"
#include "Krystal.Web/CSS/Resolution/Styleable.hpp"
#include "Krystal.Web/CSS/Resolution/TreeScopeStyle.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/PseudoElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLElement.hpp"
#include "Krystal.Web/Page/Frame.hpp"
#include "Krystal.Web/Page/FrameView.hpp"
#include "Krystal.Web/Page/FrameViewLayoutContext.hpp"
#include "Krystal.Web/Rendering/Layers/RenderLayer.hpp"
#include "Krystal.Web/Rendering/RenderBox.hpp"
#include "Krystal.Web/Rendering/RenderView.hpp"

namespace krys::web::css::tests
{
  TEST_CASE("Position visibility: position-visibility", "[Style][AnchorPosition]")
  {
    ResolverFixture fixture {u8R"html(<!DOCTYPE html><style>
      body { margin: 0 }
      #anchor { position: absolute; left: 100px; top: 50px; width: 40px; height: 20px; anchor-name: --a }
      #target { position: absolute; position-anchor: --a; left: anchor(right); top: anchor(top);
                width: 20px; height: 10px }
    </style><div id=anchor></div><div id=target></div>)html"};
    auto &anchor = fixture.ById(u8"anchor");
    auto &target = fixture.ById(u8"target");
    auto isHidden = [&]
    {
      (void)fixture.Document->UpdateLayout();
      REQUIRE(target.Renderer());
      return target.Renderer()->Style().IsForceHidden();
    };

    SECTION("anchors-visible, the initial value, hides the box with its anchor")
    {
      CHECK_FALSE(isHidden());
      SetStyle(anchor, u8"visibility: hidden");
      CHECK(isHidden());
      SetStyle(target, u8"position-visibility: always");
      CHECK_FALSE(isHidden());
    }

    SECTION("no-overflow hides an overflowing box")
    {
      SetStyle(target, u8"position-visibility: no-overflow; width: 900px");
      CHECK(isHidden());
      SetStyle(target, u8"position-visibility: no-overflow");
      CHECK_FALSE(isHidden());
    }
  }
}
