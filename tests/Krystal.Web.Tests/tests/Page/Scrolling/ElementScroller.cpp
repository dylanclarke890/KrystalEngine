#include "Krystal.Web/Page/Scrolling/ElementScroller.hpp"
#include "catch2/catch_test_macros.hpp"
#include "catch2/generators/catch_generators.hpp"
#include "Krystal.Core/Utils/ScopeExit.hpp"
#include "Krystal.Web.Tests/Loader/PageInFrameFixture.hpp"
#include "Krystal.Web/DOM/Collections/NodeList.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/HTML/Elements/HTMLSelectElement.hpp"
#include "Krystal.Web/Input/Internals/AutoscrollController.hpp"
#include "Krystal.Web/Input/Internals/EventHandler.hpp"
#include "Krystal.Web/Page/Frame.hpp"
#include "Krystal.Web/Page/FrameView.hpp"
#include "Krystal.Web/Page/Scrolling/ScrollOptions.hpp"
#include "Krystal.Web/Page/Settings.hpp"
#include "Krystal.Web/Platform/Events/PlatformMouseEvent.hpp"
#include "Krystal.Web/Platform/Scrolling/ScrollAnimator.hpp"
#include "Krystal.Web/Platform/Scrolling/Scrollbar.hpp"
#include "Krystal.Web/Rendering/HitTesting/HitTestResult.hpp"
#include "Krystal.Web/Rendering/Layers/RenderLayer.hpp"
#include "Krystal.Web/Rendering/Layers/RenderLayerScrollableArea.hpp"
#include "Krystal.Web/Rendering/RenderBox.hpp"
#include <tuple>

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
    auto restore = MakeScopeExit([&, was = settings.UsesBoxLayout] { settings.UsesBoxLayout = was; });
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
    auto restore = MakeScopeExit([&, was = settings.UsesBoxLayout] { settings.UsesBoxLayout = was; });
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
    auto restore = MakeScopeExit([&, was = settings.UsesBoxLayout] { settings.UsesBoxLayout = was; });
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
    auto restore = MakeScopeExit([&, was = settings.UsesBoxLayout] { settings.UsesBoxLayout = was; });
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

  TEST_CASE("ElementScroller: scrollbars are pressed and dragged where the box layout has them",
            "[ElementScroller]")
  {
    PageInFrameFixture fixture(
      u8R"html(<style>body { margin: 0 } .s { box-sizing: border-box; width: 200px; height: 200px; border: 10px solid; overflow: scroll } .s div { width: 600px; height: 1000px }</style>)html"
      u8R"html(<div class=s id=plain><div></div></div><div class=s id=moved style="transform: translate(300px, 20px)"><div></div></div>)html"
      u8R"html(<div class=s id=hidden style="overflow: hidden"><div></div></div>)html",
      {800, 700});
    auto &settings = fixture.Document->GetSettings();
    auto restore = MakeScopeExit([&, was = settings.UsesBoxLayout] { settings.UsesBoxLayout = was; });
    settings.UsesBoxLayout = true;
    (void)fixture.Document->UpdateLayout();
    auto &view = *fixture.Document->View();
    auto &handler = view.Frame().GetEventHandler();
    auto mouse = [](PlatformEvent::Type type, PointI position)
    {
      auto point = PointD(position.X(), position.Y());
      return PlatformMouseEvent(point, point, MouseButton::Left, type,
                                type == PlatformEvent::Type::MousePressed ? 1 : 0, {}, MonotonicTime::Now());
    };

    CHECK(!view.ScrollerOf(fixture.ById(u8"hidden"))->VerticalScrollbar());
    for (auto [id, origin] : {std::pair {u8"plain", PointI(0, 0)}, std::pair {u8"moved", PointI(300, 220)}})
    {
      INFO(reinterpret_cast<const char *>(id));
      auto &element = fixture.ById(id);
      auto *scroller = view.ScrollerOf(element);
      REQUIRE(scroller);
      auto *scrollbar = scroller->VerticalScrollbar();
      REQUIRE(scrollbar);
      REQUIRE(scroller->HorizontalScrollbar());
      CHECK(scrollbar->Enabled());
      CHECK(scrollbar->FrameRect().MaxX() == 190);
      CHECK(scrollbar->FrameRect().Y() == 10);

      // On the thumb, which starts at the top of the scrollbar.
      auto onThumb = PointI(origin.X() + scrollbar->FrameRect().X() + scrollbar->FrameRect().Width() / 2,
                            origin.Y() + 10 + 15);
      auto hit = handler.HitTestResultAtPoint(LayoutPoint(onThumb), {HitTestRequest::Type::ReadOnly});
      CHECK(hit.InnerNode() == &element);
      CHECK(hit.GetScrollbar() == scrollbar);
      CHECK(
        !handler.HitTestResultAtPoint(LayoutPoint(origin + SizeI(50, 50)), {HitTestRequest::Type::ReadOnly})
           .GetScrollbar());

      (void)handler.HandleMouseMoveEvent(mouse(PlatformEvent::Type::MouseMoved, onThumb));
      (void)handler.HandleMousePressEvent(mouse(PlatformEvent::Type::MousePressed, onThumb));
      CHECK(scrollbar->PressedPart() == ThumbPart);
      (void)handler.HandleMouseMoveEvent(mouse(PlatformEvent::Type::MouseMoved, onThumb + SizeI(0, 40)));
      CHECK(element.ScrollTop() > 100);
      CHECK(element.ScrollTop() < 1'000);
      (void)handler.HandleMouseReleaseEvent(
        mouse(PlatformEvent::Type::MouseReleased, onThumb + SizeI(0, 40)));
      CHECK(scrollbar->PressedPart() == NoPart);
    }

    // They come and go with layout.
    auto &plain = fixture.ById(u8"plain");
    REQUIRE(!plain.SetAttribute(u8"style", u8"overflow: visible").HasException());
    (void)fixture.Document->UpdateLayout();
    CHECK(!view.ScrollerOf(plain));
    REQUIRE(!plain.SetAttribute(u8"style", u8"overflow: hidden scroll").HasException());
    (void)fixture.Document->UpdateLayout();
    REQUIRE(view.ScrollerOf(plain));
    CHECK(view.ScrollerOf(plain)->VerticalScrollbar());
    CHECK(!view.ScrollerOf(plain)->HorizontalScrollbar());
  }

  TEST_CASE("ElementScroller: scrollers and the page snap to where sticky boxes are before they stick",
            "[ElementScroller]")
  {
    // In a scroller, and in the page.
    auto [id, markup] = GENERATE(
      std::pair {
        u8"s",
        u8R"html(<style>body { margin: 0 } #s { width: 100px; height: 100px; overflow: scroll; scrollbar-width: none; scroll-snap-type: y mandatory } #sticky { position: sticky; top: 0; height: 20px; scroll-snap-align: start } .gap { height: 200px }</style>)html"
        u8R"html(<div id=s><div class=gap></div><div id=sticky></div><div class=gap id=last style="scroll-snap-align: end"></div></div>)html"},
      std::pair {
        u8"",
        u8R"html(<style>html { scroll-snap-type: y mandatory; scrollbar-width: none } body { margin: 0 } #sticky { position: sticky; top: 0; height: 20px; scroll-snap-align: start } .gap { height: 200px }</style>)html"
        u8R"html(<div class=gap></div><div id=sticky></div><div class=gap id=last style="scroll-snap-align: end"></div>)html"});
    PageInFrameFixture fixture(markup, {100, 100});
    auto &settings = fixture.Document->GetSettings();
    auto restore = MakeScopeExit([&, was = settings.UsesBoxLayout] { settings.UsesBoxLayout = was; });
    settings.UsesBoxLayout = true;
    (void)fixture.Document->UpdateLayout();
    auto &view = *fixture.Document->View();
    ScrollableArea *area = &view;
    if (*id)
    {
      area = view.ScrollerOf(fixture.ById(id));
    }
    REQUIRE(area);
    auto offsets = [&]
    {
      List<int32> positions;
      REQUIRE(area->ExistingScrollAnimator()->SnapOffsetsInfo());
      for (const auto &offset : area->ExistingScrollAnimator()->SnapOffsetsInfo()->VerticalSnapOffsets)
      {
        positions.push_back(RoundToInt(offset.Offset));
      }
      return positions;
    };
    CHECK(offsets() == List<int32> {200, 320});

    // It's stuck at the end, 120 pixels on, and another layout finds the same positions.
    (void)area->ScrollToPositionWithoutAnimation(ScrollPosition(0, 320));
    REQUIRE(!fixture.ById(u8"last").SetAttribute(u8"title", u8"x").HasException());
    REQUIRE(!fixture.ById(u8"last")
               .SetAttribute(u8"style", u8"scroll-snap-align: end; width: 50px")
               .HasException());
    (void)fixture.Document->UpdateLayout();
    CHECK(area->GetScrollPosition().Y() == 320);
    CHECK(offsets() == List<int32> {200, 320});
  }

  TEST_CASE("ElementScroller: a list box scrolls and selects its rows where the box layout has them",
            "[ElementScroller][RenderListBox]")
  {
    PageInFrameFixture fixture(
      u8R"html(<style>body { margin: 0 } select { margin: 0; transform: translate(100px, 50px) }</style>)html"
      u8R"html(<select id=s size=4><option>a</option><option>b</option><option>c</option><option>d</option>)html"
      u8R"html(<optgroup label=e id=group><option>f</option><option>g</option></optgroup><option>h</option>)html"
      u8R"html(<option>i</option><option>j</option><option>k</option></select>)html",
      {400, 300});
    auto &settings = fixture.Document->GetSettings();
    auto restore = MakeScopeExit([&, was = settings.UsesBoxLayout] { settings.UsesBoxLayout = was; });
    settings.UsesBoxLayout = true;
    (void)fixture.Document->UpdateLayout();
    auto &view = *fixture.Document->View();
    auto &handler = view.Frame().GetEventHandler();
    auto &select = Downcast<HTMLSelectElement>(fixture.ById(u8"s"));
    auto *scroller = view.ScrollerOf(select);
    REQUIRE(scroller);
    REQUIRE(scroller->VerticalScrollbar());
    CHECK(scroller->VerticalScrollbar()->Enabled());
    CHECK(!scroller->HorizontalScrollbar());

    auto centreOf = [&](size_t index)
    {
      auto rect = select.ListItems()[index]->GetBoundingClientRect();
      return PointI(static_cast<int32>(rect->X() + rect->Width() / 2),
                    static_cast<int32>(rect->Y() + rect->Height() / 2));
    };
    auto mouse = [](PlatformEvent::Type type, PointI position)
    {
      auto point = PointD(position.X(), position.Y());
      return PlatformMouseEvent(point, point, MouseButton::Left, type,
                                type == PlatformEvent::Type::MousePressed ? 1 : 0, {}, MonotonicTime::Now());
    };
    auto rowHeight = centreOf(1).Y() - centreOf(0).Y();
    CHECK(rowHeight > 0);
    CHECK(centreOf(0).Y() > 50);
    // A group's box takes in its options.
    CHECK(select.ListItems()[4]->GetBoundingClientRect()->Height() == 3 * rowHeight);
    // Eleven rows, four of them in view.
    CHECK(select.ScrollHeight() == 11 * rowHeight - 1);

    // A row just past the end comes into view at the bottom, and one before the start at the top.
    select.ListItems()[5]->ScrollIntoView(ScrollIntoViewOptions {});
    CHECK(select.ScrollTop() == 2 * rowHeight);
    select.ListItems()[1]->ScrollIntoView(ScrollIntoViewOptions {});
    CHECK(select.ScrollTop() == rowHeight);
    // Scrolling the list box itself into view leaves its rows alone.
    select.ScrollIntoView(true);
    CHECK(select.ScrollTop() == rowHeight);

    auto hit = handler.HitTestResultAtPoint(LayoutPoint(centreOf(2)), {HitTestRequest::Type::ReadOnly});
    CHECK(hit.InnerNode() == select.ListItems()[2].get());
    (void)handler.HandleMousePressEvent(mouse(PlatformEvent::Type::MousePressed, centreOf(2)));
    (void)handler.HandleMouseReleaseEvent(mouse(PlatformEvent::Type::MouseReleased, centreOf(2)));
    CHECK(select.SelectedIndex() == 2);
    CHECK(select.ScrollTop() == rowHeight);

    // Its scrollbar is where it's drawn, and pages by the rows in view less one.
    auto *scrollbar = scroller->VerticalScrollbar();
    auto onTrack = PointI(100 + scrollbar->FrameRect().Center().X(), 50 + scrollbar->FrameRect().MaxY() - 4);
    hit = handler.HitTestResultAtPoint(LayoutPoint(onTrack), {HitTestRequest::Type::ReadOnly});
    CHECK(hit.GetScrollbar() == scrollbar);
    CHECK(scrollbar->LineStep() == rowHeight);
    CHECK(scrollbar->PageStep() == 3 * rowHeight);

    // With the mouse past its end, each step of an autoscroll shows and selects another row.
    (void)handler.HandleMouseMoveEvent(mouse(PlatformEvent::Type::MouseMoved, PointI(120, 290)));
    select.AutoscrollListBox();
    CHECK(select.ScrollTop() == 2 * rowHeight);
    CHECK(select.SelectedIndex() == 4);
    select.AutoscrollListBox();
    CHECK(select.ScrollTop() == 3 * rowHeight);
    CHECK(select.SelectedIndex() == 5);
  }

  TEST_CASE(
    "ElementScroller: sticky boxes stop at the ends of tables, cells, flex and grid containers and padding",
    "[ElementScroller][css-position-3:stickypos-insets]")
  {
    // From the web platform's position-sticky tests, each in a scroller of its own.
    PageInFrameFixture fixture(
      u8R"html(<style>body { margin: 0 } .s { position: relative; width: 100px; height: 100px; overflow: scroll; scrollbar-width: none } .s::after { content: ""; display: block; width: 900px; height: 900px } b { display: block; width: 20px; height: 20px } .t { position: sticky; top: 5px; left: 5px } td { padding: 0 } table { border-spacing: 0; margin: 60px } .f { display: flex; width: 60px; height: 60px; margin: 60px; align-items: start } .g { display: grid; grid-template-columns: 50% 50%; width: 80px; height: 60px; margin: 60px }</style>)html"
      u8R"html(<div class=s><table><tr><td><b></b><td class=t><b></b><td><b></b><tr><td><b></b></table></div>)html"
      u8R"html(<div class=s><table><thead class=t><tr><td><b></b></thead><tr><td><b></b><tr><td><b></b></table></div>)html"
      u8R"html(<div class=s><table><tr><td style="height: 80px; vertical-align: top"><b class=t></b></table></div>)html"
      u8R"html(<div class=s><div class=f><b class=t></b></div></div>)html"
      u8R"html(<div class=s><div class=g><b class=t></b><b></b></div></div>)html"
      u8R"html(<div class=s style="padding: 10px"><b class=t style="height: 950px"></b></div>)html",
      {800, 900});
    auto &settings = fixture.Document->GetSettings();
    auto restore = MakeScopeExit([&, was = settings.UsesBoxLayout] { settings.UsesBoxLayout = was; });
    auto placesAt = [&](bool usesBoxLayout, int32 scrolled)
    {
      settings.UsesBoxLayout = usesBoxLayout;
      (void)fixture.Document->UpdateLayout();
      List<RectF> places;
      auto scrollers = fixture.Document->QuerySelectorAll(u8".s").ReleaseValue();
      for (size_t index = 0; index < scrollers->Length(); ++index)
      {
        Downcast<Element>(*scrollers->Item(index)).ScrollTo(scrolled, scrolled);
      }
      auto sticky = fixture.Document->QuerySelectorAll(u8".t").ReleaseValue();
      for (size_t index = 0; index < sticky->Length(); ++index)
      {
        auto rect = Downcast<Element>(*sticky->Item(index)).GetBoundingClientRect();
        places.push_back(RectF(static_cast<float>(rect->X()), static_cast<float>(rect->Y()),
                               static_cast<float>(rect->Width()), static_cast<float>(rect->Height())));
      }
      return places;
    };
    for (auto scrolled : {0, 70, 100, 140, 1'000})
    {
      INFO(scrolled);
      auto expected = placesAt(false, scrolled);
      auto actual = placesAt(true, scrolled);
      REQUIRE(actual.size() == 6uz);
      REQUIRE(expected.size() == 6uz);
      for (size_t index = 0; index < 6; ++index)
      {
        INFO(index);
        CHECK(actual[index] == expected[index]);
      }
    }
  }

  TEST_CASE("ElementScroller: a sticky box in one the scroller doesn't move sticks in the viewport",
            "[ElementScroller][css-position-3:stickypos-insets]")
  {
    auto [position, scrolled, expected] =
      GENERATE(std::tuple {u8"fixed; top: 30px", 200, 30.0}, std::tuple {u8"absolute; top: 100px", 60, 40.0},
               std::tuple {u8"absolute; top: 100px", 500, 10.0});
    PageInFrameFixture fixture(
      utf8_string(
        u8R"html(<style>body { margin: 0; height: 3000px }</style><div id=s style="width: 100px; height: 100px; overflow: hidden"><div style="position: )html")
        + position
        + u8R"html(; height: 2000px"><div id=t style="position: sticky; top: 10px; height: 20px; width: 20px"></div></div><div style="height: 1000px"></div></div>)html",
      {300, 300});
    auto &settings = fixture.Document->GetSettings();
    auto restore = MakeScopeExit([&, was = settings.UsesBoxLayout] { settings.UsesBoxLayout = was; });
    settings.UsesBoxLayout = true;
    (void)fixture.Document->UpdateLayout();
    fixture.ById(u8"s").SetScrollTop(150);
    fixture.Document->View()->SetScrollPosition({0, scrolled});
    CHECK(fixture.ById(u8"t").GetBoundingClientRect()->Y() == expected);
  }

  TEST_CASE("ElementScroller: a right-to-left box smaller than its scrollbars starts at its start",
            "[ElementScroller]")
  {
    PageInFrameFixture fixture(
      u8R"html(<style>body { margin: 8px; font: 16px/20px "Liberation Sans" }</style><div id=s dir=rtl style="overflow: scroll; box-sizing: border-box; border: 1px solid; width: 8px; height: 30px">x</div>)html");
    auto &settings = fixture.Document->GetSettings();
    auto restore = MakeScopeExit([&, was = settings.UsesBoxLayout] { settings.UsesBoxLayout = was; });
    settings.UsesBoxLayout = true;
    (void)fixture.Document->UpdateLayout();
    auto &scrolled = fixture.ById(u8"s");
    CHECK(scrolled.ScrollLeft() == 0);
    scrolled.ScrollTo(-100, 0);
    CHECK(scrolled.ScrollLeft() == -8);
    scrolled.ScrollTo(100, 0);
    CHECK(scrolled.ScrollLeft() == 0);
  }

  TEST_CASE("ElementScroller: snap positions are the render tree's", "[ElementScroller][css-scroll-snap]")
  {
    auto content = GENERATE(
      as<utf8_string> {},
      // Margins and padding, areas larger than the scrollport, and both axes.
      u8R"html(<div id=s style="scroll-snap-type: both mandatory; scroll-padding: 10px 5% 20px 7px"><i style="left: 40px; top: 150px; scroll-margin: 5px 6px 7px 8px"></i><i style="left: 300px; top: 220px; width: 180px; height: 170px"></i><i style="left: 20px; top: 500px; scroll-snap-align: center end"></i></div>)html",
      u8R"html(<div id=s dir=rtl style="scroll-snap-type: x mandatory"><i style="right: 150px; top: 0"></i><i style="right: 320px; top: 0; scroll-snap-align: end"></i></div>)html",
      u8R"html(<div id=s style="writing-mode: vertical-lr; scroll-snap-type: block mandatory"><i style="left: 150px; top: 0"></i><i style="left: 330px; top: 0; scroll-snap-align: end"></i></div>)html",
      // Transforms count.
      u8R"html(<div id=s style="scroll-snap-type: y mandatory"><i style="top: 100px; transform: translateY(35px)"></i><i style="top: 300px; transform: scale(2)"></i><i style="top: 500px; transform: rotate(45deg)"></i></div>)html",
      // Only what the scroller moves, and the innermost scroller's.
      u8R"html(<div id=s style="scroll-snap-type: y mandatory"><i style="top: 120px"></i><div style="overflow: hidden; height: 60px; position: relative"><i style="top: 30px"></i></div><i style="position: fixed; top: 40px"></i></div>)html",
      u8R"html(<div id=s style="position: static; scroll-snap-type: y mandatory"><i style="top: 120px"></i><p></p><p></p></div>)html",
      // In lines, tables, flex containers and columns.
      u8R"html(<div id=s style="scroll-snap-type: y mandatory"><p></p><b style="display: inline-block; width: 60px; height: 40px"></b><br><b style="display: inline-block; width: 60px; height: 40px"></b><p></p></div>)html",
      u8R"html(<div id=s style="scroll-snap-type: y mandatory; border: 5px solid; padding: 9px"><table><tr><td><b style="display: block; height: 90px; width: 30px"></b></td></tr><tr><td><b style="display: block; height: 90px; width: 30px"></b></td></tr></table></div>)html",
      u8R"html(<div id=s style="scroll-snap-type: x mandatory; display: flex"><b style="flex: 0 0 70px; height: 20px"></b><b style="flex: 0 0 90px; height: 20px; order: -1"></b><b style="flex: 0 0 80px; height: 20px"></b></div>)html");
    INFO(reinterpret_cast<const char *>(content.c_str()));
    PageInFrameFixture fixture(
      u8R"html(<style>body { margin: 10px } #s { position: relative; width: 150px; height: 140px; overflow: scroll; scrollbar-width: none } #s::after { content: ""; display: block; flex: 0 0 800px; width: 800px; height: 800px } i { position: absolute; width: 50px; height: 40px; scroll-snap-align: start } b { scroll-snap-align: start } p { height: 100px; margin: 0; scroll-snap-align: center }</style>)html"
        + content,
      {400, 400});
    auto &settings = fixture.Document->GetSettings();
    auto restore = MakeScopeExit([&, was = settings.UsesBoxLayout] { settings.UsesBoxLayout = was; });
    auto &scrolled = fixture.ById(u8"s");
    (void)fixture.Document->UpdateLayout();
    auto positionsWith = [&](bool usesBoxLayout)
    {
      settings.UsesBoxLayout = usesBoxLayout;
      // A layout of its own, as the setting doesn't call for one.
      REQUIRE(!scrolled.SetAttribute(u8"class", usesBoxLayout ? u8"on" : u8"off").HasException());
      scrolled.Renderer()->SetNeedsLayout();
      (void)fixture.Document->UpdateLayout();
      ScrollableArea *area = fixture.Document->View()->ScrollerOf(scrolled);
      if (!area)
      {
        area = Downcast<RenderBox>(*scrolled.Renderer()).Layer()->GetScrollableArea();
      }
      List<int32> positions;
      const auto *animator = area->ExistingScrollAnimator();
      REQUIRE(animator);
      REQUIRE(animator->SnapOffsetsInfo());
      for (const auto &offset : animator->SnapOffsetsInfo()->HorizontalSnapOffsets)
      {
        positions.push_back(RoundToInt(offset.Offset));
      }
      positions.push_back(-1);
      for (const auto &offset : animator->SnapOffsetsInfo()->VerticalSnapOffsets)
      {
        positions.push_back(RoundToInt(offset.Offset));
      }
      return positions;
    };
    auto expected = positionsWith(false);
    CHECK(positionsWith(true) == expected);
    CHECK(expected.size() > 1uz);
  }
}
