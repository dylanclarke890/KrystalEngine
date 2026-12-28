#include "catch2/catch_test_macros.hpp"
#include "catch2/generators/catch_generators.hpp"
#include "Krystal.Web.Tests/BoxLayout/BlockLayoutTestUtils.hpp"
#include "Krystal.Web.Tests/BoxLayout/LayoutTestUtils.hpp"
#include "Krystal.Web/BoxLayout/LayoutBoxTree.hpp"

namespace krys::web::layout::tests
{
  TEST_CASE("BlockLayout: tables match the render tree", "[Layout][BlockLayout][css2:tables]")
  {
    // Columns as wide as their cells need, sharing what's left in proportion to what they'd take; rows as
    // high as their highest cell; border spacing around each cell.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"table { margin-bottom: 4px } td { border: 1px solid }",
      u8R"html(<table id=a><tr id=r1><td id=c1>xx</td><td id=c2>xxxx xx</td></tr>)html"
      u8R"html(<tr id=r2><td id=c3>x</td><td id=c4></td></tr></table>)html"
      u8R"html(<table id=b style="width: 300px; border: 3px solid; padding: 2px 4px; border-spacing: 5px 3px">)html"
      u8R"html(<tr><td id=b1 style="width: 40px">x</td><td id=b2 style="width: 20%">xx</td><td id=b3>xxx</td>)html"
      u8R"html(<td id=b4>x x x</td></tr></table>)html"
      u8R"html(<table id=c style="margin: 0 auto 4px"><tr><td id=c5 style="padding: 3px 6px">xx xx</td></tr></table>)html"
      u8R"html(<table id=d style="width: 100px"><tr><td id=d1>xxxxxxxxxx xxxx</td></tr></table>)html"));
  }

  TEST_CASE("BlockLayout: table cells align their content as the render tree's do",
            "[Layout][BlockLayout][css2:tables]")
  {
    // A row is as high as its specified height, its cells', and what its baseline-aligned cells need
    // above and below its baseline; cells stretch to it, their content aligned by vertical-align.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"td { border: 1px solid }",
      u8R"html(<table><tr id=r1 style="height: 50px"><td id=t1 style="vertical-align: top">x</td>)html"
      u8R"html(<td id=m1 style="vertical-align: middle">x<br>x</td><td id=b1 style="vertical-align: bottom">x</td>)html"
      u8R"html(<td id=s1>x</td></tr>)html"
      u8R"html(<tr><td id=s2 style="vertical-align: baseline; font-size: 30px">x</td>)html"
      u8R"html(<td id=s3 style="vertical-align: baseline; padding-top: 12px">x<br>x</td>)html"
      u8R"html(<td id=s4 style="vertical-align: baseline; padding-bottom: 70px">x</td>)html"
      u8R"html(<td id=s5 style="vertical-align: baseline"><div id=s6 style="height: 9px"></div></td></tr></table>)html"));
  }

  TEST_CASE("BlockLayout: table cells spanning columns match the render tree",
            "[Layout][BlockLayout][css2:tables]")
  {
    // A spanning cell's widths are shared by its columns once the other cells have theirs: its minimum
    // first to auto columns, its maximum in proportion to theirs, its percentage to those without one.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"table { margin-bottom: 4px } td { border: 1px solid }",
      u8R"html(<table><tr><td id=a1>x</td><td id=a2 colspan=2>xxxxxxxx xxxxxxxx</td></tr>)html"
      u8R"html(<tr><td id=a3>xx</td><td id=a4>x</td><td id=a5>xxx</td></tr></table>)html"
      u8R"html(<table><tr><td id=b1 style="width: 20px">x</td><td id=b2 style="width: 30px">x</td></tr>)html"
      u8R"html(<tr><td id=b3 colspan=2>xxxxxxxxxxxx</td></tr></table>)html"
      u8R"html(<table style="width: 400px"><tr><td id=c1>xx</td><td id=c2>x</td><td id=c3>xxx</td></tr>)html"
      u8R"html(<tr><td id=c4 colspan=2 style="width: 60%">x</td><td id=c5>x</td></tr></table>)html"
      u8R"html(<table><tr><td id=d1 colspan=3>xx xx</td></tr><tr><td id=d2 colspan=3>x</td></tr></table>)html"
      u8R"html(<table><tr><td id=e1 style="width: 10%">x</td><td id=e2 style="width: 20%">x</td></tr>)html"
      u8R"html(<tr><td id=e3 colspan=2>xxxxxxxxxx</td></tr></table>)html"));
  }

  TEST_CASE("BlockLayout: table cells spanning rows match the render tree",
            "[Layout][BlockLayout][css2:tables]")
  {
    // A cell takes the slots of the rows it spans, so the cells below it start after it. (How rows share what
    // a spanning cell needs, and its baseline, differ from the render tree's: see the next test.)
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"table { margin-bottom: 4px } td { border: 1px solid }",
      u8R"html(<table><tr><td id=a1 rowspan=2>x</td><td id=a2>a</td><td id=a3 rowspan=3>b</td></tr>)html"
      u8R"html(<tr><td id=a4>c</td></tr><tr><td id=a5>d</td><td id=a6>e</td></tr></table>)html"
      u8R"html(<table><tbody><tr><td id=d1 rowspan=0>x</td><td id=d2>a</td></tr><tr><td id=d3>b</td></tr></tbody>)html"
      u8R"html(<tbody><tr><td id=d4>c</td><td id=d5>d</td></tr></tbody></table>)html"
      u8R"html(<table><tr><td id=e1 rowspan=2 colspan=2>xx</td><td id=e2>a</td></tr>)html"
      u8R"html(<tr><td id=e3>b</td></tr><tr><td id=e4>c</td><td id=e5>d</td><td id=e6>e</td></tr></table>)html"));
  }

  TEST_CASE("BlockLayout: rows share what a cell spanning them needs as other browsers' do",
            "[Layout][BlockLayout][css2:tables]")
  {
    // What more a spanning cell needs goes to the rows in proportion to their heights (#a), only to those
    // without a fixed height (#b), to the last if they're all empty (#c), or to the later rows starting
    // spanning cells of their own, equally (#d); shorter spans share first. A spanning cell aligns to its
    // first row's baseline, which the row's height then takes with its cells' descents below it (#e). (The
    // render tree gives it all to the last row, and raises the first row to the baseline only after laying
    // out the rows below it, so that it loses their descents.)
    // @see https://github.com/w3c/csswg-drafts/issues/4418
    ResolverFixture fixture {AhemDocument(
      u8"table { border-spacing: 0 } td { padding: 0 }",
      u8R"html(<table id=a><tr><td rowspan=2>x<br>x<br>x<br>x<br>x<br>x</td><td>x</td></tr>)html"
      u8R"html(<tr><td>x<br>x</td></tr></table>)html"
      u8R"html(<table id=b><tr style="height: 10px"><td rowspan=2>x<br>x<br>x<br>x<br>x</td><td>x</td></tr>)html"
      u8R"html(<tr><td>x</td></tr></table>)html"
      u8R"html(<table id=c><tr><td rowspan=2>x<br>x</td></tr><tr></tr></table>)html"
      u8R"html(<table id=d><tr><td rowspan=3>x<br>x<br>x<br>x<br>x<br>x</td><td>x</td></tr>)html"
      u8R"html(<tr><td rowspan=2>x</td></tr><tr></tr></table>)html"
      u8R"html(<table id=e><tr><td rowspan=2 style="vertical-align: baseline; font-size: 20px">x</td>)html"
      u8R"html(<td style="vertical-align: baseline">x</td></tr><tr><td>y</td></tr></table>)html")};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);

    CHECK(DumpFragmentTree(LayoutBoxTree(tree, BlockLayoutViewportSize), tree)
          == u8"(initial containing block) at (0,0) size 800x600\n"
             u8"  html at (0,0) size 800x218\n"
             u8"    body at (0,0) size 800x218\n"
             u8"      table#a at (0,0) size 20x60\n"
             u8"        tbody at (0,0) size 20x60\n"
             u8"          tr at (0,0) size 20x20\n"
             u8"            td at (0,0) size 10x60\n"
             u8"              line at (0,0) size 10x10\n"
             u8"                \"x\" at (0,0) size 10x10\n"
             u8"                br at (10,0) size 0x10\n"
             u8"              line at (0,10) size 10x10\n"
             u8"                \"x\" at (0,10) size 10x10\n"
             u8"                br at (10,10) size 0x10\n"
             u8"              line at (0,20) size 10x10\n"
             u8"                \"x\" at (0,20) size 10x10\n"
             u8"                br at (10,20) size 0x10\n"
             u8"              line at (0,30) size 10x10\n"
             u8"                \"x\" at (0,30) size 10x10\n"
             u8"                br at (10,30) size 0x10\n"
             u8"              line at (0,40) size 10x10\n"
             u8"                \"x\" at (0,40) size 10x10\n"
             u8"                br at (10,40) size 0x10\n"
             u8"              line at (0,50) size 10x10\n"
             u8"                \"x\" at (0,50) size 10x10\n"
             u8"            td at (10,0) size 10x20\n"
             u8"              line at (0,5) size 10x10\n"
             u8"                \"x\" at (0,5) size 10x10\n"
             u8"          tr at (0,20) size 20x40\n"
             u8"            td at (10,0) size 10x40\n"
             u8"              line at (0,10) size 10x10\n"
             u8"                \"x\" at (0,10) size 10x10\n"
             u8"                br at (10,10) size 0x10\n"
             u8"              line at (0,20) size 10x10\n"
             u8"                \"x\" at (0,20) size 10x10\n"
             u8"      table#b at (0,60) size 20x50\n"
             u8"        tbody at (0,0) size 20x50\n"
             u8"          tr at (0,0) size 20x10\n"
             u8"            td at (0,0) size 10x50\n"
             u8"              line at (0,0) size 10x10\n"
             u8"                \"x\" at (0,0) size 10x10\n"
             u8"                br at (10,0) size 0x10\n"
             u8"              line at (0,10) size 10x10\n"
             u8"                \"x\" at (0,10) size 10x10\n"
             u8"                br at (10,10) size 0x10\n"
             u8"              line at (0,20) size 10x10\n"
             u8"                \"x\" at (0,20) size 10x10\n"
             u8"                br at (10,20) size 0x10\n"
             u8"              line at (0,30) size 10x10\n"
             u8"                \"x\" at (0,30) size 10x10\n"
             u8"                br at (10,30) size 0x10\n"
             u8"              line at (0,40) size 10x10\n"
             u8"                \"x\" at (0,40) size 10x10\n"
             u8"            td at (10,0) size 10x10\n"
             u8"              line at (0,0) size 10x10\n"
             u8"                \"x\" at (0,0) size 10x10\n"
             u8"          tr at (0,10) size 20x40\n"
             u8"            td at (10,0) size 10x40\n"
             u8"              line at (0,15) size 10x10\n"
             u8"                \"x\" at (0,15) size 10x10\n"
             u8"      table#c at (0,110) size 10x20\n"
             u8"        tbody at (0,0) size 10x20\n"
             u8"          tr at (0,0) size 10x0\n"
             u8"            td at (0,0) size 10x20\n"
             u8"              line at (0,0) size 10x10\n"
             u8"                \"x\" at (0,0) size 10x10\n"
             u8"                br at (10,0) size 0x10\n"
             u8"              line at (0,10) size 10x10\n"
             u8"                \"x\" at (0,10) size 10x10\n"
             u8"          tr at (0,0) size 10x20\n"
             u8"      table#d at (0,130) size 20x60\n"
             u8"        tbody at (0,0) size 20x60\n"
             u8"          tr at (0,0) size 20x10\n"
             u8"            td at (0,0) size 10x60\n"
             u8"              line at (0,0) size 10x10\n"
             u8"                \"x\" at (0,0) size 10x10\n"
             u8"                br at (10,0) size 0x10\n"
             u8"              line at (0,10) size 10x10\n"
             u8"                \"x\" at (0,10) size 10x10\n"
             u8"                br at (10,10) size 0x10\n"
             u8"              line at (0,20) size 10x10\n"
             u8"                \"x\" at (0,20) size 10x10\n"
             u8"                br at (10,20) size 0x10\n"
             u8"              line at (0,30) size 10x10\n"
             u8"                \"x\" at (0,30) size 10x10\n"
             u8"                br at (10,30) size 0x10\n"
             u8"              line at (0,40) size 10x10\n"
             u8"                \"x\" at (0,40) size 10x10\n"
             u8"                br at (10,40) size 0x10\n"
             u8"              line at (0,50) size 10x10\n"
             u8"                \"x\" at (0,50) size 10x10\n"
             u8"            td at (10,0) size 10x10\n"
             u8"              line at (0,0) size 10x10\n"
             u8"                \"x\" at (0,0) size 10x10\n"
             u8"          tr at (0,10) size 20x40\n"
             u8"            td at (10,0) size 10x50\n"
             u8"              line at (0,20) size 10x10\n"
             u8"                \"x\" at (0,20) size 10x10\n"
             u8"          tr at (0,50) size 20x10\n"
             u8"      table#e at (0,190) size 30x28\n"
             u8"        tbody at (0,0) size 30x28\n"
             u8"          tr at (0,0) size 30x18\n"
             u8"            td at (0,0) size 20x28\n"
             u8"              line at (0,0) size 20x20\n"
             u8"                \"x\" at (0,0) size 20x20\n"
             u8"            td at (20,0) size 10x18\n"
             u8"              line at (0,8) size 10x10\n"
             u8"                \"x\" at (0,8) size 10x10\n"
             u8"          tr at (0,18) size 30x10\n"
             u8"            td at (20,0) size 10x10\n"
             u8"              line at (0,0) size 10x10\n"
             u8"                \"y\" at (0,0) size 10x10\n");
  }

  TEST_CASE("BlockLayout: tables with collapsed borders match the render tree",
            "[Layout][BlockLayout][css2:collapsing-borders]")
  {
    // Neighbouring cells share the border that wins between them, each taking half; the table takes half of
    // the widest at its edges and has no padding or spacing.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"table { border-collapse: collapse; margin-bottom: 4px; padding: 7px } td { border: 1px solid }",
      u8R"html(<table id=a style="border: 3px solid"><tr><td id=a1>x</td><td id=a2 style="border-right-width: 5px">xx</td>)html"
      u8R"html(<td id=a3>x</td></tr><tr><td id=a4 style="border-top: 4px solid">xxx</td><td id=a5>x</td>)html"
      u8R"html(<td id=a6 style="border-width: 6px">x</td></tr></table>)html"
      u8R"html(<table id=b style="width: 200px; border: 2px solid"><tr><td id=b1 style="width: 50px">x</td>)html"
      u8R"html(<td id=b2>x</td></tr></table>)html"
      u8R"html(<div id=c style="display: table; border-collapse: collapse; width: 150px; border: 4px solid">)html"
      u8R"html(<div id=c1 style="display: table-cell; border: 2px solid">x</div></div>)html"));
  }

  TEST_CASE("BlockLayout: border conflicts resolve as the render tree's do",
            "[Layout][BlockLayout][css2:collapsing-borders]")
  {
    // Hidden borders suppress the others, none loses, then the wider border wins; rows' and row groups'
    // borders compete at their cells' edges, and the table's at its own.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"table { border-collapse: collapse; margin-bottom: 4px } td { border: 1px solid }",
      u8R"html(<table style="border: 2px solid"><tr><td id=a1 style="border-right-style: hidden">x</td>)html"
      u8R"html(<td id=a2 style="border-left: 8px solid">x</td><td id=a3 style="border: none">x</td></tr>)html"
      u8R"html(<tr style="border: 5px solid"><td id=a4>x</td><td id=a5>x</td><td id=a6>x</td></tr></table>)html"
      u8R"html(<table style="border: 1px solid"><thead style="border-bottom: 6px solid"><tr><td id=b1>x</td></tr></thead>)html"
      u8R"html(<tbody style="border: 3px solid"><tr><td id=b2>x</td></tr><tr><td id=b3>x</td></tr></tbody></table>)html"
      u8R"html(<table style="border: 9px hidden"><tr><td id=c1 style="border-width: 4px">x</td></tr></table>)html"
      u8R"html(<table><tr><td id=d1 rowspan=2 style="border-width: 3px">x</td><td id=d2 colspan=2>xx</td></tr>)html"
      u8R"html(<tr><td id=d3 style="border-width: 5px">x</td><td id=d4>x</td></tr></table>)html"));
  }

  TEST_CASE("BlockLayout: a cell spanning rows meets the bottom border of the last of them",
            "[Layout][BlockLayout][css2:collapsing-borders]")
  {
    // Its bottom edge is on its last row's bottom, so that row's border competes there, winning as the
    // wider; its first row's, wider still, doesn't. (The render tree takes its first row's.)
    ResolverFixture fixture {AhemDocument(
      u8"table { border-collapse: collapse } td { border: 1px solid; padding: 0 }",
      u8R"html(<table><tr style="border-bottom: 10px solid"><td id=a rowspan=2 style="vertical-align: bottom">x</td><td id=b>x</td></tr>)html"
      u8R"html(<tr style="border-bottom: 2px solid"><td id=c>x</td></tr></table>)html")};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);

    CHECK(DumpFragmentTree(LayoutBoxTree(tree, BlockLayoutViewportSize), tree)
          == u8"(initial containing block) at (0,0) size 800x600\n"
             u8"  html at (0,0) size 800x33\n"
             u8"    body at (0,0) size 800x33\n"
             u8"      table at (0,0) size 23x33\n"
             u8"        tbody at (0,0) size 22x32\n"
             u8"          tr at (0,0) size 22x16\n"
             u8"            td#a at (0,0) size 11x32\n"
             u8"              line at (1,21) size 10x10\n"
             u8"                \"x\" at (1,21) size 10x10\n"
             u8"            td#b at (11,0) size 11x16\n"
             u8"              line at (1,1) size 10x10\n"
             u8"                \"x\" at (1,1) size 10x10\n"
             u8"          tr at (0,16) size 22x16\n"
             u8"            td#c at (11,0) size 11x16\n"
             u8"              line at (1,5) size 10x10\n"
             u8"                \"x\" at (1,5) size 10x10\n");
  }

  TEST_CASE("BlockLayout: table captions match the render tree", "[Layout][BlockLayout][css2:tables]")
  {
    // Captions go above or below the table box, as wide as the table, which is at least as wide as they need.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"table { margin-bottom: 4px } td { border: 1px solid }",
      u8R"html(<table id=a style="border: 3px solid"><caption id=a1>xx xx</caption><tr><td id=a2>xxxx</td></tr>)html"
      u8R"html(<caption id=a3 style="caption-side: bottom; margin: 2px 5px; padding: 1px">x</caption></table>)html"
      u8R"html(<table id=b><caption id=b1>xxxxxxxxxxxx</caption><tr><td id=b2>x</td><td id=b3>x</td></tr></table>)html"
      u8R"html(<table id=c style="border-collapse: collapse; border: 4px solid"><caption id=c1 style="width: 40px; margin: 0 auto">)html"
      u8R"html(x</caption><tr><td id=c2>xxxxxx</td></tr></table>)html"));
  }

  TEST_CASE("BlockLayout: table columns match the render tree", "[Layout][BlockLayout][css2:tables]")
  {
    // Columns and column groups spanning one column ask for their widths, and give them to their cells with
    // auto widths; in the collapsing border model their borders compete with their cells'.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"table { margin-bottom: 4px } td { border: 1px solid; padding: 2px }",
      u8R"html(<table><col style="width: 60px"><col span=2 style="width: 30px"><col style="width: 20%">)html"
      u8R"html(<tr><td id=a1>x</td><td id=a2>x</td><td id=a3>x</td><td id=a4>x</td></tr></table>)html"
      u8R"html(<table><colgroup style="width: 50px"><col><col style="width: 25px"></colgroup><colgroup span=2></colgroup>)html"
      u8R"html(<tr><td id=b1>x</td><td id=b2>x</td><td id=b3>x</td><td id=b4 style="width: 10px">x</td></tr>)html"
      u8R"html(<tr><td id=b5 colspan=2>xxxxxxxxxxxx</td><td id=b6>x</td><td id=b7>x</td></tr></table>)html"
      u8R"html(<table style="border-collapse: collapse"><colgroup style="border: 5px solid"><col><col style="border-left: 7px solid">)html"
      u8R"html(</colgroup><col style="border: 3px solid"><tr><td id=c1>x</td><td id=c2>x</td><td id=c3>x</td></tr>)html"
      u8R"html(<tr><td id=c4>x</td><td id=c5>x</td><td id=c6>x</td></tr></table>)html"));
  }

  TEST_CASE("BlockLayout: table parts outside tables match the render tree",
            "[Layout][BlockLayout][css2:tables]")
  {
    // A run of table parts outside a table, and the white space between them, gets an anonymous table, or an
    // inline table in an inline box.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8".c { display: table-cell; border: 1px solid; padding: 2px } .r { display: table-row }",
      u8R"html(<div>before <div id=a1 class=c>xx</div> <div id=a2 class=c>x x</div> after)html"
      u8R"html(<div id=a3 class=r><div id=a4 class=c>row</div></div></div>)html"
      u8R"html(<div><div id=b1 style="display: table-row-group"><div id=b2 class=c>group</div></div>)html"
      u8R"html(<div id=b3 style="display: table-caption">caption</div><div id=b4>block</div></div>)html"
      u8R"html(<div>x <span id=s>y <span id=c1 class=c>in</span><span id=c2 class=c>line</span> z</span></div>)html"
      u8R"html(<div style="display: table"><div id=d1 style="display: table-row-group"><div id=d2 class=r>)html"
      u8R"html(<div id=d3 class=c>a</div></div><div id=d4 style="display: table-row-group"><div id=d5 class=r>)html"
      u8R"html(<div id=d6 class=c>nested</div></div></div></div></div>)html"
      u8R"html(<div style="display: table"><div id=e1 class=r><div id=e2 class=c>b</div><div id=e3 class=r>)html"
      u8R"html(<div id=e4 class=c>inner</div></div><div id=e5 style="display: table-caption">cap</div></div></div>)html"));
  }

  TEST_CASE("BlockLayout: inline and floated tables match the render tree",
            "[Layout][BlockLayout][css2:tables]")
  {
    // An inline table sits on its line by its first row's baseline; a floated one shrinks to fit too, and
    // text flows around it.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"td { border: 1px solid }",
      u8R"html(<div>xx <table id=a style="display: inline-table"><tr><td id=a1>x</td><td id=a2>x<br>x</td></tr>)html"
      u8R"html(</table> xx <span id=s style="display: inline-table; border: 2px solid"><span id=s1 )html"
      u8R"html(style="display: table-cell; padding: 3px">yy</span></span> zz</div>)html"
      u8R"html(<div><table id=b style="float: left; margin: 0 auto"><tr><td id=b1>float</td></tr></table>)html"
      u8R"html(<table id=c style="float: right; border-collapse: collapse; border: 3px solid"><tr><td id=c1>x</td></tr></table>)html"
      u8R"html(text beside the floats</div>)html"
      u8R"html(<div>x<table id=d style="display: inline-table"><tr><td id=d1></td></tr></table>x</div>)html"));
  }

  TEST_CASE("BlockLayout: fixed table layouts match the render tree",
            "[Layout][BlockLayout][css2:fixed-table-layout]")
  {
    // Columns take their widths from their columns or the first row's cells, whatever the cells' content;
    // auto columns share what's left, and the rest grow to fill the table's width.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"table { table-layout: fixed; margin-bottom: 4px } td { border: 1px solid; padding: 2px }",
      u8R"html(<table style="width: 300px"><tr><td id=a1 style="width: 50px">xxxxxxxxxxxx</td><td id=a2>x</td>)html"
      u8R"html(<td id=a3 style="width: 20%">x</td><td id=a4>xx xx</td></tr><tr><td id=a5 style="width: 200px">x</td>)html"
      u8R"html(<td id=a6>x</td><td id=a7>x</td><td id=a8>x</td></tr></table>)html"
      u8R"html(<table style="width: 200px"><col style="width: 30px"><col span=2 style="width: 25px"><col style="width: 10%">)html"
      u8R"html(<col style="width: 40px"><tr><td id=b1 colspan=2>x</td><td id=b2>x</td><td id=b3 style="width: 90px">x</td></tr>)html"
      u8R"html(</table>)html"
      u8R"html(<table style="width: 150px; border-collapse: collapse; border: 3px solid"><tr><td id=c1 style="width: 30px">x</td>)html"
      u8R"html(<td id=c2 style="width: 40px">x</td></tr></table>)html"
      u8R"html(<table style="width: 100px"><tr><td id=d1 style="width: 80px">x</td><td id=d2 style="width: 70px">x</td></tr></table>)html"
      u8R"html(<table style="width: 120px"><caption id=e1>caption</caption><tr><td id=e2 colspan=3>x</td></tr>)html"
      u8R"html(<tr><td id=e3>x</td><td id=e4>x</td><td id=e5>x</td></tr></table>)html"));
  }

  TEST_CASE("BlockLayout: right-to-left tables match the render tree", "[Layout][BlockLayout][css2:tables]")
  {
    // Columns run from the right, and collapsed borders' start and end sides are the boxes' right and left.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"td { border: 1px solid; padding: 2px } table { margin-bottom: 4px; direction: rtl }",
      u8R"html(<table style="border-spacing: 3px"><tr><td id=a1>x</td><td id=a2 colspan=2>xxx</td></tr>)html"
      u8R"html(<tr><td id=a3 rowspan=2>xx</td><td id=a4>x</td><td id=a5>xxxx</td></tr><tr><td id=a6>x</td><td id=a7>x</td>)html"
      u8R"html(</tr></table><table style="border-collapse: collapse; border: 5px solid; border-left-width: 9px">)html"
      u8R"html(<tr><td id=b1 style="border-right: 7px solid">x</td><td id=b2 style="border-left: 4px solid">xx</td>)html"
      u8R"html(<td id=b3 style="border-right: 3px double">x</td></tr><tr><td id=b4>x</td><td id=b5 colspan=2>x</td></tr>)html"
      u8R"html(</table><table style="width: 200px; table-layout: fixed"><tr><td id=c1 style="width: 50px">x</td>)html"
      u8R"html(<td id=c2>x</td></tr></table>)html"));
  }

  TEST_CASE("BlockLayout: collapsed table rows match the render tree",
            "[Layout][BlockLayout][css2:dynamic-effects]")
  {
    // A row with visibility: collapse takes no height or spacing.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"td { border: 1px solid; padding: 2px } table { margin-bottom: 4px; border-spacing: 3px }",
      u8R"html(<table><tr><td id=a1>x</td><td id=a2>xx</td></tr><tr id=a3 style="visibility: collapse"><td id=a4>x<br>x</td>)html"
      u8R"html(<td id=a5>xxxx</td></tr><tr><td id=a6>x</td><td id=a7>x</td></tr></table>)html"
      u8R"html(<table style="height: 100px"><tr style="visibility: collapse"><td id=b1>x</td></tr><tr><td id=b2>x</td></tr>)html"
      u8R"html(</table>)html"
      u8R"html(<table><tbody id=c1 style="visibility: collapse"><tr><td id=c2>x</td></tr></tbody><tr><td id=c3>x</td></tr>)html"
      u8R"html(</table>)html"));
  }

  TEST_CASE("BlockLayout: absolutely positioned tables match the render tree",
            "[Layout][BlockLayout][css2:tables]")
  {
    // An absolutely positioned table is as wide as in flow, as high as its rows, and placed by its insets.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"td { border: 1px solid; padding: 2px } table { position: absolute; border: 2px solid }",
      u8R"html(<div style="position: relative; width: 400px; height: 300px; padding: 5px">)html"
      u8R"html(<table id=a style="left: 10px; top: 20px"><tr><td id=a1>xx xx</td><td id=a2>x</td></tr></table>)html"
      u8R"html(<table id=b style="right: 15px; bottom: 5px; margin: 3px"><tr><td id=b1>xxx</td></tr></table>)html"
      u8R"html(<table id=c style="left: 0; right: 0; top: 50px; bottom: 0; width: 100px; margin: auto"><tr><td id=c1>x</td>)html"
      u8R"html(</tr></table>)html"
      u8R"html(<table id=d style="left: 0; right: 0; top: 100px"><tr><td id=d1>xxxx</td></tr></table>)html"
      u8R"html(<p id=e1>x</p><table id=e><caption id=e2>caption</caption><tr><td id=e3 style="width: 300px">x</td></tr>)html"
      u8R"html(</table><table id=f style="top: 150px; left: 20px; width: 50%; height: 60px; border-collapse: collapse">)html"
      u8R"html(<tr><td id=f1>x</td><td id=f2>x</td></tr></table></div>)html"));
  }

  TEST_CASE("BlockLayout: tables in cells match the render tree", "[Layout][BlockLayout][css2:tables]")
  {
    // A table's percentage columns widen it to fit their content at those percentages, but not in a cell,
    // whose own table's columns do.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"td { border: 1px solid; padding: 2px } table { margin-bottom: 4px }",
      u8R"html(<table><tr><td id=a1 style="width: 20%">xx</td><td id=a2>xxxxxxxx</td></tr></table>)html"
      u8R"html(<table><tr><td id=b1><table id=b2><tr><td id=b3 style="width: 20%">xx</td><td id=b4>xxxxxxxx</td></tr>)html"
      u8R"html(</table></td><td id=b5>x</td></tr></table>)html"
      u8R"html(<table><tr><td id=c1><div id=c2><table id=c3><tr><td id=c4 style="width: 50%">x</td><td id=c5>xxx</td></tr>)html"
      u8R"html(</table></div></td></tr></table>)html"));
  }

  TEST_CASE("BlockLayout: table heights match the render tree", "[Layout][BlockLayout][css2:height-layout]")
  {
    // A table's specified height gives its first body's rows the height they don't take: rows with
    // percentages first, then auto rows, then all of them; cells with children of percentage heights are
    // laid out again for them to fill.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"table { margin-bottom: 4px } td { border: 1px solid; padding: 2px }",
      u8R"html(<table style="height: 100px; border: 2px solid; padding: 3px"><thead><tr><td id=a1>head</td></tr></thead>)html"
      u8R"html(<tr><td id=a2>x</td></tr><tr style="height: 20px"><td id=a3>x</td></tr><tr><td id=a4>x<br>x</td></tr></table>)html"
      u8R"html(<table style="height: 120px"><tr style="height: 30%"><td id=b1>x</td></tr><tr><td id=b2 style="height: 50%">x</td></tr>)html"
      u8R"html(<tr style="height: 15px"><td id=b3>x</td></tr></table>)html"
      u8R"html(<table style="height: 90px"><tr style="height: 20px"><td id=c1>x</td></tr><tr style="height: 30px"><td id=c2>x</td>)html"
      u8R"html(</tr></table>)html"
      u8R"html(<table style="height: 20px; min-height: 60px"><tr><td id=d1>x</td></tr></table>)html"));
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"table { margin-bottom: 4px } td { border: 1px solid; padding: 2px }",
      u8R"html(<div style="display: table; height: 50px; padding: 5px; border: 1px solid"><div id=e1 style="display: table-cell">x</div></div>)html"
      u8R"html(<table id=f style="height: 30px"></table>)html"
      u8R"html(<table style="height: 80px"><tr><td id=g1><div id=g2 style="height: 50%; border: 1px solid; box-sizing: border-box"></div></td>)html"
      u8R"html(<td id=g3 style="vertical-align: baseline">x</td></tr></table>)html"
      u8R"html(<table><tr><td id=h1 style="height: 60px"><div id=h2 style="height: 50%; border: 1px solid; box-sizing: border-box"></div>x</td></tr></table>)html"
      u8R"html(<table><tr><td id=i1 style="height: 50px">x <img id=i2 src="file:///image.png" style="height: 50%"></td>)html"
      u8R"html(<td id=i3 style="height: 40px">x <span><img id=i4 src="file:///image.png" style="height: 100%"></span></td></tr>)html"
      u8R"html(</table><table style="height: 80px"><tr><td id=j1>x <img id=j2 src="file:///image.png" style="height: 25%">)html"
      u8R"html(<div id=j3>block</div></td></tr></table>)html"));
  }

  TEST_CASE("BlockLayout: table percentage heights match the render tree",
            "[Layout][BlockLayout][css2:height-layout]")
  {
    // A table's percentage height resolves against its containing block's height wherever a block's would: a
    // fixed height through anonymous blocks, a cell's in a table with a height, a positioned box's from its
    // insets, an inline-block's or a float's; and with none, it takes its content's height.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"table { margin-bottom: 4px; border: 1px solid } td { border: 1px solid }",
      u8R"html(<table><tr><td style="height: 100px">x</td><td id=a1><table id=a2 style="height: 50%"><tr><td>x</td></tr></table>)html"
      u8R"html(</td></tr></table>)html"
      u8R"html(<div style="display: inline-block; height: 60px; width: 50px"><table id=b style="height: 50%"><tr><td>x</td></tr>)html"
      u8R"html(</table></div>)html"
      u8R"html(<div style="float: left; height: 60px; width: 50px"><table id=c style="height: 50%"><tr><td>x</td></tr></table></div>)html"
      u8R"html(<div style="position: fixed; height: 60px; top: 400px; width: 50px"><table id=d style="height: 50%"><tr><td>x</td>)html"
      u8R"html(</tr></table></div>)html"
      u8R"html(<div style="height: 80px">text<table id=e style="height: 50%"><tr><td>x</td></tr></table>more</div>)html"
      u8R"html(<div style="height: 80px"><div><table id=f style="min-height: 50%"><tr><td>x</td></tr></table></div></div>)html"
      u8R"html(<div style="height: 80px"><div style="height: 50%"><table id=g style="height: 50%"><tr><td>x</td></tr></table>)html"
      u8R"html(</div></div>)html"
      u8R"html(<div style="height: 80px"><table id=h style="height: 50%; max-height: 10%"><tr><td>x<br>x</td></tr></table></div>)html"
      u8R"html(<div style="display: table; height: 80px"><div style="display: table-cell"><table id=i style="height: 50%"><tr>)html"
      u8R"html(<td>x</td></tr></table></div></div>)html"));
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"table { margin-bottom: 4px; border: 1px solid } td { border: 1px solid }",
      u8R"html(<table style="height: 100px"><tr><td id=j1><table id=j2 style="height: 50%"><tr><td>x</td></tr></table></td></tr>)html"
      u8R"html(</table>)html"
      u8R"html(<table><tr><td id=k1 style="height: 80px"><table id=k2 style="height: 50%"><tr><td>x</td></tr></table></td></tr>)html"
      u8R"html(</table>)html"
      u8R"html(<div style="height: 100px"><div><table id=l style="height: 50%"><tr><td>x</td></tr></table></div></div>)html"
      u8R"html(<div style="position: absolute; top: 300px; bottom: 100px; left: 400px"><table id=m style="height: 50%"><tr>)html"
      u8R"html(<td>x</td></tr></table></div>)html"
      u8R"html(<div style="height: 60px"><span><table id=n style="height: 50%"><tr><td>x</td></tr></table></span></div>)html"
      u8R"html(<table style="height: 90px"><tr><td><div><table id=o style="height: 50%"><tr><td>x</td></tr></table></div></td>)html"
      u8R"html(</tr></table>)html"));
  }

  TEST_CASE("BlockLayout: table cells' minimum and maximum widths",
            "[Layout][BlockLayout][css-tables-3:computing-cell-measures]")
  {
    // They limit how wide a cell's content makes its column, a maximum the content's minimum too, and a
    // minimum wins over a maximum. Percentages have nothing to resolve against.
    using Case = Pair<utf8_string, utf8_string>;
    auto [table, expected] = GENERATE(values<Case>(
      {{u8"<table><tr><td style='min-width: 50px'>a<td>b", u8"50x10 10x10"},
       {u8"<table><tr><td style='max-width: 15px'>aaa a<td>b", u8"15x20 10x20"},
       {u8"<table><tr><td style='min-width: 20px; max-width: 15px'>aaa<td>b", u8"20x10 10x10"},
       {u8"<table><tr><td style='width: 100px; max-width: 15px'>a<td>b", u8"15x10 10x10"},
       {u8"<table><tr><td style='width: 10px; min-width: 40px'>a<td>b", u8"40x10 10x10"},
       {u8"<table><tr><td style='min-width: 50%'>a<td>b", u8"10x10 10x10"},
       {u8"<table><tr><td style='min-width: 50px; padding: 0 5px'>a<td>b", u8"60x10 10x10"},
       {u8"<table><tr><td style='min-width: 50px; padding: 0 5px; box-sizing: border-box'>a<td>b",
        u8"50x10 10x10"},
       {u8"<table><tr><td colspan=2 style='min-width: 60px'>a<tr><td>b<td>c", u8"60x10 30x10 30x10"},
       // Keywords.
       {u8"<table style='width: 1px'><tr><td style='min-width: max-content'>a a<td>b", u8"30x10 10x10"},
       {u8"<table><tr><td style='max-width: min-content'>aa a<td>b", u8"20x20 10x20"},
       {u8"<table><tr><td style='width: 90px; max-width: min-content'>aa a<td>b", u8"20x20 10x20"},
       {u8"<table><tr><td style='width: min-content'>aa a<td>b", u8"20x20 10x20"},
       {u8"<table style='width: 1px'><tr><td style='width: max-content'>aa a<td>b", u8"40x10 10x10"},
       // A vertical cell's are its physical ones.
       {u8"<table><tr><td class=v style='min-width: 50px'>a<td>b", u8"50x10 10x10"},
       {u8"<table><tr><td class=v style='max-width: 5px'>aa<td>b", u8"5x20 10x20"},
       // A maximum percentage limits a percentage.
       {u8"<table style='width: 100px'><tr><td style='width: 50%; max-width: 20%'>a<td>b", u8"20x10 80x10"},
       // In a fixed table layout, they limit the width a cell asks for.
       {u8"<table class=f><tr><td style='width: 60px; max-width: 30px'>a<td>b", u8"30x10 70x10"},
       {u8"<table class=f><tr><td style='width: 10px; min-width: 40px'>a<td>b", u8"40x10 60x10"},
       {u8"<table class=f><tr><td class=v style='width: 30px; height: 40px'>a<td>b", u8"30x40 70x40"}}));
    CAPTURE(table);
    CHECK(BlockLayoutCellSizes(
            AhemDocument(u8"table { border-spacing: 0 } td { padding: 0 } .v { writing-mode: vertical-rl } "
                         u8".f { table-layout: fixed; width: 100px }",
                         table + u8"</table>"))
          == expected);
  }

  TEST_CASE("BlockLayout: table columns' minimum and maximum widths",
            "[Layout][BlockLayout][css-tables-3:computing-cell-measures]")
  {
    // A column's minimum width counts whatever its cells', its maximum limits its width, and both do for each
    // column a column element spans; a column group's only if it has no columns.
    using Case = Pair<utf8_string, utf8_string>;
    auto [table, expected] = GENERATE(values<Case>(
      {{u8"<table><col style='min-width: 50px'><tr><td>a<td>b", u8"50x10 10x10"},
       {u8"<table><col span=2 style='min-width: 50px'><tr><td>a<td>b<td>c", u8"50x10 50x10 10x10"},
       {u8"<table><col style='width: 100px; max-width: 30px'><tr><td>a<td>b", u8"30x10 10x10"},
       {u8"<table><col style='width: 10px; min-width: 40px'><tr><td>a<td>b", u8"40x10 10x10"},
       {u8"<table><col style='width: 100px; max-width: 0'><tr><td>a<td>b", u8"10x10 10x10"},
       {u8"<table><colgroup style='min-width: 50px'><col></colgroup><tr><td>a<td>b", u8"10x10 10x10"},
       {u8"<table><colgroup span=2 style='min-width: 50px'></colgroup><tr><td>a<td>b", u8"50x10 50x10"},
       {u8"<table style='width: 100px'><col style='width: 50%; max-width: 20%'><tr><td>a<td>b",
        u8"20x10 80x10"},
       {u8"<table class=f><col style='width: 60px; max-width: 30px'><tr><td>a<td>b", u8"30x10 70x10"},
       // So do their widths, wider than their cells'.
       {u8"<table><col span=2 style='width: 40px'><tr><td style='width: 10px'>a<td>b<td>c",
        u8"40x10 40x10 10x10"},
       {u8"<table style='width: 200px'><col span=2 style='width: 25%'><tr><td style='width: "
        u8"10px'>a<td>b<td>c",
        u8"50x10 50x10 100x10"},
       // Columns no cell ends between ask for theirs together.
       {u8"<table><col style='width: 30px'><col style='width: 40px'><tr><td colspan=2 style='width: 10px'>a",
        u8"70x10"},
       {u8"<table><col style='min-width: 30px'><col style='min-width: 40px'><tr><td colspan=2>a", u8"70x10"},
       {u8"<table><col style='width: 30px'><col><tr><td colspan=2>a", u8"30x10"},
       {u8"<table style='width: 100px'><col style='width: 20%'><col style='width: 30%'>"
        u8"<tr><td colspan=2>a<td>b",
        u8"50x10 50x10"}}));
    CAPTURE(table);
    CHECK(BlockLayoutCellSizes(AhemDocument(u8"table { border-spacing: 0 } td { padding: 0 } "
                                            u8".f { table-layout: fixed; width: 100px }",
                                            table + u8"</table>"))
          == expected);
  }

  TEST_CASE("BlockLayout: form controls fill table cells with percentage heights",
            "[Layout][BlockLayout][css-tables-3]")
  {
    // As replaced and scrolling boxes do; a fieldset doesn't.
    auto content =
      GENERATE(as<utf8_string> {}, u8"<button>a</button>", u8"<input>", u8"<textarea></textarea>",
               u8"<fieldset></fieldset>", u8"<div></div>", u8"<div style='overflow: auto'></div>");
    CAPTURE(content);
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"td > * { height: 100%; box-sizing: border-box; margin: 0; padding: 0 }",
      u8"<table><tr><td style='height: 40px'>" + content + u8"<td style='height: 60px'>b</table>"));
  }

  TEST_CASE("BlockLayout: table structure matches the render tree", "[Layout][BlockLayout][css2:tables]")
  {
    // The header group comes first and the footer group last, wherever they are; runs of other boxes get
    // anonymous row groups, rows and cells. A table avoids floats.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"td { border: 1px solid }",
      u8R"html(<table id=a><tfoot id=f><tr><td id=f1>foot</td></tr></tfoot><tbody id=b><tr><td id=b1>body</td></tr>)html"
      u8R"html(</tbody><thead id=h><tr><td id=h1>head</td></tr></thead></table>)html"
      u8R"html(<div id=t style="display: table; border-spacing: 4px"><div id=t1 style="display: table-cell">a</div>)html"
      u8R"html(text <span id=s>inline</span></div>)html"
      u8R"html(<div id=fl style="float: left; width: 50px; height: 30px"></div>)html"
      u8R"html(<table id=beside><tr><td id=x1>beside</td></tr></table>)html"));
  }

  TEST_CASE("BlockLayout: scroll container table cells match the render tree", "[Layout][BlockLayout]")
  {
    // A cell its row stretches keeps its content box where its alignment moves its content, and scrolls
    // as far as its stretched client box.
    RegisterAhem();
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"td { border: 2px solid; padding: 1px 2px 3px 4px }",
      u8R"html(<table><tr><td>x<br>x<br>x</td><td style="overflow: auto">x</td><td style="overflow: auto; vertical-align: top">x</td></tr><tr><td style="overflow: auto">xxxx</td><td>x</td></tr></table>)html"));
  }

  TEST_CASE("BlockLayout: canvases in table cells and lines", "[Layout][BlockLayout][css-tables-3]")
  {
    // Percentage heights are of the cell's height if it has one.
    CheckBlockLayoutScenes(
      u8"td { padding: 0 }",
      {u8R"html(<canvas id=d width=200 height=100></canvas>)html",
       u8R"html(<div style="height: 50px; line-height: 0">)html"
       u8R"html(<canvas id=d width=200 height=100 style="max-height: 100%"></canvas></div>)html",
       u8R"html(<div style="height: 50px; line-height: 0"><img src="data:image/svg+xml,)html"
       u8R"html(<svg xmlns='http://www.w3.org/2000/svg' width='200' height='100'/>" id=d )html"
       u8R"html(style="max-height: 100%"></div>)html",
       u8R"html(<div style="height: 50px; line-height: 0; width: max-content">)html"
       u8R"html(<canvas id=d width=200 height=100 style="max-height: 100%"></canvas></div>)html",
       u8R"html(<div style="height: 50px; line-height: 0; width: max-content">)html"
       u8R"html(<canvas id=d width=200 height=100 style="height: 100%"></canvas></div>)html",
       u8R"html(<div style="height: 50px; line-height: 0; display: table-cell">)html"
       u8R"html(<canvas id=d width=200 height=100 style="height: 100%"></canvas></div>)html",
       u8R"html(<div style="height: 50px; line-height: 0; display: table-cell">)html"
       u8R"html(<svg id=d width=200 height=100 viewBox="0 0 200 100" style="width: auto; height: )html"
       u8R"html(100%"></svg></div>)html",
       u8R"html(<div style="height: 50px; line-height: 0; display: table-cell">)html"
       u8R"html(<canvas id=d width=200 height=100 style="height: 50%"></canvas></div>)html"});
    CheckBlockLayoutRects(
      u8"td { padding: 0 }",
      {u8R"html(<div style="line-height: 0; display: table-cell">)html"
       u8R"html(<canvas id=d rect="0 0 200 100" width=200 height=100 style="height: 50%"></canvas>)html"
       u8R"html(</div>)html",
       u8R"html(<div style="line-height: 0; display: table-cell">)html"
       u8R"html(<canvas id=d rect="0 0 200 100" width=200 height=100 style="max-height: 50%">)html"
       u8R"html(</canvas></div>)html"});
    // Rows align cells by their first lines, absolutely positioned boxes not counting.
    CheckBlockLayoutScenes(
      u8R"html(table { width: 100px; height: 100px; position: relative; line-height: 0; )html"
      u8R"html(border-spacing: 0 } td { vertical-align: baseline; width: 50px; padding: 0 } div { )html"
      u8R"html(width: 50px; height: 100px })html",
      {u8R"html(<table id=t><td id=c> <div id=d style="display: inline-block"></div> </td><td id=e> )html"
       u8R"html(<div id=f style="position: absolute"></div> </td></table>)html",
       u8R"html(<table id=t><td id=c> <div id=d style="display: inline-block"></div> </td><td id=e>)html"
       u8R"html(<div style="height: 0"></div><div id=f style="position: absolute"></div></td>)html"
       u8R"html(</table>)html",
       u8R"html(<table id=t><td id=c> <div id=d style="display: inline-block"></div> </td><td id=e>)html"
       u8R"html(<div style="height: 10px"></div><div id=f style="position: absolute"></div></td>)html"
       u8R"html(</table>)html",
       u8R"html(<table id=t><td id=c> <div id=d style="display: inline-block"></div> </td>)html"
       u8R"html(<td id=e style="padding-top: 5px"> <div id=f style="position: absolute"></div> </td>)html"
       u8R"html(</table>)html"});
    CheckBlockLayoutRects(
      u8R"html(table { width: 100px; height: 100px; position: relative; line-height: 0; )html"
      u8R"html(border-spacing: 0 } td { vertical-align: baseline; width: 50px; padding: 0 } div { )html"
      u8R"html(width: 50px; height: 100px })html",
      {u8R"html(<table id=t rect="0 0 100 100"><td id=c rect="0 0 50 100"> )html"
       u8R"html(<div id=d rect="0 0 50 100" style="display: inline-block"></div> </td>)html"
       u8R"html(<td id=e rect="50 0 50 100"><span></span><div id=f rect="50 0 50 100" )html"
       u8R"html(style="position: absolute"></div></td></table>)html"});
  }

  TEST_CASE("BlockLayout: percentage heights in table cells", "[Layout][BlockLayout][css-tables-3]")
  {
    // They're of a cell with a height of its own, in pixels, or of one in a table with a height, once its row
    // has one; otherwise they act as auto. Borders come on top of them.
    CheckBlockLayoutScenes(
      u8"td > * { height: 100%; box-sizing: border-box; margin: 0; padding: 0 }",
      {u8R"html(<table><tr><td style="height: 50%"><div style="width: 10px"></div>)html"
       u8R"html(<td style="height: 60px">b</table>)html",
       u8R"html(<table><tr><td style="height: 40px"><div style="overflow: auto; width: 10px"></div>)html"
       u8R"html(<td style="height: 60px">b</table>)html",
       u8R"html(<table style="height: 80px"><tr><td><div style="overflow: auto; width: 10px"></div>)html"
       u8R"html(<td style="height: 60px">b</table>)html"});
    CheckBlockLayoutRects(
      u8"td { border: 1px solid; padding: 2px }",
      {u8R"html(<table style="height: 80px"><tr><td><div rect="5 21.5 2 37" style="height: 50%; )html"
       u8R"html(border: 1px solid"></div><td style="vertical-align: baseline">x</table>)html",
       u8R"html(<table><tr><td style="height: 60px"><div rect="5 14 10 32" style="height: 50%; )html"
       u8R"html(border: 1px solid"></div>x</table>)html"});
    CheckBlockLayoutRects(
      u8"td > * { height: 100%; box-sizing: border-box; margin: 0; padding: 0 }",
      {u8R"html(<table><tr><td style="height: 50%"><button rect="3 26 14 14">a</button>)html"
       u8R"html(<td style="height: 60px">b</table>)html",
       u8R"html(<table><tr><td style="height: 50%"><div rect="3 33 10 0" style="overflow: auto; )html"
       u8R"html(width: 10px"></div><td style="height: 60px">b</table>)html"});
    // In quirks mode, they don't go past the cell from inside a block with an auto height.
    CheckBlockLayoutScenes(
      u8"td { border: 1px solid; padding: 0 } canvas { display: block }",
      {u8R"html(<table><tr><td style="height: 40px"><div style="height: 30px"><div>)html"
       u8R"html(<canvas width=10 height=8 style="height: 50%"></canvas></div></div><td><div>)html"
       u8R"html(<div style="height: 50%; border: 1px solid"></div></div></table>)html"},
      u8"");
    CheckBlockLayoutRects(
      u8"td { border: 1px solid; padding: 0 } canvas { display: block }",
      {u8R"html(<table><tr><td style="height: 50px"><canvas width=10 height=8 rect="3 14.5 31.25 25" )html"
       u8R"html(style="height: 50%"></canvas><td style="height: 50px"><div>)html"
       u8R"html(<canvas width=10 height=8 rect="38.25 23 10 8" style="height: 50%"></canvas></div>)html"
       u8R"html(</table>)html",
       u8R"html(<table style="height: 60px"><tr><td><canvas width=10 height=8 rect="3 16.5 33.75 27" )html"
       u8R"html(style="height: 50%"></canvas><td><div><canvas width=10 height=8 rect="17 26 10 8" )html"
       u8R"html(style="height: 50%"></canvas></div></table>)html",
       u8R"html(<div style="height: 100px"><table><tr><td><div>)html"
       u8R"html(<canvas width=10 height=8 rect="3 3 10 8" style="height: 50%"></canvas></div>)html"
       u8R"html(</table></div>)html"},
      u8"");
  }

  TEST_CASE("BlockLayout: collapsed borders and padding in fixed table layouts",
            "[Layout][BlockLayout][CSS2:fixed-table-layout]")
  {
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } table { border-collapse: c)html"
      u8R"html(ollapse; table-layout: fixed; width: 300px } td { padding: 0 24px } .b { border-)html"
      u8R"html(left: solid 72px; border-right: solid 0; width: 80px })html",
      {u8R"html(<table rect="0 0 300 10"><tr><td rect="0 0 68 10">a</td><td class=b rect="68 0 1)html"
       u8R"html(64 10">b</td><td rect="232 0 68 10">c</td></tr></table>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } table { border-collapse: c)html"
      u8R"html(ollapse; table-layout: fixed; width: 300px } td { padding: 0 24px } .b { border-)html"
      u8R"html(left: solid 10px; border-right: solid 20px; width: 80px })html",
      {u8R"html(<table rect="0 0 300 10"><tr><td rect="0 0 78.5 10">a</td><td class=b rect="78.5)html"
       u8R"html( 0 143 10">b</td><td rect="221.5 0 78.5 10">c</td></tr></table>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } table { border-collapse: c)html"
      u8R"html(ollapse; table-layout: fixed; width: 300px } td { padding: 0 24px } .b { border-)html"
      u8R"html(left: solid 0; border-right: solid 0; width: 80px })html",
      {u8R"html(<table rect="0 0 300 10"><tr><td rect="0 0 86 10">a</td><td class=b rect="86 0 1)html"
       u8R"html(28 10">b</td><td rect="214 0 86 10">c</td></tr></table>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } table { border-collapse: c)html"
      u8R"html(ollapse; table-layout: fixed; width: 300px } td { padding: 0 24px } .b { border-)html"
      u8R"html(left: solid 72px; border-right: solid 0; width: auto })html",
      {u8R"html(<table rect="0 0 300 10"><tr><td rect="0 0 100 10">a</td><td class=b rect="100 0)html"
       u8R"html( 100 10">b</td><td rect="200 0 100 10">c</td></tr></table>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } table { border-collapse: c)html"
      u8R"html(ollapse; table-layout: fixed; width: 300px } td { padding: 0 24px } .b { border-)html"
      u8R"html(left: solid 10px; border-right: solid 20px; width: auto })html",
      {u8R"html(<table rect="0 0 300 10"><tr><td rect="0 0 100 10">a</td><td class=b rect="100 0)html"
       u8R"html( 100 10">b</td><td rect="200 0 100 10">c</td></tr></table>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } table { border-collapse: c)html"
      u8R"html(ollapse; table-layout: fixed; width: 300px } td { padding: 0 24px } .b { border-)html"
      u8R"html(left: solid 0; border-right: solid 0; width: auto })html",
      {u8R"html(<table rect="0 0 300 10"><tr><td rect="0 0 100 10">a</td><td class=b rect="100 0)html"
       u8R"html( 100 10">b</td><td rect="200 0 100 10">c</td></tr></table>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } table { border-collapse: c)html"
      u8R"html(ollapse; table-layout: fixed; width: 300px } td { padding: 0 0 } .b { border-lef)html"
      u8R"html(t: solid 72px; border-right: solid 0; width: 80px })html",
      {u8R"html(<table rect="0 0 300 10"><tr><td rect="0 0 92 10">a</td><td class=b rect="92 0 1)html"
       u8R"html(16 10">b</td><td rect="208 0 92 10">c</td></tr></table>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } table { border-collapse: c)html"
      u8R"html(ollapse; table-layout: fixed; width: 300px } td { padding: 0 0 } .b { border-lef)html"
      u8R"html(t: solid 10px; border-right: solid 20px; width: 80px })html",
      {u8R"html(<table rect="0 0 300 10"><tr><td rect="0 0 102.5 10">a</td><td class=b rect="102)html"
       u8R"html(.5 0 95 10">b</td><td rect="197.5 0 102.5 10">c</td></tr></table>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } table { border-collapse: c)html"
      u8R"html(ollapse; table-layout: fixed; width: 300px } td { padding: 0 0 } .b { border-lef)html"
      u8R"html(t: solid 0; border-right: solid 0; width: 80px })html",
      {u8R"html(<table rect="0 0 300 10"><tr><td rect="0 0 110 10">a</td><td class=b rect="110 0)html"
       u8R"html( 80 10">b</td><td rect="190 0 110 10">c</td></tr></table>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } table { border-collapse: c)html"
      u8R"html(ollapse; table-layout: fixed; width: 300px } td { padding: 0 0 } .b { border-lef)html"
      u8R"html(t: solid 72px; border-right: solid 0; width: auto })html",
      {u8R"html(<table rect="0 0 300 10"><tr><td rect="0 0 100 10">a</td><td class=b rect="100 0)html"
       u8R"html( 100 10">b</td><td rect="200 0 100 10">c</td></tr></table>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } table { border-collapse: c)html"
      u8R"html(ollapse; table-layout: fixed; width: 300px } td { padding: 0 0 } .b { border-lef)html"
      u8R"html(t: solid 10px; border-right: solid 20px; width: auto })html",
      {u8R"html(<table rect="0 0 300 10"><tr><td rect="0 0 100 10">a</td><td class=b rect="100 0)html"
       u8R"html( 100 10">b</td><td rect="200 0 100 10">c</td></tr></table>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } table { border-collapse: c)html"
      u8R"html(ollapse; table-layout: fixed; width: 300px } td { padding: 0 0 } .b { border-lef)html"
      u8R"html(t: solid 0; border-right: solid 0; width: auto })html",
      {u8R"html(<table rect="0 0 300 10"><tr><td rect="0 0 100 10">a</td><td class=b rect="100 0)html"
       u8R"html( 100 10">b</td><td rect="200 0 100 10">c</td></tr></table>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } table { border-collapse: c)html"
      u8R"html(ollapse; table-layout: fixed; width: 300px } td { padding: 0 0 } .b { border-lef)html"
      u8R"html(t: solid 0; border-right: solid 0; width: 50% })html",
      {u8R"html(<table rect="0 0 300 10"><tr><td rect="0 0 75 10">a</td><td class=b rect="75 0 1)html"
       u8R"html(50 10">b</td><td rect="225 0 75 10">c</td></tr></table>)html"});
  }

  TEST_CASE("BlockLayout: fixed table layouts keep the padding of border-box cells",
            "[Layout][BlockLayout][CSS2:fixed-table-layout]")
  {
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .t { width: 300px; table-layout: fixed; bo)html"
      u8R"html(rder-spacing: 0 } td { padding: 0 } .a { box-sizing: border-box; padding: 0 50px)html"
      u8R"html(; width: 30px })html",
      {u8R"html(<table class=t rect="0 0 300 10"><tr><td class=a rect="0 0 100 10"></td><td rect)html"
       u8R"html(="100 0 100 10">a</td><td rect="200 0 100 10">b</td></tr></table>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .t { width: 300px; table-layout: fixed; bo)html"
      u8R"html(rder-spacing: 0 } td { padding: 0 } .a { box-sizing: content-box; padding: 0 50p)html"
      u8R"html(x; width: 30px })html",
      {u8R"html(<table class=t rect="0 0 300 10"><tr><td class=a rect="0 0 130 10"></td><td rect)html"
       u8R"html(="130 0 85 10">a</td><td rect="215 0 85 10">b</td></tr></table>)html"});
  }

  TEST_CASE("BlockLayout: the heights of rows whose cells share a baseline",
            "[Layout][BlockLayout][css-tables-3:row-layout]")
  {
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } td { padding: 0; vertical-align: baseline )html"
      u8R"html(} .t { border-spacing: 0 } .a { height: 100px } .b { font-size: 40px; line-heigh)html"
      u8R"html(t: 1.5 } .d { height: 100px })html",
      {u8R"html(<table class=t rect="0 0 50 200"><tr rect="0 0 50 100"><td class=a rect="0 0 10 )html"
       u8R"html(100"><i rect="0 34 10 10">a</i></td><td class=b rect="10 0 40 200" rowspan=2><i )html"
       u8R"html(rect="10 10 40 40">a</i><br>b<br>c</td></tr><tr rect="0 100 50 100"><td class=d )html"
       u8R"html(rect="0 100 10 100">a</td></tr></table>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } td { padding: 0; vertical-align: baseline )html"
      u8R"html(} .t { border-spacing: 0 } .a { height: 100px } .b { font-size: 40px; line-heigh)html"
      u8R"html(t: 1.5 } .d {  })html",
      {u8R"html(<table class=t rect="0 0 50 180"><tr rect="0 0 50 100"><td class=a rect="0 0 10 )html"
       u8R"html(100"><i rect="0 34 10 10">a</i></td><td class=b rect="10 0 40 180" rowspan=2><i )html"
       u8R"html(rect="10 10 40 40">a</i><br>b<br>c</td></tr><tr rect="0 100 50 80"><td class=d r)html"
       u8R"html(ect="0 100 10 80">a</td></tr></table>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } td { padding: 0; vertical-align: baseline )html"
      u8R"html(} .t { border-spacing: 0 } .a {  } .b { font-size: 40px; line-height: 1.5 } .d {)html"
      u8R"html( height: 100px })html",
      {u8R"html(<table class=t rect="0 0 50 180"><tr rect="0 0 50 80"><td class=a rect="0 0 10 8)html"
       u8R"html(0"><i rect="0 34 10 10">a</i></td><td class=b rect="10 0 40 180" rowspan=2><i re)html"
       u8R"html(ct="10 10 40 40">a</i><br>b<br>c</td></tr><tr rect="0 80 50 100"><td class=d rec)html"
       u8R"html(t="0 80 10 100">a</td></tr></table>)html",
       u8R"html(<table class=t rect="0 0 50 204"><tr rect="0 0 50 104"><td class=a rect="0 0 10 )html"
       u8R"html(104"><i rect="0 34 10 10">a</i><div style='height: 60px'></div></td><td class=b )html"
       u8R"html(rect="10 0 40 204" rowspan=2><i rect="10 10 40 40">a</i><br>b<br>c</td></tr><tr )html"
       u8R"html(rect="0 104 50 100"><td class=d rect="0 104 10 100">a</td></tr></table>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } td { padding: 0; vertical-align: baseline )html"
      u8R"html(} .t { border-spacing: 0 } .a {  } .b { font-size: 40px; line-height: 1.5 } .d {)html"
      u8R"html(  })html",
      {u8R"html(<table class=t rect="0 0 50 180"><tr rect="0 0 50 146.65625"><td class=a rect="0)html"
       u8R"html( 0 10 146.65625"><i rect="0 34 10 10">a</i></td><td class=b rect="10 0 40 180" r)html"
       u8R"html(owspan=2><i rect="10 10 40 40">a</i><br>b<br>c</td></tr><tr rect="0 146.65625 50)html"
       u8R"html( 33.34375"><td class=d rect="0 146.65625 10 33.34375">a</td></tr></table>)html",
       u8R"html(<table class=t rect="0 0 50 180"><tr rect="0 0 50 164.20312"><td class=a rect="0)html"
       u8R"html( 0 10 164.20312"><i rect="0 34 10 10">a</i><div style='height: 60px'></div></td>)html"
       u8R"html(<td class=b rect="10 0 40 180" rowspan=2><i rect="10 10 40 40">a</i><br>b<br>c</)html"
       u8R"html(td></tr><tr rect="0 164.20312 50 15.796875"><td class=d rect="0 164.20312 10 15.)html"
       u8R"html(796875">a</td></tr></table>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .t { border-spacing: 0 } td { padding: 0; )html"
      u8R"html(vertical-align: baseline } .a { height: 200px;  })html",
      {u8R"html(<table class=t rect="0 0 60 200"><tr rect="0 0 60 200"><td class=a rect="0 0 10 )html"
       u8R"html(200"><i rect="0 92 10 10">a</i></td><td rect="10 0 50 200"><div style='width: 50)html"
       u8R"html(px; height: 100px'></div></td></tr></table>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .t { border-spacing: 0 } td { padding: 0; )html"
      u8R"html(vertical-align: baseline } .a { height: 200px;  } .b { font-size: 60px })html",
      {u8R"html(<table class=t rect="0 0 70 200"><tr rect="0 0 70 200"><td class=a rect="0 0 10 )html"
       u8R"html(200"><i rect="0 40 10 10">a</i></td><td class=b rect="10 0 60 200"><i rect="10 0)html"
       u8R"html( 60 60">b</i></td></tr></table>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .t { border-spacing: 0 } td { padding: 0; )html"
      u8R"html(vertical-align: baseline } .a { height: 200px; padding: 5px 0 })html",
      {u8R"html(<table class=t rect="0 0 60 210"><tr rect="0 0 60 210"><td class=a rect="0 0 10 )html"
       u8R"html(210"><i rect="0 92 10 10">a</i></td><td rect="10 0 50 210"><div style='width: 50)html"
       u8R"html(px; height: 100px'></div></td></tr></table>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .t { border-spacing: 0 } td { padding: 0; )html"
      u8R"html(vertical-align: baseline } .a { height: 200px; padding: 5px 0 } .b { font-size: )html"
      u8R"html(60px })html",
      {u8R"html(<table class=t rect="0 0 70 210"><tr rect="0 0 70 210"><td class=a rect="0 0 10 )html"
       u8R"html(210"><i rect="0 40 10 10">a</i></td><td class=b rect="10 0 60 210"><i rect="10 0)html"
       u8R"html( 60 60">b</i></td></tr></table>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .t { border-spacing: 0 } td { padding: 0; )html"
      u8R"html(vertical-align: baseline } .a { height: 200px; box-sizing: border-box; padding: )html"
      u8R"html(5px 0 })html",
      {u8R"html(<table class=t rect="0 0 60 200"><tr rect="0 0 60 200"><td class=a rect="0 0 10 )html"
       u8R"html(200"><i rect="0 92 10 10">a</i></td><td rect="10 0 50 200"><div style='width: 50)html"
       u8R"html(px; height: 100px'></div></td></tr></table>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .t { border-spacing: 0 } td { padding: 0; )html"
      u8R"html(vertical-align: baseline } .a { height: 200px; box-sizing: border-box; padding: )html"
      u8R"html(5px 0 } .b { font-size: 60px })html",
      {u8R"html(<table class=t rect="0 0 70 200"><tr rect="0 0 70 200"><td class=a rect="0 0 10 )html"
       u8R"html(200"><i rect="0 40 10 10">a</i></td><td class=b rect="10 0 60 200"><i rect="10 0)html"
       u8R"html( 60 60">b</i></td></tr></table>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .t { border-spacing: 0 } td { padding: 0; )html"
      u8R"html(vertical-align: baseline } .a { height: 40px;  })html",
      {u8R"html(<table class=t rect="0 0 60 102"><tr rect="0 0 60 102"><td class=a rect="0 0 10 )html"
       u8R"html(102"><i rect="0 92 10 10">a</i></td><td rect="10 0 50 102"><div style='width: 50)html"
       u8R"html(px; height: 100px'></div></td></tr></table>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .t { border-spacing: 0 } td { padding: 0; )html"
      u8R"html(vertical-align: baseline } .a { height: 40px;  } .b { font-size: 60px })html",
      {u8R"html(<table class=t rect="0 0 70 60"><tr rect="0 0 70 60"><td class=a rect="0 0 10 60)html"
       u8R"html("><i rect="0 40 10 10">a</i></td><td class=b rect="10 0 60 60"><i rect="10 0 60 )html"
       u8R"html(60">b</i></td></tr></table>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .t { border-spacing: 0 } td { padding: 0; )html"
      u8R"html(vertical-align: baseline } .a { height: 40px; padding: 5px 0 })html",
      {u8R"html(<table class=t rect="0 0 60 107"><tr rect="0 0 60 107"><td class=a rect="0 0 10 )html"
       u8R"html(107"><i rect="0 92 10 10">a</i></td><td rect="10 0 50 107"><div style='width: 50)html"
       u8R"html(px; height: 100px'></div></td></tr></table>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .t { border-spacing: 0 } td { padding: 0; )html"
      u8R"html(vertical-align: baseline } .a { height: 40px; padding: 5px 0 } .b { font-size: 6)html"
      u8R"html(0px })html",
      {u8R"html(<table class=t rect="0 0 70 60"><tr rect="0 0 70 60"><td class=a rect="0 0 10 60)html"
       u8R"html("><i rect="0 40 10 10">a</i></td><td class=b rect="10 0 60 60"><i rect="10 0 60 )html"
       u8R"html(60">b</i></td></tr></table>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .t { border-spacing: 0 } td { padding: 0; )html"
      u8R"html(vertical-align: baseline } .a { height: 40px; box-sizing: border-box; padding: 5)html"
      u8R"html(px 0 })html",
      {u8R"html(<table class=t rect="0 0 60 107"><tr rect="0 0 60 107"><td class=a rect="0 0 10 )html"
       u8R"html(107"><i rect="0 92 10 10">a</i></td><td rect="10 0 50 107"><div style='width: 50)html"
       u8R"html(px; height: 100px'></div></td></tr></table>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .t { border-spacing: 0 } td { padding: 0; )html"
      u8R"html(vertical-align: baseline } .a { height: 40px; box-sizing: border-box; padding: 5)html"
      u8R"html(px 0 } .b { font-size: 60px })html",
      {u8R"html(<table class=t rect="0 0 70 60"><tr rect="0 0 70 60"><td class=a rect="0 0 10 60)html"
       u8R"html("><i rect="0 40 10 10">a</i></td><td class=b rect="10 0 60 60"><i rect="10 0 60 )html"
       u8R"html(60">b</i></td></tr></table>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .t { border-spacing: 0 } td { padding: 0; )html"
      u8R"html(vertical-align: baseline } .a { height: 100px;  })html",
      {u8R"html(<table class=t rect="0 0 60 102"><tr rect="0 0 60 102"><td class=a rect="0 0 10 )html"
       u8R"html(102"><i rect="0 92 10 10">a</i></td><td rect="10 0 50 102"><div style='width: 50)html"
       u8R"html(px; height: 100px'></div></td></tr></table>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .t { border-spacing: 0 } td { padding: 0; )html"
      u8R"html(vertical-align: baseline } .a { height: 100px;  } .b { font-size: 60px })html",
      {u8R"html(<table class=t rect="0 0 70 100"><tr rect="0 0 70 100"><td class=a rect="0 0 10 )html"
       u8R"html(100"><i rect="0 40 10 10">a</i></td><td class=b rect="10 0 60 100"><i rect="10 0)html"
       u8R"html( 60 60">b</i></td></tr></table>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .t { border-spacing: 0 } td { padding: 0; )html"
      u8R"html(vertical-align: baseline } .a { height: 100px; padding: 5px 0 })html",
      {u8R"html(<table class=t rect="0 0 60 110"><tr rect="0 0 60 110"><td class=a rect="0 0 10 )html"
       u8R"html(110"><i rect="0 92 10 10">a</i></td><td rect="10 0 50 110"><div style='width: 50)html"
       u8R"html(px; height: 100px'></div></td></tr></table>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .t { border-spacing: 0 } td { padding: 0; )html"
      u8R"html(vertical-align: baseline } .a { height: 100px; padding: 5px 0 } .b { font-size: )html"
      u8R"html(60px })html",
      {u8R"html(<table class=t rect="0 0 70 110"><tr rect="0 0 70 110"><td class=a rect="0 0 10 )html"
       u8R"html(110"><i rect="0 40 10 10">a</i></td><td class=b rect="10 0 60 110"><i rect="10 0)html"
       u8R"html( 60 60">b</i></td></tr></table>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .t { border-spacing: 0 } td { padding: 0; )html"
      u8R"html(vertical-align: baseline } .a { height: 100px; box-sizing: border-box; padding: )html"
      u8R"html(5px 0 })html",
      {u8R"html(<table class=t rect="0 0 60 107"><tr rect="0 0 60 107"><td class=a rect="0 0 10 )html"
       u8R"html(107"><i rect="0 92 10 10">a</i></td><td rect="10 0 50 107"><div style='width: 50)html"
       u8R"html(px; height: 100px'></div></td></tr></table>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .t { border-spacing: 0 } td { padding: 0; )html"
      u8R"html(vertical-align: baseline } .a { height: 100px; box-sizing: border-box; padding: )html"
      u8R"html(5px 0 } .b { font-size: 60px })html",
      {u8R"html(<table class=t rect="0 0 70 100"><tr rect="0 0 70 100"><td class=a rect="0 0 10 )html"
       u8R"html(100"><i rect="0 40 10 10">a</i></td><td class=b rect="10 0 60 100"><i rect="10 0)html"
       u8R"html( 60 60">b</i></td></tr></table>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .t { border-spacing: 0 } td { padding: 0; )html"
      u8R"html(vertical-align: baseline } .a { ;  })html",
      {u8R"html(<table class=t rect="0 0 60 102"><tr rect="0 0 60 102"><td class=a rect="0 0 10 )html"
       u8R"html(102"><i rect="0 92 10 10">a</i></td><td rect="10 0 50 102"><div style='width: 50)html"
       u8R"html(px; height: 100px'></div></td></tr></table>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .t { border-spacing: 0 } td { padding: 0; )html"
      u8R"html(vertical-align: baseline } .a { ;  } .b { font-size: 60px })html",
      {u8R"html(<table class=t rect="0 0 70 60"><tr rect="0 0 70 60"><td class=a rect="0 0 10 60)html"
       u8R"html("><i rect="0 40 10 10">a</i></td><td class=b rect="10 0 60 60"><i rect="10 0 60 )html"
       u8R"html(60">b</i></td></tr></table>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .t { border-spacing: 0 } td { padding: 0; )html"
      u8R"html(vertical-align: baseline } .a { ; padding: 5px 0 })html",
      {u8R"html(<table class=t rect="0 0 60 107"><tr rect="0 0 60 107"><td class=a rect="0 0 10 )html"
       u8R"html(107"><i rect="0 92 10 10">a</i></td><td rect="10 0 50 107"><div style='width: 50)html"
       u8R"html(px; height: 100px'></div></td></tr></table>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .t { border-spacing: 0 } td { padding: 0; )html"
      u8R"html(vertical-align: baseline } .a { ; padding: 5px 0 } .b { font-size: 60px })html",
      {u8R"html(<table class=t rect="0 0 70 60"><tr rect="0 0 70 60"><td class=a rect="0 0 10 60)html"
       u8R"html("><i rect="0 40 10 10">a</i></td><td class=b rect="10 0 60 60"><i rect="10 0 60 )html"
       u8R"html(60">b</i></td></tr></table>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .t { border-spacing: 0 } td { padding: 0; )html"
      u8R"html(vertical-align: baseline } .a { ; box-sizing: border-box; padding: 5px 0 })html",
      {u8R"html(<table class=t rect="0 0 60 107"><tr rect="0 0 60 107"><td class=a rect="0 0 10 )html"
       u8R"html(107"><i rect="0 92 10 10">a</i></td><td rect="10 0 50 107"><div style='width: 50)html"
       u8R"html(px; height: 100px'></div></td></tr></table>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .t { border-spacing: 0 } td { padding: 0; )html"
      u8R"html(vertical-align: baseline } .a { ; box-sizing: border-box; padding: 5px 0 } .b { )html"
      u8R"html(font-size: 60px })html",
      {u8R"html(<table class=t rect="0 0 70 60"><tr rect="0 0 70 60"><td class=a rect="0 0 10 60)html"
       u8R"html("><i rect="0 40 10 10">a</i></td><td class=b rect="10 0 60 60"><i rect="10 0 60 )html"
       u8R"html(60">b</i></td></tr></table>)html"});
  }

  TEST_CASE("BlockLayout: inline tables with captions",
            "[Layout][BlockLayout][css-tables-3:layout-principles]")
  {
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .w { writing-mode: horizontal-tb; inline-s)html"
      u8R"html(ize: 200px; line-height: 0 } .t { display: inline-table; border: 5px solid; padd)html"
      u8R"html(ing: 10px; baseline-source: auto; border-spacing: 0 } tr { vertical-align: basel)html"
      u8R"html(ine } td { padding: 0 } caption { margin: 10px; block-size: 20px } span { displa)html"
      u8R"html(y: inline-block; width: 10px; height: 10px })html",
      {u8R"html(<div class=w rect="0 0 200 70"><span rect="0 15 10 10"></span><table class=t rec)html"
       u8R"html(t="10 0 40 70"><tr><td><span></span><br><span></span></td></tr><tr><td><span></s)html"
       u8R"html(pan><br><span></span></td></tr></table></div>)html",
       u8R"html(<div class=w rect="0 0 200 150"><span rect="0 55 10 10"></span><table class=t re)html"
       u8R"html(ct="10 0 40 150"><caption rect="20 10 20 20"></caption><tr><td><span></span><br>)html"
       u8R"html(<span></span></td></tr><tr><td><span></span><br><span></span></td></tr><caption )html"
       u8R"html(rect="20 120 20 20" style='caption-side: bottom'></caption></table></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .w { writing-mode: horizontal-tb; inline-s)html"
      u8R"html(ize: 200px; line-height: 0 } .t { display: inline-table; border: 5px solid; padd)html"
      u8R"html(ing: 10px; baseline-source: first; border-spacing: 0 } tr { vertical-align: base)html"
      u8R"html(line } td { padding: 0 } caption { margin: 10px; block-size: 20px } span { displ)html"
      u8R"html(ay: inline-block; width: 10px; height: 10px })html",
      {u8R"html(<div class=w rect="0 0 200 70"><span rect="0 15 10 10"></span><table class=t rec)html"
       u8R"html(t="10 0 40 70"><tr><td><span></span><br><span></span></td></tr><tr><td><span></s)html"
       u8R"html(pan><br><span></span></td></tr></table></div>)html",
       u8R"html(<div class=w rect="0 0 200 150"><span rect="0 55 10 10"></span><table class=t re)html"
       u8R"html(ct="10 0 40 150"><caption rect="20 10 20 20"></caption><tr><td><span></span><br>)html"
       u8R"html(<span></span></td></tr><tr><td><span></span><br><span></span></td></tr><caption )html"
       u8R"html(rect="20 120 20 20" style='caption-side: bottom'></caption></table></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .w { writing-mode: vertical-lr; inline-siz)html"
      u8R"html(e: 200px; line-height: 0 } .t { display: inline-table; border: 5px solid; paddin)html"
      u8R"html(g: 10px; baseline-source: auto; border-spacing: 0 } tr { vertical-align: baselin)html"
      u8R"html(e } td { padding: 0 } caption { margin: 10px; block-size: 20px } span { display:)html"
      u8R"html( inline-block; width: 10px; height: 10px })html",
      {u8R"html(<div class=w rect="0 0 70 200"><span rect="15 0 10 10"></span><table class=t rec)html"
       u8R"html(t="0 10 70 40"><tr><td><span></span><br><span></span></td></tr><tr><td><span></s)html"
       u8R"html(pan><br><span></span></td></tr></table></div>)html",
       u8R"html(<div class=w rect="0 0 150 200"><span rect="55 0 10 10"></span><table class=t re)html"
       u8R"html(ct="0 10 150 40"><caption rect="10 20 20 20"></caption><tr><td><span></span><br>)html"
       u8R"html(<span></span></td></tr><tr><td><span></span><br><span></span></td></tr><caption )html"
       u8R"html(rect="120 20 20 20" style='caption-side: bottom'></caption></table></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .w { writing-mode: vertical-lr; inline-siz)html"
      u8R"html(e: 200px; line-height: 0 } .t { display: inline-table; border: 5px solid; paddin)html"
      u8R"html(g: 10px; baseline-source: first; border-spacing: 0 } tr { vertical-align: baseli)html"
      u8R"html(ne } td { padding: 0 } caption { margin: 10px; block-size: 20px } span { display)html"
      u8R"html(: inline-block; width: 10px; height: 10px })html",
      {u8R"html(<div class=w rect="0 0 70 200"><span rect="15 0 10 10"></span><table class=t rec)html"
       u8R"html(t="0 10 70 40"><tr><td><span></span><br><span></span></td></tr><tr><td><span></s)html"
       u8R"html(pan><br><span></span></td></tr></table></div>)html",
       u8R"html(<div class=w rect="0 0 150 200"><span rect="55 0 10 10"></span><table class=t re)html"
       u8R"html(ct="0 10 150 40"><caption rect="10 20 20 20"></caption><tr><td><span></span><br>)html"
       u8R"html(<span></span></td></tr><tr><td><span></span><br><span></span></td></tr><caption )html"
       u8R"html(rect="120 20 20 20" style='caption-side: bottom'></caption></table></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .w { writing-mode: vertical-rl; inline-siz)html"
      u8R"html(e: 200px; line-height: 0 } .t { display: inline-table; border: 5px solid; paddin)html"
      u8R"html(g: 10px; baseline-source: auto; border-spacing: 0 } tr { vertical-align: baselin)html"
      u8R"html(e } td { padding: 0 } caption { margin: 10px; block-size: 20px } span { display:)html"
      u8R"html( inline-block; width: 10px; height: 10px })html",
      {u8R"html(<div class=w rect="0 0 70 200"><span rect="45 0 10 10"></span><table class=t rec)html"
       u8R"html(t="0 10 70 40"><tr><td><span></span><br><span></span></td></tr><tr><td><span></s)html"
       u8R"html(pan><br><span></span></td></tr></table></div>)html",
       u8R"html(<div class=w rect="0 0 150 200"><span rect="85 0 10 10"></span><table class=t re)html"
       u8R"html(ct="0 10 150 40"><caption rect="120 20 20 20"></caption><tr><td><span></span><br)html"
       u8R"html(><span></span></td></tr><tr><td><span></span><br><span></span></td></tr><caption)html"
       u8R"html( rect="10 20 20 20" style='caption-side: bottom'></caption></table></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .w { writing-mode: vertical-rl; inline-siz)html"
      u8R"html(e: 200px; line-height: 0 } .t { display: inline-table; border: 5px solid; paddin)html"
      u8R"html(g: 10px; baseline-source: first; border-spacing: 0 } tr { vertical-align: baseli)html"
      u8R"html(ne } td { padding: 0 } caption { margin: 10px; block-size: 20px } span { display)html"
      u8R"html(: inline-block; width: 10px; height: 10px })html",
      {u8R"html(<div class=w rect="0 0 70 200"><span rect="45 0 10 10"></span><table class=t rec)html"
       u8R"html(t="0 10 70 40"><tr><td><span></span><br><span></span></td></tr><tr><td><span></s)html"
       u8R"html(pan><br><span></span></td></tr></table></div>)html",
       u8R"html(<div class=w rect="0 0 150 200"><span rect="85 0 10 10"></span><table class=t re)html"
       u8R"html(ct="0 10 150 40"><caption rect="120 20 20 20"></caption><tr><td><span></span><br)html"
       u8R"html(><span></span></td></tr><tr><td><span></span><br><span></span></td></tr><caption)html"
       u8R"html( rect="10 20 20 20" style='caption-side: bottom'></caption></table></div>)html"});
  }

  TEST_CASE(
    "BlockLayout: containment, columns and shares of heights do as much to tables as in the render tree",
    "[Layout][BlockLayout][css-tables-3]")
  {
    const auto *display = GENERATE(u8"table", u8"inline-table");
    // Containment, columns, alignment and keyword sizes, which tables have none or their own of.
    CheckBlockLayoutScenes(
      utf8_string(u8".t { border: 3px solid; padding: 5px; display: ") + display
        + u8" } div { width: 200px }",
      {u8"<div><table class=t style='contain: size'><tr><td>abc</table></div>",
       u8"<div><table class=t style='contain: inline-size'><tr><td>abc</table></div>",
       u8"<div><table class=t style='columns: 2'><tr><td>abc def ghi</table></div>",
       u8"<div><table class=t style='height: 90px; align-content: end'><tr><td>abc</table></div>",
       u8"<div><table class=t style='width: min-content'><tr><td>abc def</table></div>",
       u8"<div><table class=t style='width: max-content'><tr><td>abc def</table></div>",
       u8"<div><table class=t style='width: fit-content'><tr><td>abc def</table></div>",
       u8"<div style='float: left; width: auto'><table class=t style='contain: size; columns: "
       u8"3'><tr><td>abc</table></div>"});
    // As high as a share of what they're in, with and without rows.
    CheckBlockLayoutScenes(
      utf8_string(u8".f { display: flex; width: 200px; height: 80px } .f > div { width: 90px } .t { height: "
                  u8"50%; display: ")
        + display + u8" }",
      {u8"<div class=f><div><table class=t><tr><td>abc</table></div></div>",
       u8"<div class=f><div><table class=t></table></div></div>",
       u8"<div class=f><div style='height: 60px'><table class=t><caption>abc</caption></table></div></div>"});
  }
}
