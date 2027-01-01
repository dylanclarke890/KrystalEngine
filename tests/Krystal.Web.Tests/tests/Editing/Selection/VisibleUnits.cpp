#include "Krystal.Web/Editing/Selection/VisibleUnits.hpp"
#include "catch2/catch_test_macros.hpp"
#include "catch2/generators/catch_generators.hpp"
#include "Krystal.Core/Utils/ScopeExit.hpp"
#include "Krystal.Web.Tests/Loader/PageInFrameFixture.hpp"
#include "Krystal.Web.Tests/Rendering/PaintTestUtils.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Text.hpp"
#include "Krystal.Web/DOM/Trees/TreeQueries.hpp"
#include "Krystal.Web/Editing/RenderedContent.hpp"
#include "Krystal.Web/Editing/Selection/PositionAtPoint.hpp"
#include "Krystal.Web/Page/Settings.hpp"
#include "Krystal.Web/Rendering/HitTesting/HitTestRequest.hpp"
#include "Krystal.Web/Rendering/HitTesting/HitTestResult.hpp"
#include <format>
#include <string>

namespace krys::web::tests
{
  namespace
  {
    struct UnitsFixture : PaintFixture
    {
      explicit UnitsFixture(utf8_stringview markup) noexcept
          : PaintFixture(u8"<!DOCTYPE html><style>body{margin:0;font:10px/20px sans-serif}</style>"
                           + utf8_string(markup),
                         {400, 300})
      {
        (void)Document->UpdateLayout();
      }

      KRYS_NODISCARD Text &TextIn(DOMStringView id) noexcept
      {
        return Downcast<Text>(*ById(id).FirstChild());
      }
    };

    KRYS_NODISCARD VisiblePosition VisibleAt(Node &node, uint32 offset) noexcept
    {
      return VisiblePosition(CreateContainerOffsetPosition(ShareRefPtr(&node), offset));
    }

    KRYS_NODISCARD int32 UnitOffsetOf(const VisiblePosition &position) noexcept
    {
      return position.DeepEquivalent().DeprecatedEditingOffset();
    }
  }

  namespace
  {
    /// @brief Where each way of moving from each position in the page goes.
    KRYS_NODISCARD List<std::string> MovesInPage(Document &document) noexcept
    {
      (void)document.UpdateLayout();
      auto describe = [](const VisiblePosition &position)
      {
        const auto &deep = position.DeepEquivalent();
        if (position.IsNull())
        {
          return std::string("none");
        }
        auto *node = deep.DeprecatedNode();
        auto name = node->NodeName();
        return std::format("{}#{} {}{}", std::string(name.begin(), name.end()),
                           dom::TreeQueries::Index(*node), deep.DeprecatedEditingOffset(),
                           position.GetAffinity() == Affinity::Upstream ? " up" : "");
      };
      auto moves = List<std::string> {};
      for (auto *node = document.Body()->FirstChild(); node; node = dom::TreeQueries::Next(*node))
      {
        const auto *text = DynamicDowncast<Text>(*node);
        auto count = text ? static_cast<uint32>(text->Length()) : dom::TreeQueries::CountChildNodes(*node);
        for (uint32 offset = 0; offset <= count; ++offset)
        {
          for (auto affinity : {Affinity::Upstream, Affinity::Downstream})
          {
            auto from = VisiblePosition(CreateContainerOffsetPosition(ShareRefPtr(node), offset), affinity);
            if (from.IsNull() || !RenderedStyleOf(*node))
            {
              continue;
            }
            auto point = LayoutUnit(from.LineDirectionPointForBlockDirectionNavigation());
            auto where = std::format("{} -> ", describe(from));
            auto add = [&](const char *how, const VisiblePosition &to)
            {
              moves.push_back(where + how + ": " + describe(to));
            };
            add("left", from.Left());
            add("right", from.Right());
            add("left word", LeftWordPosition(from, true));
            add("right word", RightWordPosition(from, true));
            add("line start", StartOfLine(from));
            add("line end", EndOfLine(from));
            add("logical line start", LogicalStartOfLine(from));
            add("logical line end", LogicalEndOfLine(from));
            // The render tree's carets are misplaced on the later lines of vertical text.
            if (RenderedStyleOf(*node)->GetWritingMode().IsHorizontal())
            {
              add("line above", PreviousLinePosition(from, point));
              add("line below", NextLinePosition(from, point));
            }
          }
        }
      }
      return moves;
    }
  }

  TEST_CASE("VisibleUnits: moves are the same from the box layout", "[Editing][VisibleUnits]")
  {
    auto page = GENERATE(
      as<utf8_string> {},
      u8"<div contenteditable style='width:90px'>Some text  that wraps, <b>bold <i>text</i></b> and "
      u8"more</div>",
      u8"<div contenteditable style='width:90px;white-space:pre-wrap'>Kept   space\nand lines\n\n  too "
      u8"</div>",
      u8"<div contenteditable>one<br>two<br><br>three<br></div><p>not editable</p><p "
      u8"contenteditable>last</p>",
      u8"<div contenteditable><p>first line</p><p></p><p>second <img width=20 height=20> one</p></div>",
      u8"<div contenteditable>one \u05D0\u05D1\u05D2 two \u05D3\u05D4 12 \u05D5</div>",
      u8"<div contenteditable dir=rtl style='width:80px'>\u05D0\u05D1 one two \u05D2 \u05D3\u05D4 "
      u8"three</div>",
      u8"<style>b::before{content:'x'}</style><ul contenteditable><li>one<li>a <b>two</b> c</ul>",
      u8"<div contenteditable style='text-align:center;width:120px'>centred text here and more of it</div>",
      u8"<div contenteditable>a <span style='display:inline-block;width:40px'>b c d</span> e</div>",
      u8"<table contenteditable><tr><td>a b<td>c<tr><td>d<td>e f</table>",
      u8"<div contenteditable style='writing-mode:vertical-rl;height:80px'>vertical text that wraps</div>",
      u8"<textarea cols=10>some text\nin a box</textarea><input value='one two'>");
    PageInFrameFixture fixture(
      u8"<!DOCTYPE html><style>body{font:16px/20px 'Liberation Sans'}</style>" + page, {400, 300});
    auto &document = *fixture.Document;
    auto &settings = document.GetSettings();
    auto restore = MakeScopeExit([&, was = settings.UsesBoxLayout] { settings.UsesBoxLayout = was; });
    settings.UsesBoxLayout = false;
    auto expected = MovesInPage(document);
    settings.UsesBoxLayout = true;
    auto moves = MovesInPage(document);
    INFO(std::string(page.begin(), page.end()));
    REQUIRE(moves.size() == expected.size());
    for (size_t index = 0; index < moves.size(); ++index)
    {
      CHECK(moves[index] == expected[index]);
    }
  }

  TEST_CASE("VisibleUnits: lines beside each other in vertical text", "[Editing][VisibleUnits]")
  {
    PageInFrameFixture fixture(
      u8"<!DOCTYPE html><style>body{font:16px/20px 'Liberation Sans'}</style>"
      u8"<div id=d style='writing-mode:vertical-rl;height:80px'>vertical text that wraps",
      {400, 300});
    auto &settings = fixture.Document->GetSettings();
    auto restore = MakeScopeExit([&, was = settings.UsesBoxLayout] { settings.UsesBoxLayout = was; });
    settings.UsesBoxLayout = true;
    (void)fixture.Document->UpdateLayout();
    // From the start of the second line to those of the lines before and after it.
    auto from = VisibleAt(*fixture.ById(u8"d").FirstChild(), 9);
    auto point = LayoutUnit(from.LineDirectionPointForBlockDirectionNavigation());
    CHECK(UnitOffsetOf(PreviousLinePosition(from, point)) == 0);
    CHECK(UnitOffsetOf(NextLinePosition(from, point)) == 19);
  }

  TEST_CASE("PositionAtPoint: clicks are at the same positions from the box layout",
            "[Editing][PositionAtPoint]")
  {
    auto page = GENERATE(
      as<utf8_string> {},
      u8"<div contenteditable style='width:90px'>Some text  that wraps, <b>bold <i>text</i></b> and "
      u8"more</div>",
      u8"<div contenteditable style='width:90px;white-space:pre-wrap'>Kept   space\nand lines\n\n  too "
      u8"</div>",
      u8"<div contenteditable>one<br>two<br><br>three<br></div><p>not editable</p><p "
      u8"contenteditable>last</p>",
      u8"<div contenteditable><p>first line</p><p></p><p>second <img width=20 height=20> one</p></div>",
      u8"<div contenteditable>one \u05D0\u05D1\u05D2 two \u05D3\u05D4 12 \u05D5</div>",
      u8"<div contenteditable dir=rtl style='width:80px'>\u05D0\u05D1 one two \u05D2 \u05D3\u05D4 "
      u8"three</div>",
      u8"<style>b::before{content:'x'}</style><ul contenteditable><li>one<li>a <b>two</b> c</ul>",
      u8"<div contenteditable style='text-align:center;width:120px'>centred text here and more of it</div>",
      u8"<div contenteditable>a <span style='display:inline-block;width:40px'>b c d</span> e</div>",
      u8"<table contenteditable><tr><td>a b<td>c<tr><td>d<td>e f</table>",
      u8"<div contenteditable style='writing-mode:vertical-rl;height:80px'>vertical text that wraps</div>",
      u8"<div contenteditable style='height:50px;overflow:auto;width:100px'>text that scrolls in a "
      u8"box<br>and more</div>",
      u8"<div style='columns:2;height:60px'>text in columns that goes on into the next one<p>and "
      u8"more</p></div>",
      u8"<div style='display:flex'><p>one two</p><p contenteditable>three</p></div><hr>a<div "
      u8"style='float:left'>b",
      u8"<svg width=300 height=80><text x=20 y=30>some <tspan fill=red>text</tspan> here</text></svg>",
      u8"<textarea cols=10>some text\nin a box</textarea><input value='one two'>");
    PageInFrameFixture fixture(
      u8"<!DOCTYPE html><style>body{font:16px/20px 'Liberation Sans'}</style>" + page, {400, 300});
    auto &document = *fixture.Document;
    auto &settings = document.GetSettings();
    auto restore = MakeScopeExit([&, was = settings.UsesBoxLayout] { settings.UsesBoxLayout = was; });
    auto clicks = [&]
    {
      (void)document.UpdateLayout();
      auto positions = List<std::string> {};
      for (auto y = 2; y < 240; y += 9)
      {
        for (auto x = 3; x < 400; x += 13)
        {
          auto result = HitTestResult(LayoutPoint(x, y));
          (void)document.HitTest(HitTestRequest(), result);
          auto *node = result.TargetNode();
          auto position = node ? PositionAtPoint(*node, result) : VisiblePosition {};
          auto *at = position.DeepEquivalent().DeprecatedNode();
          auto name = at ? at->NodeName() : DOMString {};
          positions.push_back(
            std::format("{},{} -> click: {}", x, y,
                        at ? std::format("{}#{} {}{}", std::string(name.begin(), name.end()),
                                         dom::TreeQueries::Index(*at),
                                         position.DeepEquivalent().DeprecatedEditingOffset(),
                                         position.GetAffinity() == Affinity::Upstream ? " up" : "")
                           : std::string("none")));
        }
      }
      return positions;
    };
    settings.UsesBoxLayout = false;
    auto expected = clicks();
    settings.UsesBoxLayout = true;
    auto moves = clicks();
    INFO(std::string(page.begin(), page.end()));
    for (size_t index = 0; index < moves.size(); ++index)
    {
      // Each is one of 31 across.
      auto x = 3 + static_cast<int32>(index % 31) * 13;
      auto y = 2 + static_cast<int32>(index / 31) * 9;
      // The render tree misplaces these: see the next test.
      if ((page.contains(u8"columns") && (y < 8 || y >= 47)) || (page.contains(u8"<table") && y == 56)
          || (page.contains(u8"::before") && x == 68))
      {
        continue;
      }
      CHECK(moves[index] == expected[index]);
    }
  }

  TEST_CASE("PositionAtPoint: where the render tree is wrong", "[Editing][PositionAtPoint]")
  {
    PageInFrameFixture fixture(
      u8"<!DOCTYPE html><style>body{font:16px/20px 'Liberation "
      u8"Sans';margin:8px}b::before{content:'x'}</style>"
      u8"<div>a <b id=b>two</b></div><table id=t><tr><td>a b<td>c<tr><td>d<td id=e>e f</table>"
      u8"<div id=c style='columns:2;height:60px'>text in columns that goes on into the next one</div>",
      {400, 300});
    auto &settings = fixture.Document->GetSettings();
    auto restore = MakeScopeExit([&, was = settings.UsesBoxLayout] { settings.UsesBoxLayout = was; });
    settings.UsesBoxLayout = true;
    (void)fixture.Document->UpdateLayout();
    auto at = [&](float x, float y)
    {
      return PositionAtPoint(*fixture.Document->Body(), {x, y}, {});
    };

    // Beside the text a `::before` adds, not at the start of the line.
    auto beforeB = VisibleAt(*fixture.ById(u8"b").FirstChild(), 0);
    CHECK(at(26, 18) == beforeB);

    // Below a table, in the cell above.
    auto table = fixture.ById(u8"t").GetBoundingClientRect();
    auto cell = fixture.ById(u8"e").GetBoundingClientRect();
    auto belowCell = PositionAtPoint(
      fixture.ById(u8"t"),
      {static_cast<float>(cell->Right()) - 2.f, static_cast<float>(table->Bottom()) - 1.f}, {});
    CHECK(belowCell.DeepEquivalent().DeprecatedNode() == fixture.ById(u8"e").FirstChild());

    // Above columns, at the closest character.
    auto columns = fixture.ById(u8"c").GetBoundingClientRect();
    auto above = PositionAtPoint(fixture.ById(u8"c"), {60.f, static_cast<float>(columns->Top()) - 3.f}, {});
    CHECK(above.DeepEquivalent().DeprecatedNode() == fixture.ById(u8"c").FirstChild());
    CHECK(UnitOffsetOf(above) > 3);
  }

  TEST_CASE("VisibleUnits: words", "[Editing][VisibleUnits]")
  {
    UnitsFixture fixture(u8"<p id=p>The quick, brown fox.</p>");
    auto &text = fixture.TextIn(u8"p");

    CHECK(UnitOffsetOf(StartOfWord(VisibleAt(text, 6))) == 4);
    CHECK(UnitOffsetOf(EndOfWord(VisibleAt(text, 6))) == 9);
    // On a boundary, the right word by default, the left word if asked.
    CHECK(UnitOffsetOf(StartOfWord(VisibleAt(text, 4))) == 4);
    CHECK(UnitOffsetOf(EndOfWord(VisibleAt(text, 9), WordSide::LeftWordIfOnBoundary)) == 9);
    CHECK(UnitOffsetOf(StartOfWord(VisibleAt(text, 9), WordSide::LeftWordIfOnBoundary)) == 4);
    CHECK(IsStartOfWord(VisibleAt(text, 11)));
    CHECK(!IsStartOfWord(VisibleAt(text, 12)));

    CHECK(UnitOffsetOf(NextWordPosition(VisibleAt(text, 0))) == 3);
    CHECK(UnitOffsetOf(NextWordPosition(VisibleAt(text, 3))) == 9);
    CHECK(UnitOffsetOf(PreviousWordPosition(VisibleAt(text, 9))) == 4);
    CHECK(UnitOffsetOf(PreviousWordPosition(VisibleAt(text, 4))) == 0);

    // Windows moves right to the start of the next word.
    CHECK(UnitOffsetOf(RightWordPosition(VisibleAt(text, 0), true)) == 4);
    CHECK(UnitOffsetOf(RightWordPosition(VisibleAt(text, 0), false)) == 3);
    CHECK(UnitOffsetOf(LeftWordPosition(VisibleAt(text, 9), true)) == 4);
  }

  TEST_CASE("VisibleUnits: words across elements", "[Editing][VisibleUnits]")
  {
    UnitsFixture fixture(u8"<p id=p>wo<b id=b>rd</b> next</p>");
    auto &b = *fixture.ById(u8"b").FirstChild();
    auto start = StartOfWord(VisibleAt(b, 1));
    CHECK(start.DeepEquivalent().DeprecatedNode() == &fixture.TextIn(u8"p"));
    CHECK(UnitOffsetOf(start) == 0);
    auto end = EndOfWord(VisibleAt(fixture.TextIn(u8"p"), 1));
    CHECK(end.DeepEquivalent().DeprecatedNode() == &b);
    CHECK(UnitOffsetOf(end) == 2);
  }

  TEST_CASE("VisibleUnits: lines", "[Editing][VisibleUnits]")
  {
    // 60 pixels fits about ten characters, so the text wraps after "aaaa bbbb ".
    UnitsFixture fixture(
      u8"<p id=p style=width:60px;margin:0>aaaa bbbb cccc</p><p id=q style=margin:0>dd<br>ee</p>");
    auto &text = fixture.TextIn(u8"p");

    CHECK(UnitOffsetOf(StartOfLine(VisibleAt(text, 2))) == 0);
    auto endOfFirstLine = EndOfLine(VisibleAt(text, 2));
    CHECK(UnitOffsetOf(endOfFirstLine) == 9);
    CHECK(UnitOffsetOf(StartOfLine(VisibleAt(text, 12))) == 10);
    CHECK(UnitOffsetOf(EndOfLine(VisibleAt(text, 12))) == 14);
    CHECK(InSameLine(VisibleAt(text, 1), VisibleAt(text, 3)));
    CHECK(!InSameLine(VisibleAt(text, 1), VisibleAt(text, 12)));
    CHECK(IsStartOfLine(VisibleAt(text, 0)));
    CHECK(IsEndOfLine(VisibleAt(text, 14)));
    CHECK(UnitOffsetOf(LogicalStartOfLine(VisibleAt(text, 12))) == 10);

    // The positions on the lines above and below, at the same horizontal position.
    auto below = NextLinePosition(VisibleAt(text, 2),
                                  VisibleAt(text, 2).LineDirectionPointForBlockDirectionNavigation());
    CHECK(below.DeepEquivalent().DeprecatedNode() == &text);
    CHECK(UnitOffsetOf(below) == 12);
    auto above = PreviousLinePosition(VisibleAt(text, 12),
                                      VisibleAt(text, 12).LineDirectionPointForBlockDirectionNavigation());
    CHECK(UnitOffsetOf(above) == 2);

    // A line break ends a line: the position before it is the end of the text.
    auto &q = fixture.TextIn(u8"q");
    CHECK(EndOfLine(VisibleAt(q, 1)) == VisibleAt(q, 2));
    auto &ee = *q.NextSibling()->NextSibling();
    CHECK(StartOfLine(VisibleAt(ee, 1)).DeepEquivalent().DeprecatedNode() == &ee);
  }

  TEST_CASE("VisibleUnits: paragraphs, blocks and documents", "[Editing][VisibleUnits]")
  {
    UnitsFixture fixture(u8"<div id=d>one <b>two</b><br>three</div><p id=p>four</p>");
    auto &one = *fixture.ById(u8"d").FirstChild();
    auto &three = *fixture.ById(u8"d").LastChild();

    CHECK(StartOfParagraph(VisibleAt(one, 2)).DeepEquivalent().DeprecatedNode() == &one);
    CHECK(UnitOffsetOf(StartOfParagraph(VisibleAt(one, 2))) == 0);
    auto paragraphEnd = EndOfParagraph(VisibleAt(one, 2));
    CHECK(paragraphEnd.DeepEquivalent().DeprecatedNode()
          == fixture.ById(u8"d").FirstChild()->NextSibling()->FirstChild());
    CHECK(UnitOffsetOf(paragraphEnd) == 3);
    CHECK(UnitOffsetOf(StartOfParagraph(VisibleAt(three, 2))) == 0);
    CHECK(IsStartOfParagraph(VisibleAt(three, 0)));
    CHECK(IsEndOfParagraph(VisibleAt(three, 5)));
    CHECK(!InSameParagraph(VisibleAt(one, 1), VisibleAt(three, 1)));

    // Blocks don't end at line breaks.
    CHECK(InSameBlock(VisibleAt(one, 1), VisibleAt(three, 1)));
    CHECK(!InSameBlock(VisibleAt(one, 1), VisibleAt(fixture.TextIn(u8"p"), 1)));

    auto documentStart = StartOfDocument(&one);
    CHECK(documentStart.DeepEquivalent().DeprecatedNode() == &one);
    CHECK(IsStartOfDocument(documentStart));
    auto documentEnd = EndOfDocument(&one);
    CHECK(documentEnd.DeepEquivalent().DeprecatedNode() == &fixture.TextIn(u8"p"));
    CHECK(UnitOffsetOf(documentEnd) == 4);
    CHECK(IsEndOfDocument(documentEnd));
  }

  TEST_CASE("VisibleUnits: sentences", "[Editing][VisibleUnits]")
  {
    UnitsFixture fixture(u8"<p id=p>One two. Three four. Five.</p>");
    auto &text = fixture.TextIn(u8"p");
    CHECK(UnitOffsetOf(StartOfSentence(VisibleAt(text, 12))) == 9);
    CHECK(UnitOffsetOf(EndOfSentence(VisibleAt(text, 12))) == 21);
    CHECK(UnitOffsetOf(StartOfSentence(VisibleAt(text, 3))) == 0);
  }

  TEST_CASE("VisibleUnits: editable content", "[Editing][VisibleUnits]")
  {
    UnitsFixture fixture(u8"<p>x</p><div id=e contenteditable>ab <i>cd</i></div><p>y</p>");
    auto &ab = *fixture.ById(u8"e").FirstChild();
    auto start = StartOfEditableContent(VisibleAt(ab, 2));
    CHECK(start.DeepEquivalent().DeprecatedNode() == &ab);
    CHECK(UnitOffsetOf(start) == 0);
    auto end = EndOfEditableContent(VisibleAt(ab, 2));
    CHECK(end.DeepEquivalent().DeprecatedNode() == fixture.ById(u8"e").LastChild()->FirstChild());
    CHECK(UnitOffsetOf(end) == 2);
    CHECK(IsEndOfEditableOrNonEditableContent(end) == false);

    // The next paragraph's start, skipping over editing boundaries (which needs an editable root).
    UnitsFixture paragraphs(u8"<div id=e contenteditable>one<br>two</div>");
    auto &one = *paragraphs.ById(u8"e").FirstChild();
    CHECK(StartOfNextParagraph(VisibleAt(one, 1)).DeepEquivalent().DeprecatedNode()
          == paragraphs.ById(u8"e").LastChild());
  }
}
