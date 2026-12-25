#include "catch2/catch_test_macros.hpp"
#include "catch2/generators/catch_generators.hpp"
#include "Krystal.Web.Tests/BoxLayout/BlockLayoutTestUtils.hpp"
#include "Krystal.Web.Tests/BoxLayout/LayoutTestUtils.hpp"
#include "Krystal.Web/BoxLayout/LayoutBoxTree.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutInlineTextBox.hpp"
#include "Krystal.Web/Rendering/Tables/RenderTableCell.hpp"
#include "Krystal.Web/Rendering/Tables/RenderTableRow.hpp"
#include "Krystal.Web/Rendering/Tables/RenderTableSection.hpp"

namespace krys::web::layout::tests
{
  TEST_CASE("BlockLayout: quirks mode percentage heights match the render tree",
            "[Layout][BlockLayout][quirks]")
  {
    // In quirks mode, a percentage height resolves against the nearest ancestor with a definite height, and
    // the body and html fill the viewport.
    CheckBlockLayoutMatchesRenderTree(
      u8R"html(<style>div { border: 1px solid } .p { height: 50% }</style>)html"
      u8R"html(<div style="height: 200px"><div><div class=p><div class=p></div></div></div></div>)html"
      u8R"html(<div style="height: 100px; padding: 5px"><div><span><img class=p></span></div></div>)html"
      u8R"html(<div style="position: absolute; height: 80px"><div><div class=p></div></div></div>)html");
    CheckBlockLayoutMatchesRenderTree(
      u8R"html(<body style="margin: 10px; border: 2px solid; padding: 3px"><div style="height: 50%"></div></body>)html");
  }

  TEST_CASE("BlockLayout: quirks mode table cells match the render tree", "[Layout][BlockLayout][quirks]")
  {
    // In quirks mode, a cell's specified height includes its borders and padding, and a replaced box's
    // percentage height is of the cell's whole height; it's of a block's between them, if that has one.
    CheckBlockLayoutMatchesRenderTree(
      u8R"html(<style>table { margin-bottom: 4px } td { border: 1px solid } img { width: 10px }</style>)html"
      u8R"html(<table><tr><td id=a1 style="height: 50px">x <img id=a3 src="file:///image.png" )html"
      u8R"html(style="height: 50%"></td></tr></table>)html"
      u8R"html(<table style="height: 60px"><tr><td id=c1><img id=c3 src="file:///image.png" )html"
      u8R"html(style="height: 50%"></td></tr></table>)html"
      u8R"html(<table><tr><td id=d1><img id=d3 src="file:///image.png" style="height: 50%"></td></tr>)html"
      u8R"html(</table>)html"
      u8R"html(<table><tr><td id=e1 style="height: 50px"><div id=e2><div id=e3 style="height: 50%; border: 1px solid">)html"
      u8R"html(</div></div></td></tr></table>)html"
      u8R"html(<table><tr><td id=f1 style="height: 40px"><div id=f2 style="height: 30px"><div><img id=f3 )html"
      u8R"html(src="file:///image.png" style="height: 50%"></div></div></td></tr></table>)html");
  }

  TEST_CASE("BlockLayout: images stick to what's beside them in quirks mode table cells",
            "[Layout][BlockLayout][quirks:the-table-cell-width-calculation-quirk]")
  {
    // Where a cell with an auto width is measured for its minimum, lines don't break beside an `<img>`, but
    // for white space, wbr, and in blocks inside it.
    struct Case
    {
      utf8_string Content;
      utf8_string Quirks;
      utf8_string Standards;
    };

    auto [content, quirks, standards] =
      GENERATE(values<Case>({{u8"<td><img><img><img>", u8"30x10", u8"10x30"},
                             {u8"<td><span><img><img></span>", u8"20x10", u8"10x20"},
                             {u8"<td>a<img>b", u8"30x10", u8"10x10"},
                             {u8"<td><img> <img>", u8"10x20", u8"10x20"},
                             {u8"<td><img><wbr><img><img>", u8"20x20", u8"10x30"},
                             {u8"<td><div><img><img></div>", u8"10x20", u8"10x20"},
                             {u8"<td><input type=image><input type=image>", u8"10x20", u8"10x20"},
                             {u8"<td style='width: 5px'><img><img>", u8"10x20", u8"10x20"},
                             {u8"<td class=g>", u8"300x300", u8"300x300"}}));
    CAPTURE(content);
    auto markup = AhemDocument(
      u8"table { border-spacing: 0; width: 1px; font: 10px/0 Ahem } td { padding: 0; vertical-align: top } "
      u8"img, input { width: 10px; height: 10px; margin: 0; padding: 0; border: 0; vertical-align: top } "
      u8"td.g::before { content: linear-gradient(red, red) linear-gradient(red, red) }",
      u8"<table><tr>" + content + u8"</table>");
    CHECK(BlockLayoutCellSizes(WithDoctype(markup, u8"")) == quirks);
    CHECK(BlockLayoutCellSizes(WithDoctype(markup, LimitedQuirksDoctype)) == standards);
    CHECK(BlockLayoutCellSizes(markup) == standards);
  }

  TEST_CASE("BlockLayout: nowrap cells are as wide as their width in quirks mode",
            "[Layout][BlockLayout][quirks:the-table-cell-nowrap-minimum-width-calculation-quirk]")
  {
    // Within their maximum, and only from their own width.
    struct Case
    {
      utf8_string Table;
      utf8_string Quirks;
      utf8_string Standards;
    };

    auto [table, quirks, standards] = GENERATE(
      values<Case>({{u8"<table><tr><td nowrap style='width: 50px'>a", u8"50x10", u8"10x10"},
                    {u8"<table><tr><th nowrap style='width: 50px; padding: 0 5px'>a", u8"60x10", u8"20x10"},
                    {u8"<table><tr><td nowrap style='width: 50px; max-width: 30px'>a", u8"30x10", u8"10x10"},
                    {u8"<table><tr><td style='width: 50px'>a", u8"10x10", u8"10x10"},
                    {u8"<table><tr><td nowrap style='width: 50%'>a", u8"10x10", u8"10x10"},
                    {u8"<table><col style='width: 50px'><tr><td nowrap>a", u8"10x10", u8"10x10"},
                    {u8"<div style='display: table; width: 1px'><div nowrap style='display: table-cell; "
                     u8"width: 50px'>a</div>"
                     u8"</div>",
                     u8"10x10", u8"10x10"}}));
    CAPTURE(table);
    auto markup =
      AhemDocument(u8"table { border-spacing: 0; width: 1px; font: 10px Ahem } td, th { padding: 0 }", table);
    CHECK(BlockLayoutCellSizes(WithDoctype(markup, u8"")) == quirks);
    CHECK(BlockLayoutCellSizes(WithDoctype(markup, LimitedQuirksDoctype)) == standards);
    CHECK(BlockLayoutCellSizes(markup) == standards);
  }

  TEST_CASE("BlockLayout: a table with nothing in it collapses in quirks mode",
            "[Layout][BlockLayout][quirks:the-collapsing-table-quirk]")
  {
    // Whatever height it has, with no borders, unless it has a row group, a caption or a column.
    using Case = Pair<utf8_string, bool>;
    auto [content, collapses] =
      GENERATE(values<Case>({{u8"<table id=t border=3></table>", true},
                             {u8"<table id=t border=3><colgroup></colgroup></table>", true},
                             {u8"<table id=t border=3><caption></caption></table>", false},
                             {u8"<table id=t border=3><colgroup><col></colgroup></table>", false},
                             {u8"<div id=t style='display: table; border: 3px solid; box-sizing: border-box'>"
                              u8"</div>",
                              false}}));
    auto isQuirks = GENERATE(true, false);
    CAPTURE(content, isQuirks);
    auto markup = AhemDocument(u8"#t { width: 40px; height: 30px }", content);
    ResolverFixture fixture {isQuirks ? WithDoctype(markup, u8"") : markup};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);
    auto fragments = LayoutBoxTree(tree, BlockLayoutViewportSize);
    const auto *table = FindBlockLayoutFragment(fragments, tree, *fixture.Document->GetElementById(u8"t"));
    REQUIRE(table);
    CHECK(table->BorderBoxRect.Size() == LayoutSize(40, collapses && isQuirks ? 0 : 30));
    CHECK(table->PaintsOwnBorders == !(collapses && isQuirks));
  }

  TEST_CASE("BlockLayout: boxes in quirks mode take percentage heights past their parents",
            "[Layout][BlockLayout][quirks]")
  {
    // A percentage height, or minimum or maximum one, goes past ancestors with auto heights, but not past a
    // flex or grid item that's stretched.
    CheckBlockLayoutScenes(
      u8R"html(body { margin: 0 } .p { height: 75%; min-height: 10px; width: 50px; display: )html"
      u8R"html(inline-block } .x { height: 50px; width: 50px; display: inline-block })html",
      {u8R"html(<div style="height: 80px"><div id=c style="display: flex; flex-direction: column">)html"
       u8R"html(<div id=e><div id=p class=p></div><div class=x></div></div></div></div>)html",
       u8R"html(<div style="height: 80px"><div id=c style="display: block"><div id=e>)html"
       u8R"html(<div id=p class=p></div><div class=x></div></div></div></div>)html",
       u8R"html(<div style="height: 80px"><div id=c style="display: flow-root"><div id=e>)html"
       u8R"html(<div id=p class=p></div><div class=x></div></div></div></div>)html",
       u8R"html(<div style="height: 80px"><div id=c style="display: inline-block"><div id=e>)html"
       u8R"html(<div id=p class=p></div><div class=x></div></div></div></div>)html",
       u8R"html(<div style="height: 80px"><div id=c style="display: table"><div id=e>)html"
       u8R"html(<div id=p class=p></div><div class=x></div></div></div></div>)html",
       u8R"html(<div style="height: 80px"><div id=c style="display: list-item"><div id=e>)html"
       u8R"html(<div id=p class=p></div><div class=x></div></div></div></div>)html",
       u8R"html(<div style="height: 100px"><div id=c><svg id=d viewBox="0 0 200 100" width=200 )html"
       u8R"html(height=100 style="width: auto; height: 50%"></svg></div></div>)html",
       u8R"html(<div style="height: 100px"><div id=c style="display: flex; align-items: start">)html"
       u8R"html(<svg id=d viewBox="0 0 200 100" width=200 height=100 style="width: auto; height: )html"
       u8R"html(50%"></svg></div></div>)html",
       u8R"html(<div style="height: 100px"><div id=c style="float: left">)html"
       u8R"html(<svg id=d viewBox="0 0 200 100" width=200 height=100 style="width: auto; height: )html"
       u8R"html(50%"></svg></div></div>)html",
       u8R"html(<div style="height: 100px"><div id=c><svg id=d viewBox="0 0 200 100" width=200 )html"
       u8R"html(height=100 style="width: auto; height: auto; max-height: 50%"></svg></div></div>)html",
       u8R"html(<div style="height: 100px"><div id=c style="display: flex; align-items: start">)html"
       u8R"html(<svg id=d viewBox="0 0 200 100" width=200 height=100 style="width: auto; height: )html"
       u8R"html(auto; max-height: 50%"></svg></div></div>)html",
       u8R"html(<div style="height: 100px"><div id=c style="float: left">)html"
       u8R"html(<svg id=d viewBox="0 0 200 100" width=200 height=100 style="width: auto; height: )html"
       u8R"html(auto; max-height: 50%"></svg></div></div>)html",
       u8R"html(<div style="height: 100px"><div id=c><svg id=d viewBox="0 0 200 100" width=200 )html"
       u8R"html(height=100 style="width: auto; height: auto; min-height: 50%; min-height: 150%">)html"
       u8R"html(</svg></div></div>)html",
       u8R"html(<div style="height: 100px"><div id=c style="display: flex; align-items: start">)html"
       u8R"html(<svg id=d viewBox="0 0 200 100" width=200 height=100 style="width: auto; height: )html"
       u8R"html(auto; min-height: 50%; min-height: 150%"></svg></div></div>)html",
       u8R"html(<div style="height: 100px"><div id=c style="float: left">)html"
       u8R"html(<svg id=d viewBox="0 0 200 100" width=200 height=100 style="width: auto; height: )html"
       u8R"html(auto; min-height: 50%; min-height: 150%"></svg></div></div>)html",
       u8R"html(<div style="height: 100px"><div id=c><div id=d style="max-height: 50%; min-height: )html"
       u8R"html(20%"><div style="height: 90px"></div></div></div></div>)html",
       u8R"html(<div style="height: 100px"><div id=c><div id=d style="min-height: 20%"></div></div>)html"
       u8R"html(</div>)html"},
      u8"");
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0 } .p { height: 75%; min-height: 10px; width: 50px; display: )html"
      u8R"html(inline-block } .x { height: 50px; width: 50px; display: inline-block })html",
      {u8R"html(<div style="height: 80px"><div id=c rect="0 0 800 50" style="display: flex">)html"
       u8R"html(<div id=e rect="0 0 100 50"><div id=p rect="0 12.5 50 37.5" class=p></div>)html"
       u8R"html(<div class=x></div></div></div></div>)html",
       u8R"html(<div style="height: 80px"><div id=c rect="0 0 800 50" style="display: grid">)html"
       u8R"html(<div id=e rect="0 0 800 50"><div id=p rect="0 12.5 50 37.5" class=p></div>)html"
       u8R"html(<div class=x></div></div></div></div>)html"},
      u8"");
  }
}
