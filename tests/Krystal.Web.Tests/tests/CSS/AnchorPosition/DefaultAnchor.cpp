#include "Krystal.Web/CSS/AnchorPosition/DefaultAnchor.hpp"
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
  TEST_CASE("Default anchor: position-area, anchor-center and implicit anchors", "[Style][AnchorPosition]")
  {
    ResolverFixture fixture {u8R"html(<!DOCTYPE html><style>
      body { margin: 0 }
      #anchor { position: absolute; left: 100px; top: 50px; width: 40px; height: 20px; anchor-name: --a }
      #target { position: absolute; position-anchor: --a; width: 10px; height: 10px }
      #invoker { margin-left: 200px; width: 60px; height: 30px }
      [popover] { margin: 0; padding: 0; border: 0; inset: auto; width: 10px; height: 10px }
    </style><div id=anchor></div><div id=target></div><div id=invoker></div><div id=menu popover></div>)html"};
    auto &target = fixture.ById(u8"target");

    SECTION("position-area places the box in a region of the anchor's grid")
    {
      SetStyle(target, u8"position-area: bottom right");
      CHECK(FrameRectOf(target).Location() == LayoutPoint(140, 70));
      SetStyle(target, u8"position-area: top left");
      CHECK(FrameRectOf(target).Location() == LayoutPoint(90, 40));
      // Spanning the anchor's column centres the box over it.
      SetStyle(target, u8"position-area: bottom");
      CHECK(FrameRectOf(target).Location() == LayoutPoint(115, 70));
    }

    SECTION("anchor-center centres the box on its anchor")
    {
      SetStyle(target, u8"justify-self: anchor-center; top: 0");
      CHECK(FrameRectOf(target).X() == 115);
    }

    SECTION("A popover's invoker is its implicit anchor")
    {
      auto &menu = Downcast<HTMLElement>(fixture.ById(u8"menu"));
      auto &invoker = Downcast<HTMLElement>(fixture.ById(u8"invoker"));
      SetStyle(menu, u8"left: anchor(left); top: anchor(bottom)");
      REQUIRE_FALSE(menu.ShowPopover({.Source = ShareRefPtr(&invoker)}).HasException());
      CHECK(FrameRectOf(menu).Location() == LayoutPoint(200, 30));

      auto *invokerBox = DynamicDowncast<RenderBox>(invoker.Renderer());
      REQUIRE(invokerBox);
      CHECK(css::IsImplicitAnchor(invokerBox->Style()));

      // Without an invoker, there's no implicit anchor, so anchor() is invalid.
      REQUIRE_FALSE(menu.HidePopover().HasException());
      SetStyle(menu, u8"left: anchor(left, 3px); top: anchor(bottom, 4px)");
      REQUIRE_FALSE(menu.ShowPopover().HasException());
      CHECK(FrameRectOf(menu).Location() == LayoutPoint(3, 4));
    }
  }
}
