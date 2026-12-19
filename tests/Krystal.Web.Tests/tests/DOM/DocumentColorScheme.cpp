#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Loader/LoadTestUtils.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/ColorAdjust/Computed/ColorScheme.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/HTML/EventLoop/EventLoop.hpp"
#include "Krystal.Web/Page/Frame.hpp"

namespace krys::web::tests
{
  namespace
  {
    constexpr auto SchemeRed = Colour::red;
    constexpr auto Blue = Colour::blue;

    /// @brief A page showing paragraphs coloured `light-dark(red, blue)`, one for each `color-scheme`.
    struct ColorSchemeFixture : LoadFixture
    {
      ColorSchemeFixture() noexcept
      {
        LoadMarkup(u8R"(<!DOCTYPE html><head id=head></head><style>
          p { color: light-dark(rgb(255, 0, 0), rgb(0, 0, 255)) }
          #both { color-scheme: light dark }
          #dark { color-scheme: dark }
          #light { color-scheme: light }
        </style><p id=normal>x</p><p id=both>x</p><p id=dark>x</p><p id=light>x</p>)",
                   u8"https://example.com/page.html");
        html::EventLoop::Current().RunUntilIdle();
      }

      KRYS_NODISCARD Element &ById(DOMStringView id) const
      {
        auto element = Document().GetElementById(id);
        REQUIRE(element.get());
        return *element;
      }

      /// @brief The colour of the paragraph @p id as 8-bit sRGB, after the document's style is updated.
      KRYS_NODISCARD SRGBA<uint8> ColorOf(DOMStringView id) const
      {
        Document().UpdateStyleIfNeeded();
        auto *style = ById(id).BoxStyle();
        REQUIRE(style);
        return style->Color().ToColourTypeLossy<SRGBA<uint8>>();
      }

      void SetHostDark(bool dark) noexcept
      {
        Frame().SetUseDarkAppearance(dark);
      }

      KRYS_NODISCARD Ref<Element> AddMeta(DOMStringView name, DOMStringView content) const
      {
        auto meta = Document().CreateElement(u8"meta").ReleaseValue();
        REQUIRE_FALSE(meta->SetAttribute(u8"name", DOMString(name)).HasException());
        REQUIRE_FALSE(meta->SetAttribute(u8"content", DOMString(content)).HasException());
        REQUIRE_FALSE(ById(u8"head").AppendChild(*meta).HasException());
        return meta;
      }
    };
  }

  TEST_CASE("The dark appearance follows the style's colour scheme and the host's",
            "[DOM][Document][ColorScheme]")
  {
    ColorSchemeFixture fixture;
    auto &document = fixture.Document();
    REQUIRE(document.Frame());

    CHECK(fixture.ColorOf(u8"normal") == SchemeRed);
    CHECK(fixture.ColorOf(u8"both") == SchemeRed);
    CHECK(fixture.ColorOf(u8"dark") == Blue);
    CHECK(fixture.ColorOf(u8"light") == SchemeRed);
    CHECK_FALSE(document.UseDarkAppearance(nullptr));
    CHECK(document.StyleColorOptions(nullptr) == css::ColorOptions {});

    fixture.SetHostDark(true);
    CHECK(document.Frame()->UseDarkAppearance());
    CHECK(fixture.ColorOf(u8"normal") == SchemeRed);
    CHECK(fixture.ColorOf(u8"both") == Blue);
    CHECK(fixture.ColorOf(u8"dark") == Blue);
    CHECK(fixture.ColorOf(u8"light") == SchemeRed);
    CHECK(document.StyleColorOptions(fixture.ById(u8"both").BoxStyle())
          == css::ColorOption::UseDarkAppearance);

    fixture.SetHostDark(false);
    CHECK(fixture.ColorOf(u8"both") == SchemeRed);
  }

  TEST_CASE("<meta name=color-scheme> sets the document's colour scheme",
            "[DOM][Document][ColorScheme][html:meta-color-scheme]")
  {
    ColorSchemeFixture fixture;
    auto &document = fixture.Document();
    using enum css::computed::ColorSchemeValue;

    SECTION("light dark follows the host")
    {
      auto meta = fixture.AddMeta(u8"color-scheme", u8"light dark");
      CHECK(document.ResolvedColorScheme(nullptr) == EnumSet<css::computed::ColorSchemeValue> {Light, Dark});
      CHECK(fixture.ColorOf(u8"normal") == SchemeRed);
      fixture.SetHostDark(true);
      CHECK(fixture.ColorOf(u8"normal") == Blue);
      // A style's own colour scheme wins.
      CHECK(fixture.ColorOf(u8"light") == SchemeRed);
    }

    SECTION("dark alone is dark on a light host")
    {
      auto meta = fixture.AddMeta(u8"COLOR-SCHEME", u8"dark");
      CHECK(fixture.ColorOf(u8"normal") == Blue);

      // Renaming the element or removing it drops its colour scheme.
      REQUIRE_FALSE(meta->SetAttribute(u8"name", u8"description").HasException());
      CHECK(document.ResolvedColorScheme(nullptr).empty());
      CHECK(fixture.ColorOf(u8"normal") == SchemeRed);
      // The legacy name supported-color-schemes isn't the standard's.
      REQUIRE_FALSE(meta->SetAttribute(u8"name", u8"supported-color-schemes").HasException());
      CHECK(fixture.ColorOf(u8"normal") == SchemeRed);
      REQUIRE_FALSE(meta->SetAttribute(u8"name", u8"color-scheme").HasException());
      CHECK(fixture.ColorOf(u8"normal") == Blue);
      REQUIRE_FALSE(fixture.ById(u8"head").RemoveChild(*meta).HasException());
      CHECK(fixture.ColorOf(u8"normal") == SchemeRed);
    }

    SECTION("the first valid one counts")
    {
      auto invalid = fixture.AddMeta(u8"color-scheme", u8"light, dark");
      auto valid = fixture.AddMeta(u8"color-scheme", u8"dark");
      auto later = fixture.AddMeta(u8"color-scheme", u8"light");
      CHECK(document.ResolvedColorScheme(nullptr) == EnumSet<css::computed::ColorSchemeValue> {Dark});
      REQUIRE_FALSE(valid->SetAttribute(u8"content", u8"only").HasException());
      // An element whose content doesn't parse is skipped.
      CHECK(document.ResolvedColorScheme(nullptr) == EnumSet<css::computed::ColorSchemeValue> {Light});
    }
  }
}
