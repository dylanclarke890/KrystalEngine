#include "Krystal.Web/Editing/Commands/ApplyStyleCommand.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Editing/EditorTestUtils.hpp"
#include "Krystal.Web/Editing/EditingStyle.hpp"

namespace krys::web::tests
{
  TEST_CASE_METHOD(css::tests::ValueFixture, "ApplyStyleCommand: styling the selection",
                   "[Editing][ApplyStyleCommand]")
  {
    EditorFixture fixture(u8"<div id=e contenteditable>abc</div>");
    auto &root = fixture.ById(u8"e");
    fixture.Select(fixture.TextIn(u8"e"), 1, 2);

    auto apply = [&](css::PropertyId property, css::ValueId value, EditAction action)
    {
      auto style = EditingStyle::Create(property, value);
      ApplyStyleCommand::Create(*fixture.Document, style.get(), action)->Apply();
    };

    auto applyUnderline = [&](TextDecorationChange change)
    {
      auto style = EditingStyle::Create();
      style->SetUnderlineChange(change);
      ApplyStyleCommand::Create(*fixture.Document, style.get(), EditAction::Underline)->Apply();
    };

    SECTION("Bold is a b element")
    {
      apply(css::PropertyId::FontWeight, css::ValueId::Bold, EditAction::Bold);
      CHECK(Narrow(fixture.InnerHTML(root)) == "a<b>b</b>c");
      CHECK(Narrow(fixture.GetEditor().SelectedText()) == "b");
    }

    SECTION("Italic is an i element")
    {
      apply(css::PropertyId::FontStyle, css::ValueId::Italic, EditAction::Italics);
      CHECK(Narrow(fixture.InnerHTML(root)) == "a<i>b</i>c");
    }

    SECTION("Removing bold unwraps the b element")
    {
      apply(css::PropertyId::FontWeight, css::ValueId::Bold, EditAction::Bold);
      apply(css::PropertyId::FontWeight, css::ValueId::Normal, EditAction::Bold);
      CHECK(Narrow(fixture.InnerHTML(root)) == "abc");
    }

    SECTION("Underline is a u element")
    {
      applyUnderline(TextDecorationChange::Add);
      CHECK(Narrow(fixture.InnerHTML(root)) == "a<u>b</u>c");

      // Underlining it again changes nothing.
      applyUnderline(TextDecorationChange::Add);
      CHECK(Narrow(fixture.InnerHTML(root)) == "a<u>b</u>c");

      applyUnderline(TextDecorationChange::Remove);
      CHECK(Narrow(fixture.InnerHTML(root)) == "abc");
    }

    SECTION("Styling is undone as one step")
    {
      apply(css::PropertyId::FontWeight, css::ValueId::Bold, EditAction::Bold);
      CHECK(fixture.Client->UndoStack.size() == 1);
      CHECK(fixture.Run(u8"Undo"));
      CHECK(Narrow(fixture.InnerHTML(root)) == "abc");
    }
  }

  TEST_CASE_METHOD(css::tests::ValueFixture, "ApplyStyleCommand: text decorations in inline styles",
                   "[Editing][ApplyStyleCommand]")
  {
    EditorFixture fixture(u8"<div id=e contenteditable><span id=s style=\"text-decoration: underline "
                          u8"line-through\">abc</span></div>");
    auto &root = fixture.ById(u8"e");
    fixture.Select(fixture.TextIn(u8"s"), 0, 3);

    // Only the line that's removed goes.
    auto style = EditingStyle::Create();
    style->SetUnderlineChange(TextDecorationChange::Remove);
    ApplyStyleCommand::Create(*fixture.Document, style.get(), EditAction::Underline)->Apply();
    auto html = Narrow(fixture.InnerHTML(root));
    INFO(html);
    CHECK(html.find("underline") == std::string::npos);
    CHECK(html.find("line-through") != std::string::npos);
  }
}
