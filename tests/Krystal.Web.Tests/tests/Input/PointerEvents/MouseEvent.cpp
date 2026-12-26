#include "Krystal.Web/Input/PointerEvents/MouseEvent.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Core/Utils/ScopeExit.hpp"
#include "Krystal.Web.Tests/Rendering/PaintTestUtils.hpp"
#include "Krystal.Web/DOM/Events/EventListener.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/Geometry/DOMRect.hpp"
#include "Krystal.Web/Page/Frame.hpp"
#include "Krystal.Web/Page/FrameView.hpp"
#include "Krystal.Web/Page/Settings.hpp"
#include "Krystal.Web/Painting/Placement/FragmentPlacement.hpp"
#include "Krystal.Web/Platform/Events/PlatformMouseEvent.hpp"
#include <cmath>
#include <format>
#include <string>

namespace krys::web::pointer_events::tests
{
  namespace
  {
    /// @brief Keeps the last mouse event it handles, with its offsets and layer position read during
    /// dispatch.
    struct OffsetRecorder : public EventListenerCallback
    {
      double OffsetX {-1}, OffsetY {-1};
      int32 LayerX {-1}, LayerY {-1};
      double PageX {-1}, ClientX {-1};

      void HandleEvent(Event &event) noexcept override
      {
        auto &mouse = static_cast<MouseEvent &>(event);
        OffsetX = mouse.OffsetX();
        OffsetY = mouse.OffsetY();
        LayerX = mouse.LayerX();
        LayerY = mouse.LayerY();
        PageX = mouse.PageX();
        ClientX = mouse.ClientX();
      }
    };
  }

  TEST_CASE("MouseEvent: from a dictionary", "[DOM][MouseEvent]")
  {
    Ref<MouseEvent> defaults = CreateRef<MouseEvent>(u8"click");
    CHECK(defaults->Button() == 0);
    CHECK(defaults->Buttons() == 0);
    CHECK(defaults->ButtonDown());
    CHECK(defaults->Which() == 1);
    CHECK(defaults->ClientX() == 0);
    CHECK_FALSE(defaults->CtrlKey());
    CHECK_FALSE(defaults->IsTrusted());
    CHECK_FALSE(defaults->Bubbles());
    CHECK(defaults->RelatedTarget() == nullptr);
    CHECK(defaults->IsMouseEvent());

    Ref<EventTarget> related = CreateRef<EventTarget>();
    MouseEventInit init;
    init.Bubbles = true;
    init.ScreenX = 30.7;
    init.ScreenY = 40;
    init.ClientX = 10.5;
    init.ClientY = 20.25;
    init.Button = 2;
    init.Buttons = 3;
    init.CtrlKey = true;
    init.ModifierCapsLock = true;
    init.RelatedTarget = related;
    init.Detail = 2;
    Ref<MouseEvent> event = CreateRef<MouseEvent>(u8"mousedown", init);
    CHECK(event->Bubbles());
    CHECK(event->Detail() == 2);
    CHECK(event->ScreenX() == 30);
    CHECK(event->ScreenY() == 40);
    // Coordinates are floored; with no view the page is the client area.
    CHECK(event->ClientX() == 10);
    CHECK(event->ClientY() == 20);
    CHECK(event->X() == 10);
    CHECK(event->PageX() == 10);
    CHECK(event->PageY() == 20);
    CHECK(event->Button() == 2);
    CHECK(event->ButtonType() == MouseButton::Right);
    CHECK(event->Buttons() == 3);
    CHECK(event->Which() == 3);
    CHECK(event->CtrlKey());
    CHECK_FALSE(event->ShiftKey());
    CHECK(event->GetModifierState(u8"Control"));
    CHECK(event->GetModifierState(u8"CapsLock"));
    CHECK_FALSE(event->GetModifierState(u8"Alt"));
    CHECK_FALSE(event->GetModifierState(u8"Fn"));
    CHECK(event->RelatedTarget() == related);
    // Movement is only kept for moves.
    MouseEventInit moved;
    moved.MovementX = 4;
    CHECK(CreateRef<MouseEvent>(u8"mousemove", moved)->MovementX() == 4);

    SECTION("initMouseEvent")
    {
      event->InitMouseEvent(u8"mouseup", false, true, nullptr, 1, 1, 2, 3, 4, false, true, true, false, 1,
                            nullptr);
      CHECK(event->Type() == u8"mouseup");
      CHECK_FALSE(event->Bubbles());
      CHECK(event->Cancelable());
      CHECK(event->Detail() == 1);
      CHECK(event->ScreenX() == 1);
      CHECK(event->ClientY() == 4);
      CHECK_FALSE(event->CtrlKey());
      CHECK(event->AltKey());
      CHECK(event->ShiftKey());
      CHECK(event->ButtonType() == MouseButton::Middle);
      CHECK(event->RelatedTarget() == nullptr);
    }

    SECTION("which buttons can activate")
    {
      CHECK(MouseEvent::CanTriggerActivationBehavior(*defaults));
      CHECK_FALSE(MouseEvent::CanTriggerActivationBehavior(*event));
      MouseEventInit right;
      right.Button = 2;
      CHECK_FALSE(MouseEvent::CanTriggerActivationBehavior(*CreateRef<MouseEvent>(u8"click", right)));
      CHECK(IsAnyClick(u8"auxclick"));
    }
  }

  TEST_CASE("MouseEvent: from the platform", "[DOM][MouseEvent]")
  {
    web::tests::PaintFixture fixture {
      u8"<!DOCTYPE html><style>body{margin:0}</style>"
      u8"<div id=box style=\"margin-left:20px;margin-top:10px;width:50px;height:50px;"
      u8"position:relative;border:5px solid\"></div>"};
    (void)fixture.Document->UpdateLayout();
    auto &box = fixture.ById(u8"box");

    PlatformMouseEvent platform(PointD(32.6, 27.2), PointD(132, 227), MouseButton::Left,
                                PlatformEvent::Type::MousePressed, 1, {PlatformEvent::Modifier::ShiftKey},
                                MonotonicTime::Now(), 1, PointD(3, 4));

    SECTION("enter and leave don't bubble")
    {
      auto enter = MouseEvent::Create(u8"mouseenter", fixture.Frame->View(), platform, {}, {}, 0, nullptr);
      CHECK_FALSE(enter->Bubbles());
      CHECK_FALSE(enter->Cancelable());
      CHECK_FALSE(enter->Composed());
      auto down = MouseEvent::Create(u8"mousedown", fixture.Frame->View(), platform, {}, {}, 1, nullptr);
      CHECK(down->Bubbles());
      CHECK(down->Cancelable());
      CHECK(down->Composed());
      CHECK(down->IsTrusted());
      CHECK(down->ShiftKey());
      CHECK(down->ScreenX() == 132);
      CHECK(down->ClientX() == 32);
      CHECK(down->Detail() == 1);
      CHECK(down->Buttons() == 1);
      // Movement is only kept for moves.
      CHECK(down->MovementX() == 0);
      CHECK(
        MouseEvent::Create(u8"mousemove", fixture.Frame->View(), platform, {}, {}, 0, nullptr)->MovementY()
        == 4);
    }

    SECTION("offsets are relative to the target's padding edge, layer positions to its layer's border box")
    {
      Ref<OffsetRecorder> recorder = CreateRef<OffsetRecorder>();
      box.AddEventListener(u8"mousedown", recorder, false);
      (void)box.DispatchMouseEvent(platform, u8"mousedown", 1);
      // Chrome: 8, 12 (the padding edge is inside the 5px border at 25, 15).
      CHECK(recorder->OffsetX == 8);
      CHECK(recorder->OffsetY == 12);
      CHECK(recorder->LayerX == 12);
      CHECK(recorder->LayerY == 17);
      CHECK(recorder->PageX == 32);
      CHECK(recorder->ClientX == 32);
    }

    SECTION("page zoom scales the page and client coordinates")
    {
      fixture.Frame->SetPageZoomFactor(2);
      (void)fixture.Document->UpdateLayout();
      auto down = MouseEvent::Create(u8"mousedown", fixture.Frame->View(), platform, {}, {}, 1, nullptr);
      CHECK(down->PageX() == 16);
      CHECK(down->ClientX() == 16);
    }
  }

  TEST_CASE("MouseEvent: offsets follow the target's transforms",
            "[DOM][MouseEvent][cssom-view:dom-mouseevent-offsetx]")
  {
    web::tests::PaintFixture fixture {
      u8"<!DOCTYPE html><style>body{margin:0}"
      u8"#p{position:absolute;left:100px;top:100px;transform:scale(2);transform-origin:0 0}"
      u8"#box{width:50px;height:50px;border:5px solid}</style><div id=p><div id=box></div></div>"};
    (void)fixture.Document->UpdateLayout();
    auto &box = fixture.ById(u8"box");
    Ref<OffsetRecorder> recorder = CreateRef<OffsetRecorder>();
    box.AddEventListener(u8"mousedown", recorder, false);

    PlatformMouseEvent platform(PointD(130, 140), PointD(130, 140), MouseButton::Left,
                                PlatformEvent::Type::MousePressed, 1, {}, MonotonicTime::Now(), 1, PointD());
    (void)box.DispatchMouseEvent(platform, u8"mousedown", 1);
    // Chrome: 10, 15, the point in the scaled box's own coordinates; the specification ignores transforms.
    CHECK(recorder->OffsetX == 10);
    CHECK(recorder->OffsetY == 15);
  }

  TEST_CASE("MouseEvent: offsets are the same from the box layout",
            "[DOM][MouseEvent][cssom-view:dom-mouseevent-offsetx]")
  {
    web::tests::PaintFixture fixture {
      u8"<!DOCTYPE html><style>body{margin:0;font:16px/20px 'Liberation Sans'}p{margin:0}</style>"
      u8"<div style=padding:10px>one <span id=inline style='border:3px solid;padding:2px'>two</span></div>"
      u8"<div id=block style='border:5px solid;margin:10px;padding:4px'>block</div>"
      u8"<div style=position:relative;left:20px;top:5px><p id=inRelative>in relative</p></div>"
      u8"<div id=scroller style='height:40px;width:100px;overflow:auto;border:2px solid'>"
      u8"<p>x<p>x<p id=inScroller>y<p>x<p>x</div>"
      u8"<div style=opacity:.5><p id=inOpacity>o</p></div>"
      u8"<div style='transform:translate(30px,10px);width:50px'><p id=inTransform>t</p></div>"
      u8"<table style=border-spacing:3px><tr><td id=cell style='border:2px solid;padding:3px'>cell</table>"
      u8"<svg id=svg width=100 height=60 style='border:4px solid;display:block'><g transform=translate(10,5)>"
      u8"<rect id=rect x=5 y=5 width=20 height=20 /></g></svg><div style=height:900px></div>"};
    auto &document = *fixture.Document;
    auto &settings = document.GetSettings();
    auto restore = MakeScopeExit([&, was = settings.UsesBoxLayout] { settings.UsesBoxLayout = was; });
    (void)document.UpdateLayout();
    fixture.ById(u8"scroller").SetScrollTop(25);
    document.View()->SetScrollPosition({0, 30});
    auto measure = [&](utf8_stringview id, bool usesBoxLayout)
    {
      settings.UsesBoxLayout = usesBoxLayout;
      (void)document.UpdateLayout();
      auto &element = fixture.ById(id);
      REQUIRE((painting::PlacementOf(element) != nullptr) == usesBoxLayout);
      auto box = element.GetBoundingClientRect();
      Ref<OffsetRecorder> recorder = CreateRef<OffsetRecorder>();
      element.AddEventListener(u8"mousedown", recorder, false);
      auto at = PointD(std::floor(box->X()) + 7, std::floor(box->Y()) + 9);
      PlatformMouseEvent platform(at, at, MouseButton::Left, PlatformEvent::Type::MousePressed, 1, {},
                                  MonotonicTime::Now(), 1, PointD());
      (void)element.DispatchMouseEvent(platform, u8"mousedown", 1);
      return std::format("offset {:.0f} {:.0f} layer {} {}", recorder->OffsetX, recorder->OffsetY,
                         recorder->LayerX, recorder->LayerY);
    };
    for (const auto *id : {u8"block", u8"inRelative", u8"inOpacity", u8"inTransform", u8"cell", u8"svg"})
    {
      INFO(std::string(id, id + std::char_traits<char8>::length(id)));
      auto expected = measure(id, false);
      CHECK(measure(id, true) == expected);
    }
    // A scroll container's layer isn't one to measure from, as in Chrome, though the render tree does.
    CHECK(measure(u8"inScroller", true) == "offset 7 9 layer 9 144");
    // From its own padding edge, where the render tree measures from its containing block.
    CHECK(measure(u8"inline", true).starts_with("offset 4 6 "));
    // As in Chrome: from the <svg>'s padding edge, 15 and 10 from the shape.
    CHECK(measure(u8"rect", true).starts_with("offset 22 19 "));
  }
}
