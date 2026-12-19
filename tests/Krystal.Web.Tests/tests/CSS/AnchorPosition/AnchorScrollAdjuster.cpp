#include "Krystal.Web/CSS/AnchorPosition/AnchorScrollAdjuster.hpp"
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
  TEST_CASE("Anchor scroll adjustment: scroll adjustment", "[Style][AnchorPosition]")
  {
    ResolverFixture fixture {u8R"html(<!DOCTYPE html><style>
      body { margin: 0; height: 2000px }
      #scroller { position: absolute; left: 0; top: 0; width: 300px; height: 200px; overflow: scroll }
      #content { height: 1000px }
      #anchor { position: absolute; left: 50px; top: 100px; width: 40px; height: 20px; anchor-name: --a }
      #target { position: absolute; position-anchor: --a; left: anchor(right); top: anchor(bottom);
                width: 20px; height: 10px }
      @position-try --below { bottom: auto; top: anchor(bottom) }
    </style><div id=scroller><div id=content><div id=anchor></div></div></div><div id=target></div>)html"};
    auto &scroller = fixture.ById(u8"scroller");
    auto &target = fixture.ById(u8"target");
    auto adjustment = [&]
    {
      auto *box = DynamicDowncast<RenderBox>(target.Renderer());
      REQUIRE(box);
      REQUIRE(box->Layer());
      return box->Layer()->AnchorScrollAdjustment();
    };
    auto &layoutContext = fixture.Frame->View()->LayoutContext();

    SECTION("The box is shifted by its anchor's scrolling, without a layout")
    {
      CHECK(FrameRectOf(target) == LayoutRect(90, 120, 20, 10));
      REQUIRE(adjustment());
      CHECK(*adjustment() == LayoutSize());
      auto *targetBox = DynamicDowncast<RenderBox>(target.Renderer());
      CHECK(layoutContext.AnchorScrollAdjusterFor(*targetBox));
      CHECK(targetBox->Layer()->IsTransformed());

      scroller.SetScrollTop(30);
      CHECK(*adjustment() == LayoutSize(0, -30));
      CHECK(targetBox->FrameRect() == LayoutRect(90, 120, 20, 10));
    }

    SECTION("Only the axes with anchor() are compensated")
    {
      SetStyle(target, u8"left: 10px");
      CHECK(FrameRectOf(target).X() == 10);
      SetStyle(scroller, u8"overflow: scroll; width: 100px");
      SetStyle(fixture.ById(u8"content"), u8"width: 1000px");
      (void)fixture.Document->UpdateLayout();
      scroller.ScrollTo(20, 30);
      REQUIRE(adjustment());
      CHECK(*adjustment() == LayoutSize(0, -30));
    }

    SECTION("A box without anchor() in a scrolled axis isn't adjusted")
    {
      SetStyle(target, u8"left: 10px; top: 10px");
      (void)FrameRectOf(target);
      CHECK_FALSE(adjustment());
      auto *targetBox = DynamicDowncast<RenderBox>(target.Renderer());
      CHECK_FALSE(layoutContext.AnchorScrollAdjusterFor(*targetBox));
    }

    SECTION("Scrolling past the fallback limits chooses another option")
    {
      SetStyle(target, u8"top: auto; bottom: anchor(top); height: 90px; position-try-fallbacks: --below");
      CHECK(FrameRectOf(target).Y() == 10);
      CHECK_FALSE(target.Renderer()->Style().UsedPositionOptionIndex());

      scroller.SetScrollTop(30);
      CHECK(FrameRectOf(target).Y() == 90);
      CHECK(target.Renderer()->Style().UsedPositionOptionIndex() == 0);
      REQUIRE(adjustment());
      CHECK(*adjustment() == LayoutSize());
    }

    SECTION("The adjuster goes with the box")
    {
      (void)FrameRectOf(target);
      CHECK(layoutContext.AnchorScrollAdjusters().size() == 1);
      REQUIRE_FALSE(target.Remove().HasException());
      (void)fixture.Document->UpdateLayout();
      CHECK(layoutContext.AnchorScrollAdjusters().empty());
    }
  }

  TEST_CASE("Anchor scroll adjustment: scroll adjustment of anchor-center in a vertical writing mode",
            "[Style][AnchorPosition]")
  {
    // The y axis is the inline axis, so justify-self's anchor-center compensates it.
    ResolverFixture fixture {u8R"html(<!DOCTYPE html><style>
      html { writing-mode: vertical-lr }
      body { margin: 0; width: 2000px }
      #scroller { position: absolute; left: 0; top: 0; width: 300px; height: 200px; overflow: scroll }
      #content { width: 10px; height: 1000px }
      #anchor { position: absolute; left: 50px; top: 100px; width: 40px; height: 20px; anchor-name: --a }
      #target { position: absolute; position-anchor: --a; justify-self: anchor-center; left: 0; width: 20px;
                height: 10px }
    </style><div id=scroller><div id=content><div id=anchor></div></div></div><div id=target></div>)html"};
    auto &target = fixture.ById(u8"target");

    CHECK(FrameRectOf(target) == LayoutRect(0, 105, 20, 10));
    fixture.ById(u8"scroller").SetScrollTop(30);
    auto *box = DynamicDowncast<RenderBox>(target.Renderer());
    REQUIRE(box);
    REQUIRE(box->Layer());
    REQUIRE(box->Layer()->AnchorScrollAdjustment());
    CHECK(*box->Layer()->AnchorScrollAdjustment() == LayoutSize(0, -30));
  }

  TEST_CASE("Anchor scroll adjustment: scroll adjustment of fixed boxes", "[Style][AnchorPosition]")
  {
    ResolverFixture fixture {u8R"html(<!DOCTYPE html><style>
      body { margin: 0; height: 2000px }
      #anchor { position: absolute; left: 50px; top: 100px; width: 40px; height: 20px; anchor-name: --a }
      #target { position: fixed; position-anchor: --a; left: anchor(right); top: anchor(bottom);
                width: 20px; height: 10px }
    </style><div id=anchor></div><div id=target></div>)html"};
    auto &target = fixture.ById(u8"target");
    CHECK(FrameRectOf(target) == LayoutRect(90, 120, 20, 10));

    auto *targetBox = DynamicDowncast<RenderBox>(target.Renderer());
    REQUIRE(targetBox);
    auto *adjuster = fixture.Frame->View()->LayoutContext().AnchorScrollAdjusterFor(*targetBox);
    REQUIRE(adjuster);
    CHECK(adjuster->HasViewportSnapshot());

    fixture.Frame->View()->SetScrollPosition({0, 40});
    REQUIRE(targetBox->Layer()->AnchorScrollAdjustment());
    CHECK(*targetBox->Layer()->AnchorScrollAdjustment() == LayoutSize(0, -40));
  }
}
