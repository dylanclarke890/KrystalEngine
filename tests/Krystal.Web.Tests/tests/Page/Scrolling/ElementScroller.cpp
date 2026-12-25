#include "Krystal.Web/Page/Scrolling/ElementScroller.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Core/Utils/ScopeExit.hpp"
#include "Krystal.Web.Tests/Loader/PageInFrameFixture.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/Input/Internals/AutoscrollController.hpp"
#include "Krystal.Web/Page/FrameView.hpp"
#include "Krystal.Web/Page/Scrolling/ScrollOptions.hpp"
#include "Krystal.Web/Page/Settings.hpp"

namespace krys::web::tests
{
  TEST_CASE("ElementScroller: scripts scroll boxes as far as their box layout goes", "[ElementScroller]")
  {
    PageInFrameFixture fixture(
      u8R"html(<style>div { width: 100px; height: 80px } .s > div { width: 250px; height: 300px }</style>)html"
      u8R"html(<div class=s id=a style="overflow: hidden"><div></div></div>)html"
      u8R"html(<div class=s id=b style="overflow: hidden; direction: rtl"><div></div></div><div class=s id=c><div></div></div>)html"
      u8R"html(<div class=s id=d style="overflow: hidden; scroll-snap-type: y mandatory"><div id=snaps style="height: 100px"></div><div style="scroll-snap-align: start"></div></div>)html");
    auto &settings = fixture.Document->GetSettings();
    auto restore = MakeScopeExit([&] { settings.UsesBoxLayout = false; });
    settings.UsesBoxLayout = true;

    auto &a = fixture.ById(u8"a");
    a.ScrollTo(20, 30);
    CHECK(a.ScrollLeft() == 20);
    CHECK(a.ScrollTop() == 30);
    a.SetScrollTop(1'000);
    CHECK(a.ScrollTop() == 220);
    CHECK(a.ScrollLeft() == 20);
    CHECK(a.BoxScrollPosition() == PointI(20, 220));

    // One whose text starts on the right scrolls to the left of where it starts.
    auto &b = fixture.ById(u8"b");
    b.SetScrollLeft(10);
    CHECK(b.ScrollLeft() == 0);
    b.SetScrollLeft(-1'000);
    CHECK(b.ScrollLeft() == -150);

    auto &c = fixture.ById(u8"c");
    c.ScrollTo(20, 30);
    CHECK(c.ScrollTop() == 0);
    CHECK(!fixture.Document->View()->ScrollerOf(c));

    auto &d = fixture.ById(u8"d");
    d.ScrollTo(0, 60);
    CHECK(d.ScrollTop() == 100);

    // What's revealed in a scroller is revealed in those around it too.
    a.ScrollTo(0, 0);
    a.FirstElementChild()->ScrollIntoView(
      ScrollIntoViewOptions {{}, ScrollLogicalPosition::End, ScrollLogicalPosition::End});
    CHECK(a.ScrollTop() == 220);
    CHECK(a.ScrollLeft() == 150);
    a.ScrollTo(20, 220);

    // Its content shrinks.
    REQUIRE(!a.FirstElementChild()->SetAttribute(u8"style", u8"height: 100px").HasException());
    CHECK(a.ScrollTop() == 20);
    CHECK(a.ScrollLeft() == 20);
  }

  TEST_CASE("ElementScroller: boxes snap to where their box layout has them", "[ElementScroller]")
  {
    PageInFrameFixture fixture(
      u8R"html(<style>body { margin: 0 } .s { position: relative; overflow: hidden; width: 100px; height: 80px; border: 4px solid; padding: 6px; scroll-snap-type: y mandatory } .s div { height: 100px } .a { scroll-snap-align: start }</style>)html"
      u8R"html(<div class=s id=plain><div></div><div class=a style="margin-top: 7px"></div><div></div></div>)html"
      u8R"html(<div class=s id=padded style="scroll-padding-top: 9px"><div></div><div class=a style="scroll-margin-top: 5px"></div><div></div></div>)html"
      u8R"html(<div class=s id=moved><div></div><div class=a style="transform: translateY(20px)"></div><div></div></div>)html"
      u8R"html(<div class=s id=nested><div></div><div style="overflow: hidden"><div class=a></div></div><div class=a style="position: absolute; top: 150px"></div><div></div></div>)html"
      u8R"html(<div class=s id=turned style="transform: scale(2)"><div></div><div class=a></div><div></div></div>)html");
    auto &settings = fixture.Document->GetSettings();
    auto restore = MakeScopeExit([&] { settings.UsesBoxLayout = false; });
    for (auto usesBoxLayout : {false, true})
    {
      settings.UsesBoxLayout = usesBoxLayout;
      INFO("box layout: " << usesBoxLayout);
      auto snapsTo = [&](const char8_t *id)
      {
        auto &element = fixture.ById(id);
        element.ScrollTo(0, 0);
        element.ScrollTo(0, 90);
        return element.ScrollTop();
      };
      CHECK(snapsTo(u8"plain") == 113);
      CHECK(snapsTo(u8"padded") == 92);
      CHECK(snapsTo(u8"moved") == 126);
      CHECK(snapsTo(u8"nested") == 150);
      CHECK(snapsTo(u8"turned") == 106);
    }
  }

  TEST_CASE("ElementScroller: a pan goes as far as the box does", "[ElementScroller]")
  {
    PageInFrameFixture fixture(u8"<div id=a style='width:100px;height:80px;overflow:auto'><div "
                               u8"style='width:150px;height:100px'></div></div>");
    auto &settings = fixture.Document->GetSettings();
    auto restore = MakeScopeExit([&] { settings.UsesBoxLayout = false; });
    settings.UsesBoxLayout = true;
    (void)fixture.Document->UpdateLayout();
    auto &a = fixture.ById(u8"a");
    auto *scroller = fixture.Document->View()->ScrollerOf(a);
    REQUIRE(scroller);
    auto furthest = scroller->MaximumScrollPosition();
    CHECK(scroller->PanBy(SizeI(5, 5)).IsZero());
    CHECK(a.BoxScrollPosition() == PointI(5, 5));
    CHECK(scroller->PanBy(SizeI(5, 200)) == SizeI(0, 205 - furthest.Y()));
    CHECK(a.BoxScrollPosition() == PointI(10, furthest.Y()));
  }

  TEST_CASE("AutoscrollController: a drag near a box's edge scrolls it on a scrolled page",
            "[ElementScroller]")
  {
    PageInFrameFixture fixture(
      u8"<style>body { margin: 0 }</style><div style='height:500px'></div><div id=a style='height:100px;"
      u8"overflow:auto'><div style='height:500px'></div></div><div style='height:3000px'></div>");
    auto &settings = fixture.Document->GetSettings();
    auto restore = MakeScopeExit([&] { settings.UsesBoxLayout = false; });
    settings.UsesBoxLayout = true;
    settings.AutoscrollForDragAndDropEnabled = true;
    (void)fixture.Document->UpdateLayout();
    auto &a = fixture.ById(u8"a");
    auto &view = *fixture.Document->View();
    view.SetScrollPosition({0, 400});
    REQUIRE(view.ScrollY() == 400);

    // The box is from 100 to 200 in the window, and scrolls from 20 pixels inside its edges.
    AutoscrollController controller;
    controller.UpdateDragAndDrop(&a, {50, 110}, {});
    CHECK(controller.AutoscrollTarget() == &a);
    controller.UpdateDragAndDrop(&a, {50, 150}, {});
    CHECK(!controller.AutoscrollTarget());
    controller.UpdateDragAndDrop(&a, {50, 190}, {});
    CHECK(controller.AutoscrollTarget() == &a);
    controller.StopAutoscrollTimer();
  }
}
