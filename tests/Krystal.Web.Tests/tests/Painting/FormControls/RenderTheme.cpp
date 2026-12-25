#include "Krystal.Web/Painting/FormControls/RenderTheme.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/CSS/ResolverTestUtils.hpp"
#include "Krystal.Web.Tests/Editing/EditorTestUtils.hpp"
#include "Krystal.Web.Tests/Rendering/PaintTestUtils.hpp"
#include "Krystal.Web.Tests/StringTestUtils.hpp"
#include "Krystal.Web/CSS/Borders/Computed/BordersQueries.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/Graphics/Controls/MeterPart.hpp"
#include "Krystal.Web/Graphics/Controls/ProgressBarPart.hpp"
#include "Krystal.Web/Graphics/Controls/SliderTrackPart.hpp"
#include "Krystal.Web/HTML/Elements/HTMLInputElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLProgressElement.hpp"
#include "Krystal.Web/Rendering/RenderBox.hpp"

namespace krys::web::tests
{
  using css::ColorOption;
  using css::ColorOptions;
  using css::KeywordId;
  using css::tests::ResolverFixture;

  namespace
  {
    // The colour's sRGB components, without its flags (the theme's colours are semantic).
    KRYS_NODISCARD SRGBA<uint8> Components(const Colour &color) noexcept
    {
      return color.ToColourTypeLossy<SRGBA<uint8>>();
    }

    KRYS_NODISCARD SRGBA<uint8> SystemColor(KeywordId keyword, ColorOptions options) noexcept
    {
      return Components(RenderTheme::Singleton().SystemColor(keyword, options));
    }
  }

  TEST_CASE("RenderTheme: system colours", "[Rendering][RenderTheme]")
  {
    SECTION("CSS Color 4 system colours, Adwaita's where it has its own")
    {
      CHECK(SystemColor(KeywordId::Canvas, {}) == SRGBA<uint8> {255, 255, 255});
      CHECK(SystemColor(KeywordId::Canvas, ColorOption::UseDarkAppearance) == SRGBA<uint8> {30, 30, 30});
      CHECK(SystemColor(KeywordId::Canvastext, {}) == SRGBA<uint8> {0, 0, 0});
      CHECK(SystemColor(KeywordId::Canvastext, ColorOption::UseDarkAppearance)
            == SRGBA<uint8> {255, 255, 255});
      CHECK(SystemColor(KeywordId::Buttonface, {}) == Components(Colour::lightGray));
      CHECK(SystemColor(KeywordId::Buttontext, {}) == SRGBA<uint8> {0, 0, 0, 204});
      CHECK(SystemColor(KeywordId::Highlight, {}) == SRGBA<uint8> {52, 132, 228});
      CHECK(SystemColor(KeywordId::Mark, {}) == Components(Colour::yellow));
      CHECK(SystemColor(KeywordId::Graytext, {}) == SRGBA<uint8> {0, 0, 0, 102});
      CHECK(SystemColor(KeywordId::Field, ColorOption::UseDarkAppearance) == SRGBA<uint8> {45, 45, 45});
      CHECK(SystemColor(KeywordId::Accentcolor, {}) == SRGBA<uint8> {0, 122, 255});
      CHECK(SystemColor(KeywordId::Text, {}) == SRGBA<uint8> {0, 0, 0});
    }

    SECTION("Links depend on the appearance and visited state")
    {
      CHECK(SystemColor(KeywordId::Linktext, {}) == SRGBA<uint8> {0, 0, 238});
      CHECK(SystemColor(KeywordId::Linktext, ColorOption::UseDarkAppearance) == SRGBA<uint8> {158, 158, 255});
      CHECK(SystemColor(KeywordId::Visitedtext, {}) == SRGBA<uint8> {85, 26, 139});
      CHECK(SystemColor(KeywordId::Activetext, {}) == Components(Colour::red));
      CHECK(SystemColor(KeywordId::WebkitActivelink, ColorOption::UseDarkAppearance)
            == SRGBA<uint8> {255, 158, 158});

      CHECK(SystemColor(KeywordId::WebkitLink, {}) == SystemColor(KeywordId::Linktext, {}));
    }

    SECTION("Deprecated system colours map to their replacements")
    {
      CHECK(SystemColor(KeywordId::Activeborder, {}) == SystemColor(KeywordId::Buttonborder, {}));
      CHECK(SystemColor(KeywordId::Buttonshadow, {}) == SystemColor(KeywordId::Buttonface, {}));
      CHECK(SystemColor(KeywordId::Inactivecaptiontext, {}) == SystemColor(KeywordId::Graytext, {}));
      CHECK(SystemColor(KeywordId::Menu, {}) == SystemColor(KeywordId::Canvas, {}));
      CHECK(SystemColor(KeywordId::Windowtext, {}) == SystemColor(KeywordId::Canvastext, {}));
    }

    SECTION("Anything else is the invalid colour")
    {
      auto &theme = RenderTheme::Singleton();
      CHECK_FALSE(theme.SystemColor(KeywordId::Red, {}).IsValid());
      CHECK_FALSE(theme.SystemColor(KeywordId::Currentcolor, {}).IsValid());
      CHECK_FALSE(theme.SystemColor(KeywordId::InternalDocumentTextColor, {}).IsValid());
    }
  }

  TEST_CASE("RenderTheme: selection and focus ring colours", "[Rendering][RenderTheme]")
  {
    auto &theme = RenderTheme::Singleton();

    // The accent colour at 30% over white for the active selection; a translucent grey for the inactive one.
    CHECK(Components(theme.ActiveSelectionBackgroundColor({}))
          == Components(theme.TransformSelectionBackgroundColor(
            Colour(SRGBA<uint8> {52, 132, 228}).ColourWithAlphaMultipliedBy(0.3f), {})));
    CHECK_FALSE(theme.ActiveSelectionForegroundColor({}).IsValid());

    // Selection backgrounds are whitened: an opaque colour becomes the most transparent (60% to 80%) that
    // looks the same over white, keeping its semantic flag; translucent ones are left alone.
    CHECK(Components(theme.TransformSelectionBackgroundColor(Colour::red, {}))
          == SRGBA<uint8> {255, 0, 0, 204});
    CHECK(theme.TransformSelectionBackgroundColor(Colour::white, {}).AlphaByte() == 153);
    CHECK(Components(theme.TransformSelectionBackgroundColor(SRGBA<uint8> {1, 2, 3, 4}, {}))
          == SRGBA<uint8> {1, 2, 3, 4});
    CHECK(
      theme.TransformSelectionBackgroundColor(Colour {Colour::red, ColourFlag::Semantic}, {}).IsSemantic());

    // The focus ring is the accent colour at 80%.
    CHECK(Components(theme.FocusRingColor({})) == SRGBA<uint8> {52, 132, 228, 204});

    // List boxes select in translucent black, or white when dark.
    CHECK(Components(theme.ActiveListBoxSelectionForegroundColor(ColorOption::UseDarkAppearance))
          == SRGBA<uint8> {255, 255, 255});
  }

  namespace
  {
    KRYS_NODISCARD const css::ComputedStyle &StyleOf(EditorFixture &fixture, DOMStringView id) noexcept
    {
      return fixture.ById(id).Renderer()->Style();
    }
  }

  TEST_CASE("RenderTheme: appearance and the adjusted styles", "[Rendering][RenderTheme]")
  {
    EditorFixture fixture(u8"<input type=checkbox id=check style=padding:5px;border:3px solid red>"
                          u8"<input type=radio id=radio><button id=button>Go</button>"
                          u8"<input id=field><input type=range id=range><select id=select></select>"
                          u8"<select id=list size=3></select><textarea id=area></textarea>"
                          u8"<progress id=progress></progress><meter id=meter></meter>"
                          u8"<input type=hidden id=hidden><div id=div style=appearance:auto></div>");

    // Each control's own appearance.
    CHECK(StyleOf(fixture, u8"check").UsedAppearance() == css::computed::Appearance::Checkbox);
    CHECK(StyleOf(fixture, u8"radio").UsedAppearance() == css::computed::Appearance::Radio);
    CHECK(StyleOf(fixture, u8"button").UsedAppearance() == css::computed::Appearance::Button);
    CHECK(StyleOf(fixture, u8"field").UsedAppearance() == css::computed::Appearance::TextField);
    CHECK(StyleOf(fixture, u8"range").UsedAppearance() == css::computed::Appearance::SliderHorizontal);
    CHECK(StyleOf(fixture, u8"select").UsedAppearance() == css::computed::Appearance::Menulist);
    CHECK(StyleOf(fixture, u8"list").UsedAppearance() == css::computed::Appearance::Listbox);
    CHECK(StyleOf(fixture, u8"area").UsedAppearance() == css::computed::Appearance::TextArea);
    CHECK(StyleOf(fixture, u8"progress").UsedAppearance() == css::computed::Appearance::ProgressBar);
    CHECK(StyleOf(fixture, u8"meter").UsedAppearance() == css::computed::Appearance::Meter);
    // An element that isn't a control has none, whatever `appearance` says.
    CHECK(StyleOf(fixture, u8"div").UsedAppearance() == css::computed::Appearance::None);

    // Checkboxes and radios are the theme's size, without borders or padding; text fields have rounded
    // corners.
    auto *check = fixture.ById(u8"check").GetRenderBox();
    CHECK(check->Width() == 12);
    CHECK(check->Height() == 12);
    CHECK(check->BorderLeft() == 0);
    CHECK(check->PaddingLeft() == 0);
    CHECK(css::computed::HasBorderRadius(StyleOf(fixture, u8"field")));
  }

  TEST_CASE("RenderTheme: a page's styles turn native appearance off", "[Rendering][RenderTheme]")
  {
    EditorFixture fixture(
      u8"<button id=plain>a</button><button id=styled style=background:red>b</button>"
      u8"<select id=select style=border:1px solid blue></select>"
      u8"<input id=field style=border:1px solid blue><input id=none style=appearance:none>");

    CHECK(StyleOf(fixture, u8"plain").UsedAppearance() == css::computed::Appearance::Button);
    // A background or border of the page's turns a button's and a field's appearance off, and makes a
    // drop-down's a menu list button, whose arrow the theme still draws.
    CHECK(StyleOf(fixture, u8"styled").UsedAppearance() == css::computed::Appearance::None);
    CHECK(StyleOf(fixture, u8"select").UsedAppearance() == css::computed::Appearance::MenulistButton);
    CHECK(StyleOf(fixture, u8"field").UsedAppearance() == css::computed::Appearance::None);
    CHECK(StyleOf(fixture, u8"none").UsedAppearance() == css::computed::Appearance::None);
  }

  TEST_CASE("RenderTheme: control states", "[Rendering][RenderTheme]")
  {
    EditorFixture fixture(u8"<input type=checkbox id=check checked><input type=checkbox id=mixed>"
                          u8"<input type=checkbox id=off disabled><input id=field readonly>"
                          u8"<input type=checkbox id=dark style=color-scheme:dark>");
    auto &theme = RenderTheme::Singleton();
    auto states = [&](DOMStringView id)
    {
      return theme.ExtractControlStyleStatesForRenderer(*fixture.ById(id).Renderer());
    };

    CHECK(states(u8"check").contains(ControlStyle::State::Checked));
    CHECK(states(u8"check").contains(ControlStyle::State::Enabled));
    CHECK(states(u8"check").contains(ControlStyle::State::WindowActive));
    CHECK_FALSE(states(u8"check").contains(ControlStyle::State::Hovered));

    Downcast<web::HTMLInputElement>(fixture.ById(u8"mixed")).SetIndeterminate(true);
    CHECK(states(u8"mixed").contains(ControlStyle::State::Indeterminate));

    CHECK_FALSE(states(u8"off").contains(ControlStyle::State::Enabled));
    CHECK(states(u8"field").contains(ControlStyle::State::ReadOnly));
    CHECK(states(u8"dark").contains(ControlStyle::State::DarkAppearance));

    fixture.ById(u8"check").SetHovered(true);
    CHECK(states(u8"check").contains(ControlStyle::State::Hovered));

    fixture.Document->SetFocusedAndActive(false);
    CHECK_FALSE(states(u8"check").contains(ControlStyle::State::WindowActive));
  }

  TEST_CASE("RenderTheme: controls repaint when they're hovered or pressed", "[Rendering][RenderTheme]")
  {
    // The theme draws hover and press states without a style change, so the control repaints itself.
    PaintFixture fixture(u8"<!DOCTYPE html><style>body{margin:0}</style><button id=button>Go</button>"
                         u8"<button id=off disabled>No</button><div id=plain>x</div>");
    (void)fixture.PaintedDisplayList();
    auto &view = *fixture.Frame->View();
    (void)view.TakeDamage();

    SECTION("Hovering")
    {
      fixture.ById(u8"button").SetHovered(true);
      CHECK(view.HasDamage());
    }

    SECTION("Pressing")
    {
      fixture.ById(u8"button").SetActive(true);
      CHECK(view.HasDamage());
    }

    SECTION("A disabled control doesn't repaint for a press")
    {
      fixture.ById(u8"off").SetActive(true);
      CHECK_FALSE(view.HasDamage());
    }

    SECTION("An element without an appearance waits for its style")
    {
      fixture.ById(u8"plain").SetHovered(true);
      fixture.ById(u8"plain").SetActive(true);
      CHECK_FALSE(view.HasDamage());
    }
  }

  TEST_CASE("RenderTheme: controls are painted by the theme", "[Rendering][RenderTheme]")
  {
    // The theme draws checkboxes and buttons instead of their CSS backgrounds and borders, and text fields'
    // borders over their CSS backgrounds.
    auto painted = Painted(u8"<style>body{margin:0}</style><input type=checkbox checked><button>Go</button>"
                           u8"<input style=width:50px><button style=background:red>No</button>");
    CHECK(Contains(painted, u8"(type checkbox)"));
    CHECK(Contains(painted, u8"(states [enabled, checked, window-active, read-only])"));
    CHECK(Contains(painted, u8"(type button)"));
    CHECK(Contains(painted, u8"(type textfield)"));
    CHECK_FALSE(Contains(painted, u8"#C0C0C0"));
    // A button styled by the page has its own background and no control part.
    CHECK(Contains(painted, u8"#FF0000"));
    CHECK(painted.find(u8"(type button)") == painted.rfind(u8"(type button)"));
  }

  TEST_CASE("RenderTheme::PlatformColorsDidChange: every page restyles", "[Rendering][RenderTheme]")
  {
    PaintFixture first(u8"<!DOCTYPE html><p>One");
    PaintFixture second(u8"<!DOCTYPE html><p>Two");
    (void)first.Painted();
    (void)second.Painted();
    REQUIRE_FALSE(first.Document->HasPendingFullStyleRebuild());
    REQUIRE_FALSE(second.Document->HasPendingFullStyleRebuild());

    // The theme's colours changing (its accent colour, say) restyles what's drawn with them.
    RenderTheme::Singleton().PlatformColorsDidChange();
    CHECK(first.Document->HasPendingFullStyleRebuild());
    CHECK(second.Document->HasPendingFullStyleRebuild());
    (void)first.Painted();
    CHECK_FALSE(first.Document->HasPendingFullStyleRebuild());
  }

  TEST_CASE("RenderTheme: controls' parts take their elements' values", "[Rendering][RenderTheme]")
  {
    ResolverFixture fixture {u8"<progress id=half value=1 max=2></progress><progress id=waiting></progress>"
                             u8"<meter id=meter min=1 max=5 value=2 low=3 high=4 optimum=5></meter>"
                             u8"<input type=range id=range min=10 max=20 value=12>"};
    (void)fixture.Document->UpdateLayout();
    auto update = [&](ControlPart &part, utf8_stringview id, const RectI &track = {})
    {
      RenderTheme::UpdateControlPart(part, fixture.ById(id), track);
    };
    auto bar = ProgressBarPart::Create();
    update(*bar, u8"half");
    CHECK(bar->Position() == 0.5);

    // One without a value animates from when it lost it.
    auto &waiting = Downcast<HTMLProgressElement>(fixture.ById(u8"waiting"));
    update(*bar, u8"waiting");
    CHECK(bar->Position() == HTMLProgressElement::IndeterminatePosition);
    auto created = waiting.AnimationStartTime();
    CHECK(bar->AnimationStartTime() == created);
    (void)waiting.SetAttribute(u8"value", u8"1");
    while (MonotonicTime::Now() == created)
    {
    }
    waiting.RemoveAttribute(u8"value");
    CHECK(waiting.AnimationStartTime() > created);

    auto gauge = MeterPart::Create();
    update(*gauge, u8"meter");
    CHECK(gauge->Value() == 2);
    CHECK(gauge->Minimum() == 1);
    CHECK(gauge->Maximum() == 5);
    CHECK(gauge->GetGaugeRegion() == MeterPart::GaugeRegion::EvenLessGood);

    auto slider = SliderTrackPart::Create(css::computed::Appearance::SliderHorizontal);
    update(*slider, u8"range", {1, 2, 30, 4});
    CHECK(slider->ThumbPosition() == 0.2);
    CHECK(slider->TrackBounds() == RectI {1, 2, 30, 4});
    CHECK(slider->ThumbSize() == SizeI {20, 20});
  }
}
