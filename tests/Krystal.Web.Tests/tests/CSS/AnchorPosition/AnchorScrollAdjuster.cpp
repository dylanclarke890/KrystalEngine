#include "Krystal.Web/CSS/AnchorPosition/AnchorScrollAdjuster.hpp"
#include "catch2/catch_test_macros.hpp"
#include "catch2/generators/catch_generators.hpp"
#include "Krystal.Core/Utils/ScopeExit.hpp"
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
#include "Krystal.Web/Page/Settings.hpp"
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

  TEST_CASE("Anchor scroll adjustment: boxes stay by their anchors as those scroll, whichever layout is used",
            "[Style][AnchorPosition][AnchorBothLayouts]")
  {
    // Documents share their settings.
    auto &settings = web::Settings::Default();
    auto restore = MakeScopeExit([&settings, was = settings.UsesBoxLayout] { settings.UsesBoxLayout = was; });
    settings.UsesBoxLayout = GENERATE(false, true);
    CAPTURE(settings.UsesBoxLayout);
    ResolverFixture fixture {u8R"html(<!DOCTYPE html><style>
      body { margin: 0; height: 2000px }
      #scroller { position: absolute; left: 0; top: 0; width: 300px; height: 200px; overflow: scroll }
      #content { width: 1000px; height: 1000px }
      #anchor { position: absolute; left: 50px; top: 100px; width: 40px; height: 20px; anchor-name: --a }
      #page { position: absolute; left: 400px; top: 100px; width: 40px; height: 20px; anchor-name: --p }
      .target { position: absolute; position-anchor: --a; width: 20px; height: 10px }
      #both { left: anchor(right); top: anchor(bottom) }
      #down { left: 10px; top: anchor(bottom) }
      #area { position-area: bottom right }
      #plain { left: 10px; top: 10px }
      #chained { position-anchor: --b; left: anchor(right); top: anchor(bottom) }
      #both { anchor-name: --b }
      #fixed { position: fixed; position-anchor: --p; left: anchor(right); top: anchor(bottom) }
    </style><div id=scroller><div id=content><div id=anchor></div></div></div><div id=page></div>
    <div id=both class=target></div><div id=down class=target></div><div id=area class=target></div>
    <div id=plain class=target></div><div id=chained class=target></div><div id=fixed class=target></div>)html"};
    auto locationOf = [&](DOMStringView id)
    {
      auto rect = fixture.ById(id).GetBoundingClientRect();
      return LayoutPoint(LayoutUnit(rect->X()), LayoutUnit(rect->Y()));
    };
    (void)fixture.Document->UpdateLayout();
    CHECK(locationOf(u8"both") == LayoutPoint(90, 120));
    CHECK(locationOf(u8"down") == LayoutPoint(10, 120));
    CHECK(locationOf(u8"area") == LayoutPoint(90, 120));
    CHECK(locationOf(u8"plain") == LayoutPoint(10, 10));
    CHECK(locationOf(u8"chained") == LayoutPoint(110, 130));
    CHECK(locationOf(u8"fixed") == LayoutPoint(440, 120));

    fixture.ById(u8"scroller").ScrollTo(20, 30);
    CHECK(locationOf(u8"both") == LayoutPoint(70, 90));
    CHECK(locationOf(u8"down") == LayoutPoint(10, 90));
    CHECK(locationOf(u8"area") == LayoutPoint(70, 90));
    CHECK(locationOf(u8"plain") == LayoutPoint(10, 10));
    CHECK(locationOf(u8"chained") == LayoutPoint(90, 100));

    fixture.Frame->View()->SetScrollPosition({0, 40});
    CHECK(locationOf(u8"fixed") == LayoutPoint(440, 80));
  }

  TEST_CASE("Anchor positioning: what's asked of the layout is the same whichever is used",
            "[Style][AnchorPosition][AnchorBothLayouts]")
  {
    auto &settings = web::Settings::Default();
    auto restore = MakeScopeExit([&settings, was = settings.UsesBoxLayout] { settings.UsesBoxLayout = was; });
    settings.UsesBoxLayout = GENERATE(false, true);
    CAPTURE(settings.UsesBoxLayout);
    ResolverFixture fixture {u8R"html(<!DOCTYPE html><style>
      body { margin: 0; height: 2000px }
      #scroller { position: absolute; left: 0; top: 0; width: 300px; height: 200px; overflow: scroll }
      #content { height: 1000px }
      #anchor { position: absolute; left: 50px; top: 100px; width: 40px; height: 20px; anchor-name: --a }
      #around { position: absolute; left: 400px; top: 10px; width: 200px; height: 100px; border: 5px solid }
      #inner { margin: 20px 0 0 30px; width: 40px; height: 20px; anchor-name: --i }
      #target { position: absolute; position-anchor: --a; width: 20px; height: 10px }
      #within { position: absolute; position-anchor: --i; width: 20px; height: 10px }
      @position-try --below { bottom: auto; top: anchor(bottom) }
      @position-try --right { right: auto; left: anchor(right) }
      #around::before { content: ''; position: absolute; left: 0; top: 0; width: 7px; height: 5px;
                        anchor-name: --before }
      #around::after { content: ''; position: absolute; position-anchor: --i; left: anchor(right);
                       top: anchor(top); width: 5px; height: 5px; anchor-name: --after }
    </style><div id=scroller><div id=content><div id=anchor></div></div></div><div id=target></div>
    <div id=around><div id=inner></div><div id=within></div></div>)html"};
    auto &scroller = fixture.ById(u8"scroller");
    auto &anchor = fixture.ById(u8"anchor");
    auto &target = fixture.ById(u8"target");
    auto &within = fixture.ById(u8"within");
    auto rectOf = [&](web::Element &element)
    {
      (void)fixture.Document->UpdateLayout();
      auto rect = element.GetBoundingClientRect();
      return LayoutRect(LayoutUnit(rect->X()), LayoutUnit(rect->Y()), LayoutUnit(rect->Width()),
                        LayoutUnit(rect->Height()));
    };
    auto isHidden = [&]
    {
      (void)fixture.Document->UpdateLayout();
      REQUIRE(target.BoxStyle());
      return target.BoxStyle()->IsForceHidden();
    };

    SECTION("Sides and sizes, from a containing block with a border")
    {
      SetStyle(within, u8"left: anchor(right); top: anchor(center); width: anchor-size(height)");
      CHECK(rectOf(within) == LayoutRect(475, 45, 20, 10));
      SetStyle(within, u8"right: anchor(left); bottom: anchor(bottom)");
      CHECK(rectOf(within) == LayoutRect(415, 45, 20, 10));
      SetStyle(within, u8"right: anchor(25%); top: anchor(outside)");
      CHECK(rectOf(within).X() == 425);
      SetStyle(fixture.ById(u8"around"), u8"direction: rtl");
      SetStyle(within, u8"inset-inline-start: anchor(start); top: anchor(inside)");
      CHECK(rectOf(within) == LayoutRect(585, 35, 20, 10));
      SetStyle(fixture.ById(u8"around"), u8"writing-mode: vertical-rl");
      SetStyle(within, u8"inset-block-start: anchor(end); inset-inline-start: anchor(start)");
      auto inner = rectOf(fixture.ById(u8"inner"));
      auto placed = rectOf(within);
      CHECK(placed.MaxX() == inner.X());
      CHECK(placed.Y() == inner.Y());
    }

    SECTION("What's laid out while it's scrolled")
    {
      (void)fixture.Document->UpdateLayout();
      scroller.SetScrollTop(30);
      SetStyle(target, u8"left: anchor(right); top: anchor(bottom)");
      CHECK(rectOf(target) == LayoutRect(90, 90, 20, 10));
      scroller.SetScrollTop(50);
      CHECK(rectOf(target) == LayoutRect(90, 70, 20, 10));
      SetStyle(anchor, u8"left: 70px");
      CHECK(rectOf(target) == LayoutRect(110, 70, 20, 10));
      SetStyle(target, u8"position-area: bottom right");
      CHECK(rectOf(target) == LayoutRect(110, 70, 20, 10));
      scroller.SetScrollTop(0);
      CHECK(rectOf(target) == LayoutRect(110, 120, 20, 10));
    }

    SECTION("Fallbacks, and scrolling to one")
    {
      SetStyle(target, u8"right: anchor(left); top: 0; width: 80px; position-try-fallbacks: --right");
      CHECK(rectOf(target).X() == 90);
      SetStyle(target, u8"left: 0; bottom: anchor(top); height: 90px; position-try-fallbacks: --below");
      CHECK(rectOf(target).Y() == 10);
      scroller.SetScrollTop(30);
      CHECK(rectOf(target).Y() == 90);
      SetStyle(target, u8"right: anchor(left); top: 0; width: 80px; position-try-fallbacks: flip-inline");
      CHECK(rectOf(target).X() == 90);
    }

    SECTION("Pseudo-elements, in the order they're in")
    {
      auto &after = *fixture.ById(u8"around").AfterPseudoElement();
      CHECK(rectOf(after) == LayoutRect(475, 35, 5, 5));
      SetStyle(within, u8"left: anchor(--after left, 1px); top: 0");
      CHECK(rectOf(within).X() == 406);
      SetStyle(within, u8"left: anchor(--before right, 1px); top: 0");
      CHECK(rectOf(within).X() == 412);
    }

    SECTION("position-visibility")
    {
      SetStyle(target, u8"left: anchor(right); top: anchor(top)");
      CHECK_FALSE(isHidden());
      scroller.SetScrollTop(150);
      CHECK(isHidden());
      scroller.SetScrollTop(20);
      CHECK_FALSE(isHidden());
      SetStyle(target,
               u8"left: anchor(right); top: anchor(top); width: 900px; position-visibility: no-overflow");
      CHECK(isHidden());
    }
  }
}
