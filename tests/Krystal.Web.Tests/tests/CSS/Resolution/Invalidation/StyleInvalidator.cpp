#include "Krystal.Web/CSS/Resolution/Invalidation/StyleInvalidator.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/CSS/ResolverTestUtils.hpp"
#include "Krystal.Web.Tests/CSS/StyleTestUtils.hpp"
#include "Krystal.Web.Tests/DOM/DOMTestUtils.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/CSSOM/StyleSheetContents.hpp"
#include "Krystal.Web/CSS/Syntax/ParserContext.hpp"
#include "Krystal.Web/DOM/Nodes/ShadowRoot.hpp"
#include "Krystal.Web/HTML/Elements/HTMLStyleElement.hpp"

namespace krys::web::css::tests
{
  using web::tests::CreateElement;

  namespace
  {
    const Colour InvalidatorRed {Colour::red};
  }

  TEST_CASE("StyleInvalidator: style sheet changes", "[Style][StyleInvalidator]")
  {
    ResolverFixture fixture {u8R"(<!DOCTYPE html><style>p { color: rgb(255, 0, 0) }</style>
      <body><p id=a class=x></p><p id=b></p></body>)"};
    auto &document = *fixture.Document;
    document.UpdateStyleIfNeeded();
    auto &a = fixture.ById(u8"a");
    auto &b = fixture.ById(u8"b");
    REQUIRE(Rendered(a).Color() == InvalidatorRed);

    SECTION("An added style sheet invalidates the elements its rules match")
    {
      auto style = CreateStyle(document, u8".x { color: rgb(0, 0, 255) }");
      REQUIRE_FALSE(document.Body()->AppendChild(*style).HasException());
      document.TreeScopeStyle().FlushPendingUpdate();

      CHECK_FALSE(document.HasPendingFullStyleRebuild());
      CHECK(a.StyleValidity() == StyleValidity::ElementInvalid);
      CHECK(b.StyleValidity() == StyleValidity::Valid);

      document.UpdateStyleIfNeeded();
      CHECK(Rendered(a).Color() == Blue);
      CHECK(Rendered(b).Color() == InvalidatorRed);

      SECTION("A removed one rebuilds all style")
      {
        REQUIRE_FALSE(document.Body()->RemoveChild(*style).HasException());
        document.TreeScopeStyle().FlushPendingUpdate();
        CHECK(document.HasPendingFullStyleRebuild());

        document.UpdateStyleIfNeeded();
        CHECK(Rendered(a).Color() == InvalidatorRed);
      }
    }

    SECTION("Rules other than style rules rebuild all style")
    {
      auto style =
        CreateStyle(document, u8"@font-face { font-family: f; src: local(f) } .x { color: rgb(0, 0, 255) }");
      REQUIRE_FALSE(document.Body()->AppendChild(*style).HasException());
      document.TreeScopeStyle().FlushPendingUpdate();
      CHECK(document.HasPendingFullStyleRebuild());

      document.UpdateStyleIfNeeded();
      CHECK(Rendered(a).Color() == Blue);
    }

    SECTION("Media and nested style rules are looked into")
    {
      auto style =
        CreateStyle(document, u8"@media all { .x { color: rgb(0, 0, 255) } } #b { & { color: blue } }");
      REQUIRE_FALSE(document.Body()->AppendChild(*style).HasException());
      document.TreeScopeStyle().FlushPendingUpdate();
      CHECK_FALSE(document.HasPendingFullStyleRebuild());
      CHECK(a.StyleValidity() == StyleValidity::ElementInvalid);
      CHECK(b.StyleValidity() == StyleValidity::ElementInvalid);

      document.UpdateStyleIfNeeded();
      CHECK(Rendered(a).Color() == Blue);
      CHECK(Rendered(b).Color() == Blue);
    }
  }

  TEST_CASE("StyleInvalidator: :has() before the subject", "[Style][StyleInvalidator]")
  {
    ResolverFixture fixture {u8R"(<!DOCTYPE html><style>.p:has(> .a .b) > .s { color: rgb(255, 0, 0) }</style>
      <body><div class=p><div id=a><span id=b></span></div><i id=s class=s></i></div></body>)"};
    auto &document = *fixture.Document;
    document.UpdateStyleIfNeeded();
    auto &s = fixture.ById(u8"s");
    REQUIRE_FALSE(Rendered(s).Color() == InvalidatorRed);

    // Each part of the argument, the leftmost included, can make the subject match.
    REQUIRE_FALSE(fixture.ById(u8"b").SetAttribute(u8"class", u8"b").HasException());
    document.UpdateStyleIfNeeded();
    REQUIRE_FALSE(Rendered(s).Color() == InvalidatorRed);
    REQUIRE_FALSE(fixture.ById(u8"a").SetAttribute(u8"class", u8"a").HasException());
    document.UpdateStyleIfNeeded();
    CHECK(Rendered(s).Color() == InvalidatorRed);

    SECTION("A sheet whose only :has() is before the subject still invalidates on insertion")
    {
      ResolverFixture childFixture {
        u8R"(<!DOCTYPE html><style>.q:has(> .c) > .t { color: rgb(255, 0, 0) }</style>
        <body><div id=q class=q><i id=t class=t></i></div></body>)"};
      auto &childDocument = *childFixture.Document;
      childDocument.UpdateStyleIfNeeded();
      auto &t = childFixture.ById(u8"t");
      REQUIRE_FALSE(Rendered(t).Color() == InvalidatorRed);

      auto child = CreateElement(childDocument, u8"b");
      REQUIRE_FALSE(child->SetAttribute(u8"class", u8"c").HasException());
      REQUIRE_FALSE(childFixture.ById(u8"q").AppendChild(*child).HasException());
      childDocument.UpdateStyleIfNeeded();
      CHECK(Rendered(t).Color() == InvalidatorRed);
    }
  }

  TEST_CASE("StyleInvalidator: rule information and direct invalidation", "[Style][StyleInvalidator]")
  {
    ResolverFixture fixture {
      u8R"(<!DOCTYPE html><body><div id=d class=x><p id=p class=y></p><p id=q></p></div>
      <div id=e></div></body>)"};
    auto &document = *fixture.Document;
    document.UpdateStyleIfNeeded();

    SECTION("Sheets with only style rules don't dirty all style")
    {
      StyleInvalidator invalidator({ParseSheet(u8".y { color: blue }")},
                                   fixture.GetResolver().MediaQueryEvaluator());
      CHECK_FALSE(invalidator.DirtiesAllStyle());

      invalidator.InvalidateStyle(document);
      CHECK(fixture.ById(u8"p").StyleValidity() == StyleValidity::ElementInvalid);
      CHECK(fixture.ById(u8"q").StyleValidity() == StyleValidity::Valid);
      CHECK(fixture.ById(u8"d").StyleValidity() == StyleValidity::Valid);
    }

    SECTION("Other rules dirty all style")
    {
      StyleInvalidator invalidator({ParseSheet(u8"@font-face { font-family: a }")},
                                   fixture.GetResolver().MediaQueryEvaluator());
      CHECK(invalidator.DirtiesAllStyle());

      invalidator.InvalidateStyle(document.TreeScopeStyle());
      CHECK(document.HasPendingFullStyleRebuild());
    }

    SECTION("Invalidating an element's subtree")
    {
      StyleInvalidator invalidator({ParseSheet(u8".x, .y { color: blue }")},
                                   fixture.GetResolver().MediaQueryEvaluator());
      invalidator.InvalidateStyle(fixture.ById(u8"d"));
      CHECK(fixture.ById(u8"d").StyleValidity() == StyleValidity::ElementInvalid);
      CHECK(fixture.ById(u8"p").StyleValidity() == StyleValidity::ElementInvalid);
      CHECK(fixture.ById(u8"e").StyleValidity() == StyleValidity::Valid);
    }
  }

  TEST_CASE("StyleInvalidator: shadow trees", "[Style][StyleInvalidator]")
  {
    ResolverFixture fixture {
      u8R"html(<!DOCTYPE html><body><div id=host><span id=light class=s></span></div></body>)html"};
    auto &document = *fixture.Document;
    auto &host = fixture.ById(u8"host");
    auto shadow = host.AttachShadow({}).ReleaseValue();
    auto inner = CreateElement(document, u8"div");
    REQUIRE_FALSE(inner->SetAttribute(u8"class", u8"i").HasException());
    auto slot = CreateElement(document, u8"slot");
    REQUIRE_FALSE(shadow->AppendChild(*inner).HasException());
    REQUIRE_FALSE(shadow->AppendChild(*slot).HasException());
    document.UpdateStyleIfNeeded();
    REQUIRE(Rendered(*inner).Color() != Blue);

    SECTION("An added sheet invalidates its shadow tree")
    {
      auto style = CreateStyle(document, u8".i { color: rgb(0, 0, 255) }");
      REQUIRE_FALSE(shadow->AppendChild(*style).HasException());
      document.UpdateStyleIfNeeded();
      CHECK(Rendered(*inner).Color() == Blue);
    }

    SECTION(":host and ::slotted() rules invalidate the host and its children")
    {
      auto style = CreateStyle(document, u8":host { color: rgb(0, 0, 255) } ::slotted(.s) { width: 5px }");
      REQUIRE_FALSE(shadow->AppendChild(*style).HasException());
      document.UpdateStyleIfNeeded();
      CHECK(Rendered(host).Color() == Blue);
      CHECK(ResolverFixture::Serialised(Rendered(fixture.ById(u8"light")),
                                        Rendered(fixture.ById(u8"light")).Width())
            == "5px");

      StyleInvalidator::InvalidateHostAndSlottedStyleIfNeeded(*shadow);
      CHECK(host.StyleValidity() == StyleValidity::ElementInvalid);
      CHECK(fixture.ById(u8"light").StyleValidity() == StyleValidity::ElementInvalid);
      document.UpdateStyleIfNeeded();

      // Changing the sheet's contents invalidates them again.
      REQUIRE_FALSE(style->TextContent(u8".i { color: rgb(0, 0, 255) }").HasException());
      document.UpdateStyleIfNeeded();
      CHECK(Rendered(host).Color() != Blue);
      CHECK(ResolverFixture::Serialised(Rendered(fixture.ById(u8"light")),
                                        Rendered(fixture.ById(u8"light")).Width())
            == "auto");
    }

    SECTION("::part() rules")
    {
      REQUIRE_FALSE(inner->SetAttribute(u8"part", u8"p").HasException());
      auto style = CreateStyle(document, u8"#host::part(p) { color: rgb(0, 0, 255) }");
      REQUIRE_FALSE(document.Body()->AppendChild(*style).HasException());
      document.UpdateStyleIfNeeded();
      CHECK(Rendered(*inner).Color() == Blue);

      // Changing the part name invalidates the element.
      REQUIRE_FALSE(inner->SetAttribute(u8"part", u8"q").HasException());
      CHECK(inner->StyleValidity() == StyleValidity::ElementInvalid);
      document.UpdateStyleIfNeeded();
      CHECK(Rendered(*inner).Color() != Blue);

      StyleInvalidator::InvalidateShadowParts(*shadow);
      CHECK(inner->StyleValidity() == StyleValidity::ElementInvalid);
    }
  }
}
