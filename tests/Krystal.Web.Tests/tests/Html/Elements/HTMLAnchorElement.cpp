#include "Krystal.Web/Html/Elements/HTMLAnchorElement.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Loader/NavigationTestUtils.hpp"
#include "Krystal.Web/Dom/Events/EventListenerHandle.hpp"
#include "Krystal.Web/Dom/Nodes/Text.hpp"
#include "Krystal.Web/Html/Elements/HTMLAreaElement.hpp"
#include "Krystal.Web/Html/Elements/HTMLImageElement.hpp"
#include "Krystal.Web/Html/Interaction/DragAndDrop/DragController.hpp"
#include "Krystal.Web/Input/Internals/EventHandler.hpp"
#include "Krystal.Web/Input/PointerEvents/MouseEvent.hpp"
#include "Krystal.Web/Input/UIEvents/KeyboardEvent.hpp"
#include "Krystal.Web/Page/Frame.hpp"
#include "Krystal.Web/Page/Settings.hpp"

namespace krys::web::html::tests
{
  using web::tests::NavigationFixture;
  using web::tests::Str;

  namespace
  {
    /// @brief Dispatches a trusted-looking click of @p button at @p target, with Ctrl held if @p ctrlKey and
    /// Shift if @p shiftKey.
    void DispatchClick(Element &target, int16 button = 0, bool ctrlKey = false,
                       bool shiftKey = false) noexcept
    {
      MouseEventInit init;
      init.Bubbles = true;
      init.Cancelable = true;
      init.Composed = true;
      init.Button = button;
      init.CtrlKey = ctrlKey;
      init.ShiftKey = shiftKey;
      auto type = button == 0 ? DOMStringAtom(u8"click") : DOMStringAtom(u8"auxclick");
      (void)target.DispatchEvent(*CreateRef<MouseEvent>(type, init));
    }

    /// @brief Dispatches a mouse press at @p target, with Shift held if @p shiftKey.
    void MouseDown(Element &target, bool shiftKey) noexcept
    {
      MouseEventInit init;
      init.Bubbles = true;
      init.Cancelable = true;
      init.ShiftKey = shiftKey;
      (void)target.DispatchEvent(*CreateRef<MouseEvent>(u8"mousedown", init));
    }
  }

  TEST_CASE("HTMLAnchorElement: a click follows the link", "[HTML][HTMLAnchorElement]")
  {
    NavigationFixture fixture(
      u8R"(<a id=a href="next.html"><span id=inner>Next</span></a><a id=plain>No href</a>
      <a id=blank href="https://other.test/" target=_blank>Blank</a>
      <a id=named href="x.html" target=results rel="noopener">Named</a>
      <a id=dl href="file.zip" download="saved.zip" target=_blank>Download</a>)");

    SECTION("the host is asked, with the action")
    {
      DispatchClick(fixture.ById(u8"inner"), 0, true);
      REQUIRE(fixture.Navigations().size() == 1);
      auto &navigation = fixture.Navigations()[0];
      CHECK(navigation.Url == "https://example.com/dir/next.html");
      CHECK(navigation.HttpMethod == "GET");
      CHECK_FALSE(navigation.IsNewWindow);
      CHECK(navigation.Action.Type() == NavigationType::LinkClicked);
      CHECK(navigation.Action.SourceElement() == &fixture.ById(u8"a"));
      REQUIRE(navigation.Action.GetMouseEventData());
      CHECK(navigation.Action.GetMouseEventData()->Button == MouseButton::Left);
      REQUIRE(navigation.Action.KeyStateEventData());
      CHECK(navigation.Action.KeyStateEventData()->CtrlKey);
      CHECK_FALSE(navigation.Action.KeyStateEventData()->ShiftKey);
      // Another document isn't loaded yet, so the page stays.
      CHECK(fixture.DocumentUrl() == "https://example.com/dir/page.html");
    }

    SECTION("a link without href isn't followed")
    {
      DispatchClick(fixture.ById(u8"plain"));
      CHECK(fixture.Navigations().empty());
    }

    SECTION("a canceled click isn't followed")
    {
      auto handle =
        fixture.ById(u8"a").AddEventListener(u8"click", [](Event &event) { event.PreventDefault(); });
      DispatchClick(fixture.ById(u8"inner"));
      CHECK(fixture.Navigations().empty());
    }

    SECTION("a target naming another browsing context asks for a new window")
    {
      DispatchClick(fixture.ById(u8"blank"));
      REQUIRE(fixture.Navigations().size() == 1);
      CHECK(fixture.Navigations()[0].IsNewWindow);
      CHECK(fixture.Navigations()[0].NewWindowName == "_blank");

      DispatchClick(fixture.ById(u8"named"));
      REQUIRE(fixture.Navigations().size() == 2);
      CHECK(fixture.Navigations()[1].NewWindowName == "results");
    }

    SECTION("a download ignores the target")
    {
      DispatchClick(fixture.ById(u8"dl"));
      REQUIRE(fixture.Navigations().size() == 1);
      CHECK_FALSE(fixture.Navigations()[0].IsNewWindow);
      CHECK(fixture.Navigations()[0].Action.DownloadAttribute() == u8"saved.zip");
    }

    SECTION("the document's base target applies to links without one")
    {
      auto base = fixture.Document->CreateElement(u8"base").ReleaseValue();
      (void)base->SetAttribute(u8"target", u8"side");
      REQUIRE_FALSE(fixture.ById(u8"a").ParentNode()->AppendChild(*base).HasException());
      DispatchClick(fixture.ById(u8"inner"));
      REQUIRE(fixture.Navigations().size() == 1);
      CHECK(fixture.Navigations()[0].NewWindowName == "side");
    }

    SECTION("the middle button follows it too, and the host sees which button")
    {
      DispatchClick(fixture.ById(u8"inner"), 1);
      REQUIRE(fixture.Navigations().size() == 1);
      CHECK(fixture.Navigations()[0].Action.GetMouseEventData().value().Button == MouseButton::Middle);
      // The right button doesn't.
      DispatchClick(fixture.ById(u8"inner"), 2);
      CHECK(fixture.Navigations().size() == 1);
    }
  }

  TEST_CASE("HTMLAnchorElement: links in editable content follow the editable link behaviour",
            "[HTML][HTMLAnchorElement]")
  {
    NavigationFixture fixture(u8R"(<div contenteditable><a id=a href="next.html">Next</a></div>)");
    auto settings = Settings::Create();
    fixture.Document->SetSettings(Ref<Settings>(settings));
    auto &a = fixture.Get<HTMLAnchorElement>(u8"a");

    SECTION("by default, they never act as links")
    {
      DispatchClick(a);
      DispatchClick(a, 0, false, true);
      CHECK(fixture.Navigations().empty());
      MouseDown(a, true);
      CHECK_FALSE(a.IsLiveLink());
      CHECK_FALSE(IsDraggableLink(a));
    }

    SECTION("always")
    {
      settings->EditableLinkBehavior = EditableLinkBehavior::AlwaysLive;
      DispatchClick(a);
      CHECK(fixture.Navigations().size() == 1);
      MouseDown(a, false);
      CHECK(IsDraggableLink(a));
    }

    SECTION("only with the shift key")
    {
      settings->EditableLinkBehavior = EditableLinkBehavior::OnlyLiveWithShiftKey;
      DispatchClick(a);
      CHECK(fixture.Navigations().empty());
      DispatchClick(a, 0, false, true);
      CHECK(fixture.Navigations().size() == 1);

      // A drag takes the shift key from the press that starts it.
      MouseDown(a, false);
      CHECK_FALSE(IsDraggableLink(a));
      MouseDown(a, true);
      CHECK(IsDraggableLink(a));
    }
  }

  TEST_CASE("HTMLAnchorElement: Enter follows a focused link", "[HTML][HTMLAnchorElement]")
  {
    NavigationFixture fixture(u8R"(<a id=a href="other.html">Other</a>)");
    auto &a = fixture.Get<HTMLAnchorElement>(u8"a");
    (void)fixture.Document->UpdateLayoutIgnorePendingStylesheets();
    a.Focus();
    REQUIRE(a.Focused());

    KeyboardEventInit init;
    init.Bubbles = true;
    init.Cancelable = true;
    init.Key = u8"Enter";
    init.ShiftKey = true;
    (void)a.DispatchEvent(*CreateRef<KeyboardEvent>(u8"keydown", init));

    REQUIRE(fixture.Navigations().size() == 1);
    auto &navigation = fixture.Navigations()[0];
    CHECK(navigation.Url == "https://example.com/dir/other.html");
    // The simulated click's underlying key press has the modifiers.
    REQUIRE(navigation.Action.KeyStateEventData());
    CHECK(navigation.Action.KeyStateEventData()->ShiftKey);
  }

  TEST_CASE("HTMLAreaElement: a click follows the link", "[HTML][HTMLAreaElement]")
  {
    NavigationFixture fixture(
      u8R"(<map name=m><area id=area href="area.html" target=_self><area id=nohref></map>)");
    DispatchClick(fixture.ById(u8"area"));
    REQUIRE(fixture.Navigations().size() == 1);
    CHECK(fixture.Navigations()[0].Url == "https://example.com/dir/area.html");
    CHECK_FALSE(fixture.Navigations()[0].IsNewWindow);

    DispatchClick(fixture.ById(u8"nohref"));
    CHECK(fixture.Navigations().size() == 1);
  }

  TEST_CASE("HTMLAnchorElement: following a link to its URL with a suffix",
            "[HTML][HTMLAnchorElement][html:the-a-element][html:following-hyperlinks-2]")
  {
    NavigationFixture fixture(
      u8R"(<style>body { margin: 0 } img { display: block; width: 100px; height: 50px }</style>
      <a id=map href="map.html#f"><img id=image ismap></a><a id=bad href="http://[bad">Bad</a>)");
    (void)fixture.Document->UpdateLayoutIgnorePendingStylesheets();

    SECTION("a URL that doesn't parse isn't followed")
    {
      DispatchClick(fixture.ById(u8"bad"));
      CHECK(fixture.Navigations().empty());
    }

    SECTION("a click on a server-side image map adds where it clicked, after the fragment")
    {
      auto event = [](PlatformEvent::Type type)
      {
        return PlatformMouseEvent(PointD(30, 10), PointD(30, 10), MouseButton::Left, type, 1, {},
                                  MonotonicTime::Now());
      };
      auto &handler = fixture.Frame->GetEventHandler();
      (void)handler.HandleMousePressEvent(event(PlatformEvent::Type::MousePressed));
      (void)handler.HandleMouseReleaseEvent(event(PlatformEvent::Type::MouseReleased));
      REQUIRE(fixture.Navigations().size() == 1);
      CHECK(fixture.Navigations()[0].Url == "https://example.com/dir/map.html#f?30,10");
    }

    SECTION("an untrusted click on a server-side image map adds 0,0")
    {
      DispatchClick(fixture.ById(u8"image"));
      REQUIRE(fixture.Navigations().size() == 1);
      CHECK(fixture.Navigations()[0].Url == "https://example.com/dir/map.html#f?0,0");
    }
  }

  TEST_CASE("HTMLAnchorElement: the rest of its interface",
            "[HTML][HTMLAnchorElement][html:dom-a-text][html:dom-draggable][html:attr-draggable]"
            "[html:attr-draggable-auto-state]")
  {
    NavigationFixture fixture(
      u8R"(<a id=a href="x" target=t hreflang=fr type="text/html" rel="noreferrer">A<b>a</b></a>
      <a id=b>B</a><img id=img src="i.png">)");
    auto &a = fixture.Get<HTMLAnchorElement>(u8"a");
    CHECK(Str(a.Target()) == "t");
    CHECK(Str(a.HrefLang()) == "fr");
    CHECK(Str(a.Type()) == "text/html");
    CHECK(Str(a.Text()) == "Aa");
    CHECK(a.IsInteractiveContent());
    CHECK(a.Draggable());

    auto &b = fixture.Get<HTMLAnchorElement>(u8"b");
    CHECK_FALSE(b.IsInteractiveContent());
    CHECK_FALSE(b.Draggable());
    CHECK(fixture.Get<HTMLImageElement>(u8"img").Draggable());

    b.Target(u8"_top");
    CHECK(b.GetAttribute(u8"target") == u8"_top");

    // Setting text replaces the children with a text node.
    REQUIRE_FALSE(a.Text(u8"New").HasException());
    CHECK(Str(a.Text()) == "New");
    REQUIRE(a.FirstChild());
    CHECK(a.FirstChild() == a.LastChild());
    CHECK(Is<web::Text>(*a.FirstChild()));
  }

  TEST_CASE("HTMLImageElement::IsServerMap", "[HTML][HTMLImageElement]")
  {
    NavigationFixture fixture(u8R"(<img id=plain><img id=ismap ismap><img id=client ismap usemap="#m">
      <img id=empty ismap usemap="">)");
    CHECK_FALSE(fixture.Get<HTMLImageElement>(u8"plain").IsServerMap());
    CHECK(fixture.Get<HTMLImageElement>(u8"ismap").IsServerMap());
    CHECK_FALSE(fixture.Get<HTMLImageElement>(u8"client").IsServerMap());
    CHECK_FALSE(fixture.Get<HTMLImageElement>(u8"empty").IsServerMap());
  }
}
