#include "Krystal.Web/Editing/TextIterator.hpp"
#include "catch2/catch_test_macros.hpp"
#include "catch2/generators/catch_generators.hpp"
#include "Krystal.Core/Utils/ScopeExit.hpp"
#include "Krystal.Web.Tests/Loader/PageInFrameFixture.hpp"
#include "Krystal.Web.Tests/Rendering/PaintTestUtils.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Text.hpp"
#include "Krystal.Web/DOM/Ranges/SimpleRange.hpp"
#include "Krystal.Web/Page/Settings.hpp"
#include <format>
#include <string>

namespace krys::web::tests
{
  namespace
  {
    struct TextFixture : PaintFixture
    {
      explicit TextFixture(utf8_stringview markup) noexcept
          : PaintFixture(u8"<!DOCTYPE html><style>body{margin:0;font:10px/20px sans-serif}</style>"
                           + utf8_string(markup),
                         {400, 300})
      {
        (void)Document->UpdateLayout();
      }

      KRYS_NODISCARD std::string Text(TextIteratorBehaviors behaviors = {}) noexcept
      {
        auto &body = *Document->Body();
        auto text = PlainText(dom::CreateRangeSelectingNodeContents(body), behaviors);
        return std::string(text.begin(), text.end());
      }
    };
  }

  namespace
  {
    /// @brief Each piece of text @p TIterator gives for the page, and the range it's from.
    template <typename TIterator, typename... TArgs>
    KRYS_NODISCARD std::string PiecesOfPage(Document &document, TArgs... args) noexcept
    {
      (void)document.UpdateLayout();
      auto describe = [](const dom::BoundaryPoint &point)
      {
        auto name = point.Container->NodeName();
        return std::format("{}:{}", std::string(name.begin(), name.end()), point.Offset);
      };
      auto pieces = std::string {};
      for (TIterator it(dom::CreateRangeSelectingNodeContents(*document.Body()), args...); !it.AtEnd();
           it.Advance())
      {
        auto range = it.Range();
        pieces += std::format("[{}] {}-{}\n", std::string(it.Text().begin(), it.Text().end()),
                              describe(range.Start), describe(range.End));
      }
      return pieces;
    }
  }

  TEST_CASE("TextIterator: text is the same from the box layout", "[Editing][TextIterator]")
  {
    auto page = GENERATE(
      as<utf8_string> {},
      // White space, collapsed and kept.
      u8"<div style='width:60px'>Some  text that\twraps, <b> bold <i>text </i></b> and\n more </div> <p> x "
      u8"</p>",
      u8"<pre>a  b\n\nc\n</pre><div style='white-space:pre-line'>one \n\n two </div><pre>\n\n</pre>",
      u8"<div style='white-space:pre-wrap;width:40px'>one  two three </div>a <pre>b</pre> c",
      // Blocks, and the margins between them.
      u8"<h1>one</h1><p>two</p><p style='margin:0'>three</p><div><p>four</p></div><ul><li>five<li>six</ul>",
      u8"a<div></div><div>b</div><div style='float:left'>c</div><div style='position:absolute'>d</div>e<hr>f",
      u8"<div style='display:flex'><div>one</div><div>two</div></div><div style='display:grid'><p>three</p>"
      u8"</div><div style='display:contents'>four</div><div style='display:inline-block'>five</div>",
      // Tables.
      u8"<table><caption>cap</caption><thead><tr><th>a<th>b</thead><tr><td>c<td "
      u8"rowspan=2>d<tr><td>e</table>f",
      u8"x<table style='display:inline-table'><tr><td>a<td>b</table>y",
      // What isn't shown.
      u8"a <span style='visibility:hidden'>b <i style='visibility:visible'>c</i></span> d<i hidden>e</i>",
      u8"<div style='overflow:hidden;height:0'>a<p style='position:absolute'>b</p></div>c"
      u8"<div style='content-visibility:hidden'>d<b>e</b></div>f<span style='user-select:none'>g</span>",
      // Text that isn't as it is in the document.
      u8"<style>p::first-letter{font-size:30px}</style><p>First letter</p><p> 'Quoted' text</p>",
      u8"<p style='text-transform:capitalize'>one two</p><q>quoted</q><p style='text-transform:uppercase'>a "
      u8"b",
      // Elements that stand for themselves.
      u8"a<img alt=pic width=9 height=9>b<input value=text><button>c</button><textarea>d\n</textarea>e<br>f"
      u8"<select><option>g</select><progress></progress><span role=img>h</span>",
      u8"<p dir=rtl>\u05D0\u05D1 one \u05D2</p><p>one \u05D0\u05D1 two</p>e\u0301<svg><text y=9>s "
      u8"t</text></svg>");
    PageInFrameFixture fixture(
      u8"<!DOCTYPE html><style>body{font:16px/20px 'Liberation Sans'}</style>" + page, {400, 300});
    auto &document = *fixture.Document;
    auto &settings = document.GetSettings();
    auto restore = MakeScopeExit([&, was = settings.UsesBoxLayout] { settings.UsesBoxLayout = was; });
    INFO(std::string(page.begin(), page.end()));

    for (auto behaviors :
         {TextIteratorBehaviors {}, TextIteratorBehaviors {TextIteratorBehavior::EmitsOriginalText},
          TextIteratorBehaviors {TextIteratorBehavior::IgnoresStyleVisibility},
          TextIteratorBehaviors {TextIteratorBehavior::IgnoresUserSelectNone,
                                 TextIteratorBehavior::BehavesAsIfNodesFollowing},
          TextIteratorBehaviors {TextIteratorBehavior::EntersTextControls,
                                 TextIteratorBehavior::EmitsImageAltText,
                                 TextIteratorBehavior::EntersSkippedContentRelevantToUser},
          TextIteratorBehaviors {TextIteratorBehavior::EmitsCharactersBetweenAllVisiblePositions}})
    {
      settings.UsesBoxLayout = false;
      auto expected = PiecesOfPage<TextIterator>(document, behaviors);
      settings.UsesBoxLayout = true;
      CHECK(PiecesOfPage<TextIterator>(document, behaviors) == expected);
    }
    settings.UsesBoxLayout = false;
    auto expected = PiecesOfPage<SimplifiedBackwardsTextIterator>(document);
    settings.UsesBoxLayout = true;
    CHECK(PiecesOfPage<SimplifiedBackwardsTextIterator>(document) == expected);
  }

  TEST_CASE("TextIterator: plain text", "[Editing][TextIterator]")
  {
    CHECK(TextFixture(u8"<p>one   two\nthree</p>").Text() == "one two three");
    CHECK(TextFixture(u8"<div>a</div><div>b</div>").Text() == "a\nb");
    // Paragraphs with a large enough bottom margin get an extra newline, as headings do.
    CHECK(TextFixture(u8"<p>a</p><p>b</p>").Text() == "a\n\nb");
    CHECK(TextFixture(u8"a<br>b").Text() == "a\nb");
    CHECK(TextFixture(u8"a<span style=display:none>hidden</span>b").Text() == "ab");
    CHECK(TextFixture(u8"a<b>b</b><i>c</i>").Text() == "abc");
    CHECK(TextFixture(u8"<pre>a  b\nc</pre>").Text() == "a  b\nc");
    CHECK(TextFixture(u8"x <span style=visibility:hidden>y</span> z").Text() == "x  z");
    CHECK(TextFixture(u8"<table><tr><td>a</td><td>b</td></tr><tr><td>c</td><td>d</td></tr></table>").Text()
          == "a\tb\nc\td");
    CHECK(TextFixture(u8"<p style=text-transform:uppercase>abc</p>").Text() == "ABC");
  }

  TEST_CASE("TextIterator: replaced elements", "[Editing][TextIterator]")
  {
    TextFixture fixture(u8"a<img alt=pic style=width:10px;height:10px>b");
    CHECK(fixture.Text() == "ab");
    CHECK(fixture.Text(TextIteratorBehavior::EmitsObjectReplacementCharacters)
          == "a\xEF\xBF\xBC"
             "b");
    CHECK(fixture.Text(TextIteratorBehavior::EmitsCharactersBetweenAllVisiblePositions) == "a,b");
  }

  TEST_CASE("TextIterator: ranges and character offsets", "[Editing][TextIterator]")
  {
    TextFixture fixture(u8"<p id=p>hello  world</p>");
    auto &text = Downcast<web::Text>(*fixture.ById(u8"p").FirstChild());
    auto scope = dom::CreateRangeSelectingNodeContents(*fixture.Document->Body());

    TextIterator iterator(scope);
    REQUIRE(!iterator.AtEnd());
    CHECK(std::string(iterator.Text().begin(), iterator.Text().end()) == "hello ");
    CHECK(iterator.Range().Start.Container.get() == &text);
    CHECK(iterator.Range().StartOffset() == 0);
    CHECK(iterator.Range().EndOffset() == 6);
    iterator.Advance();
    REQUIRE(!iterator.AtEnd());
    CHECK(std::string(iterator.Text().begin(), iterator.Text().end()) == "world");
    CHECK(iterator.Range().StartOffset() == 7);

    // Characters count the collapsed text once.
    CHECK(CharacterCount(scope) == 11);
    auto location = ResolveCharacterLocation(scope, 6);
    CHECK(location.Container.get() == &text);
    // A location at the end of a run is there, not at the start of the next.
    CHECK(location.Offset == 6);
    CHECK(ResolveCharacterLocation(scope, 7).Offset == 8);
    auto range = ResolveCharacterRange(scope, {1, 3});
    CHECK(range.StartOffset() == 1);
    CHECK(range.EndOffset() == 4);
    CHECK(GetCharacterRange(scope, range) == CharacterRange {1, 3});

    CharacterIterator characters(scope);
    characters.Advance(7);
    CHECK(characters.Range().StartOffset() == 8);
    CHECK(characters.CharacterOffset() == 7);
  }

  TEST_CASE("TextIterator: backwards", "[Editing][TextIterator]")
  {
    TextFixture fixture(u8"<div id=d>ab<b>cd</b></div><div>ef</div>");
    std::string text;
    for (SimplifiedBackwardsTextIterator it(dom::CreateRangeSelectingNodeContents(*fixture.Document->Body()));
         !it.AtEnd(); it.Advance())
    {
      text.insert(0, std::string(it.Text().begin(), it.Text().end()));
    }
    // The newline for the first block's start is emitted too.
    CHECK(text == "\nabcd\nef");

    BackwardsCharacterIterator characters(dom::CreateRangeSelectingNodeContents(fixture.ById(u8"d")));
    characters.Advance(1);
    CHECK(characters.Range().Start.Container.get() == fixture.ById(u8"d").LastChild()->FirstChild());
    CHECK(characters.Range().EndOffset() == 1);
  }

  TEST_CASE("TextIterator: word aware chunks", "[Editing][TextIterator]")
  {
    TextFixture fixture(u8"<p>ab<b>cd</b> ef</p>");
    WordAwareIterator iterator(dom::CreateRangeSelectingNodeContents(*fixture.Document->Body()));
    REQUIRE(!iterator.AtEnd());
    CHECK(std::string(iterator.Text().begin(), iterator.Text().end()) == "abcd");
  }
}
