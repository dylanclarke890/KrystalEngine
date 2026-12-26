#include "Krystal.Web/CSS/Fonts/FontFace.hpp"
#include "catch2/catch_test_macros.hpp"
#include "catch2/generators/catch_generators.hpp"
#include "Krystal.Core/Utils/ScopeExit.hpp"
#include "Krystal.Web.Tests/Loader/PageInFrameFixture.hpp"
#include "Krystal.Web.Tests/Loader/TestLoader.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/CSS/CSSOM/Rule.hpp"
#include "Krystal.Web/CSS/Fonts/CSSFontSelector.hpp"
#include "Krystal.Web/CSS/Fonts/FontFaceSet.hpp"
#include "Krystal.Web/Graphics/Fonts/Cascade/FontCascade.hpp"
#include "Krystal.Web/Graphics/Fonts/Font.hpp"
#include "Krystal.Web/Graphics/Fonts/FontDatabase.hpp"
#include "Krystal.Web/HTML/Elements/HTMLElement.hpp"
#include "Krystal.Web/Loader/Cache/CachedResource.hpp"
#include "Krystal.Web/Page/Settings.hpp"
#include <filesystem>
#include <string>

namespace krys::web::css::tests
{
  namespace
  {
    using namespace std::chrono_literals;
    using web::tests::LoaderFixture;
    using web::tests::PageInFrameFixture;
    using web::tests::RunNetworkingTasks;

    KRYS_NODISCARD std::filesystem::path FontPath(const char *directory, const char *name) noexcept
    {
      return std::filesystem::path {KRYS_WEB_TESTS_DATA_DIR} / directory / name;
    }

    /// @brief Serves the test fonts under `file:///fonts/`.
    void AddFonts(LoaderFixture &loader) noexcept
    {
      loader.Strategy.AddFile(u8"file:///fonts/ahem.ttf", FontPath("fonts", "Ahem.ttf"), u8"font/ttf");
      loader.Strategy.AddFile(u8"file:///fonts/ahem.otf", FontPath("webfonts", "AhemCFF.otf"), u8"font/otf");
      loader.Strategy.AddFile(u8"file:///fonts/ahem.woff", FontPath("webfonts", "Ahem.woff"), u8"font/woff");
      loader.Strategy.AddFile(u8"file:///fonts/ahem.woff2", FontPath("webfonts", "Ahem.woff2"),
                              u8"font/woff2");
      loader.Strategy.AddText(u8"file:///fonts/broken.woff2", u8"wOF2 is not a font", u8"font/woff2");
    }

    /// @brief Runs the event loop @p delta of host time after the last run.
    void Advance(MonotonicTime::duration delta) noexcept
    {
      auto &loop = html::EventLoop::Current();
      loop.Run(loop.Now() + delta);
    }

    KRYS_NODISCARD Ref<const Font> PrimaryFont(PageInFrameFixture &fixture, DOMStringView id) noexcept
    {
      (void)fixture.Document->UpdateLayout();
      auto *style = fixture.ById(id).BoxStyle();
      REQUIRE(style);
      return style->GetFontCascade().PrimaryFont();
    }

    /// @brief The font @p id's `X`s are drawn with.
    KRYS_NODISCARD const Font &GlyphFont(PageInFrameFixture &fixture, DOMStringView id) noexcept
    {
      (void)fixture.Document->UpdateLayout();
      auto *style = fixture.ById(id).BoxStyle();
      REQUIRE(style);
      auto glyphData = style->GetFontCascade().GlyphDataForCharacter(U'X', false);
      REQUIRE(glyphData.Font);
      return *glyphData.Font;
    }

    KRYS_NODISCARD utf8_string PrimaryFamily(PageInFrameFixture &fixture, DOMStringView id) noexcept
    {
      return PrimaryFont(fixture, id)->Instance().FamilyName();
    }

    /// @brief The laid out width of @p id: Ahem's glyphs are 1em wide, Liberation Sans' `X` 1366/2048em.
    KRYS_NODISCARD int32 Width(PageInFrameFixture &fixture, DOMStringView id) noexcept
    {
      return fixture.RendererSize(id).Width();
    }

    KRYS_NODISCARD utf8_string Page(utf8_stringview fontFaces, utf8_stringview text = u8"XXXX") noexcept
    {
      return u8"<style>" + utf8_string(fontFaces)
             + u8" #t { font: 10px Web, 'Liberation Sans'; display: inline-block }</style><body><span id=t>"
             + utf8_string(text) + u8"</span></body>";
    }

    /// @brief Loads the page's fonts: lays out (which starts them loading), lets the font loader start the
    /// loads, and completes them.
    void LoadFonts(PageInFrameFixture &fixture) noexcept
    {
      (void)fixture.Document->UpdateLayout();
      RunNetworkingTasks();
      (void)fixture.Document->UpdateLayout();
      RunNetworkingTasks();
    }
  }

  TEST_CASE("CSSFontFace: a web font loads once text uses it, and the page lays out again with it",
            "[CSS][CSSFontFace]")
  {
    LoaderFixture loader;
    AddFonts(loader);
    loader.Strategy.Defer = true;

    PageInFrameFixture fixture(
      Page(u8"@font-face { font-family: Web; src: url(file:///fonts/ahem.woff2) format('woff2') }"
           u8"@font-face { font-family: Unused; src: url(file:///fonts/ahem.ttf) }"));

    // Requesting the font doesn't load it: laying the text out does, soon after.
    (void)fixture.Document->UpdateLayout();
    CHECK(loader.Strategy.Requests.empty());
    RunNetworkingTasks();
    REQUIRE(loader.Strategy.Requests == List<utf8_string> {u8"file:///fonts/ahem.woff2"});

    // While it loads (in the block period), the text is laid out in the fallback, invisibly; the metrics are
    // the next family's.
    auto &loading = GlyphFont(fixture, u8"t");
    CHECK(loading.IsInterstitial());
    CHECK(loading.GetVisibility() == FontVisibility::Invisible);
    CHECK(PrimaryFamily(fixture, u8"t") == u8"Liberation Sans");
    CHECK(Width(fixture, u8"t") == 26);
    auto &faces = fixture.Document->GetFontSelector().GetCSSFontFaceSet();
    REQUIRE(faces.FaceCount() == 2);
    CHECK(faces[0].GetStatus() == CSSFontFace::Status::Loading);
    CHECK(faces[1].GetStatus() == CSSFontFace::Status::Pending);
    CHECK(faces.HasActiveFontFaces());

    loader.Strategy.CompleteDeferred();
    RunNetworkingTasks();

    CHECK(faces[0].GetStatus() == CSSFontFace::Status::Success);
    CHECK_FALSE(faces.HasActiveFontFaces());
    CHECK(PrimaryFamily(fixture, u8"t") == u8"Ahem");
    CHECK_FALSE(GlyphFont(fixture, u8"t").IsInterstitial());
    CHECK(Width(fixture, u8"t") == 40);
  }

  TEST_CASE("CSSFontFace: text laid out from its boxes is measured again once its font loads",
            "[CSS][CSSFontFace]")
  {
    LoaderFixture loader;
    AddFonts(loader);
    loader.Strategy.Defer = true;
    // A style sheet of the same text as another test's would share its rule, with the font it loaded.
    PageInFrameFixture fixture(
      Page(u8"/* late */ @font-face { font-family: Web; src: url(file:///fonts/ahem.ttf) }"));
    auto &settings = fixture.Document->GetSettings();
    auto restore = MakeScopeExit([&settings, was = settings.UsesBoxLayout] { settings.UsesBoxLayout = was; });
    settings.UsesBoxLayout = true;
    auto width = [&]
    {
      (void)fixture.Document->UpdateLayout();
      return Downcast<HTMLElement>(fixture.ById(u8"t")).OffsetWidth();
    };

    CHECK(width() == 27);
    RunNetworkingTasks();
    CHECK(width() == 27);
    loader.Strategy.CompleteDeferred();
    RunNetworkingTasks();
    CHECK(width() == 40);
  }

  TEST_CASE("CSSFontFace: TrueType, OpenType, WOFF and WOFF 2 files load", "[CSS][CSSFontFace]")
  {
    LoaderFixture loader;
    AddFonts(loader);

    auto file = GENERATE(as<utf8_string> {}, u8"ahem.ttf", u8"ahem.otf", u8"ahem.woff", u8"ahem.woff2");
    INFO(ToNarrow(file));

    PageInFrameFixture fixture(
      Page(u8"@font-face { font-family: Web; src: url(file:///fonts/" + file + u8") }"));
    LoadFonts(fixture);

    auto &face = fixture.Document->GetFontSelector().GetCSSFontFaceSet()[0];
    CHECK(face.GetStatus() == CSSFontFace::Status::Success);
    CHECK(Width(fixture, u8"t") == 40);

    // The rule keeps the loaded font, and gives it as its subresource.
    utf8_string url;
    REQUIRE(face.CssConnection());
    CHECK(face.CssConnection()->TraverseSubresources(
      [&](const CachedResource &resource)
      {
        url = resource.Url().String();
        return true;
      }));
    CHECK(url == u8"file:///fonts/" + file);
  }

  TEST_CASE("CSSFontFace: sources are tried in order", "[CSS][CSSFontFace]")
  {
    LoaderFixture loader;
    AddFonts(loader);

    SECTION("unsupported formats and technologies are skipped without loading")
    {
      PageInFrameFixture fixture(
        Page(u8"@font-face { font-family: Web; src: url(file:///fonts/a.eot) "
             u8"format('embedded-opentype'), url(file:///fonts/b.svg) format('svg'), "
             u8"url(file:///fonts/c.ttf) tech(incremental), url(file:///fonts/d.eot), "
             u8"url(file:///fonts/ahem.woff) format('woff') }"));
      LoadFonts(fixture);

      CHECK(loader.Strategy.Requests == List<utf8_string> {u8"file:///fonts/ahem.woff"});
      CHECK(Width(fixture, u8"t") == 40);
    }

    SECTION("a missing file or one that isn't a font falls through to the next source")
    {
      PageInFrameFixture fixture(Page(u8"@font-face { font-family: Web; src: url(file:///fonts/missing.ttf), "
                                      u8"url(file:///fonts/broken.woff2), url(file:///fonts/ahem.ttf) }"));
      LoadFonts(fixture);
      LoadFonts(fixture);

      CHECK(loader.Strategy.Requests
            == List<utf8_string> {u8"file:///fonts/missing.ttf", u8"file:///fonts/broken.woff2",
                                  u8"file:///fonts/ahem.ttf"});
      CHECK(Width(fixture, u8"t") == 40);
    }

    SECTION("when every source fails, the next family is used")
    {
      PageInFrameFixture fixture(
        Page(u8"@font-face { font-family: Web; src: url(file:///fonts/missing.ttf) }"));
      LoadFonts(fixture);

      CHECK(fixture.Document->GetFontSelector().GetCSSFontFaceSet()[0].GetStatus()
            == CSSFontFace::Status::Failure);
      CHECK(PrimaryFamily(fixture, u8"t") == u8"Liberation Sans");
      CHECK_FALSE(PrimaryFont(fixture, u8"t")->IsInterstitial());
      CHECK(Width(fixture, u8"t") == 26);
    }

    SECTION("local() sources name registered families, and load at once")
    {
      PageInFrameFixture fixture(
        Page(u8"@font-face { font-family: Web; src: local('No Such Font'), local('Liberation Sans') }"));
      (void)fixture.Document->UpdateLayout();

      CHECK(loader.Strategy.Requests.empty());
      CHECK(PrimaryFamily(fixture, u8"t") == u8"Liberation Sans");
      CHECK_FALSE(PrimaryFont(fixture, u8"t")->IsInterstitial());
    }
  }

  TEST_CASE("CSSFontFace: faces are matched by weight, style and unicode-range", "[CSS][CSSFontFace]")
  {
    LoaderFixture loader;
    AddFonts(loader);

    SECTION("weight and style")
    {
      PageInFrameFixture fixture(
        u8"<style>"
        u8"@font-face { font-family: Web; src: local('Liberation Sans') }"
        u8"@font-face { font-family: Web; font-weight: 600 900; src: url(file:///fonts/ahem.ttf) }"
        u8"@font-face { font-family: Web; font-style: italic; src: url(file:///fonts/ahem.woff) }"
        u8"span { font: 10px Web; display: inline-block }"
        u8"</style><body><span id=normal>XXXX</span><span id=bold style='font-weight: bold'>XXXX</span>"
        u8"<span id=italic style='font-style: italic'>XXXX</span></body>");
      LoadFonts(fixture);

      CHECK(Width(fixture, u8"normal") == 26);
      CHECK(Width(fixture, u8"bold") == 40);
      CHECK(Width(fixture, u8"italic") == 40);
      // Only the faces the text needed loaded.
      CHECK(loader.Strategy.Requests.size() == 2);
    }

    SECTION("unicode-range")
    {
      PageInFrameFixture fixture(Page(u8"@font-face { font-family: Web; src: url(file:///fonts/ahem.ttf); "
                                      u8"unicode-range: U+58 }",
                                      u8"XXyy"));
      LoadFonts(fixture);

      // The X's are Ahem's, the y's the fallback's (Liberation Sans' is 1024/2048em).
      CHECK(Width(fixture, u8"t") == 30);
    }

    SECTION("a family without the space loads its first face for the primary font's metrics only")
    {
      PageInFrameFixture fixture(Page(u8"@font-face { font-family: Web; src: url(file:///fonts/ahem.ttf); "
                                      u8"unicode-range: U+4E00-9FFF }"));
      LoadFonts(fixture);

      CHECK(loader.Strategy.Requests.size() == 1);
      CHECK(PrimaryFamily(fixture, u8"t") == u8"Ahem");
      // The X's are the fallback's.
      CHECK(Width(fixture, u8"t") == 26);
    }
  }

  TEST_CASE("CSSFontFace: font-display periods", "[CSS][CSSFontFace]")
  {
    LoaderFixture loader;
    AddFonts(loader);
    loader.Strategy.Defer = true;

    auto startLoading = [&](utf8_stringview display)
    {
      auto fixture = CreateUnique<PageInFrameFixture>(
        Page(u8"@font-face { font-family: Web; src: url(file:///fonts/ahem.ttf); font-display: "
             + utf8_string(display) + u8" }"));
      LoadFonts(*fixture);
      REQUIRE(loader.Strategy.Requests.size() == 1);
      return fixture;
    };

    SECTION("block: invisible for 3s, then the fallback, then the font whenever it loads")
    {
      auto fixture = startLoading(u8"block");
      CHECK(GlyphFont(*fixture, u8"t").GetVisibility() == FontVisibility::Invisible);

      Advance(2'999ms);
      CHECK(GlyphFont(*fixture, u8"t").GetVisibility() == FontVisibility::Invisible);
      Advance(1ms);
      auto &face = fixture->Document->GetFontSelector().GetCSSFontFaceSet()[0];
      CHECK(face.GetStatus() == CSSFontFace::Status::TimedOut);
      CHECK(GlyphFont(*fixture, u8"t").GetVisibility() == FontVisibility::Visible);

      Advance(1h);
      loader.Strategy.CompleteDeferred();
      RunNetworkingTasks();
      CHECK(face.GetStatus() == CSSFontFace::Status::Success);
      CHECK(Width(*fixture, u8"t") == 40);
    }

    SECTION("swap: the fallback at once")
    {
      auto fixture = startLoading(u8"swap");
      CHECK(fixture->Document->GetFontSelector().GetCSSFontFaceSet()[0].GetStatus()
            == CSSFontFace::Status::TimedOut);
      CHECK(GlyphFont(*fixture, u8"t").GetVisibility() == FontVisibility::Visible);

      loader.Strategy.CompleteDeferred();
      RunNetworkingTasks();
      CHECK(Width(*fixture, u8"t") == 40);
    }

    SECTION("fallback: a font that takes more than 3.1s isn't used")
    {
      auto fixture = startLoading(u8"fallback");
      Advance(100ms);
      auto &face = fixture->Document->GetFontSelector().GetCSSFontFaceSet()[0];
      CHECK(face.GetStatus() == CSSFontFace::Status::TimedOut);
      Advance(3s);
      CHECK(face.GetStatus() == CSSFontFace::Status::Failure);

      loader.Strategy.CompleteDeferred();
      RunNetworkingTasks();
      CHECK(face.GetStatus() == CSSFontFace::Status::Failure);
      CHECK(Width(*fixture, u8"t") == 26);
    }

    SECTION("optional: no swap period")
    {
      auto fixture = startLoading(u8"optional");
      Advance(100ms);
      CHECK(fixture->Document->GetFontSelector().GetCSSFontFaceSet()[0].GetStatus()
            == CSSFontFace::Status::Failure);
    }
  }

  TEST_CASE("CSSFontFace: faces follow their rules", "[CSS][CSSFontFace]")
  {
    LoaderFixture loader;
    AddFonts(loader);

    PageInFrameFixture fixture(
      Page(u8"")
      + u8"<style id=faces>@font-face { font-family: Web; src: url(file:///fonts/ahem.ttf) }</style>");
    LoadFonts(fixture);
    auto &selector = fixture.Document->GetFontSelector();
    CHECK(selector.GetCSSFontFaceSet().FaceCount() == 1);
    CHECK_FALSE(selector.IsSimpleFontSelectorForDescription());
    CHECK(Width(fixture, u8"t") == 40);

    SECTION("a style change keeps the face")
    {
      auto *face = &selector.GetCSSFontFaceSet()[0];
      REQUIRE_FALSE(fixture.ById(u8"t").SetAttribute(u8"style", u8"color: red").HasException());
      (void)fixture.Document->UpdateLayout();
      REQUIRE(selector.GetCSSFontFaceSet().FaceCount() == 1);
      CHECK(&selector.GetCSSFontFaceSet()[0] == face);
    }

    SECTION("removing the rule's sheet removes the face")
    {
      REQUIRE_FALSE(fixture.ById(u8"faces").Remove().HasException());
      (void)fixture.Document->UpdateLayout();
      CHECK(selector.GetCSSFontFaceSet().FaceCount() == 0);
      CHECK(Width(fixture, u8"t") == 26);
    }
  }

  TEST_CASE("CSSFontFace: variable fonts", "[CSS][CSSFontFace][css-fonts:font-variation-settings-def]")
  {
    LoaderFixture loader;
    loader.Strategy.AddFile(u8"file:///fonts/variable.ttf", FontPath("webfonts", "VariableTest.ttf"),
                            u8"font/ttf");

    constexpr utf8_stringview ranged =
      u8"font-weight:100 900;font-width:50% 200%;font-style:oblique -90deg 90deg";

    struct Case
    {
      utf8_stringview Descriptors;
      utf8_stringview Style;
      // The width of `a` at 100px: 100 is the default instance, and each axis adds to it.
      int32 Width;
      bool SyntheticBold;
    };

    auto testCase = GENERATE_COPY(values<Case>({
      {u8"", u8"", 140, false},
      {u8"", u8"font-weight:700", 170, false},
      {ranged, u8"font-weight:700", 170, false},
      {ranged, u8"font-weight:900", 190, false},
      {ranged, u8"font-weight:250", 115, false},
      {ranged, u8"font-weight:950", 190, false},
      {u8"font-weight:300 500", u8"font-weight:700", 150, true},
      {ranged, u8"font-width:200%", 240, false},
      {ranged, u8"font-width:50%", 115, false},
      {ranged, u8"font-width:300%", 240, false},
      {u8"", u8"font-width:200%", 240, false},
      {ranged, u8"font-style:italic", 170, false},
      {u8"", u8"font-style:italic", 170, false},
      {u8"font-style:italic", u8"font-style:italic", 170, false},
      {u8"font-style:normal", u8"font-style:italic", 170, false},
      {ranged, u8"font-style:oblique 10deg", 150, false},
      {ranged, u8"font-style:oblique 20deg", 160, false},
      {ranged, u8"font-style:oblique -10deg", 140, false},
      {ranged, u8"font-optical-sizing:none", 100, false},
      {ranged, u8"font-variation-settings:'TEST' 100", 210, false},
      {ranged, u8"font-variation-settings:'TEST' 50", 175, false},
      {ranged, u8"font-weight:900;font-variation-settings:'wght' 100", 90, false},
      {ranged, u8"font-variation-settings:'opsz' 14", 100, false},
      {ranged, u8"font-variation-settings:'NOPE' 5", 140, false},
      {ranged, u8"font-variation-settings:'TEST' 500", 210, false},
      {ranged, u8"font-variation-settings:'slnt' -20", 160, false},
      {ranged, u8"font-variation-settings:'ital' 1", 170, false},
    }));

    PageInFrameFixture fixture(u8"<style>@font-face{font-family:Web;src:url(file:///fonts/variable.ttf);"
                               + utf8_string(testCase.Descriptors)
                               + u8"}#t{font:100px Web;display:inline-block;" + utf8_string(testCase.Style)
                               + u8"}</style><body><span id=t>a</span></body>");
    LoadFonts(fixture);

    INFO(reinterpret_cast<const char *>(utf8_string(testCase.Descriptors).c_str())
         << " / " << reinterpret_cast<const char *>(utf8_string(testCase.Style).c_str()));
    CHECK(Width(fixture, u8"t") == testCase.Width);
    auto font = PrimaryFont(fixture, u8"t");
    CHECK(font->Instance().Synthetic.Bold == testCase.SyntheticBold);
    CHECK_FALSE(font->Instance().Synthetic.Oblique);
  }

  TEST_CASE("CSSFontFace: features from @font-face, @font-feature-values and the properties",
            "[CSS][CSSFontFace][css-fonts:font-rend-desc][css-fonts:font-feature-values]"
            "[css-fonts:feature-precedence]")
  {
    LoaderFixture loader;
    loader.Strategy.AddFile(u8"file:///fonts/feature.ttf", FontPath("webfonts", "FeatureTest.ttf"),
                            u8"font/ttf");

    // The width of `a` at 10px says which features reached it (see tools/make_feature_test_fonts.py); each is
    // Chrome's.
    struct Case
    {
      utf8_stringview Family;
      utf8_stringview Style;
      int32 Width;
    };

    const List<Case> cases {
      {u8"F", u8"", 10},
      {u8"F1", u8"", 20},
      {u8"F1", u8"font-feature-settings: 'ss01' 0", 10},
      {u8"F", u8"font-feature-settings: 'ss02'", 30},
      {u8"F", u8"font-variant-alternates: styleset(fancy)", 30},
      {u8"F", u8"font-variant-alternates: stylistic(one)", 40},
      {u8"F", u8"font-variant-alternates: stylistic(two)", 50},
      {u8"F", u8"font-variant-alternates: character-variant(cv)", 60},
      {u8"F", u8"font-variant-alternates: styleset(nope)", 10},
      {u8"F", u8"font-variant-alternates: styleset(other)", 10},
      {u8"F", u8"font-variant-alternates: styleset(fancy); font-feature-settings: 'ss02' 0", 10},
      {u8"F2", u8"font-variant-alternates: styleset(fancy)", 30},
      {u8"F2", u8"font-variant-alternates: styleset(first)", 20},
    };
    utf8_string markup =
      u8"<style>@font-face { font-family: F; src: url(file:///fonts/feature.ttf) }"
      u8"@font-face { font-family: F1; src: url(file:///fonts/feature.ttf); font-feature-settings: 'ss01' }"
      u8"@font-face { font-family: F2; src: url(file:///fonts/feature.ttf); font-feature-settings: 'ss02' }"
      u8"@font-feature-values F, F1 { @styleset { fancy: 2 } @stylistic { one: 1; two: 2 } "
      u8"@character-variant { cv: 1 } }"
      u8"@font-feature-values f2 { @styleset { first: 1; fancy: 2 } }"
      u8"@font-feature-values Other { @styleset { other: 2 } }"
      u8"span { font-size: 10px; display: inline-block }</style><body>";
    for (size_t index = 0; index < cases.size(); ++index)
    {
      markup += u8"<div><span id=c"
                + utf8_string(reinterpret_cast<const char8 *>(std::to_string(index).c_str()))
                + u8" style=\"font-family: " + utf8_string(cases[index].Family) + u8"; "
                + utf8_string(cases[index].Style) + u8"\">a</span></div>";
    }
    PageInFrameFixture fixture(krys::move(markup), {400, 400});
    LoadFonts(fixture);

    for (size_t index = 0; index < cases.size(); ++index)
    {
      INFO(reinterpret_cast<const char *>(utf8_string(cases[index].Family).c_str())
           << " / " << reinterpret_cast<const char *>(utf8_string(cases[index].Style).c_str()));
      auto id = u8"c" + utf8_string(reinterpret_cast<const char8 *>(std::to_string(index).c_str()));
      CHECK(Width(fixture, id) == cases[index].Width);
    }
  }

  TEST_CASE("CSSFontFace: palettes from font-palette and @font-palette-values",
            "[CSS][CSSFontFace][css-fonts:font-palette-prop][css-fonts:font-palette-values]")
  {
    LoaderFixture loader;
    loader.Strategy.AddFile(u8"file:///fonts/palette.ttf", FontPath("webfonts", "PaletteTest.ttf"),
                            u8"font/ttf");

    // Palette 1 is for light backgrounds, palette 2 for dark ones. Each is Chrome's.
    struct Case
    {
      utf8_stringview Style;
      uint32 Palette;
      List<text::PaletteColour> Overrides;
    };

    const List<Case> cases {
      {u8"", 0, {}},
      {u8"font-palette: light", 1, {}},
      {u8"font-palette: dark", 2, {}},
      {u8"font-palette: --one", 1, {}},
      {u8"font-palette: --over", 0, {{.Index = 1, .R = 0, .G = 0, .B = 0, .A = 255}}},
      {u8"font-palette: --lightOver", 1, {{.Index = 0, .R = 255, .G = 0, .B = 255, .A = 255}}},
      {u8"font-palette: --range", 0, {}},
      {u8"font-palette: --badIndex", 0, {{.Index = 0, .R = 128, .G = 128, .B = 128, .A = 255}}},
      {u8"font-palette: --qOnly", 0, {}},
      {u8"font-palette: --dup", 2, {}},
      {u8"font-palette: --missing", 0, {}},
      {u8"font-palette: --clear", 0, {{.Index = 1, .R = 0, .G = 0, .B = 0, .A = 0}}},
      {u8"font-family: Q; font-palette: --qOnly", 2, {}},
    };
    utf8_string markup =
      u8"<style>@font-face { font-family: P; src: url(file:///fonts/palette.ttf) }"
      u8"@font-face { font-family: Q; src: url(file:///fonts/palette.ttf) }"
      u8"@font-palette-values --one { font-family: P; base-palette: 1 }"
      u8"@font-palette-values --over { font-family: P; override-colors: 1 #000000 }"
      u8"@font-palette-values --lightOver { font-family: P; base-palette: light; override-colors: 0 #FF00FF }"
      u8"@font-palette-values --range { font-family: P; base-palette: 9 }"
      u8"@font-palette-values --badIndex { font-family: P; override-colors: 7 #000000, 0 #808080 }"
      u8"@font-palette-values --qOnly { font-family: Q; base-palette: 2 }"
      u8"@font-palette-values --dup { font-family: P; base-palette: 1 }"
      u8"@font-palette-values --dup { font-family: P; base-palette: 2 }"
      u8"@font-palette-values --clear { font-family: P; override-colors: 1 transparent }"
      u8"span { font: 40px P }</style><body>";
    for (size_t index = 0; index < cases.size(); ++index)
    {
      markup += u8"<span id=c" + utf8_string(reinterpret_cast<const char8 *>(std::to_string(index).c_str()))
                + u8" style=\"" + utf8_string(cases[index].Style) + u8"\">a</span>";
    }
    PageInFrameFixture fixture(krys::move(markup), {400, 400});
    LoadFonts(fixture);

    for (size_t index = 0; index < cases.size(); ++index)
    {
      INFO(reinterpret_cast<const char *>(utf8_string(cases[index].Style).c_str()));
      auto id = u8"c" + utf8_string(reinterpret_cast<const char8 *>(std::to_string(index).c_str()));
      const auto &instance = PrimaryFont(fixture, id)->Instance();
      CHECK(instance.FamilyName() == u8"Palette Test");
      CHECK(instance.FaceOptions().Palette.Index == cases[index].Palette);
      CHECK(instance.FaceOptions().Palette.Overrides == cases[index].Overrides);
    }
  }

  TEST_CASE("CSSFontFace: a host's font takes @font-feature-values and @font-palette-values",
            "[CSS][CSSFontFace][css-fonts:font-feature-values][css-fonts:font-palette-values]")
  {
    auto &database = FontDatabase::Singleton();
    (void)database.AddFontFile(FontPath("webfonts", "FeatureTest.ttf"));
    (void)database.AddFontFile(FontPath("webfonts", "PaletteTest.ttf"));
    PageInFrameFixture fixture(
      u8"<style>@font-feature-values 'Feature Test' { @styleset { wide: 2 } }"
      u8"@font-palette-values --dark { font-family: 'Palette Test'; base-palette: dark; override-colors: 1 "
      u8"red }"
      u8"span { display: inline-block; font-size: 10px }</style><body>"
      u8"<span id=plain style=\"font-family: 'Feature Test'\">a</span>"
      u8"<span id=wide style=\"font-family: 'Feature Test'; font-variant-alternates: "
      u8"styleset(wide)\">a</span>"
      u8"<span id=light style=\"font-family: 'Palette Test'; font-palette: light\">a</span>"
      u8"<span id=dark style=\"font-family: 'Palette Test'; font-palette: --dark\">a</span></body>");
    (void)fixture.Document->UpdateLayout();

    CHECK(Width(fixture, u8"plain") == 10);
    CHECK(Width(fixture, u8"wide") == 30);
    CHECK(PrimaryFont(fixture, u8"light")->Instance().FaceOptions().Palette.Index == 1u);
    const auto &dark = PrimaryFont(fixture, u8"dark")->Instance();
    CHECK(dark.FaceOptions().Palette.Index == 2u);
    CHECK(dark.FaceOptions().Palette.Overrides
          == List<text::PaletteColour> {{.Index = 1, .R = 255, .G = 0, .B = 0, .A = 255}});
    // A local() source takes its @font-face rule's features, and the palettes of the rule's family.
    PageInFrameFixture local(
      u8"<style>@font-face { font-family: LocalFeature; src: local('Feature Test'); font-feature-settings: "
      u8"'ss01' }"
      u8"@font-face { font-family: LocalPalette; src: local('Palette Test') }"
      u8"@font-palette-values --dark { font-family: LocalPalette; base-palette: 2 }"
      u8"span { display: inline-block; font-size: 10px }</style><body>"
      u8"<span id=feature style=\"font-family: LocalFeature\">a</span>"
      u8"<span id=palette style=\"font-family: LocalPalette; font-palette: --dark\">a</span></body>");
    (void)local.Document->UpdateLayout();
    CHECK(Width(local, u8"feature") == 20);
    CHECK(PrimaryFont(local, u8"palette")->Instance().FaceOptions().Palette.Index == 2u);

    // The font itself is shared: another document's text gets no palette.
    PageInFrameFixture other(u8"<body><span id=a style=\"font: 10px 'Palette Test'\">a</span></body>");
    CHECK(PrimaryFont(other, u8"a")->Instance().FaceOptions().Palette.Index == 0u);
  }

  TEST_CASE("CSSFontFace: a variable font's instances", "[CSS][CSSFontFace]")
  {
    LoaderFixture loader;
    loader.Strategy.AddFile(u8"file:///fonts/variable.ttf", FontPath("webfonts", "VariableTest.ttf"),
                            u8"font/ttf");

    PageInFrameFixture fixture(
      u8"<style>@font-face{font-family:Web;src:url(file:///fonts/variable.ttf)}"
      u8"span{font-family:Web;display:inline-block}</style><body>"
      u8"<span id=a style=font-size:40px>a</span><span id=b style=font-size:40px>a</span>"
      u8"<span id=c style=font-size:20px>a</span><span id=d style='font-size:8px'>a</span>"
      u8"<span id=e style=font-size:14px>a</span><span id=f style='font:14px/1 "
      u8"Web;font-optical-sizing:none'>a</span>"
      u8"</body>");
    LoadFonts(fixture);

    auto faceOf = [&](DOMStringView id)
    {
      return PrimaryFont(fixture, id)->Instance().Face.get();
    };

    SECTION("optical sizing is the font size in pixels")
    {
      REQUIRE(faceOf(u8"a")->Variations().size() == 1);
      CHECK(faceOf(u8"a")->Variations()[0] == text::FontVariationValue {text::FontTagValue("opsz"), 40});
      CHECK(faceOf(u8"c")->Variations()[0] == text::FontVariationValue {text::FontTagValue("opsz"), 20});
      CHECK(faceOf(u8"d")->Variations()[0] == text::FontVariationValue {text::FontTagValue("opsz"), 8});
    }

    SECTION("the same values share a face, and the default instance is the font's own")
    {
      CHECK(faceOf(u8"a") == faceOf(u8"b"));
      CHECK(faceOf(u8"a") != faceOf(u8"c"));
      CHECK(faceOf(u8"e")->Variations().empty());
      CHECK(faceOf(u8"e") == faceOf(u8"f"));
    }

    SECTION("the axes")
    {
      const auto &axes = faceOf(u8"a")->VariationAxes();
      REQUIRE(axes.size() == 6);
      CHECK(axes[0].Tag == text::FontTagValue("wght"));
      CHECK(axes[0].Minimum == 100);
      CHECK(axes[0].Default == 400);
      CHECK(axes[0].Maximum == 900);
    }
  }

  TEST_CASE("CSSFontFace: a host's variable font covers what its axes reach", "[CSS][CSSFontFace]")
  {
    auto &database = FontDatabase::Singleton();
    (void)database.AddFontFile(FontPath("webfonts", "VariableTest.ttf"));
    PageInFrameFixture fixture(
      u8"<style>span{font:100px 'Variable Test';display:inline-block;font-optical-sizing:none}</style><body>"
      u8"<span id=a>a</span><span id=b style=font-weight:700>a</span><span id=c "
      u8"style=font-style:italic>a</span>"
      u8"<span id=d style='font-style:oblique 10deg'>a</span><span id=e "
      u8"style=font-width:200%>a</span></body>");
    (void)fixture.Document->UpdateLayout();

    CHECK(Width(fixture, u8"a") == 100);
    CHECK(Width(fixture, u8"b") == 130);
    CHECK_FALSE(PrimaryFont(fixture, u8"b")->Instance().Synthetic.Bold);
    CHECK(Width(fixture, u8"c") == 130);
    CHECK_FALSE(PrimaryFont(fixture, u8"c")->Instance().Synthetic.Oblique);
    CHECK(Width(fixture, u8"d") == 110);
    CHECK_FALSE(PrimaryFont(fixture, u8"d")->Instance().Synthetic.Oblique);
    CHECK(Width(fixture, u8"e") == 200);
  }
}
