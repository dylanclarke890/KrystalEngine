#include "Krystal.Web/Painting/Placement/CaretPlacement.hpp"
#include "catch2/catch_test_macros.hpp"
#include "catch2/generators/catch_generators.hpp"
#include "Krystal.Core/Types/Pair.hpp"
#include "Krystal.Core/Utils/ScopeExit.hpp"
#include "Krystal.Web.Tests/Loader/PageInFrameFixture.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/DOM/Nodes/Text.hpp"
#include "Krystal.Web/DOM/Trees/TreeQueries.hpp"
#include "Krystal.Web/Editing/Position.hpp"
#include "Krystal.Web/Editing/Selection/VisiblePosition.hpp"
#include "Krystal.Web/Page/FrameView.hpp"
#include "Krystal.Web/Page/Settings.hpp"
#include <cstdlib>
#include <format>
#include <string>

namespace krys::web::tests
{
  namespace
  {
    /// @brief Where the caret is at each position in the page, with each affinity: only its bottom and not
    /// its top if @p byBottom.
    KRYS_NODISCARD List<Pair<std::string, RectI>> CaretsInPage(Document &document, bool byBottom)
    {
      List<Pair<std::string, RectI>> carets;
      (void)document.UpdateLayout();
      for (auto *node = document.Body()->FirstChild(); node; node = dom::TreeQueries::Next(*node))
      {
        const auto *text = DynamicDowncast<Text>(*node);
        auto count = text ? static_cast<uint32>(text->Length()) : dom::TreeQueries::CountChildNodes(*node);
        for (uint32 offset = 0; offset <= count; ++offset)
        {
          for (auto affinity : {Affinity::Upstream, Affinity::Downstream})
          {
            auto position =
              VisiblePosition(CreateContainerOffsetPosition(ShareRefPtr(node), offset), affinity);
            auto rect = position.IsNull() ? RectI() : position.AbsoluteCaretBounds();
            if (byBottom)
            {
              rect = RectI(rect.X(), rect.MaxY(), rect.Width(), 0);
            }
            auto name = node->NodeName();
            carets.push_back({std::format("{} {} {}", std::string(name.begin(), name.end()), offset,
                                          affinity == Affinity::Upstream ? "up" : "down"),
                              rect});
          }
        }
      }
      return carets;
    }
  }

  TEST_CASE("CaretPlacement: carets are where the render tree's are", "[Placement][Editing]")
  {
    auto page = GENERATE(
      as<utf8_string> {},
      // Text: wrapped, with white space collapsed and kept, in other elements and aligned.
      u8"<div contenteditable style='width:90px'>Some text  that wraps, <b>bold <i>text</i></b> and "
      u8"more</div>",
      u8"<div contenteditable style='width:90px;white-space:pre-wrap'>Kept   space\nand lines\n\n  too "
      u8"</div>",
      u8"<div contenteditable style='width:120px;text-align:center'>centred text here</div><div "
      u8"contenteditable style='width:120px;text-align:right'>right<br>aligned</div>",
      u8"<div contenteditable style='width:60px'>one<b>two</b><b>three</b>four <u>five</u></div>",
      u8"<div contenteditable "
      u8"style='text-indent:20px;letter-spacing:3px;word-spacing:5px;line-height:40px'>spaced out text</div>",
      u8"<div contenteditable "
      u8"style='width:50px;overflow:hidden;text-overflow:ellipsis;white-space:nowrap'>cut short text</div>",
      u8"<pre contenteditable>\n\n</pre><pre contenteditable "
      u8"style='height:30px;overflow:auto;padding:4px'>\n\none\n</pre><textarea>\n\n</textarea>",
      u8"<div contenteditable style='white-space:pre-line;text-align:center'>one \n\n two</div>",
      // Breaks, and nothing.
      u8"<div contenteditable>one<br>two<br><br>three<br></div>",
      u8"<div contenteditable><br></div><p contenteditable></p><p contenteditable "
      u8"style='text-align:center;text-indent:10px'></p><p contenteditable "
      u8"style='text-align:right;border:3px solid;padding:5px 7px;line-height:40px'></p>",
      u8"<div contenteditable style='direction:rtl;padding:4px;text-indent:9px'></div><div "
      u8"contenteditable>a<span style='padding:3px 5px;border:2px solid'></span>b</div>",
      // Boxes, and what's in and beside them.
      u8"<div contenteditable>a <img style='width:30px;height:40px'> b <span "
      u8"style='display:inline-block;width:40px'>in it</span> c</div>",
      u8"<div contenteditable><img style='display:block;width:30px;height:40px'><hr><p>after</p></div>",
      u8"<div contenteditable>a<table border=1><tr><td>one<td>two<tr><td><br><td></table>b</div>",
      u8"<div contenteditable><button>b</button> <input value=text> <select><option>o</select> end</div>",
      u8"<div contenteditable style='display:flex;padding:6px'><p>one</p><p style='width:50px'>two "
      u8"three</p></div>",
      u8"<div contenteditable><ul><li>one<li>two <b>three</b></ul><ol "
      u8"style='list-style-position:inside'><li>four<li></ol></div>",
      // Bidirectional text.
      u8"<div contenteditable>abc אבג def דה</div><div contenteditable dir=rtl style='width:90px'>אבג abc דה "
      u8"וז def</div>",
      // SVG text.
      u8"<svg width=300 height=90><text x=10 y=30>some <tspan font-size=24>larger</tspan> text</text><text "
      u8"x=20 y=70 textLength=150>stretched</text></svg>",
      u8"<svg width=300 height=90 viewBox='0 0 150 45'><text x=10 y=20>scaled</text><text "
      u8"transform='translate(100 10)'>moved</text></svg>",
      // Scrolled, positioned and transformed.
      u8"<div style='height:60px;overflow:auto' id=s><p contenteditable>one</p><p contenteditable "
      u8"style='margin-top:50px'>two</p><p style='height:200px'></p></div>",
      u8"<div contenteditable style='position:fixed;left:40px;top:50px'>fixed</div><div "
      u8"style='position:absolute;left:100px;top:90px;transform:translate(10px,20px) rotate(90deg)' "
      u8"contenteditable>turned</div>",
      u8"<div contenteditable style='columns:2;width:200px;height:60px;column-fill:auto'>text in columns "
      u8"that goes on from the first one to the second one</div>");
    INFO(reinterpret_cast<const char *>(page.c_str()));
    PageInFrameFixture fixture(u8"<style>body{margin:8px;font:16px/20px 'Liberation Sans'}</style>" + page
                                 + u8"<p style='height:900px'></p>",
                               {400, 300});
    auto &document = *fixture.Document;
    auto &settings = document.GetSettings();
    auto restore = MakeScopeExit([&, was = settings.UsesBoxLayout] { settings.UsesBoxLayout = was; });
    settings.UsesBoxLayout = false;
    (void)document.UpdateLayout();
    if (auto scroller = document.GetElementById(u8"s"))
    {
      scroller->ScrollTo(0, 20);
    }
    document.View()->SetScrollPosition({0, 13});
    // The render tree's carets at the top of a column are higher than it.
    auto byBottom = page.contains(u8"columns:");
    // It rounds the cells of characters in SVG out.
    auto isSVG = page.contains(u8"<svg");
    auto expected = CaretsInPage(document, byBottom);
    settings.UsesBoxLayout = true;
    if (auto scroller = document.GetElementById(u8"s"))
    {
      scroller->ScrollTo(0, 20);
    }
    document.View()->SetScrollPosition({0, 13});
    auto actual = CaretsInPage(document, byBottom);
    REQUIRE(actual.size() == expected.size());
    for (size_t index = 0; index < actual.size(); ++index)
    {
      INFO(expected[index].first);
      CHECK(actual[index].first == expected[index].first);
      const auto &rect = actual[index].second;
      const auto &expectedRect = expected[index].second;
      if (!isSVG)
      {
        CHECK(std::format("{} {} {} {}", rect.X(), rect.Y(), rect.Width(), rect.Height())
              == std::format("{} {} {} {}", expectedRect.X(), expectedRect.Y(), expectedRect.Width(),
                             expectedRect.Height()));
        continue;
      }
      CHECK(rect.IsEmpty() == expectedRect.IsEmpty());
      CHECK(std::abs(rect.X() - expectedRect.X()) <= 2);
      CHECK(std::abs(rect.Y() - expectedRect.Y()) <= 2);
      CHECK(std::abs(rect.MaxY() - expectedRect.MaxY()) <= 2);
    }
  }

  TEST_CASE("CaretPlacement: carets where the render tree's are wrong", "[Placement][Editing]")
  {
    PageInFrameFixture fixture(
      u8"<style>body{margin:8px;font:16px/20px 'Liberation "
      u8"Sans'}p::first-letter{font-size:40px}div{height:80px}"
      u8"</style><div id=rl style='writing-mode:vertical-rl'>Down the page</div><div id=lr "
      u8"style='writing-mode:vertical-lr'>Down the page</div><div id=up style='writing-mode:sideways-lr'>Up "
      u8"the "
      u8"page it goes</div><p id=p>First</p>",
      {400, 600});
    auto &document = *fixture.Document;
    auto &settings = document.GetSettings();
    auto restore = MakeScopeExit([&, was = settings.UsesBoxLayout] { settings.UsesBoxLayout = was; });
    settings.UsesBoxLayout = true;
    (void)document.UpdateLayout();
    auto caretAt = [&](DOMStringView id, uint32 offset, Affinity affinity = Affinity::Downstream)
    {
      auto *text = fixture.ById(id).FirstChild();
      return VisiblePosition(CreateContainerOffsetPosition(ShareRefPtr(text), offset), affinity)
        .AbsoluteCaretBounds();
    };
    // Each line's carets start at its top, or its bottom if it runs up, and go on along it.
    for (const auto *id : {u8"rl", u8"lr"})
    {
      auto box = fixture.ById(id).GetBoundingClientRect();
      auto first = caretAt(id, 0);
      auto second = caretAt(id, 9);
      CHECK(first.Y() == box->Y());
      CHECK(second.Y() == box->Y());
      CHECK((second.X() < first.X()) == (DOMStringView(id) == u8"rl"));
      CHECK(caretAt(id, 11).Y() > caretAt(id, 10).Y());
      CHECK(second.Height() == 1);
      CHECK(second.Width() >= 17);
    }
    auto up = fixture.ById(u8"up").GetBoundingClientRect();
    CHECK(caretAt(u8"up", 0).MaxY() == up->Y() + up->Height());
    CHECK(caretAt(u8"up", 2).Y() < caretAt(u8"up", 1).Y());
    // Before and after the first letter.
    CHECK(caretAt(u8"p", 0).X() == 8);
    CHECK(caretAt(u8"p", 1).X() > 25);
    CHECK(caretAt(u8"p", 2).X() > caretAt(u8"p", 1).X());
  }
}
