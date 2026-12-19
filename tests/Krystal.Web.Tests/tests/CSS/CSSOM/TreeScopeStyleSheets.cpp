#include "Krystal.Web/CSS/CSSOM/TreeScopeStyleSheets.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/CSS/CSSOMTestUtils.hpp"
#include "Krystal.Web.Tests/DOM/DOMTestUtils.hpp"
#include "Krystal.Web/CSS/CSSOM/StyleSheetList.hpp"
#include "Krystal.Web/CSS/Resolution/TreeScopeStyle.hpp"
#include "Krystal.Web/DOM/Nodes/HTMLDocument.hpp"
#include "Krystal.Web/DOM/Nodes/Text.hpp"
#include "Krystal.Web/DOM/Types/ExceptionOr.hpp"
#include "Krystal.Web/HTML/Elements/HTMLHeadElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLStyleElement.hpp"

namespace krys::web::css::tests
{
  namespace
  {
    /// @brief Whether the rules of the sheet of the `<style>` with id @p id apply.
    KRYS_NODISCARD bool SheetSetApplies(Document &document, utf8_stringview id)
    {
      auto element = document.GetElementById(DOMString(id));
      REQUIRE(element);
      auto *sheet = Downcast<HTMLStyleElement>(*element).Sheet();
      REQUIRE(sheet);
      return document.TreeScopeStyle().ActiveStyleSheetsContains(*sheet);
    }
  }

  TEST_CASE("TreeScopeStyleSheets: style sheet sets",
            "[CSS][CSSOM][TreeScopeStyleSheets][cssom-1:css-style-sheet-collections]")
  {
    web::tests::RunTasks();
    auto document = web::tests::ParseDocument(u8"<!DOCTYPE html><style id=persistent>a {}</style>"
                                              u8"<style id=first title=First>a {}</style>"
                                              u8"<style id=second title=Second>a {}</style>"
                                              u8"<style id=alsoFirst title=First>a {}</style>");
    auto &scope = document->TreeScopeStyle();
    scope.FlushPendingUpdate();

    // The first titled sheet names the preferred set; untitled sheets always apply.
    CHECK(SheetSetApplies(*document, u8"persistent"));
    CHECK(SheetSetApplies(*document, u8"first"));
    CHECK(SheetSetApplies(*document, u8"alsoFirst"));
    CHECK_FALSE(SheetSetApplies(*document, u8"second"));
    // Every sheet is listed, applying or not.
    CHECK(document->StyleSheets().Length() == 4u);

    SECTION("Changing the preferred set name chooses another set")
    {
      scope.ChangePreferredStyleSheetSetName(u8"Second");
      scope.FlushPendingUpdate();
      CHECK(SheetSetApplies(*document, u8"persistent"));
      CHECK(SheetSetApplies(*document, u8"second"));
      CHECK_FALSE(SheetSetApplies(*document, u8"first"));
    }

    SECTION("Adopted sheets are in no set")
    {
      auto sheet = CSSStyleSheet::Create(*document, {}).ReleaseValue();
      REQUIRE_FALSE(sheet->ReplaceSync(u8"a {}").HasException());
      sheet->SetTitle(u8"Second");
      REQUIRE_FALSE(document->SetAdoptedStyleSheets({sheet}).HasException());
      scope.FlushPendingUpdate();
      CHECK(scope.ActiveStyleSheetsContains(*sheet));
    }

    SECTION("A sheet added by script before the others keeps tree order")
    {
      auto style = document->CreateElement(u8"style").ReleaseValue();
      REQUIRE_FALSE(style->SetAttribute(u8"id", u8"early").HasException());
      REQUIRE_FALSE(style->AppendChild(*document->CreateTextNode(u8"b {}")).HasException());
      auto head = document->Head();
      REQUIRE_FALSE(head->InsertBefore(*style, head->FirstChild()).HasException());
      scope.FlushPendingUpdate();
      auto *sheet = Downcast<HTMLStyleElement>(*style).Sheet();
      REQUIRE(sheet);
      CHECK(document->StyleSheets().Item(0) == sheet);
    }
  }

  // FIXME: Set the disabled flag of the sheets outside the enabled set, as CSSOM does.
  TEST_CASE("TreeScopeStyleSheets: sheets outside the preferred set are disabled",
            "[CSS][CSSOM][TreeScopeStyleSheets][cssom-1:add-a-css-style-sheet][!shouldfail]")
  {
    web::tests::RunTasks();
    auto document = web::tests::ParseDocument(
      u8"<!DOCTYPE html><style title=First>a {}</style><style id=second title=Second>a {}</style>");
    document->TreeScopeStyle().FlushPendingUpdate();
    auto element = document->GetElementById(u8"second");
    REQUIRE(element);
    auto *sheet = Downcast<HTMLStyleElement>(*element).Sheet();
    REQUIRE(sheet);
    CHECK(sheet->Disabled());
  }
}
