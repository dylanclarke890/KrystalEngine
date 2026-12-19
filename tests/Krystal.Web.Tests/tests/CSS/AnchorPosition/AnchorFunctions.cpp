#include "Krystal.Web/CSS/AnchorPosition/AnchorFunctions.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/CSS/AnchorPositionTestUtils.hpp"
#include "Krystal.Web.Tests/CSS/ResolverTestUtils.hpp"
#include "Krystal.Web.Tests/CSS/ValueTestUtils.hpp"
#include "Krystal.Web/CSS/AnchorPosition/AnchorResolution.hpp"
#include "Krystal.Web/CSS/AnchorPosition/DefaultAnchor.hpp"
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
  TEST_CASE("Anchor functions: anchor() and anchor-size()", "[Style][AnchorPosition]")
  {
    ResolverFixture fixture {u8R"html(<!DOCTYPE html><style>
      body { margin: 0 }
      #anchor { position: absolute; left: 100px; top: 50px; width: 40px; height: 20px; anchor-name: --a }
      #target { position: absolute; position-anchor: --a; height: 10px }
    </style><div id=anchor></div><div id=target></div>)html"};
    auto &anchor = fixture.ById(u8"anchor");
    auto &target = fixture.ById(u8"target");

    SECTION("Sides of the default anchor, and its size")
    {
      SetStyle(target, u8"left: anchor(right); top: anchor(bottom); width: anchor-size(width)");
      CHECK(FrameRectOf(target) == LayoutRect(140, 70, 40, 10));

      auto *anchorBox = DynamicDowncast<RenderBox>(anchor.Renderer());
      auto *targetBox = DynamicDowncast<RenderBox>(target.Renderer());
      REQUIRE(anchorBox);
      REQUIRE(targetBox);
      CHECK(css::DefaultAnchorForBox(*targetBox) == anchorBox);
      CHECK(targetBox->Style().UsesAnchorFunctions());
      CHECK(css::IsAnchor(anchorBox->Style()));
      CHECK(fixture.Document->GetRenderView()->Anchors().contains(anchorBox));
    }

    SECTION("A named anchor, the opposite insets, logical sides, centers and percentages")
    {
      SetStyle(target, u8"right: anchor(--a left); bottom: anchor(--a top); width: anchor-size(--a height)");
      CHECK(FrameRectOf(target) == LayoutRect(80, 40, 20, 10));

      SetStyle(target, u8"inset-inline-start: anchor(end); inset-block-start: anchor(center); width: 5px");
      CHECK(FrameRectOf(target) == LayoutRect(140, 60, 5, 10));

      SetStyle(target, u8"left: anchor(25%); top: anchor(start); width: anchor-size(self-inline)");
      CHECK(FrameRectOf(target) == LayoutRect(110, 50, 40, 10));
    }

    SECTION("The target follows its anchor")
    {
      SetStyle(target, u8"left: anchor(right); top: anchor(bottom); width: 5px");
      CHECK(FrameRectOf(target).Location() == LayoutPoint(140, 70));
      SetStyle(anchor, u8"left: 300px; width: 10px");
      CHECK(FrameRectOf(target).Location() == LayoutPoint(310, 70));
    }

    SECTION("Without an anchor, the fallback is used, or the property is invalid")
    {
      SetStyle(target, u8"left: anchor(--missing right, 7px); top: anchor(--missing top); "
                       u8"width: anchor-size(--missing width, 3px)");
      CHECK(FrameRectOf(target) == LayoutRect(7, 0, 3, 10));
    }

    SECTION("A physical side in the other axis is invalid")
    {
      SetStyle(target, u8"left: anchor(top, 9px); top: anchor(left, 4px); width: 5px");
      CHECK(FrameRectOf(target) == LayoutRect(9, 4, 5, 10));
    }

    SECTION("anchor() only works on absolutely positioned boxes")
    {
      SetStyle(target, u8"position: relative; left: anchor(right, 6px); width: 5px");
      (void)FrameRectOf(target);
      CHECK(Downcast<RenderBox>(*target.Renderer()).OffsetLeft() == 6);
    }
  }
}
