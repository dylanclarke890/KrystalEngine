#include "Krystal.Web/Input/SpatialNavigation/SpatialNavigation.hpp"
#include "catch2/catch_test_macros.hpp"
#include "catch2/generators/catch_generators.hpp"
#include "Krystal.Core/Types/Tuple.hpp"
#include "Krystal.Core/Utils/ScopeExit.hpp"
#include "Krystal.Web.Tests/Rendering/PaintTestUtils.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/HTML/Elements/HTMLElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLInputElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLSelectElement.hpp"
#include "Krystal.Web/HTML/EventLoop/EventLoop.hpp"
#include "Krystal.Web/HTML/Interaction/Focus/FocusAlgorithms.hpp"
#include "Krystal.Web/Input/Internals/EventHandler.hpp"
#include "Krystal.Web/Input/UIEvents/LegacyKeyCodes.hpp"
#include "Krystal.Web/Page/Frame.hpp"
#include "Krystal.Web/Page/FrameView.hpp"
#include "Krystal.Web/Page/Settings.hpp"
#include "Krystal.Web/Painting/Placement/FragmentPlacement.hpp"
#include "Krystal.Web/Platform/Events/PlatformKeyboardEvent.hpp"
#include <format>
#include <string>

namespace krys::web::tests
{
  namespace
  {
    using Direction = html::FocusDirection;

    /// @brief A laid out document in a 400x300 view.
    struct SpatialNavigationFixture : PaintFixture
    {
      explicit SpatialNavigationFixture(utf8_stringview markup) noexcept
          : PaintFixture(u8"<!DOCTYPE html><style>body{margin:0}</style>" + utf8_string(markup), {400, 300})
      {
        (void)Document->UpdateLayout();
      }

      bool Move(Direction direction) noexcept
      {
        return html::FocusAlgorithms::DirectionalNavigation(*Document, direction);
      }

      /// @brief The focused element's id, or "none".
      KRYS_NODISCARD std::string Focused() const noexcept
      {
        auto *element = Document->FocusedElement();
        if (!element)
        {
          return "none";
        }
        auto id = element->GetAttribute(u8"id").value_or(DOMString());
        return std::string(id.begin(), id.end());
      }

      void Focus(utf8_stringview id) noexcept
      {
        Downcast<HTMLElement>(ById(id)).Focus();
      }

      bool Key(utf8_string key, int32 keyCode, EnumSet<PlatformEvent::Modifier> modifiers = {}) noexcept
      {
        return Frame->GetEventHandler().KeyEvent(
          PlatformKeyboardEvent(PlatformEvent::Type::KeyDown, u8"", u8"", krys::move(key), u8"", keyCode,
                                false, false, false, modifiers, MonotonicTime::Now()));
      }
    };

    /// @brief Turns spatial navigation on while it lives (the settings are shared).
    /// @brief The keyboard scrolling at once, for what's about where it goes rather than how.
    struct ScrollAnimatorOff
    {
      Settings &Value;

      explicit ScrollAnimatorOff(Settings &settings) noexcept : Value(settings)
      {
        Value.ScrollAnimatorEnabled = false;
      }

      ~ScrollAnimatorOff() noexcept
      {
        Value.ScrollAnimatorEnabled = true;
      }
    };

    struct SpatialNavigationOn
    {
      Settings &Value;

      explicit SpatialNavigationOn(Settings &settings) noexcept : Value(settings)
      {
        Value.SpatialNavigationEnabled = true;
      }

      ~SpatialNavigationOn() noexcept
      {
        Value.SpatialNavigationEnabled = false;
      }
    };

    /// @brief Absolutely positioned 40x40 buttons named by their ids, at the given positions.
    KRYS_NODISCARD utf8_string Buttons(std::initializer_list<Tuple<const char *, int32, int32>> buttons)
    {
      std::string markup =
        "<style>button{position:absolute;width:40px;height:40px;padding:0;border:0}</style>";
      for (const auto &[id, x, y] : buttons)
      {
        markup += std::string("<button id=") + id + " style=left:" + std::to_string(x)
                  + "px;top:" + std::to_string(y) + "px></button>";
      }
      return utf8_string(markup.begin(), markup.end());
    }
  }

  TEST_CASE("SpatialNavigation: the focus moves by direction", "[Page][SpatialNavigation]")
  {
    SECTION("about a grid, from the edge of the view")
    {
      SpatialNavigationFixture fixture {Buttons(
        {{"a", 20, 20}, {"b", 100, 20}, {"c", 180, 20}, {"d", 20, 100}, {"e", 100, 100}, {"f", 180, 100}})};
      // With nothing focused, it starts from the edge it moves away from.
      CHECK(fixture.Move(Direction::Down));
      CHECK(fixture.Focused() == "a");
      CHECK(fixture.Document->FocusedElement()->HasFocusVisible());
      CHECK(fixture.Move(Direction::Right));
      CHECK(fixture.Focused() == "b");
      CHECK(fixture.Move(Direction::Down));
      CHECK(fixture.Focused() == "e");
      CHECK(fixture.Move(Direction::Right));
      CHECK(fixture.Focused() == "f");
      CHECK(fixture.Move(Direction::Left));
      CHECK(fixture.Focused() == "e");
      CHECK(fixture.Move(Direction::Up));
      CHECK(fixture.Focused() == "b");

      // At the edge there's nothing to move to, and the view can't scroll.
      CHECK_FALSE(fixture.Move(Direction::Up));
      CHECK(fixture.Focused() == "b");
    }

    SECTION("an aligned element wins over a nearer one that isn't")
    {
      // `far` is level with `start`; `near` is closer but entirely below it.
      SpatialNavigationFixture fixture {Buttons({{"start", 20, 20}, {"near", 80, 80}, {"far", 200, 20}})};
      fixture.Focus(u8"start");
      CHECK(fixture.Move(Direction::Right));
      CHECK(fixture.Focused() == "far");
    }

    SECTION("of elements that overlap, the one on top")
    {
      SpatialNavigationFixture fixture {Buttons({{"start", 20, 20}, {"under", 100, 20}, {"over", 110, 20}})
                                        + u8"<style>#over{z-index:1}</style>"};
      fixture.Focus(u8"start");
      CHECK(fixture.Move(Direction::Right));
      CHECK(fixture.Focused() == "over");
    }

    SECTION("an element out of view: the view scrolls a line at a time until it's in view")
    {
      SpatialNavigationFixture fixture {Buttons({{"top", 20, 20}, {"bottom", 20, 400}})
                                        + u8"<div style=height:1000px></div>"};
      auto &view = *fixture.Frame->View();
      fixture.Focus(u8"top");
      CHECK(fixture.Move(Direction::Down));
      CHECK(fixture.Focused() == "top");
      CHECK(view.GetScrollPosition() == ScrollPosition(0, 40));
      CHECK(fixture.Move(Direction::Down));
      CHECK(fixture.Focused() == "top");
      CHECK(view.GetScrollPosition() == ScrollPosition(0, 80));
      // Within a line of the view, it's focused (and scrolled into view).
      CHECK(fixture.Move(Direction::Down));
      CHECK(fixture.Focused() == "bottom");
      html::EventLoop::Current().RunUntilIdle();
      CHECK(view.GetScrollPosition().Y() > 80);
    }

    SECTION("nothing in the direction: the view scrolls")
    {
      SpatialNavigationFixture fixture {Buttons({{"only", 20, 20}}) + u8"<div style=height:1000px></div>"};
      fixture.Focus(u8"only");
      CHECK(fixture.Move(Direction::Down));
      CHECK(fixture.Frame->View()->GetScrollPosition() == ScrollPosition(0, 40));
      CHECK(fixture.Focused() == "only");
    }

    SECTION("into and out of a scrollable box")
    {
      SpatialNavigationFixture fixture {
        u8"<style>button{display:block;width:40px;height:40px;margin:0;padding:0;border:0}</style>"
        u8"<button id=above></button>"
        u8"<div id=box style=height:100px;width:100px;overflow:auto>"
        u8"<button id=first></button><div style=height:50px></div><button id=last></button></div>"
        u8"<button id=below></button>"};
      auto &box = fixture.ById(u8"box");
      fixture.Focus(u8"above");
      CHECK(fixture.Move(Direction::Down));
      CHECK(fixture.Focused() == "first");
      // `last` is partly in the box's visible part, so it's focused.
      CHECK(fixture.Move(Direction::Down));
      CHECK(fixture.Focused() == "last");
      // With nothing more below it in the box, the box scrolls (to its end), and then the focus leaves it.
      CHECK(fixture.Move(Direction::Down));
      CHECK(fixture.Focused() == "last");
      CHECK(box.ScrollTop() == 30);
      CHECK(fixture.Move(Direction::Down));
      CHECK(fixture.Focused() == "below");
      CHECK(fixture.Move(Direction::Up));
      CHECK(fixture.Focused() == "last");
    }

    SECTION("an image map's areas")
    {
      SpatialNavigationFixture fixture {
        u8"<img usemap=#m width=200 height=40 style=display:block;margin-top:20px>"
        u8"<map name=m><area id=left href=#a shape=rect coords=0,0,80,40>"
        u8"<area id=right href=#b shape=rect coords=120,0,200,40></map>"};
      CHECK(fixture.Move(Direction::Right));
      CHECK(fixture.Focused() == "left");
      CHECK(fixture.Move(Direction::Right));
      CHECK(fixture.Focused() == "right");
      CHECK(fixture.Move(Direction::Left));
      CHECK(fixture.Focused() == "left");
    }
  }

  TEST_CASE("SpatialNavigation: the arrow keys under the setting", "[Page][SpatialNavigation]")
  {
    SECTION("they scroll without it, and move the focus with it")
    {
      SpatialNavigationFixture fixture {Buttons({{"a", 20, 20}, {"b", 20, 100}})
                                        + u8"<div style=height:1000px></div>"};
      fixture.Focus(u8"a");
      ScrollAnimatorOff animatorOff {fixture.Document->GetSettings()};
      CHECK(fixture.Key(u8"ArrowDown", vk::Down));
      CHECK(fixture.Focused() == "a");
      CHECK(fixture.Frame->View()->GetScrollPosition() == ScrollPosition(0, 40));
      fixture.Frame->View()->SetScrollPosition({});

      SpatialNavigationOn on {fixture.Document->GetSettings()};
      CHECK(fixture.Key(u8"ArrowDown", vk::Down));
      CHECK(fixture.Focused() == "b");
      CHECK(fixture.Frame->View()->GetScrollPosition() == ScrollPosition());
      CHECK(fixture.Key(u8"ArrowUp", vk::Up));
      CHECK(fixture.Focused() == "a");
      // Not with modifiers.
      CHECK_FALSE(fixture.Key(u8"ArrowDown", vk::Down, {PlatformEvent::Modifier::ShiftKey}));
      CHECK(fixture.Focused() == "a");
    }

    SECTION("radios move the focus without checking")
    {
      SpatialNavigationFixture fixture {u8"<input type=radio name=r id=one checked style=display:block>"
                                        u8"<input type=radio name=r id=two style=display:block>"};
      fixture.Focus(u8"one");
      SpatialNavigationOn on {fixture.Document->GetSettings()};
      CHECK(fixture.Key(u8"ArrowDown", vk::Down));
      CHECK(fixture.Focused() == "two");
      CHECK(Downcast<HTMLInputElement>(fixture.ById(u8"one")).Checked());
      CHECK_FALSE(Downcast<HTMLInputElement>(fixture.ById(u8"two")).Checked());
    }

    SECTION("a list box changes its selection until it reaches its end, then the focus moves")
    {
      SpatialNavigationFixture fixture {
        u8"<select id=list size=3 style=display:block><option>A<option>B</select>"
        u8"<button id=after style=display:block;width:40px;height:40px></button>"};
      auto &list = Downcast<HTMLSelectElement>(fixture.ById(u8"list"));
      list.Focus();
      SpatialNavigationOn on {fixture.Document->GetSettings()};
      CHECK(fixture.Key(u8"ArrowDown", vk::Down));
      CHECK(list.SelectedIndex() == 0);
      CHECK(fixture.Key(u8"ArrowDown", vk::Down));
      CHECK(list.SelectedIndex() == 1);
      CHECK(fixture.Focused() == "list");
      // At the last option, Down moves the focus on.
      CHECK(fixture.Key(u8"ArrowDown", vk::Down));
      CHECK(fixture.Focused() == "after");
    }
  }

  TEST_CASE("SpatialNavigation: goes the same way about the box layout", "[Page][SpatialNavigation]")
  {
    auto page = GENERATE(
      as<utf8_string> {},
      u8"<p>some <a href=x id=a>link</a> and <a href=x id=b>another that</a> goes <a href=x id=c>on</a></p>"
      u8"<p style=width:120px>a <a href=x id=d>link that wraps over lines</a> <a href=x id=e>next</a></p>",
      u8"<button id=a>a</button><div style='width:150px;height:60px;overflow:auto'><button id=b>b</button>"
      u8"<div style=height:150px></div><button id=c>c</button></div><button id=d>d</button>",
      u8"<button id=a>a</button><div style='width:100px;height:40px;overflow:hidden'><button id=b>b</button>"
      u8"<div style=height:90px></div><button id=c>c</button></div><button id=d>d</button>",
      u8"<button id=a>a</button><div style='transform:translate(80px,40px) rotate(20deg);width:90px'>"
      u8"<button id=b>b</button> <button id=c>c</button></div><button id=d>d</button>",
      u8"<div style='width:120px;overflow:auto;white-space:nowrap'><button id=a>a</button>"
      u8"<span style='padding-left:200px'></span><button id=b>b</button></div><button id=c>c</button>",
      u8"<table><tr><td><button id=a>a</button><td><button id=b>b</button><tr><td><button id=c>c</button>"
      u8"<td><button id=d>d</button></table><div style=height:500px></div><button id=e>e</button>",
      u8"<img usemap=#m width=120 height=80 style='border:4px solid'><map name=m>"
      u8"<area id=a href=x shape=rect coords=0,0,40,40><area id=b href=x shape=circle coords=90,30,20>"
      u8"<area id=c href=x shape=rect coords=0,50,40,80></map><button id=d>d</button>");
    INFO(std::string(page.begin(), page.end()));
    auto walk = [&](bool usesBoxLayout)
    {
      SpatialNavigationFixture fixture {page};
      auto &settings = fixture.Document->GetSettings();
      SpatialNavigationOn on {settings};
      auto restore = MakeScopeExit([&, was = settings.UsesBoxLayout] { settings.UsesBoxLayout = was; });
      settings.UsesBoxLayout = usesBoxLayout;
      (void)fixture.Document->UpdateLayout();
      REQUIRE((painting::PlacementOf(*fixture.Document->Body()) != nullptr) == usesBoxLayout);
      std::string found;
      using enum Direction;
      for (auto direction :
           {Down, Right, Right, Down, Down,  Left,  Down,  Down,  Down, Down, Right, Up,   Up,
            Left, Up,    Up,    Up,   Right, Right, Right, Right, Left, Left, Left,  Left, Down})
      {
        auto moved = fixture.Move(direction);
        (void)fixture.Document->UpdateLayout();
        found += std::format("{}{}:{}", moved ? "" : "!", fixture.Focused(),
                             fixture.Document->View()->GetScrollPosition().Y());
        for (auto child = fixture.Document->Body()->FirstElementChild(); child;
             child = child->NextElementSibling())
        {
          if (child->ScrollLeft() || child->ScrollTop())
          {
            found += std::format("({},{})", child->ScrollLeft(), child->ScrollTop());
          }
        }
        found += " ";
      }
      return found;
    };
    auto expected = walk(false);
    CHECK(walk(true) == expected);
  }

  // (The render tree says that it scrolled right when there's nowhere to go, and can't scroll left.)
  TEST_CASE("SpatialNavigation: a box scrolls from right to left in the box layout",
            "[Page][SpatialNavigation]")
  {
    SpatialNavigationFixture fixture {
      u8"<div id=box style='direction:rtl;width:120px;overflow:auto;white-space:nowrap'>"
      u8"<button id=a>a</button><span style='padding-left:200px'></span></div>"};
    auto &settings = fixture.Document->GetSettings();
    auto restore = MakeScopeExit([&, was = settings.UsesBoxLayout] { settings.UsesBoxLayout = was; });
    settings.UsesBoxLayout = true;
    (void)fixture.Document->UpdateLayout();
    auto &box = fixture.ById(u8"box");
    CHECK_FALSE(CanScrollInDirection(box, Direction::Right));
    CHECK(CanScrollInDirection(box, Direction::Left));
    box.SetScrollLeft(-1'000);
    (void)fixture.Document->UpdateLayout();
    CHECK(CanScrollInDirection(box, Direction::Right));
    CHECK_FALSE(CanScrollInDirection(box, Direction::Left));
  }

  TEST_CASE("SpatialNavigation: what's scrolled out of sight is off screen", "[Page][SpatialNavigation]")
  {
    SpatialNavigationFixture fixture {
      u8"<style>button{width:20px;height:20px;padding:0;border:0;display:inline-block}</style>"
      u8"<div id=across style='width:120px;overflow:auto;white-space:nowrap'><button id=a>a</button>"
      u8"<span style='padding-left:300px'></span></div>"
      u8"<div id=down style='width:120px;height:60px;overflow:auto'><button id=b>b</button>"
      u8"<div style=height:300px></div></div>"};
    auto &settings = fixture.Document->GetSettings();
    auto restore = MakeScopeExit([&, was = settings.UsesBoxLayout] { settings.UsesBoxLayout = was; });
    auto areOffScreen = [&](bool usesBoxLayout)
    {
      settings.UsesBoxLayout = usesBoxLayout;
      std::string found;
      for (auto position : {0, 10, 19, 21, 80})
      {
        (void)fixture.Document->UpdateLayout();
        fixture.ById(u8"across").SetScrollLeft(position);
        fixture.ById(u8"down").SetScrollTop(position);
        (void)fixture.Document->UpdateLayout();
        found += std::format("{}{} ", HasOffscreenRect(fixture.ById(u8"a")) ? "off" : "on",
                             HasOffscreenRect(fixture.ById(u8"b")) ? "off" : "on");
      }
      return found;
    };
    CHECK(areOffScreen(true) == "onon onon onon offoff offoff ");
    CHECK(areOffScreen(false) == "onon onon onon offoff offoff ");
  }
}
