#include "Krystal.Web/CSS/AnchorPosition/AnchorResolution.hpp"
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
  TEST_CASE("Anchor resolution: acceptable anchors and anchor-scope", "[Style][AnchorPosition]")
  {
    SECTION("The last acceptable anchor with the name wins; one laid out after the target isn't acceptable")
    {
      ResolverFixture fixture {u8R"html(<!DOCTYPE html><style>
        body { margin: 0 }
        .anchor { position: absolute; width: 10px; height: 10px; anchor-name: --a }
        #target { position: absolute; left: anchor(--a left, 1px); top: 0; width: 5px; height: 5px }
      </style><div class=anchor style="left: 20px"></div><div class=anchor style="left: 40px"></div>
      <div id=target></div><div class=anchor style="left: 60px"></div>)html"};
      CHECK(FrameRectOf(fixture.ById(u8"target")).X() == 40);
    }

    SECTION("An in-flow anchor after the target is acceptable")
    {
      ResolverFixture fixture {u8R"html(<!DOCTYPE html><style>
        body { margin: 0 }
        #target { position: absolute; left: anchor(--a right); top: 0; width: 5px; height: 5px }
        #anchor { margin-left: 30px; width: 10px; height: 10px; anchor-name: --a }
      </style><div id=target></div><div id=anchor></div>)html"};
      CHECK(FrameRectOf(fixture.ById(u8"target")).X() == 40);
    }

    SECTION("An anchor-positioned box can be an anchor itself")
    {
      ResolverFixture fixture {u8R"html(<!DOCTYPE html><style>
        body { margin: 0 }
        div { position: absolute; top: 0; width: 10px; height: 10px }
        #a { left: 10px; anchor-name: --a }
        #b { position-anchor: --a; left: anchor(right); anchor-name: --b }
        #c { left: anchor(--b right) }
      </style><div id=a></div><div id=b></div><div id=c></div>)html"};
      CHECK(FrameRectOf(fixture.ById(u8"b")).X() == 20);
      CHECK(FrameRectOf(fixture.ById(u8"c")).X() == 30);
    }

    SECTION("A pseudo-element's implicit anchor is its originating element")
    {
      ResolverFixture fixture {u8R"html(<!DOCTYPE html><style>
        body { margin: 0 }
        #host { width: 50px; height: 20px }
        #host::before { content: ''; position: absolute; left: anchor(right); top: anchor(bottom); width: 5px;
                        height: 5px }
      </style><div id=host></div>)html"};
      auto &host = fixture.ById(u8"host");
      (void)FrameRectOf(host);
      auto *before = host.BeforePseudoElement();
      REQUIRE(before);
      CHECK(FrameRectOf(*before).Location() == LayoutPoint(50, 20));
    }

    SECTION("anchor-scope limits a name to a subtree")
    {
      ResolverFixture fixture {u8R"html(<!DOCTYPE html><style>
        body { margin: 0 }
        .scope { anchor-scope: --a }
        .anchor { position: absolute; top: 0; width: 10px; height: 10px; anchor-name: --a }
        .target { position: absolute; left: anchor(--a left, 1px); top: 20px; width: 5px; height: 5px }
      </style><div class=scope><div class=anchor style="left: 20px"></div><div id=first class=target></div></div>
      <div class=scope><div class=anchor style="left: 50px"></div><div id=second class=target></div></div>
      <div id=outside class=target></div>)html"};
      CHECK(FrameRectOf(fixture.ById(u8"first")).X() == 20);
      CHECK(FrameRectOf(fixture.ById(u8"second")).X() == 50);
      CHECK(FrameRectOf(fixture.ById(u8"outside")).X() == 1);
    }
  }
}
