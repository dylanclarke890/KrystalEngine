#include "Krystal.Web/Css/CSSOM/CSSImportRule.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/CSSOMTestUtils.hpp"
#include "Krystal.Web.Tests/Loader/PageInFrameFixture.hpp"
#include "Krystal.Web.Tests/Loader/TestLoader.hpp"
#include "Krystal.Web/Css/CSSOM/MediaList.hpp"
#include "Krystal.Web/Css/CSSOM/StyleSheetList.hpp"
#include "Krystal.Web/Dom/Nodes/HTMLDocument.hpp"

namespace krys::web::css::tests
{
  TEST_CASE(
    "CSSImportRule",
    "[CSS][CSSOM][CSSImportRule][cssom-1:dom-cssimportrule-href][cssom-1:dom-cssimportrule-stylesheet]")
  {
    auto sheet = SheetFromText(u8"@import \"a.css\"; "
                               u8"@import url(b.css) layer; "
                               u8"@import url(\"c.css\") layer(x.y) supports(display: grid) screen, print; "
                               u8"@import 'd\"e.css';");

    SECTION("plain")
    {
      auto &rule = RuleAt<CSSImportRule>(*sheet, 0);
      CHECK(TypeOf(rule) == RuleType::Import);
      CHECK(ToNarrow(rule.Href()) == "a.css");
      CHECK_FALSE(rule.LayerName());
      CHECK_FALSE(rule.SupportsText());
      CHECK(rule.Media().Length() == 0);
      CHECK(rule.GetStyleSheet() == nullptr);
      CHECK_FALSE(rule.GetStyleSheet());
      CHECK(RuleText(rule) == "@import url(\"a.css\");");
    }

    SECTION("an anonymous layer")
    {
      auto &rule = RuleAt<CSSImportRule>(*sheet, 1);
      REQUIRE(rule.LayerName());
      CHECK(rule.LayerName()->empty());
      CHECK(RuleText(rule) == "@import url(\"b.css\") layer;");
    }

    SECTION("a layer, a supports condition and media queries")
    {
      auto &rule = RuleAt<CSSImportRule>(*sheet, 2);
      REQUIRE(rule.LayerName());
      CHECK(ToNarrow(*rule.LayerName()) == "x.y");
      REQUIRE(rule.SupportsText());
      CHECK(ToNarrow(*rule.SupportsText()) == "display: grid");
      CHECK(ToNarrow(rule.Media().MediaText()) == "screen, print");
      CHECK(RuleText(rule) == "@import url(\"c.css\") layer(x.y) supports(display: grid) screen, print;");
    }

    SECTION("an escaped URL")
    {
      CHECK(RuleText(*sheet->Item(3)) == "@import url(\"d\\\"e.css\");");
    }
  }

  TEST_CASE("CSSImportRule: the imported style sheet",
            "[CSS][CSSOM][CSSImportRule][cssom-1:dom-cssimportrule-media]"
            "[cssom-1:dom-cssimportrule-stylesheet]")
  {
    web::tests::LoaderFixture loader;
    loader.Strategy.AddText(u8"file:///a.css", u8"b { }");
    web::tests::PageInFrameFixture page {u8"<style>@import 'file:///a.css' print;</style>"};
    web::tests::RunNetworkingTasks();

    REQUIRE(page.Document->StyleSheets().Length() == 1u);
    auto &sheet = Downcast<CSSStyleSheet>(*page.Document->StyleSheets().Item(0));
    auto &rule = RuleAt<CSSImportRule>(sheet, 0);
    auto *imported = rule.GetStyleSheet();
    REQUIRE(imported);
    CHECK(imported == rule.GetStyleSheet());
    CHECK(imported->OwnerRule() == &rule);
    CHECK(imported->ParentStyleSheet() == &sheet);
    CHECK(imported->Length() == 1u);

    // The rule's media is its style sheet's.
    CHECK(imported->Media() == &rule.Media());
    CHECK(ToNarrow(imported->Media()->MediaText()) == "print");
    imported->Media()->AppendMedium(u8"screen");
    CHECK(RuleText(rule) == "@import url(\"file:///a.css\") print, screen;");
  }

  TEST_CASE("CSSImportRule: an import whose supports() condition is false isn't fetched",
            "[CSS][CSSOM][CSSImportRule][css-cascade-5:conditional-import]")
  {
    web::tests::LoaderFixture loader;
    loader.Strategy.AddText(u8"file:///a.css", u8"b { }");
    loader.Strategy.AddText(u8"file:///b.css", u8"b { }");
    web::tests::PageInFrameFixture page {u8"<link rel=stylesheet href='file:///a.css'>"
                                         u8"<style>@import 'file:///a.css' supports(foo: bar); @import "
                                         u8"'file:///b.css' supports(foo: bar);</style>"};
    web::tests::RunNetworkingTasks();

    // The imports don't fetch, and have no style sheet even when the sheet is loaded through a link.
    CHECK_FALSE(std::ranges::contains(loader.Strategy.Requests, utf8_string(u8"file:///b.css")));
    REQUIRE(page.Document->StyleSheets().Length() == 2u);
    auto &sheet = Downcast<CSSStyleSheet>(*page.Document->StyleSheets().Item(1));
    CHECK_FALSE(RuleAt<CSSImportRule>(sheet, 0).GetStyleSheet());
    CHECK_FALSE(RuleAt<CSSImportRule>(sheet, 1).GetStyleSheet());
  }
}
