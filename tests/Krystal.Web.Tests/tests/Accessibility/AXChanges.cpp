#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Accessibility/AXTestUtils.hpp"
#include "Krystal.Web.Tests/BoxLayout/LayoutTestUtils.hpp"
#include "Krystal.Web/Accessibility/AXLogger.hpp"
#include "Krystal.Web/Accessibility/AXNotifications.hpp"
#include "Krystal.Web/Accessibility/AXObject.hpp"
#include "Krystal.Web/DOM/Nodes/CharacterData.hpp"
#include "Krystal.Web/HTML/Elements/HTMLSelectElement.hpp"

#include <algorithm>
#include <filesystem>
#include <format>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

namespace krys::web::ax::tests
{
  namespace
  {
    struct AXChange
    {
      const char *Name;
      void (*Apply)(AXFixture &);
    };

    void SetOn(AXFixture &page, DOMStringView id, DOMStringAtom name, DOMString value)
    {
      REQUIRE_FALSE(page.ById(id).SetAttribute(krys::move(name), krys::move(value)).HasException());
    }

    KRYS_NODISCARD std::string AsText(utf8_stringview text)
    {
      return std::string(text.begin(), text.end());
    }

    /// @brief Makes the objects of everything in the tree.
    void MakeObjectsUnder(AXObject &object)
    {
      for (const auto &child : object.Children())
      {
        MakeObjectsUnder(*child);
      }
    }

    constexpr utf8_stringview ChangingPage =
      u8"<style>.gone { display: none } .shown { display: block !important } .hidden { visibility: hidden }"
      u8".before::before { content: 'Before' } .contents { display: contents }</style>"
      u8"<main id=main><p id=p>First <b id=b>bold</b></p><p id=second>Second</p>"
      u8"<div id=off style='display: none'><button id=inOff>In off</button></div>"
      u8"<div id=wrapper><section id=section aria-label=Part><p id=inner>Inner</p></section></div>"
      u8"<ul id=list><li id=item>Item</li><li>Other</li></ul>"
      u8"<table id=table><caption>Data</caption><tr id=row><th>A<th>B<tr><td id=cell>1<td>2</table>"
      u8"<select id=menu><option>One<option id=two>Two</select>"
      u8"<select id=box size=3><option>Red<option id=blue>Blue</select>"
      u8"<div id=live aria-live=polite>Quiet</div></main>";

    const AXChange Changes[] = {
      {"nothing", [](AXFixture &) {}},
      {"text", [](AXFixture &page)
       { Downcast<CharacterData>(*page.ById(u8"second").FirstChild()).Data(u8"Changed"); }},
      {"text to nothing",
       [](AXFixture &page) { Downcast<CharacterData>(*page.ById(u8"second").FirstChild()).Data(u8""); }},
      {"text in a live region",
       [](AXFixture &page) { Downcast<CharacterData>(*page.ById(u8"live").FirstChild()).Data(u8"Loud"); }},
      {"new content", [](AXFixture &page)
       { REQUIRE_FALSE(page.ById(u8"p").InnerHTML(u8"New <a href=x>link</a>").HasException()); }},
      {"removed element", [](AXFixture &page) { REQUIRE_FALSE(page.ById(u8"b").Remove().HasException()); }},
      {"display: none", [](AXFixture &page) { SetOn(page, u8"section", u8"class", u8"gone"); }},
      {"display: none around a section",
       [](AXFixture &page) { SetOn(page, u8"wrapper", u8"class", u8"gone"); }},
      {"display: block", [](AXFixture &page) { SetOn(page, u8"off", u8"class", u8"shown"); }},
      {"display: contents", [](AXFixture &page) { SetOn(page, u8"section", u8"class", u8"contents"); }},
      {"display: flex", [](AXFixture &page) { SetOn(page, u8"wrapper", u8"style", u8"display: flex"); }},
      {"visibility: hidden", [](AXFixture &page) { SetOn(page, u8"section", u8"class", u8"hidden"); }},
      {"inert", [](AXFixture &page) { SetOn(page, u8"section", u8"inert", u8""); }},
      {"::before", [](AXFixture &page) { SetOn(page, u8"second", u8"class", u8"before"); }},
      {"no list markers", [](AXFixture &page) { SetOn(page, u8"list", u8"style", u8"list-style: none"); }},
      {"colour", [](AXFixture &page) { SetOn(page, u8"p", u8"style", u8"color: red"); }},
      {"table row removed",
       [](AXFixture &page) { REQUIRE_FALSE(page.ById(u8"row").Remove().HasException()); }},
      {"cell text",
       [](AXFixture &page) { Downcast<CharacterData>(*page.ById(u8"cell").FirstChild()).Data(u8"100"); }},
      {"menu selection",
       [](AXFixture &page) { Downcast<HTMLSelectElement>(page.ById(u8"menu")).SelectedIndex(1); }},
      {"list box selection",
       [](AXFixture &page) { Downcast<HTMLSelectElement>(page.ById(u8"box")).SelectedIndex(1); }},
      {"option removed", [](AXFixture &page) { REQUIRE_FALSE(page.ById(u8"two").Remove().HasException()); }},
      {"role", [](AXFixture &page) { SetOn(page, u8"second", u8"role", u8"note"); }},
    };
  }

  // What each change to a page tells the host, and the tree afterwards, against what was last recorded. A
  // missing recording is written, to be reviewed: delete it to record it again.
  TEST_CASE("AXChanges: changes post the notifications that were recorded", "[Accessibility][AXChanges]")
  {
    layout::tests::RegisterAhem();
    std::string text;
    for (const auto &change : Changes)
    {
      AXFixture page(utf8_string(ChangingPage), {400, 600});
      auto *root = page.Cache().RootObject();
      REQUIRE(root);
      MakeObjectsUnder(*root);
      (void)page.TakeNotifications();
      change.Apply(page);
      (void)page.Document->UpdateLayout();

      std::vector<std::string> posted;
      for (const auto &[object, notification] : page.TakeNotifications())
      {
        posted.push_back(
          AsText(NotificationToString(notification)) + ": "
          + AsText(AXLogger::ObjectAsText(
            *object, {AXStreamOption::Role, AXStreamOption::IdentifierAttribute, AXStreamOption::Name})));
      }
      std::ranges::sort(posted);
      text += std::format("## {}\n", change.Name);
      for (const auto &line : posted)
      {
        text += line + "\n";
      }
      text +=
        AsText(page.Tree({AXStreamOption::Role, AXStreamOption::IdentifierAttribute, AXStreamOption::Name}))
        + "\n";
    }

    const auto recording = std::filesystem::path {KRYS_WEB_TESTS_DATA_DIR} / "accessibility" / "changes.txt";
    if (!std::filesystem::exists(recording))
    {
      std::ofstream(recording, std::ios::binary) << text;
      FAIL_CHECK("What changes post wasn't recorded, and is now; review it before committing.");
      return;
    }
    std::ifstream stream(recording, std::ios::binary);
    auto recorded = std::string(std::istreambuf_iterator<char>(stream), {});
    std::erase(recorded, '\r');
    CHECK(text == recorded);
  }
}
