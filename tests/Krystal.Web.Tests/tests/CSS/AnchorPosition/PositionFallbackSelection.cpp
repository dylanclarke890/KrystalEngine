#include "Krystal.Web/CSS/AnchorPosition/PositionFallbackSelection.hpp"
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
  TEST_CASE("Position fallback selection: position options", "[Style][AnchorPosition]")
  {
    ResolverFixture fixture {u8R"html(<!DOCTYPE html><style>
      body { margin: 0 }
      #anchor { position: absolute; left: 700px; top: 50px; width: 40px; height: 20px; anchor-name: --a }
      #target { position: absolute; position-anchor: --a; left: anchor(right); top: anchor(top);
                width: 200px; height: 10px }
      @position-try --left { left: auto; right: anchor(left) }
      @position-try --below { left: anchor(left); top: anchor(bottom) }
      #host.on::before { content: ''; position: absolute; position-anchor: --a; left: anchor(right); top: 0;
                         width: 200px; height: 5px; position-try-fallbacks: --left }
    </style><div id=anchor></div><div id=target></div><div id=host></div>)html"};
    auto &anchor = fixture.ById(u8"anchor");
    auto &target = fixture.ById(u8"target");
    auto usedIndex = [&]
    {
      return target.Renderer()->Style().UsedPositionOptionIndex();
    };

    SECTION("The first option that doesn't overflow is used")
    {
      SetStyle(target, u8"position-try-fallbacks: --below, --left");
      CHECK(FrameRectOf(target) == LayoutRect(500, 50, 200, 10));
      CHECK(usedIndex() == 1);

      auto *targetBox = DynamicDowncast<RenderBox>(target.Renderer());
      REQUIRE(targetBox);
      CHECK(fixture.Document->GetRenderView()->PositionTryBoxes().contains(targetBox));
    }

    SECTION("The original style is used while it fits, or when no option does")
    {
      SetStyle(target, u8"position-try-fallbacks: --left");
      SetStyle(anchor, u8"left: 100px");
      CHECK(FrameRectOf(target).X() == 140);
      CHECK_FALSE(usedIndex());

      SetStyle(target, u8"position-try-fallbacks: --left; width: 900px");
      CHECK(FrameRectOf(target).X() == 140);
      CHECK_FALSE(usedIndex());
    }

    SECTION("Try tactics flip the original style")
    {
      SetStyle(target, u8"position-try-fallbacks: flip-inline");
      CHECK(FrameRectOf(target).X() == 500);
      CHECK(usedIndex() == 0);
    }

    SECTION("position-try-order sorts the options by their inset-modified containing block")
    {
      SetStyle(anchor, u8"left: 300px");
      SetStyle(target, u8"left: 750px; width: 100px; position-try-fallbacks: --left, --below");
      CHECK(FrameRectOf(target).X() == 200);
      SetStyle(target, u8"left: 750px; width: 100px; position-try-fallbacks: --left, --below; "
                       u8"position-try-order: most-width");
      CHECK(FrameRectOf(target).Location() == LayoutPoint(300, 70));
    }

    SECTION("The last successful option is tried first, until the fallbacks change")
    {
      SetStyle(target, u8"position-try-fallbacks: --left");
      CHECK(FrameRectOf(target).X() == 500);
      fixture.Document->UpdateResizeObservations(*fixture.Document->Frame());
      CHECK(fixture.Document->TreeScopeStyle().AnchorPositioning().LastSuccessfulPositionOptionIndexFor(
              Styleable {target, null})
            == 0);

      // Both styles fit now, but the last successful option stays.
      SetStyle(anchor, u8"left: 400px");
      CHECK(FrameRectOf(target).X() == 200);

      SetStyle(target, u8"position-try-fallbacks: --left, --below");
      CHECK(FrameRectOf(target).X() == 440);
      CHECK_FALSE(fixture.Document->TreeScopeStyle().AnchorPositioning().LastSuccessfulPositionOptionIndexFor(
        Styleable {target, null}));
    }

    SECTION("A pseudo-element's position options")
    {
      auto &host = fixture.ById(u8"host");
      REQUIRE_FALSE(host.SetAttribute(u8"class", u8"on").HasException());
      (void)fixture.Document->UpdateLayout();
      auto *before = host.BeforePseudoElement();
      REQUIRE(before);
      auto *beforeBox = DynamicDowncast<RenderBox>(before->Renderer());
      REQUIRE(beforeBox);
      CHECK(beforeBox->Style().UsedPositionOptionIndex() == 0);
    }
  }
}
