#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/BoxLayout/BlockLayoutTestUtils.hpp"

namespace krys::web::layout::tests
{
  TEST_CASE("BlockLayout: multi-column containers' flows match the render tree",
            "[Layout][BlockLayout][css-multicol-1]")
  {
    // Blocks balanced into columns, one taller than the rest breaking across them.
    CheckBlockLayoutMatchesRenderTree(
      u8R"html(<!DOCTYPE html><style>body { margin: 8px } .m { width: 200px; columns: 3; column-gap: 12px; padding: 4px; border: 2px solid } .b { height: 20px } .t { height: 70px }</style>)html"
      u8R"html(<div id=m class=m><div id=a class=b></div><div id=b class=b></div><div id=c class=t></div><div id=d class=b></div><div id=e class=b></div></div>)html");
    // Forced breaks, and blocks that don't break, pushed to the next column.
    CheckBlockLayoutMatchesRenderTree(
      u8R"html(<!DOCTYPE html><style>.m { width: 200px; columns: 2 } .b { height: 20px }</style>)html"
      u8R"html(<div id=m class=m><div id=a class=b></div><div id=b style="break-inside: avoid; height: 30px"></div><div id=c class=b style="break-before: column"></div></div>)html"
      u8R"html(<div id=n class=m><div id=d class=b style="break-after: column; margin-bottom: 10px"></div><div id=e class=b></div><div id=f class=b></div><div id=g class=b></div></div>)html");
    // Columns filled to a height, sized by their width, and limited by a maximum height.
    CheckBlockLayoutMatchesRenderTree(
      u8R"html(<!DOCTYPE html><style>.b { height: 30px }</style>)html"
      u8R"html(<div id=m style="width: 300px; height: 60px; columns: 3; column-fill: auto"><div id=a class=b></div><div id=b class=b></div><div id=c class=b></div></div>)html"
      u8R"html(<div id=n style="width: 300px; column-width: 80px; column-gap: normal"><div id=d class=b></div><div id=e class=b></div><div id=f class=b></div></div>)html"
      u8R"html(<div id=o style="width: 300px; columns: 4 100px; max-height: 40px"><div id=g class=b></div><div id=h class=b></div><div id=i class=b></div></div>)html");
    // Unbreakable boxes at the top of the blocks they're in take them along to the next column.
    CheckBlockLayoutMatchesRenderTree(
      u8R"html(<!DOCTYPE html><style>.m { width: 200px; columns: 2 } .b { height: 25px }</style>)html"
      u8R"html(<div id=m class=m><div id=a class=b></div><div id=w><div id=x style="height: 40px; overflow: auto"></div><div id=y class=b></div></div><div id=z class=b></div></div>)html");
  }

  TEST_CASE("BlockLayout: spanners in multi-column containers match the render tree",
            "[Layout][BlockLayout][css-multicol-1:column-span]")
  {
    constexpr auto style =
      u8R"html(<!DOCTYPE html><style>body { font: 14px/20px "Liberation Sans"; orphans: 1; widows: 1 } .m { width: 300px; columns: 3 } )html"
      u8R"html(.b { height: 30px } .s { column-span: all; height: 25px; margin: 10px 0 } p { margin: 6px 0 }</style>)html";
    // Between blocks, its margins kept, and with blocks and text around it.
    CheckBlockLayoutMatchesRenderTree(
      utf8_string(style)
      + u8R"html(<div id=m class=m><div id=a class=b></div><div id=b class=b></div><div id=s class=s></div><div id=c class=b></div><div id=d class=b style="height: 90px"></div></div>)html"
        u8R"html(<div id=n class=m><p id=e>Text before the spanner, long enough to fill some lines in each column.</p><h2 id=t class=s style="height: auto">Spanning heading</h2><p id=f>And text after it, over a few lines in the columns.</p></div>)html");
    // First, last, one after another, and in a block in the flow.
    CheckBlockLayoutMatchesRenderTree(
      utf8_string(style)
      + u8R"html(<div id=m class=m><div id=s class=s></div><div id=a class=b></div><div id=b class=b></div></div>)html"
        u8R"html(<div id=n class=m><div id=c class=b></div><div id=d class=b></div><div id=t class=s></div></div>)html"
        u8R"html(<div id=o class=m><div id=e class=b></div><div id=u class=s></div><div id=v class=s style="margin-top: 20px"></div><div id=f class=b></div></div>)html"
        u8R"html(<div id=p class=m><div id=w style="margin: 9px 0"><div id=g class=b></div><div id=x class=s></div><div id=h class=b></div></div></div>)html");
    // Below floats in the flow, with forced breaks, and filling the height given.
    CheckBlockLayoutMatchesRenderTree(
      utf8_string(style)
      + u8R"html(<div id=m class=m><div id=a class=b style="float: left; width: 40px; height: 72px"></div><div id=b class=b></div><div id=s class=s></div><div id=c class=b></div></div>)html"
        u8R"html(<div id=n class=m><div id=d class=b></div><div id=e class=b style="break-before: column"></div><div id=t class=s></div><div id=f class=b></div></div>)html"
        u8R"html(<div id=o class=m style="height: 200px; column-fill: auto"><div id=g class=b></div><div id=u class=s></div><div id=h class=b style="height: 200px"></div></div>)html"
        u8R"html(<div id=p class=m><div id=i class=b></div><div id=v class=s></div><div id=j class=b style="height: 20px"></div><div id=k class=b style="height: 80px; break-before: column"></div></div>)html");
    // Inside inline boxes, with blocks around it there paginated as blocks.
    CheckBlockLayoutMatchesRenderTree(
      utf8_string(style)
      + u8R"html(<div id=m class=m><span id=a>Text before <div id=b class=b style="height: 32px"></div>more text<div id=s class=s></div>and after it</span></div>)html"
        u8R"html(<div id=n class=m><span id=c>Text <div id=d class=b style="height: 45px"></div><div id=e class=b style="height: 45px"></div>after<div id=f class=b style="height: 45px"></div></span></div>)html"
        u8R"html(<div id=o class=m><span id=g><div id=h class=b style="height: 45px"><div id=i style="height: 20px"></div><div id=j style="height: 20px"></div></div><div id=k class=b style="height: 45px; break-inside: avoid"></div></span>)html"
        u8R"html(<div id=l class=b style="height: 45px"></div></div>)html");
  }

  TEST_CASE("BlockLayout: floats and positioned boxes in columns match the render tree",
            "[Layout][BlockLayout][css-multicol-1]")
  {
    constexpr auto style =
      u8R"html(<!DOCTYPE html><style>body { font: 14px/20px "Liberation Sans" } .m { width: 300px; columns: 3 } )html"
      u8R"html(.b { height: 30px } p { margin: 6px 0 }</style>)html";
    SECTION("abspos")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=m class=m style="position: relative"><div id=a class=b></div><div id=b class=b></div><div id=x style="position: absolute; top: 10px; left: 10px; width: 20px; height: 20px"></div><div id=c class=b></div>)html"
          u8R"html(<div id=r class=b style="position: relative"><div id=y style="position: absolute; top: 5px; left: 5px; width: 10px; height: 10px"></div></div><div id=d class=b></div></div>)html");
    }
  }

  TEST_CASE("BlockLayout: multi-column containers in vertical writing modes match the render tree",
            "[Layout][BlockLayout][css-multicol-1][css-writing-modes-4]")
  {
    constexpr auto style =
      u8R"html(<!DOCTYPE html><style>body { font: 14px/20px "Liberation Sans" } .m { height: 300px; columns: 3 } )html"
      u8R"html(.b { width: 30px } p { margin: 6px 0 }</style>)html";
    SECTION("vertical-rl")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=m class=m style="writing-mode: vertical-rl"><div id=a class=b></div><div id=b class=b></div><div id=c class=b></div><div id=d class=b style="width: 48px"></div></div>)html");
    }
    SECTION("vertical-lr")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=m class=m style="writing-mode: vertical-lr"><div id=a class=b></div><div id=b class=b></div><div id=c class=b></div><div id=d class=b style="width: 48px"></div></div>)html");
    }
    SECTION("text")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=m class=m style="writing-mode: vertical-rl"><p id=p>Text in vertical columns, long enough to break into a few of them.</p></div>)html"
          u8R"html(<div id=n class=m style="writing-mode: vertical-lr"><p id=q>Text in vertical columns, long enough to break into a few of them.</p></div>)html");
    }
    SECTION("spanners")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=m class=m style="writing-mode: vertical-rl"><div id=a class=b></div><div id=b class=b></div><div id=s style="column-span: all; width: 20px; margin: 0 6px"></div><div id=c class=b></div><p id=p>Text after the spanner.</p></div>)html");
    }
  }

  TEST_CASE("BlockLayout: multi-column containers' sizes and overflow match the render tree",
            "[Layout][BlockLayout][css-multicol-1]")
  {
    // Shrinking to fit, their columns' content widths make theirs; scrolling, their auto scrollbars lay
    // them out afresh; right to left, their flow starts at the right; and margins at column boundaries are
    // truncated (#c).
    constexpr auto style =
      u8R"html(<!DOCTYPE html><style>body { font: 14px/20px "Liberation Sans"; orphans: 1; widows: 1 } .b { height: 30px } p { margin: 6px 0 }</style>)html";
    SECTION("shrink to fit")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=m style="float: left; columns: 3; column-gap: 10px"><p id=p style="margin: 0">Some words to size by</p><div id=a style="width: 50px" class=b></div></div>)html"
          u8R"html(<div id=n style="display: inline-block; columns: 80px 2"><p id=q style="margin: 0">Some words to size by</p></div>)html"
          u8R"html(<div id=o style="position: absolute; top: 200px; columns: 2"><p id=r>Words</p><div id=c style="width: 120px" class=b></div></div>)html");
    }
    SECTION("overflow")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=m style="width: 300px; columns: 3; height: 50px; overflow: auto; column-fill: auto"><div id=a class=b></div><div id=b class=b></div><div id=c class=b></div><div id=d class=b></div><div id=e class=b></div><div id=f class=b></div><div id=g class=b></div></div>)html"
          u8R"html(<div id=n style="width: 300px; columns: 2; overflow: hidden; max-height: 40px"><div id=h class=b></div><div id=i class=b></div><div id=j class=b></div><div id=k class=b></div></div>)html"
          u8R"html(<div id=o style="width: 300px; columns: 2; direction: rtl"><div id=l class=b></div><div id=q class=b style="width: 50px"></div><div id=r class=b></div></div>)html");
    }
  }

  TEST_CASE("BlockLayout: floats and size containment in columns match the render tree",
            "[Layout][BlockLayout][css-multicol-1][css-contain-2]")
  {
    // Floats across column boundaries and first in the flow; a box with size containment pushed past a
    // boundary, which then makes the columns taller to fit it where it was.
    constexpr auto style =
      u8R"html(<!DOCTYPE html><style>body { font: 14px/20px "Liberation Sans" } .m { width: 300px; columns: 3 } .b { height: 30px } p { margin: 6px 0 }</style>)html";
    SECTION("floats")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=m class=m><div id=a class=b></div><div id=f style="float: left; width: 30px; height: 45px"></div><p id=p>Text beside the float, over a few lines of it to wrap.</p><div id=g style="float: right; width: 30px; height: 25px"></div><div id=b class=b></div></div>)html");
    }
    SECTION("first child float")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=m class=m><div id=f style="float: left; width: 30px; height: 81px"></div><div id=a class=b></div><div id=b class=b></div></div>)html");
    }
  }

  TEST_CASE("BlockLayout: column sets and spanners in particular cases match the render tree",
            "[Layout][BlockLayout][css-multicol-1]")
  {
    // Blocks holding spanners laid out again, margins at placeholders and through empty spanners, spanners
    // overflowing, blocks paginated inside inline boxes, size containment over overflow and twice, lines
    // taller than a vertical column, content widths of columns, and widows.
    constexpr auto style =
      u8R"html(<!DOCTYPE html><style>body { font: 14px/20px "Liberation Sans" } .m { width: 300px; columns: 3 } )html"
      u8R"html(.b { height: 30px } .s { column-span: all; height: 25px; margin: 10px 0 } p { margin: 6px 0 }</style>)html";
    SECTION("relayout")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=m class=m><div id=a class=b></div><div id=w><p id=p style="margin: 20px 0 0">Text that wraps over several lines in the first column set, before the spanner in its block.</p><div id=s class=s></div></div><div id=c class=b></div></div>)html");
    }
    SECTION("empty spanner")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=m class=m><div id=a class=b></div><div id=s style="column-span: all; margin: 10px 0 20px"></div><div id=c class=b></div></div>)html");
    }
    SECTION("overflowing spanner")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=m class=m style="overflow: auto; height: 120px"><div id=a class=b></div><div id=s class=s style="width: 400px"></div><div id=c class=b></div></div>)html");
    }
    SECTION("inline margins")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=m class=m style="height: 50px; column-fill: auto"><span id=g>Text<br>more<div id=h class=b style="margin-top: 15px"></div>after</span></div>)html");
    }
    SECTION("contained twice")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=m class=m><div id=a class=b style="height: 20px"></div><div id=c style="contain: size; height: 45px"></div><div id=b class=b style="height: 25px"></div><div id=d style="contain: size; height: 35px"></div><div id=e class=b></div></div>)html");
    }
    SECTION("contained text")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=m class=m style="height: 60px"><p id=p>Text over a good few lines in the columns, more than fit in them all.</p><div id=c style="contain: size; height: 50px"></div><p id=q>More text after the contained box, over lines.</p></div>)html");
    }
    SECTION("min-content width")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=m style="width: min-content; column-width: 50px">Supercalifragilistic</div><div id=n style="width: min-content; columns: 2; column-gap: 7px">Supercalifragilistic</div><div id=o style="width: max-content; column-width: 200px">Short</div>)html");
    }
    SECTION("pushed in an inline box")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=m class=m><div id=a class=b style="height: 20px"></div><div id=w><span id=g><div id=h style="height: 40px; break-inside: avoid"></div></span></div><div id=c class=b></div></div>)html");
    }
    SECTION("contained shortages")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=m class=m><div id=a class=b style="height: 25px"></div><div id=c style="contain: size; height: 40px"></div><div id=b class=b style="height: 15px"></div><div id=d style="contain: size; height: 40px"></div><div id=e class=b style="height: 35px"></div><div id=f style="contain: size; height: 40px"></div></div>)html");
    }
    SECTION("widows")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=m class=m style="height: 60px; column-fill: auto; widows: 2"><span id=g>one<br>two<br><div id=h style="height: 15px"></div>three<br>four</span></div>)html");
    }
  }

  TEST_CASE("BlockLayout: lines in multi-column containers' flows match the render tree",
            "[Layout][BlockLayout][css-multicol-1][css-break-3]")
  {
    // Text balanced into columns, its lines pushed past their boundaries.
    CheckBlockLayoutMatchesRenderTree(
      u8R"html(<!DOCTYPE html><style>body { font: 14px/20px "Liberation Sans" } .m { width: 300px; columns: 3 }</style>)html"
      u8R"html(<div id=m class=m><p id=a>Text across columns, as many lines as it takes to fill three of them with words.</p><p id=b>And a second paragraph after it.</p></div>)html");
    // Text right in the container, and in blocks with borders.
    CheckBlockLayoutMatchesRenderTree(
      u8R"html(<!DOCTYPE html><style>body { font: 14px/20px "Liberation Sans" } .m { width: 300px; columns: 2; column-gap: 20px }</style>)html"
      u8R"html(<div id=m class=m>Text right in the container, over enough lines to split into columns.</div>)html"
      u8R"html(<div id=n class=m><div id=a style="border: 3px solid; padding: 2px">Text in a bordered block, over enough lines to split into columns.</div></div>)html");
  }

  TEST_CASE("BlockLayout: boxes that clear floats in columns, and lines ending in a `br` that does",
            "[Layout][BlockLayout][css-break-3:breaking-rules]")
  {
    CheckBlockLayoutRects(
      u8R"html(.m { width: 100px })html",
      {u8R"html(<div class=m rect="0 0 100 70"><div rect="0 0 50 50" style='float:left;width:50p)html"
       u8R"html(x;height:50px'></div><div rect="0 0 100 50"><br clear=all></div><div rect="0 50 )html"
       u8R"html(100 20" style='height:20px'></div></div>)html",
       u8R"html(<div class=m rect="0 0 100 70"><div rect="0 0 50 50" style='float:left;width:50p)html"
       u8R"html(x;height:50px'></div><div rect="0 0 100 50">x<br clear=all></div><div rect="0 50)html"
       u8R"html( 100 20" style='height:20px'></div></div>)html",
       u8R"html(<div class=m rect="0 0 100 80"><div rect="0 0 50 50" style='float:left;width:50p)html"
       u8R"html(x;height:50px'></div><div rect="0 0 100 60">x<br clear=all>y</div><div rect="0 6)html"
       u8R"html(0 100 20" style='height:20px'></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.m { width: 100px; columns: 2; height: 100px; column-fill: auto; column-gap: 0 })html",
      {u8R"html(<div class=m rect="0 0 100 100"><div style='float:left;width:50%;height:150px'><)html"
       u8R"html(/div><div>x<br clear=all></div><div rect="50 50 50 20" style='height:20px'></div)html"
       u8R"html(></div>)html",
       u8R"html(<div class=m rect="0 0 100 100"><div rect="0 0 25 50" style='float:left;width:50)html"
       u8R"html(%;height:50px'></div><div rect="0 0 50 50">x<br clear=all></div><div rect="0 50 )html"
       u8R"html(50 20" style='height:20px'></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.m { width: 100px; columns: 2; column-gap: 0 })html",
      {u8R"html(<div class=m rect="0 0 100 87.5"><div style='float:left;width:50%;height:150px'>)html"
       u8R"html(</div><div style='border-bottom: 5px solid'>x<br clear=all></div><div rect="50 6)html"
       u8R"html(7.5 50 20" style='height:20px'></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.m { columns: 4; width: 100px; height: 100px; column-gap: 0; column-fill: auto })html",
      {u8R"html(<div class=m rect="0 0 100 100"><div style='float:left;width:50%;height:350px'><)html"
       u8R"html(/div><div><br rect="12.5 0 0 10" clear=all></div><div rect="75 50 25 50" style=')html"
       u8R"html(height:50px'></div></div>)html",
       u8R"html(<div class=m rect="0 0 100 100"><div style='float:left;width:50%;height:350px'><)html"
       u8R"html(/div><div rect="75 50 25 0" style='clear:both'></div><div rect="75 50 25 50" sty)html"
       u8R"html(le='height:50px'></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.m { columns: 2; width: 100px; height: 100px; column-gap: 0; column-fill: auto })html",
      {u8R"html(<div class=m rect="0 0 100 100"><div rect="0 0 50 20" style='height:20px'></div>)html"
       u8R"html(<div><div style='float:left;width:10px;height:180px'></div><div rect="50 100 50 )html"
       u8R"html(0" style='clear:both'></div></div></div>)html",
       u8R"html(<div class=m rect="0 0 100 100"><div rect="0 0 50 20" style='height:20px'></div>)html"
       u8R"html(<div><div style='float:left;width:10px;height:180px'></div><div rect="100 0 50 1)html"
       u8R"html(0" style='clear:both;height:10px'></div></div></div>)html",
       u8R"html(<div class=m rect="0 0 100 100"><div rect="0 0 50 20" style='height:20px'></div>)html"
       u8R"html(<div><div style='float:left;width:10px;height:100px'></div><div rect="50 20 50 0)html"
       u8R"html(" style='clear:both'></div></div><div rect="50 20 50 30" style='height:30px'></d)html"
       u8R"html(iv></div>)html"});
  }

  TEST_CASE("BlockLayout: margins of flex and grid items at the ends of columns",
            "[Layout][BlockLayout][css-break-3:break-margins]")
  {
    CheckBlockLayoutRects(
      u8R"html(.m { columns: 5; width: 100px; height: 100px; column-gap: 0; column-fill: auto })html"
      u8R"html( .f { display: flex; position: relative } .f > div { width: 10px })html",
      {u8R"html(<div class=m rect="0 0 100 100"><div rect="0 0 20 50" style='height:50px;width:2)html"
       u8R"html(0px'></div><div class=f style='flex-flow:column nowrap;'><div rect="20 0 10 100")html"
       u8R"html( style='height:100px;margin-top:50px'></div><div style='height:150px;margin-top:)html"
       u8R"html(150px'></div><div style='height:100px;margin-top:50px'></div><div style='height:)html"
       u8R"html(150px;margin-top:150px'></div></div></div>)html",
       u8R"html(<div class=m rect="0 0 100 100"><div rect="0 0 20 50" style='height:50px;width:2)html"
       u8R"html(0px'></div><div class=f style='flex-flow:column nowrap;height: 500px'><div rect=)html"
       u8R"html("20 0 10 20" style='height:100px;margin-top:50px'></div><div rect="40 70 10 30" )html"
       u8R"html(style='height:150px;margin-top:150px'></div><div rect="60 50 10 20" style='heigh)html"
       u8R"html(t:100px;margin-top:50px'></div><div rect="100 20 10 30" style='height:150px;marg)html"
       u8R"html(in-top:150px'></div></div></div>)html",
       u8R"html(<div class=m rect="0 0 100 100"><div rect="0 0 20 50" style='height:50px;width:2)html"
       u8R"html(0px'></div><div class=f style='flex-flow:column wrap;'><div rect="20 0 10 100" s)html"
       u8R"html(tyle='height:100px;margin-top:50px'></div><div style='height:150px;margin-top:15)html"
       u8R"html(0px'></div><div style='height:100px;margin-top:50px'></div><div style='height:15)html"
       u8R"html(0px;margin-top:150px'></div></div></div>)html",
       u8R"html(<div class=m rect="0 0 100 100"><div rect="0 0 20 50" style='height:50px;width:2)html"
       u8R"html(0px'></div><div class=f style='flex-flow:column wrap;height: 500px'><div rect="2)html"
       u8R"html(0 0 10 100" style='height:100px;margin-top:50px'></div><div style='height:150px;)html"
       u8R"html(margin-top:150px'></div><div rect="30 0 10 100" style='height:100px;margin-top:5)html"
       u8R"html(0px'></div><div style='height:150px;margin-top:150px'></div></div></div>)html",
       u8R"html(<div class=m rect="0 0 100 100"><div class=f style='flex-wrap:wrap'><div style=')html"
       u8R"html(margin-top:50px;height:100px'></div><div rect="30 0 10 50" style='margin-top:100)html"
       u8R"html(px;height:50px'></div><div style='margin-top:100px;height:250px'></div><div styl)html"
       u8R"html(e='margin-top:50px;height:300px'></div></div></div>)html",
       u8R"html(<div class=m rect="0 0 100 100"><div class=f><div style='margin-top:250px;height)html"
       u8R"html(:250px'></div><div rect="30 0 10 100" style='margin-top:100px;height:100px'></di)html"
       u8R"html(v></div></div>)html",
       u8R"html(<div class=m rect="0 0 100 100"><div rect="0 0 20 40" style='height:40px'></div>)html"
       u8R"html(<div class=f style='flex-flow:row'><div style='margin-top:30px;height:70px'></di)html"
       u8R"html(v><div style='margin-top:20px;height:90px;margin-bottom:30px'></div></div><div r)html"
       u8R"html(ect="20 80 20 10" style='height:10px'></div></div>)html",
       u8R"html(<div class=m rect="0 0 100 100"><div rect="0 0 20 40" style='height:40px'></div>)html"
       u8R"html(<div class=f style='flex-flow:column'><div style='margin-top:30px;height:70px'><)html"
       u8R"html(/div><div style='margin-top:20px;height:90px;margin-bottom:30px'></div></div><di)html"
       u8R"html(v rect="40 80 20 10" style='height:10px'></div></div>)html",
       u8R"html(<div class=m rect="0 0 100 100"><div rect="0 0 20 40" style='height:40px'></div>)html"
       u8R"html(<div class=f style='flex-flow:row'><div rect="20 20 10 70" style='margin-top:80p)html"
       u8R"html(x;height:70px'></div><div style='margin-top:20px;height:90px;margin-bottom:30px')html"
       u8R"html(></div></div><div rect="20 90 20 10" style='height:10px'></div></div>)html",
       u8R"html(<div class=m rect="0 0 100 100"><div rect="0 0 20 40" style='height:40px'></div>)html"
       u8R"html(<div class=f style='flex-flow:row'><div style='margin-top:120px;height:70px'></d)html"
       u8R"html(iv><div style='margin-top:20px;height:90px;margin-bottom:30px'></div></div><div )html"
       u8R"html(rect="40 30 20 10" style='height:10px'></div></div>)html",
       u8R"html(<div class=m rect="0 0 100 100"><div rect="0 0 20 40" style='height:40px'></div>)html"
       u8R"html(<div class=f style='flex-flow:column'><div style='margin-top:120px;height:70px'>)html"
       u8R"html(</div><div style='margin-top:20px;height:90px;margin-bottom:30px'></div></div><d)html"
       u8R"html(iv rect="60 70 20 10" style='height:10px'></div></div>)html",
       u8R"html(<div class=m rect="0 0 100 100"><div rect="0 0 20 40" style='height:40px'></div>)html"
       u8R"html(<div class=f style='flex-flow:row'><div style='margin-top:250px;height:70px'></d)html"
       u8R"html(iv><div style='margin-top:20px;height:90px;margin-bottom:30px'></div></div><div )html"
       u8R"html(rect="60 60 20 10" style='height:10px'></div></div>)html",
       u8R"html(<div class=m rect="0 0 100 100"><div rect="0 0 20 40" style='height:40px'></div>)html"
       u8R"html(<div class=f style='flex-flow:column'><div style='margin-top:250px;height:70px'>)html"
       u8R"html(</div><div style='margin-top:20px;height:90px;margin-bottom:30px'></div></div><d)html"
       u8R"html(iv rect="100 0 20 10" style='height:10px'></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.m { columns: 5; width: 100px; height: 100px; column-gap: 0; column-fill: auto })html"
      u8R"html( .f { display: flex; flex-direction: column; row-gap: 50px } .f > div { width: 1)html"
      u8R"html(0px } .a { height: 70px;  } .b { height: 40px;  } .z { height: 5px })html",
      {u8R"html(<div class=m rect="0 0 100 100"><div class=f><div class=a rect="0 0 10 70"></div)html"
       u8R"html(><div class=b rect="20 0 10 40"></div></div><div class=z rect="20 40 20 5"></div)html"
       u8R"html(></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.m { columns: 5; width: 100px; height: 100px; column-gap: 0; column-fill: auto })html"
      u8R"html( .f { display: flex; flex-direction: column; row-gap: 20px } .f > div { width: 1)html"
      u8R"html(0px } .a { height: 70px;  } .b { height: 40px; margin-top: 30px } .z { height: 5)html"
      u8R"html(px })html",
      {u8R"html(<div class=m rect="0 0 100 100"><div class=f><div class=a rect="0 0 10 70"></div)html"
       u8R"html(><div class=b rect="20 20 10 40"></div></div><div class=z rect="20 60 20 5"></di)html"
       u8R"html(v></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.m { columns: 5; width: 100px; height: 100px; column-gap: 0; column-fill: auto })html"
      u8R"html( .f { display: flex; flex-direction: column; row-gap: 20px } .f > div { width: 1)html"
      u8R"html(0px } .a { height: 70px; margin-bottom: 30px } .b { height: 40px;  } .z { height)html"
      u8R"html(: 5px })html",
      {u8R"html(<div class=m rect="0 0 100 100"><div class=f><div class=a rect="0 0 10 70"></div)html"
       u8R"html(><div class=b rect="20 0 10 40"></div></div><div class=z rect="20 40 20 5"></div)html"
       u8R"html(></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.m { columns: 5; width: 100px; height: 100px; column-gap: 0; column-fill: auto })html"
      u8R"html( .f { display: flex; flex-direction: column; row-gap: 40px } .f > div { width: 1)html"
      u8R"html(0px } .a { height: 70px;  } .b { height: 40px; margin-top: 5px } .z { height: 5p)html"
      u8R"html(x })html",
      {u8R"html(<div class=m rect="0 0 100 100"><div class=f><div class=a rect="0 0 10 70"></div)html"
       u8R"html(><div class=b rect="20 5 10 40"></div></div><div class=z rect="20 45 20 5"></div)html"
       u8R"html(></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.m { columns: 5; width: 100px; height: 100px; column-gap: 0; column-fill: auto })html"
      u8R"html( .f { display: flex; flex-direction: column; row-gap: 40px } .f > div { width: 1)html"
      u8R"html(0px } .a { height: 70px; margin-bottom: 5px } .b { height: 40px;  } .z { height:)html"
      u8R"html( 5px })html",
      {u8R"html(<div class=m rect="0 0 100 100"><div class=f><div class=a rect="0 0 10 70"></div)html"
       u8R"html(><div class=b rect="20 0 10 40"></div></div><div class=z rect="20 40 20 5"></div)html"
       u8R"html(></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.m { columns: 5; width: 100px; height: 100px; column-gap: 0; column-fill: auto })html"
      u8R"html( .f { display: flex; flex-direction: column; row-gap: 30px } .f > div { width: 1)html"
      u8R"html(0px } .a { height: 70px;  } .b { height: 40px;  } .z { height: 5px })html",
      {u8R"html(<div class=m rect="0 0 100 100"><div class=f><div class=a rect="0 0 10 70"></div)html"
       u8R"html(><div class=b rect="20 0 10 40"></div></div><div class=z rect="20 40 20 5"></div)html"
       u8R"html(></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.m { columns: 5; width: 100px; height: 100px; column-gap: 0; column-fill: auto })html"
      u8R"html( .f { display: flex; flex-direction: column; row-gap: 130px } .f > div { width: )html"
      u8R"html(10px } .a { height: 70px;  } .b { height: 40px;  } .z { height: 5px })html",
      {u8R"html(<div class=m rect="0 0 100 100"><div class=f><div class=a rect="0 0 10 70"></div)html"
       u8R"html(><div class=b rect="20 0 10 40"></div></div><div class=z rect="20 40 20 5"></div)html"
       u8R"html(></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.m { columns: 5; width: 100px; height: 100px; column-gap: 0; column-fill: auto })html"
      u8R"html( .f { display: flex; flex-direction: column;  } .f > div { width: 10px } .a { he)html"
      u8R"html(ight: 70px;  } .b { height: 40px; margin-top: 130px } .z { height: 5px })html",
      {u8R"html(<div class=m rect="0 0 100 100"><div class=f><div class=a rect="0 0 10 70"></div)html"
       u8R"html(><div class=b rect="40 0 10 40"></div></div><div class=z rect="40 40 20 5"></div)html"
       u8R"html(></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.m { columns: 5; width: 100px; height: 100px; column-gap: 0; column-fill: auto })html"
      u8R"html( .f { display: flex; flex-direction: column;  } .f > div { width: 10px } .a { he)html"
      u8R"html(ight: 70px;  } .b { height: 40px; margin-top: 50px } .z { height: 5px })html",
      {u8R"html(<div class=m rect="0 0 100 100"><div class=f><div class=a rect="0 0 10 70"></div)html"
       u8R"html(><div class=b rect="20 20 10 40"></div></div><div class=z rect="20 60 20 5"></di)html"
       u8R"html(v></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.m { columns: 5; width: 100px; height: 100px; column-gap: 0; column-fill: auto })html"
      u8R"html( .f { display: flex; flex-direction: column;  } .f > div { width: 10px } .a { he)html"
      u8R"html(ight: 70px;  } .b { height: 40px; margin-bottom: 30px } .z { height: 5px })html",
      {u8R"html(<div class=m rect="0 0 100 100"><div class=f><div class=a rect="0 0 10 70"></div)html"
       u8R"html(><div class=b></div></div><div class=z rect="20 40 20 5"></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.m { columns: 5; width: 100px; height: 100px; column-gap: 0; column-fill: auto })html"
      u8R"html( .f { display: flex; flex-direction: column;  } .f > div { width: 10px } .a { he)html"
      u8R"html(ight: 70px; height: 100px } .b { height: 40px; margin-top: 10px } .z { height: 5)html"
      u8R"html(px })html",
      {u8R"html(<div class=m rect="0 0 100 100"><div class=f><div class=a rect="0 0 10 100"></di)html"
       u8R"html(v><div class=b rect="20 10 10 40"></div></div><div class=z rect="20 50 20 5"></d)html"
       u8R"html(iv></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.m { columns: 5; width: 100px; height: 100px; column-gap: 0; column-fill: auto })html"
      u8R"html( .f { display: flex; flex-direction: column; row-gap: 10px } .f > div { width: 1)html"
      u8R"html(0px } .a { height: 70px; height: 100px } .b { height: 40px;  } .z { height: 5px )html"
      u8R"html(})html",
      {u8R"html(<div class=m rect="0 0 100 100"><div class=f><div class=a rect="0 0 10 100"></di)html"
       u8R"html(v><div class=b rect="20 0 10 40"></div></div><div class=z rect="20 40 20 5"></di)html"
       u8R"html(v></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.m { columns: 5; width: 100px; height: 100px; column-gap: 0; column-fill: auto })html"
      u8R"html( .f { display: flex; flex-direction: column;  } .f > div { width: 10px } .a { he)html"
      u8R"html(ight: 70px;  } .b { height: 40px; margin-top: 50px; break-inside: avoid } .z { h)html"
      u8R"html(eight: 5px })html",
      {u8R"html(<div class=m rect="0 0 100 100"><div class=f><div class=a rect="0 0 10 70"></div)html"
       u8R"html(><div class=b rect="20 20 10 40"></div></div><div class=z rect="20 60 20 5"></di)html"
       u8R"html(v></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.m { columns: 5; width: 100px; height: 100px; column-gap: 0; column-fill: auto })html"
      u8R"html( .f { display: flex; flex-direction: column; row-gap: 10px } .f > div { width: 1)html"
      u8R"html(0px } .a { height: 70px; margin-top: 60px } .b { height: 40px; margin-top: 50px;)html"
      u8R"html( margin-bottom: 20px } .z { height: 5px })html",
      {u8R"html(<div class=m rect="0 0 100 100"><div class=f><div class=a></div><div class=b></d)html"
       u8R"html(iv></div><div class=z rect="40 50 20 5"></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.m { columns: 5; width: 100px; height: 100px; column-gap: 0; column-fill: auto })html"
      u8R"html( .f { display: flex; flex-direction: column; height: 300px; justify-content: spa)html"
      u8R"html(ce-between; align-content: space-between } .f > div { width: 10px } .a { height:)html"
      u8R"html( 70px;  } .b { height: 40px;  } .z { height: 5px })html",
      {u8R"html(<div class=m rect="0 0 100 100"><div class=f><div class=a rect="0 0 10 70"></div)html"
       u8R"html(><div class=b rect="20 0 10 40"></div></div><div class=z rect="60 0 20 5"></div>)html"
       u8R"html(</div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.m { columns: 5; width: 100px; height: 100px; column-gap: 0; column-fill: auto })html"
      u8R"html( .f { display: flex; flex-direction: column; height: 160px; justify-content: spa)html"
      u8R"html(ce-between; align-content: space-between } .f > div { width: 10px } .a { height:)html"
      u8R"html( 70px;  } .b { height: 40px;  } .z { height: 5px })html",
      {u8R"html(<div class=m rect="0 0 100 100"><div class=f><div class=a rect="0 0 10 70"></div)html"
       u8R"html(><div class=b rect="20 0 10 40"></div></div><div class=z rect="20 60 20 5"></div)html"
       u8R"html(></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.m { columns: 5; width: 100px; height: 100px; column-gap: 0; column-fill: auto })html"
      u8R"html( .f { display: flex; flex-direction: column; height: 300px; justify-content: end)html"
      u8R"html(; align-content: end } .f > div { width: 10px } .a { height: 70px;  } .b { heigh)html"
      u8R"html(t: 40px;  } .z { height: 5px })html",
      {u8R"html(<div class=m rect="0 0 100 100"><div class=f><div class=a></div><div class=b rec)html"
       u8R"html(t="40 60 10 40"></div></div><div class=z rect="60 0 20 5"></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.m { columns: 5; width: 100px; height: 100px; column-gap: 0; column-fill: auto })html"
      u8R"html( .f { display: grid; row-gap: 50px } .f > div { width: 10px } .a { height: 70px;)html"
      u8R"html(  } .b { height: 40px;  } .z { height: 5px })html",
      {u8R"html(<div class=m rect="0 0 100 100"><div class=f><div class=a rect="0 0 10 70"></div)html"
       u8R"html(><div class=b rect="20 0 10 40"></div></div><div class=z rect="20 40 20 5"></div)html"
       u8R"html(></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.m { columns: 5; width: 100px; height: 100px; column-gap: 0; column-fill: auto })html"
      u8R"html( .f { display: grid; row-gap: 20px } .f > div { width: 10px } .a { height: 70px;)html"
      u8R"html(  } .b { height: 40px; margin-top: 30px } .z { height: 5px })html",
      {u8R"html(<div class=m rect="0 0 100 100"><div class=f><div class=a rect="0 0 10 70"></div)html"
       u8R"html(><div class=b rect="20 30 10 40"></div></div><div class=z rect="20 70 20 5"></di)html"
       u8R"html(v></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.m { columns: 5; width: 100px; height: 100px; column-gap: 0; column-fill: auto })html"
      u8R"html( .f { display: grid; row-gap: 20px } .f > div { width: 10px } .a { height: 70px;)html"
      u8R"html( margin-bottom: 30px } .b { height: 40px;  } .z { height: 5px })html",
      {u8R"html(<div class=m rect="0 0 100 100"><div class=f><div class=a rect="0 0 10 70"></div)html"
       u8R"html(><div class=b rect="20 0 10 40"></div></div><div class=z rect="20 40 20 5"></div)html"
       u8R"html(></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.m { columns: 5; width: 100px; height: 100px; column-gap: 0; column-fill: auto })html"
      u8R"html( .f { display: grid; row-gap: 40px } .f > div { width: 10px } .a { height: 70px;)html"
      u8R"html(  } .b { height: 40px; margin-top: 5px } .z { height: 5px })html",
      {u8R"html(<div class=m rect="0 0 100 100"><div class=f><div class=a rect="0 0 10 70"></div)html"
       u8R"html(><div class=b rect="20 5 10 40"></div></div><div class=z rect="20 45 20 5"></div)html"
       u8R"html(></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.m { columns: 5; width: 100px; height: 100px; column-gap: 0; column-fill: auto })html"
      u8R"html( .f { display: grid; row-gap: 40px } .f > div { width: 10px } .a { height: 70px;)html"
      u8R"html( margin-bottom: 5px } .b { height: 40px;  } .z { height: 5px })html",
      {u8R"html(<div class=m rect="0 0 100 100"><div class=f><div class=a rect="0 0 10 70"></div)html"
       u8R"html(><div class=b rect="20 0 10 40"></div></div><div class=z rect="20 40 20 5"></div)html"
       u8R"html(></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.m { columns: 5; width: 100px; height: 100px; column-gap: 0; column-fill: auto })html"
      u8R"html( .f { display: grid; row-gap: 30px } .f > div { width: 10px } .a { height: 70px;)html"
      u8R"html(  } .b { height: 40px;  } .z { height: 5px })html",
      {u8R"html(<div class=m rect="0 0 100 100"><div class=f><div class=a rect="0 0 10 70"></div)html"
       u8R"html(><div class=b rect="20 0 10 40"></div></div><div class=z rect="20 40 20 5"></div)html"
       u8R"html(></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.m { columns: 5; width: 100px; height: 100px; column-gap: 0; column-fill: auto })html"
      u8R"html( .f { display: grid; row-gap: 130px } .f > div { width: 10px } .a { height: 70px)html"
      u8R"html(;  } .b { height: 40px;  } .z { height: 5px })html",
      {u8R"html(<div class=m rect="0 0 100 100"><div class=f><div class=a rect="0 0 10 70"></div)html"
       u8R"html(><div class=b rect="20 0 10 40"></div></div><div class=z rect="20 40 20 5"></div)html"
       u8R"html(></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.m { columns: 5; width: 100px; height: 100px; column-gap: 0; column-fill: auto })html"
      u8R"html( .f { display: grid;  } .f > div { width: 10px } .a { height: 70px; margin-botto)html"
      u8R"html(m: 130px } .b { height: 40px;  } .z { height: 5px })html",
      {u8R"html(<div class=m rect="0 0 100 100"><div class=f><div class=a rect="0 0 10 70"></div)html"
       u8R"html(><div class=b rect="40 0 10 40"></div></div><div class=z rect="40 40 20 5"></div)html"
       u8R"html(></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.m { columns: 5; width: 100px; height: 100px; column-gap: 0; column-fill: auto })html"
      u8R"html( .f { display: grid;  } .f > div { width: 10px } .a { height: 70px; margin-botto)html"
      u8R"html(m: 50px } .b { height: 40px;  } .z { height: 5px })html",
      {u8R"html(<div class=m rect="0 0 100 100"><div class=f><div class=a rect="0 0 10 70"></div)html"
       u8R"html(><div class=b rect="20 20 10 40"></div></div><div class=z rect="20 60 20 5"></di)html"
       u8R"html(v></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.m { columns: 5; width: 100px; height: 100px; column-gap: 0; column-fill: auto })html"
      u8R"html( .f { display: grid;  } .f > div { width: 10px } .a { height: 70px;  } .b { heig)html"
      u8R"html(ht: 40px; margin-top: 50px } .z { height: 5px })html",
      {u8R"html(<div class=m rect="0 0 100 100"><div class=f><div class=a rect="0 0 10 70"></div)html"
       u8R"html(><div class=b rect="20 50 10 40"></div></div><div class=z rect="20 90 20 5"></di)html"
       u8R"html(v></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.m { columns: 5; width: 100px; height: 100px; column-gap: 0; column-fill: auto })html"
      u8R"html( .f { display: grid;  } .f > div { width: 10px } .a { height: 70px;  } .b { heig)html"
      u8R"html(ht: 40px; margin-bottom: 200px } .z { height: 5px })html",
      {u8R"html(<div class=m rect="0 0 100 100"><div class=f><div class=a rect="0 0 10 70"></div)html"
       u8R"html(><div class=b></div></div><div class=z rect="60 10 20 5"></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.m { columns: 5; width: 100px; height: 100px; column-gap: 0; column-fill: auto })html"
      u8R"html( .f { display: grid;  } .f > div { width: 10px } .a { height: 70px;  } .b { heig)html"
      u8R"html(ht: 40px; margin-bottom: 30px } .z { height: 5px })html",
      {u8R"html(<div class=m rect="0 0 100 100"><div class=f><div class=a rect="0 0 10 70"></div)html"
       u8R"html(><div class=b></div></div><div class=z rect="20 40 20 5"></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.m { columns: 5; width: 100px; height: 100px; column-gap: 0; column-fill: auto })html"
      u8R"html( .f { display: grid;  } .f > div { width: 10px } .a { height: 70px; height: 100p)html"
      u8R"html(x } .b { height: 40px; margin-top: 10px } .z { height: 5px })html",
      {u8R"html(<div class=m rect="0 0 100 100"><div class=f><div class=a rect="0 0 10 100"></di)html"
       u8R"html(v><div class=b rect="20 10 10 40"></div></div><div class=z rect="20 50 20 5"></d)html"
       u8R"html(iv></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.m { columns: 5; width: 100px; height: 100px; column-gap: 0; column-fill: auto })html"
      u8R"html( .f { display: grid; row-gap: 10px } .f > div { width: 10px } .a { height: 70px;)html"
      u8R"html( height: 100px } .b { height: 40px;  } .z { height: 5px })html",
      {u8R"html(<div class=m rect="0 0 100 100"><div class=f><div class=a rect="0 0 10 100"></di)html"
       u8R"html(v><div class=b rect="20 0 10 40"></div></div><div class=z rect="20 40 20 5"></di)html"
       u8R"html(v></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.m { columns: 5; width: 100px; height: 100px; column-gap: 0; column-fill: auto })html"
      u8R"html( .f { display: grid;  } .f > div { width: 10px } .a { height: 70px;  } .b { heig)html"
      u8R"html(ht: 40px; margin-top: 50px; break-inside: avoid } .z { height: 5px })html",
      {u8R"html(<div class=m rect="0 0 100 100"><div class=f><div class=a rect="0 0 10 70"></div)html"
       u8R"html(><div class=b rect="20 50 10 40"></div></div><div class=z rect="20 90 20 5"></di)html"
       u8R"html(v></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.m { columns: 5; width: 100px; height: 100px; column-gap: 0; column-fill: auto })html"
      u8R"html( .f { display: grid; row-gap: 10px } .f > div { width: 10px } .a { height: 70px;)html"
      u8R"html( margin-top: 60px } .b { height: 40px; margin-top: 50px; margin-bottom: 20px } .)html"
      u8R"html(z { height: 5px })html",
      {u8R"html(<div class=m rect="0 0 100 100"><div class=f><div class=a></div><div class=b></d)html"
       u8R"html(iv></div><div class=z rect="40 50 20 5"></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.m { columns: 5; width: 100px; height: 100px; column-gap: 0; column-fill: auto })html"
      u8R"html( .f { display: grid; height: 300px; justify-content: space-between; align-conten)html"
      u8R"html(t: space-between } .f > div { width: 10px } .a { height: 70px;  } .b { height: 4)html"
      u8R"html(0px;  } .z { height: 5px })html",
      {u8R"html(<div class=m rect="0 0 100 100"><div class=f><div class=a rect="0 0 10 70"></div)html"
       u8R"html(><div class=b rect="20 0 10 40"></div></div><div class=z rect="60 0 20 5"></div>)html"
       u8R"html(</div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.m { columns: 5; width: 100px; height: 100px; column-gap: 0; column-fill: auto })html"
      u8R"html( .f { display: grid; height: 160px; justify-content: space-between; align-conten)html"
      u8R"html(t: space-between } .f > div { width: 10px } .a { height: 70px;  } .b { height: 4)html"
      u8R"html(0px;  } .z { height: 5px })html",
      {u8R"html(<div class=m rect="0 0 100 100"><div class=f><div class=a rect="0 0 10 70"></div)html"
       u8R"html(><div class=b rect="20 0 10 40"></div></div><div class=z rect="20 60 20 5"></div)html"
       u8R"html(></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.m { columns: 5; width: 100px; height: 100px; column-gap: 0; column-fill: auto })html"
      u8R"html( .f { display: grid; height: 300px; justify-content: end; align-content: end } .)html"
      u8R"html(f > div { width: 10px } .a { height: 70px;  } .b { height: 40px;  } .z { height:)html"
      u8R"html( 5px })html",
      {u8R"html(<div class=m rect="0 0 100 100"><div class=f><div class=a></div><div class=b rec)html"
       u8R"html(t="50 60 10 40"></div></div><div class=z rect="60 0 20 5"></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.m { columns: 5; width: 100px; height: 100px; column-gap: 0; column-fill: auto })html"
      u8R"html( .f { display: flex; flex-wrap: wrap; width: 10px; row-gap: 50px } .f > div { wi)html"
      u8R"html(dth: 10px } .a { height: 70px;  } .b { height: 40px;  } .z { height: 5px })html",
      {u8R"html(<div class=m rect="0 0 100 100"><div class=f><div class=a rect="0 0 10 70"></div)html"
       u8R"html(><div class=b rect="20 0 10 40"></div></div><div class=z rect="20 40 20 5"></div)html"
       u8R"html(></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.m { columns: 5; width: 100px; height: 100px; column-gap: 0; column-fill: auto })html"
      u8R"html( .f { display: flex; flex-wrap: wrap; width: 10px; row-gap: 20px } .f > div { wi)html"
      u8R"html(dth: 10px } .a { height: 70px;  } .b { height: 40px; margin-top: 30px } .z { hei)html"
      u8R"html(ght: 5px })html",
      {u8R"html(<div class=m rect="0 0 100 100"><div class=f><div class=a rect="0 0 10 70"></div)html"
       u8R"html(><div class=b rect="20 20 10 40"></div></div><div class=z rect="20 60 20 5"></di)html"
       u8R"html(v></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.m { columns: 5; width: 100px; height: 100px; column-gap: 0; column-fill: auto })html"
      u8R"html( .f { display: flex; flex-wrap: wrap; width: 10px; row-gap: 20px } .f > div { wi)html"
      u8R"html(dth: 10px } .a { height: 70px; margin-bottom: 30px } .b { height: 40px;  } .z { )html"
      u8R"html(height: 5px })html",
      {u8R"html(<div class=m rect="0 0 100 100"><div class=f><div class=a rect="0 0 10 70"></div)html"
       u8R"html(><div class=b rect="20 0 10 40"></div></div><div class=z rect="20 40 20 5"></div)html"
       u8R"html(></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.m { columns: 5; width: 100px; height: 100px; column-gap: 0; column-fill: auto })html"
      u8R"html( .f { display: flex; flex-wrap: wrap; width: 10px; row-gap: 40px } .f > div { wi)html"
      u8R"html(dth: 10px } .a { height: 70px;  } .b { height: 40px; margin-top: 5px } .z { heig)html"
      u8R"html(ht: 5px })html",
      {u8R"html(<div class=m rect="0 0 100 100"><div class=f><div class=a rect="0 0 10 70"></div)html"
       u8R"html(><div class=b rect="20 5 10 40"></div></div><div class=z rect="20 45 20 5"></div)html"
       u8R"html(></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.m { columns: 5; width: 100px; height: 100px; column-gap: 0; column-fill: auto })html"
      u8R"html( .f { display: flex; flex-wrap: wrap; width: 10px; row-gap: 40px } .f > div { wi)html"
      u8R"html(dth: 10px } .a { height: 70px; margin-bottom: 5px } .b { height: 40px;  } .z { h)html"
      u8R"html(eight: 5px })html",
      {u8R"html(<div class=m rect="0 0 100 100"><div class=f><div class=a rect="0 0 10 70"></div)html"
       u8R"html(><div class=b rect="20 0 10 40"></div></div><div class=z rect="20 40 20 5"></div)html"
       u8R"html(></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.m { columns: 5; width: 100px; height: 100px; column-gap: 0; column-fill: auto })html"
      u8R"html( .f { display: flex; flex-wrap: wrap; width: 10px; row-gap: 30px } .f > div { wi)html"
      u8R"html(dth: 10px } .a { height: 70px;  } .b { height: 40px;  } .z { height: 5px })html",
      {u8R"html(<div class=m rect="0 0 100 100"><div class=f><div class=a rect="0 0 10 70"></div)html"
       u8R"html(><div class=b rect="20 0 10 40"></div></div><div class=z rect="20 40 20 5"></div)html"
       u8R"html(></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.m { columns: 5; width: 100px; height: 100px; column-gap: 0; column-fill: auto })html"
      u8R"html( .f { display: flex; flex-wrap: wrap; width: 10px; row-gap: 130px } .f > div { w)html"
      u8R"html(idth: 10px } .a { height: 70px;  } .b { height: 40px;  } .z { height: 5px })html",
      {u8R"html(<div class=m rect="0 0 100 100"><div class=f><div class=a rect="0 0 10 70"></div)html"
       u8R"html(><div class=b rect="20 0 10 40"></div></div><div class=z rect="20 40 20 5"></div)html"
       u8R"html(></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.m { columns: 5; width: 100px; height: 100px; column-gap: 0; column-fill: auto })html"
      u8R"html( .f { display: flex; flex-wrap: wrap; width: 10px;  } .f > div { width: 10px } .)html"
      u8R"html(a { height: 70px;  } .b { height: 40px; margin-top: 50px } .z { height: 5px })html",
      {u8R"html(<div class=m rect="0 0 100 100"><div class=f><div class=a rect="0 0 10 70"></div)html"
       u8R"html(><div class=b rect="20 20 10 40"></div></div><div class=z rect="20 60 20 5"></di)html"
       u8R"html(v></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.m { columns: 5; width: 100px; height: 100px; column-gap: 0; column-fill: auto })html"
      u8R"html( .f { display: flex; flex-wrap: wrap; width: 10px;  } .f > div { width: 10px } .)html"
      u8R"html(a { height: 70px;  } .b { height: 40px; margin-bottom: 30px } .z { height: 5px })html",
      {u8R"html(<div class=m rect="0 0 100 100"><div class=f><div class=a rect="0 0 10 70"></div)html"
       u8R"html(><div class=b></div></div><div class=z rect="20 40 20 5"></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.m { columns: 5; width: 100px; height: 100px; column-gap: 0; column-fill: auto })html"
      u8R"html( .f { display: flex; flex-wrap: wrap; width: 10px;  } .f > div { width: 10px } .)html"
      u8R"html(a { height: 70px; height: 100px } .b { height: 40px; margin-top: 10px } .z { hei)html"
      u8R"html(ght: 5px })html",
      {u8R"html(<div class=m rect="0 0 100 100"><div class=f><div class=a rect="0 0 10 100"></di)html"
       u8R"html(v><div class=b rect="20 10 10 40"></div></div><div class=z rect="20 50 20 5"></d)html"
       u8R"html(iv></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.m { columns: 5; width: 100px; height: 100px; column-gap: 0; column-fill: auto })html"
      u8R"html( .f { display: flex; flex-wrap: wrap; width: 10px; row-gap: 10px } .f > div { wi)html"
      u8R"html(dth: 10px } .a { height: 70px; height: 100px } .b { height: 40px;  } .z { height)html"
      u8R"html(: 5px })html",
      {u8R"html(<div class=m rect="0 0 100 100"><div class=f><div class=a rect="0 0 10 100"></di)html"
       u8R"html(v><div class=b rect="20 0 10 40"></div></div><div class=z rect="20 40 20 5"></di)html"
       u8R"html(v></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.m { columns: 5; width: 100px; height: 100px; column-gap: 0; column-fill: auto })html"
      u8R"html( .f { display: flex; flex-wrap: wrap; width: 10px;  } .f > div { width: 10px } .)html"
      u8R"html(a { height: 70px;  } .b { height: 40px; margin-top: 50px; break-inside: avoid } )html"
      u8R"html(.z { height: 5px })html",
      {u8R"html(<div class=m rect="0 0 100 100"><div class=f><div class=a rect="0 0 10 70"></div)html"
       u8R"html(><div class=b rect="20 20 10 40"></div></div><div class=z rect="20 60 20 5"></di)html"
       u8R"html(v></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.m { columns: 5; width: 100px; height: 100px; column-gap: 0; column-fill: auto })html"
      u8R"html( .f { display: flex; flex-wrap: wrap; width: 10px; row-gap: 10px } .f > div { wi)html"
      u8R"html(dth: 10px } .a { height: 70px; margin-top: 60px } .b { height: 40px; margin-top:)html"
      u8R"html( 50px; margin-bottom: 20px } .z { height: 5px })html",
      {u8R"html(<div class=m rect="0 0 100 100"><div class=f><div class=a></div><div class=b></d)html"
       u8R"html(iv></div><div class=z rect="40 50 20 5"></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.m { columns: 5; width: 100px; height: 100px; column-gap: 0; column-fill: auto })html"
      u8R"html( .f { display: flex; flex-wrap: wrap; width: 10px; height: 300px; justify-conten)html"
      u8R"html(t: space-between; align-content: space-between } .f > div { width: 10px } .a { h)html"
      u8R"html(eight: 70px;  } .b { height: 40px;  } .z { height: 5px })html",
      {u8R"html(<div class=m rect="0 0 100 100"><div class=f><div class=a rect="0 0 10 70"></div)html"
       u8R"html(><div class=b rect="20 0 10 40"></div></div><div class=z rect="60 0 20 5"></div>)html"
       u8R"html(</div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.m { columns: 5; width: 100px; height: 100px; column-gap: 0; column-fill: auto })html"
      u8R"html( .f { display: flex; flex-wrap: wrap; width: 10px; height: 160px; justify-conten)html"
      u8R"html(t: space-between; align-content: space-between } .f > div { width: 10px } .a { h)html"
      u8R"html(eight: 70px;  } .b { height: 40px;  } .z { height: 5px })html",
      {u8R"html(<div class=m rect="0 0 100 100"><div class=f><div class=a rect="0 0 10 70"></div)html"
       u8R"html(><div class=b rect="20 0 10 40"></div></div><div class=z rect="20 60 20 5"></div)html"
       u8R"html(></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.m { columns: 5; width: 100px; height: 100px; column-gap: 0; column-fill: auto })html"
      u8R"html( .f { display: flex; flex-wrap: wrap; width: 10px; height: 300px; justify-conten)html"
      u8R"html(t: end; align-content: end } .f > div { width: 10px } .a { height: 70px;  } .b {)html"
      u8R"html( height: 40px;  } .z { height: 5px })html",
      {u8R"html(<div class=m rect="0 0 100 100"><div class=f><div class=a></div><div class=b rec)html"
       u8R"html(t="40 60 10 40"></div></div><div class=z rect="60 0 20 5"></div></div>)html"});
    // The end of a column cuts off the margin below an item, which overflows it in Chrome.
    CheckBlockLayoutRects(
      u8R"html(.m { columns: 5; width: 100px; height: 100px; column-gap: 0; column-fill: auto })html"
      u8R"html( .f { display: flex; position: relative } .f > div { width: 10px })html",
      {u8R"html(<div class=m rect="0 0 100 100"><div rect="0 0 20 40" style='height:40px'></div>)html"
       u8R"html(<div class=f style='flex-flow:column'><div rect="20 20 10 70" style='margin-top:)html"
       u8R"html(80px;height:70px'></div><div rect="40 10 10 90" style='margin-top:20px;height:90)html"
       u8R"html(px;margin-bottom:30px'></div></div><div rect="60 0 20 10" style='height:10px'></)html"
       u8R"html(div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.m { columns: 5; width: 100px; height: 100px; column-gap: 0; column-fill: auto })html"
      u8R"html( .f { display: flex; flex-direction: column;  } .f > div { width: 10px } .a { he)html"
      u8R"html(ight: 70px; margin-bottom: 130px } .b { height: 40px;  } .z { height: 5px })html",
      {u8R"html(<div class=m rect="0 0 100 100"><div class=f><div class=a rect="0 0 10 70"></div)html"
       u8R"html(><div class=b rect="20 0 10 40"></div></div><div class=z rect="20 40 20 5"></div)html"
       u8R"html(></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.m { columns: 5; width: 100px; height: 100px; column-gap: 0; column-fill: auto })html"
      u8R"html( .f { display: flex; flex-direction: column;  } .f > div { width: 10px } .a { he)html"
      u8R"html(ight: 70px; margin-bottom: 50px } .b { height: 40px;  } .z { height: 5px })html",
      {u8R"html(<div class=m rect="0 0 100 100"><div class=f><div class=a rect="0 0 10 70"></div)html"
       u8R"html(><div class=b rect="20 0 10 40"></div></div><div class=z rect="20 40 20 5"></div)html"
       u8R"html(></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.m { columns: 5; width: 100px; height: 100px; column-gap: 0; column-fill: auto })html"
      u8R"html( .f { display: flex; flex-direction: column;  } .f > div { width: 10px } .a { he)html"
      u8R"html(ight: 70px;  } .b { height: 40px; margin-bottom: 200px } .z { height: 5px })html",
      {u8R"html(<div class=m rect="0 0 100 100"><div class=f><div class=a rect="0 0 10 70"></div)html"
       u8R"html(><div class=b></div></div><div class=z rect="40 0 20 5"></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.m { columns: 5; width: 100px; height: 100px; column-gap: 0; column-fill: auto })html"
      u8R"html( .f { display: flex; flex-wrap: wrap; width: 10px;  } .f > div { width: 10px } .)html"
      u8R"html(a { height: 70px; margin-bottom: 130px } .b { height: 40px;  } .z { height: 5px )html"
      u8R"html(})html",
      {u8R"html(<div class=m rect="0 0 100 100"><div class=f><div class=a rect="0 0 10 70"></div)html"
       u8R"html(><div class=b rect="20 0 10 40"></div></div><div class=z rect="20 40 20 5"></div)html"
       u8R"html(></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.m { columns: 5; width: 100px; height: 100px; column-gap: 0; column-fill: auto })html"
      u8R"html( .f { display: flex; flex-wrap: wrap; width: 10px;  } .f > div { width: 10px } .)html"
      u8R"html(a { height: 70px; margin-bottom: 50px } .b { height: 40px;  } .z { height: 5px })html",
      {u8R"html(<div class=m rect="0 0 100 100"><div class=f><div class=a rect="0 0 10 70"></div)html"
       u8R"html(><div class=b rect="20 0 10 40"></div></div><div class=z rect="20 40 20 5"></div)html"
       u8R"html(></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.m { columns: 5; width: 100px; height: 100px; column-gap: 0; column-fill: auto })html"
      u8R"html( .f { display: flex; flex-wrap: wrap; width: 10px;  } .f > div { width: 10px } .)html"
      u8R"html(a { height: 70px;  } .b { height: 40px; margin-bottom: 200px } .z { height: 5px )html"
      u8R"html(})html",
      {u8R"html(<div class=m rect="0 0 100 100"><div class=f><div class=a rect="0 0 10 70"></div)html"
       u8R"html(><div class=b></div></div><div class=z rect="40 0 20 5"></div></div>)html"});
  }

  TEST_CASE("BlockLayout: percentages of the heights of items and cells that columns break",
            "[Layout][BlockLayout][css-break-3:varying-size-boxes]")
  {
    CheckBlockLayoutRects(
      u8R"html(.m { columns: 2; width: 100px; height: 100px; column-gap: 0; column-fill: auto })html",
      {u8R"html(<div class=m rect="0 0 100 100"><div style='display:flex;flex-flow:column wrap;h)html"
       u8R"html(eight:200px'><div style='height:100%'></div><div style='min-height:100px'><div s)html"
       u8R"html(tyle='height:200%'></div></div></div></div>)html",
       u8R"html(<div class=m rect="0 0 100 100"><div style='display:flex;flex-flow:column;height)html"
       u8R"html(:200px'><div style='min-height:100px'><div style='height:200%'></div></div></div)html"
       u8R"html(></div>)html",
       u8R"html(<div class=m rect="0 0 100 100"><div style='display:flex;flex-direction:column;h)html"
       u8R"html(eight:200px'><div style='flex:none'><div rect="0 0 50 100" style='width:50px;hei)html"
       u8R"html(ght:100%'></div><div rect="50 0 50 100" style='contain:size;width:50px;height:10)html"
       u8R"html(0px'></div></div></div></div>)html",
       u8R"html(<div class=m rect="0 0 100 100"><div style='display:flex;min-height:100px'><div )html"
       u8R"html(style='width:100px'><div rect="0 0 50 100" style='width:50px;height:100%'></div>)html"
       u8R"html(<div rect="50 0 50 100" style='width:50px;height:100px'></div></div></div></div>)html",
       u8R"html(<div class=m rect="0 0 100 100"><div style='display:table-cell;height:200px'><di)html"
       u8R"html(v style='width:50px;height:200%'></div></div></div>)html",
       u8R"html(<div class=m rect="0 0 100 100"><div style='display:flex;flex-flow:column'><div )html"
       u8R"html(style='height:100px;width:50px'><div rect="0 0 50 50" style='height:50px'></div>)html"
       u8R"html(<div rect="50 0 50 10" style='height:10px;break-before:column'></div></div><div )html"
       u8R"html(rect="50 10 50 50" style='height:50px;width:50px;margin-top:10px'></div><div rec)html"
       u8R"html(t="50 60 50 40" style='height:40px;width:50px'></div></div></div>)html",
       u8R"html(<div class=m rect="0 0 100 100"><div style='display:flex;flex-flow:column'><div )html"
       u8R"html(style='height:100px;width:50px'><div rect="0 0 50 50" style='height:50px'></div>)html"
       u8R"html(<div rect="50 0 50 10" style='height:10px;break-before:column'></div></div><div )html"
       u8R"html(rect="50 10 50 50" style='height:50px;width:50px;margin-top:10px;break-before:co)html"
       u8R"html(lumn'></div><div rect="50 60 50 40" style='height:40px;width:50px'></div></div><)html"
       u8R"html(/div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.m { columns: 2; width: 100px; height: 100px; column-gap: 0 })html",
      {u8R"html(<div class=m rect="0 0 100 100"><div style='display:flex;flex-direction:column'>)html"
       u8R"html(<div style='flex-basis:content;height:10px'><div rect="0 0 50 50" style='contain)html"
       u8R"html(:size;width:50px;height:50px'></div><div rect="50 0 50 100" style='contain:size;)html"
       u8R"html(width:50px;height:100px'></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.m { columns: 2; width: 100px; column-gap: 0 })html",
      {u8R"html(<div class=m rect="0 0 100 100"><div style='display:grid'><div style='min-height)html"
       u8R"html(:100px'><div style='height:200%'></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.m { columns: 2; column-gap: 0; column-fill: auto; height: 100px; width: 100px })html",
      {u8R"html(<div class=m rect="0 0 100 100"><div style='display:table-cell;height:200px'><di)html"
       u8R"html(v style='width:50px;height:200%'></div></div></div>)html",
       u8R"html(<div class=m rect="0 0 100 100"><div style='display:table-cell;height:120px'><di)html"
       u8R"html(v style='width:50px;height:200%'></div></div></div>)html",
       u8R"html(<div class=m rect="0 0 100 100"><div rect="0 0 50 40" style='display:table-cell;)html"
       u8R"html(height:40px'><div rect="0 0 50 80" style='width:50px;height:200%'></div></div></)html"
       u8R"html(div>)html",
       u8R"html(<div class=m rect="0 0 100 100"><div rect="0 0 50 0" style='display:table-cell;')html"
       u8R"html(><div rect="0 0 50 0" style='width:50px;height:200%'></div></div></div>)html",
       u8R"html(<div class=m rect="0 0 100 100"><div style='display:table-cell;height:120px'><di)html"
       u8R"html(v rect="0 0 50 60" style='width:50px;height:50%'></div><div rect="0 60 50 30" st)html"
       u8R"html(yle='height:30px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.m { width: 100px })html",
      {u8R"html(<div class=m rect="0 0 100 200"><div rect="0 0 50 200" style='display:table-cell)html"
       u8R"html(;height:200px'><div rect="0 0 50 400" style='width:50px;height:200%'></div></div)html"
       u8R"html(></div>)html",
       u8R"html(<div class=m rect="0 0 100 120"><div rect="0 0 50 120" style='display:table-cell)html"
       u8R"html(;height:120px'><div rect="0 0 50 240" style='width:50px;height:200%'></div></div)html"
       u8R"html(></div>)html",
       u8R"html(<div class=m rect="0 0 100 40"><div rect="0 0 50 40" style='display:table-cell;h)html"
       u8R"html(eight:40px'><div rect="0 0 50 80" style='width:50px;height:200%'></div></div></d)html"
       u8R"html(iv>)html",
       u8R"html(<div class=m rect="0 0 100 0"><div rect="0 0 50 0" style='display:table-cell;'><)html"
       u8R"html(div rect="0 0 50 0" style='width:50px;height:200%'></div></div></div>)html",
       u8R"html(<div class=m rect="0 0 100 120"><div rect="0 0 50 120" style='display:table-cell)html"
       u8R"html(;height:120px'><div rect="0 0 50 60" style='width:50px;height:50%'></div><div re)html"
       u8R"html(ct="0 60 50 30" style='height:30px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.m { columns: 2; column-gap: 0; column-fill: auto; height: 50px; width: 100px })html",
      {u8R"html(<div class=m rect="0 0 100 50"><div style='display:table-cell;height:200px'><div)html"
       u8R"html( style='width:50px;height:200%'></div></div></div>)html",
       u8R"html(<div class=m rect="0 0 100 50"><div style='display:table-cell;height:120px'><div)html"
       u8R"html( style='width:50px;height:200%'></div></div></div>)html",
       u8R"html(<div class=m rect="0 0 100 50"><div style='display:table-cell;height:40px'><div )html"
       u8R"html(style='width:50px;height:200%'></div></div></div>)html",
       u8R"html(<div class=m rect="0 0 100 50"><div rect="0 0 50 0" style='display:table-cell;'>)html"
       u8R"html(<div rect="0 0 50 0" style='width:50px;height:200%'></div></div></div>)html",
       u8R"html(<div class=m rect="0 0 100 50"><div style='display:table-cell;height:120px'><div)html"
       u8R"html( style='width:50px;height:50%'></div><div rect="50 10 50 30" style='height:30px')html"
       u8R"html(></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.m { columns: 2; column-gap: 0; column-fill: auto; height: 100px; width: 100px })html",
      {u8R"html(<div class=m rect="0 0 100 100"><div style='display:grid;grid-template-rows:200p)html"
       u8R"html(x'><div><div rect="0 0 50 150" style='contain:size;width:50px;height:150px'></di)html"
       u8R"html(v><div rect="50 0 10 20" style='width:10px;height:20px'></div></div></div><div r)html"
       u8R"html(ect="50 50 50 20" style='height:20px'></div></div>)html",
       u8R"html(<div class=m rect="0 0 100 100"><div style='display:flex;height:200px'><div><div)html"
       u8R"html( rect="0 0 50 150" style='contain:size;width:50px;height:150px'></div><div rect=)html"
       u8R"html("50 0 10 20" style='width:10px;height:20px'></div></div></div><div rect="50 50 5)html"
       u8R"html(0 20" style='height:20px'></div></div>)html",
       u8R"html(<div class=m rect="0 0 100 100"><div style='height:200px'><div style='height:200)html"
       u8R"html(px'><div rect="0 0 50 150" style='contain:size;width:50px;height:150px'></div><d)html"
       u8R"html(iv rect="50 0 10 20" style='width:10px;height:20px'></div></div></div><div rect=)html"
       u8R"html("50 50 50 20" style='height:20px'></div></div>)html",
       u8R"html(<div class=m rect="0 0 100 100"><div style='display:grid;grid-template-rows:200p)html"
       u8R"html(x'><div><div rect="0 0 50 150" style='contain:size;width:50px;height:150px'></di)html"
       u8R"html(v><div rect="50 0 10 60" style='width:10px;height:60px'></div></div></div><div r)html"
       u8R"html(ect="50 50 50 20" style='height:20px'></div></div>)html",
       u8R"html(<div class=m rect="0 0 100 100"><div style='display:grid;height:200px'><div><div)html"
       u8R"html( rect="0 0 50 150" style='contain:size;width:50px;height:150px'></div><div rect=)html"
       u8R"html("50 0 10 60" style='width:10px;height:60px'></div></div></div><div rect="50 50 5)html"
       u8R"html(0 20" style='height:20px'></div></div>)html",
       u8R"html(<div class=m rect="0 0 100 100"><div style='display:flex;height:200px'><div><div)html"
       u8R"html( rect="0 0 50 150" style='contain:size;width:50px;height:150px'></div><div rect=)html"
       u8R"html("50 0 10 60" style='width:10px;height:60px'></div></div></div><div rect="50 50 5)html"
       u8R"html(0 20" style='height:20px'></div></div>)html",
       u8R"html(<div class=m rect="0 0 100 100"><div style='height:200px'><div style='height:200)html"
       u8R"html(px'><div rect="0 0 50 150" style='contain:size;width:50px;height:150px'></div><d)html"
       u8R"html(iv rect="50 0 10 60" style='width:10px;height:60px'></div></div></div><div rect=)html"
       u8R"html("50 50 50 20" style='height:20px'></div></div>)html",
       u8R"html(<div class=m rect="0 0 100 100"><div style='display:grid;grid-template-rows:200p)html"
       u8R"html(x'><div><div rect="0 0 50 150" style='contain:size;width:50px;height:150px'></di)html"
       u8R"html(v><div rect="50 0 10 100" style='width:10px;height:100px'></div></div></div><div)html"
       u8R"html( rect="50 50 50 20" style='height:20px'></div></div>)html",
       u8R"html(<div class=m rect="0 0 100 100"><div style='display:grid;height:200px'><div><div)html"
       u8R"html( rect="0 0 50 150" style='contain:size;width:50px;height:150px'></div><div rect=)html"
       u8R"html("50 0 10 100" style='width:10px;height:100px'></div></div></div><div rect="50 50)html"
       u8R"html( 50 20" style='height:20px'></div></div>)html",
       u8R"html(<div class=m rect="0 0 100 100"><div style='display:flex;height:200px'><div><div)html"
       u8R"html( rect="0 0 50 150" style='contain:size;width:50px;height:150px'></div><div rect=)html"
       u8R"html("50 0 10 100" style='width:10px;height:100px'></div></div></div><div rect="50 50)html"
       u8R"html( 50 20" style='height:20px'></div></div>)html",
       u8R"html(<div class=m rect="0 0 100 100"><div style='height:200px'><div style='height:200)html"
       u8R"html(px'><div rect="0 0 50 150" style='contain:size;width:50px;height:150px'></div><d)html"
       u8R"html(iv rect="50 0 10 100" style='width:10px;height:100px'></div></div></div><div rec)html"
       u8R"html(t="50 50 50 20" style='height:20px'></div></div>)html",
       u8R"html(<div class=m rect="0 0 100 100"><div style='display:grid;grid-template-rows:200p)html"
       u8R"html(x'><div><div rect="0 0 50 250" style='contain:size;width:50px;height:250px'></di)html"
       u8R"html(v><div rect="50 0 10 20" style='width:10px;height:20px'></div></div></div><div r)html"
       u8R"html(ect="50 0 50 20" style='height:20px'></div></div>)html",
       u8R"html(<div class=m rect="0 0 100 100"><div style='display:grid;height:200px'><div><div)html"
       u8R"html( rect="0 0 50 250" style='contain:size;width:50px;height:250px'></div><div rect=)html"
       u8R"html("50 0 10 20" style='width:10px;height:20px'></div></div></div><div rect="50 0 50)html"
       u8R"html( 20" style='height:20px'></div></div>)html",
       u8R"html(<div class=m rect="0 0 100 100"><div style='display:flex;height:200px'><div><div)html"
       u8R"html( rect="0 0 50 250" style='contain:size;width:50px;height:250px'></div><div rect=)html"
       u8R"html("50 0 10 20" style='width:10px;height:20px'></div></div></div><div rect="50 0 50)html"
       u8R"html( 20" style='height:20px'></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.m { columns: 2; column-fill: auto; column-gap: 0; width: 100px; height: 100px })html",
      {u8R"html(<div class=m rect="0 0 100 100"><div style='display:grid;grid-template-columns:1)html"
       u8R"html(fr 1fr;height:200px'><div><div style='height:100%'></div></div><div><div rect="2)html"
       u8R"html(5 0 25 130" style='contain:size;height:130px'></div><div rect="75 0 25 100" styl)html"
       u8R"html(e='height:100px'></div></div></div></div>)html"});
  }

  TEST_CASE("BlockLayout: absolutely positioned boxes go on in the columns after a spanner",
            "[Layout][BlockLayout][css-multicol-1:column-span]")
  {
    CheckBlockLayoutRects(
      u8R"html(.m { columns: 2; column-gap: 0; column-fill: auto; height: 100px; width: 100px })html",
      {u8R"html(<div class=m rect="0 0 100 100"><div style='position:relative;height:200px'><div)html"
       u8R"html( style='height:60px'></div><div rect="0 30 100 20" style='column-span:all;height)html"
       u8R"html(:20px'></div><div style='position:absolute;top:0;bottom:0;width:10px'></div></di)html"
       u8R"html(v></div>)html",
       u8R"html(<div class=m rect="0 0 100 100"><div style='position:relative;height:100px'><div)html"
       u8R"html( style='height:60px'></div><div rect="0 30 100 20" style='column-span:all;height)html"
       u8R"html(:20px'></div><div style='position:absolute;top:0;height:90px;width:10px'></div><)html"
       u8R"html(/div></div>)html"});
  }

  TEST_CASE("BlockLayout: boxes that floats in later columns are in the way of",
            "[Layout][BlockLayout][css-break-3:varying-size-boxes]")
  {
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { columns: 4; column-ga)html"
      u8R"html(p: 0; column-fill: auto; width: 100px; height: 100px } .h { height: 70px } .f { )html"
      u8R"html(float: left; break-inside: avoid; width: 100%; height: 150px } .r { display: flo)html"
      u8R"html(w-root; width: 100%; height: 180px })html",
      {u8R"html(<div class=c rect="0 0 100 100"><div class=h rect="0 0 25 70"></div><div class=f)html"
       u8R"html(></div><div class=r></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { columns: 4; column-ga)html"
      u8R"html(p: 0; column-fill: auto; width: 100px; height: 100px } .h { height: 70px } .f { )html"
      u8R"html(float: left; break-inside: avoid; width: 100%; height: 150px } .r { display: flo)html"
      u8R"html(w-root; width: 100%; height: 80px })html",
      {u8R"html(<div class=c rect="0 0 100 100"><div class=h rect="0 0 25 70"></div><div class=f)html"
       u8R"html(></div><div class=r></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { columns: 4; column-ga)html"
      u8R"html(p: 0; column-fill: auto; width: 100px; height: 100px } .h { height: 70px } .f { )html"
      u8R"html(float: left; break-inside: avoid; width: 100%; height: 150px } .r { display: flo)html"
      u8R"html(w-root; width: 20px })html",
      {u8R"html(<div class=c rect="0 0 100 100"><div class=h rect="0 0 25 70"></div><div class=f)html"
       u8R"html(></div><div class=r><div style="height: 40px"></div><div style="height: 60px"></)html"
       u8R"html(div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { columns: 4; column-ga)html"
      u8R"html(p: 0; column-fill: auto; width: 100px; height: 100px } .h { height: 70px } .f { )html"
      u8R"html(float: left; break-inside: avoid; width: 100%; height: 150px } .r { display: flo)html"
      u8R"html(w-root; width: 100% })html",
      {u8R"html(<div class=c rect="0 0 100 100"><div class=h rect="0 0 25 70"></div><div class=f)html"
       u8R"html(></div><div class=r>ab<br>cd<br>ef<br>gh<br>ij<br>kl<br>mn<br>op</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { columns: 4; column-ga)html"
      u8R"html(p: 0; column-fill: auto; width: 100px; height: 100px } .h { height: 70px } .f { )html"
      u8R"html(float: left; break-inside: avoid; width: 100%; height: 150px } .r { display: flo)html"
      u8R"html(w-root; width: 100%; border: 2px solid; padding: 3px 0; box-sizing: border-box; )html"
      u8R"html(height: 120px })html",
      {u8R"html(<div class=c rect="0 0 100 100"><div class=h rect="0 0 25 70"></div><div class=f)html"
       u8R"html(></div><div class=r></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { columns: 4; column-ga)html"
      u8R"html(p: 0; column-fill: auto; width: 100px; height: 100px } .h { height: 70px } .f { )html"
      u8R"html(float: left; break-inside: avoid; width: 100%; height: 250px } .r { display: flo)html"
      u8R"html(w-root; width: 100%; height: 180px })html",
      {u8R"html(<div class=c rect="0 0 100 100"><div class=h rect="0 0 25 70"></div><div class=f)html"
       u8R"html(></div><div class=r></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { columns: 4; column-ga)html"
      u8R"html(p: 0; column-fill: auto; width: 100px; height: 100px } .h { height: 70px } .f { )html"
      u8R"html(float: left; break-inside: avoid; width: 100%; height: 250px } .r { display: flo)html"
      u8R"html(w-root; width: 100%; height: 80px })html",
      {u8R"html(<div class=c rect="0 0 100 100"><div class=h rect="0 0 25 70"></div><div class=f)html"
       u8R"html(></div><div class=r></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { columns: 4; column-ga)html"
      u8R"html(p: 0; column-fill: auto; width: 100px; height: 100px } .h { height: 70px } .f { )html"
      u8R"html(float: left; break-inside: avoid; width: 100%; height: 250px } .r { display: flo)html"
      u8R"html(w-root; width: 20px })html",
      {u8R"html(<div class=c rect="0 0 100 100"><div class=h rect="0 0 25 70"></div><div class=f)html"
       u8R"html(></div><div class=r><div style="height: 40px"></div><div style="height: 60px"></)html"
       u8R"html(div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { columns: 4; column-ga)html"
      u8R"html(p: 0; column-fill: auto; width: 100px; height: 100px } .h { height: 70px } .f { )html"
      u8R"html(float: left; break-inside: avoid; width: 100%; height: 250px } .r { display: flo)html"
      u8R"html(w-root; width: 100% })html",
      {u8R"html(<div class=c rect="0 0 100 100"><div class=h rect="0 0 25 70"></div><div class=f)html"
       u8R"html(></div><div class=r>ab<br>cd<br>ef<br>gh<br>ij<br>kl<br>mn<br>op</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { columns: 4; column-ga)html"
      u8R"html(p: 0; column-fill: auto; width: 100px; height: 100px } .h { height: 70px } .f { )html"
      u8R"html(float: left; break-inside: avoid; width: 100%; height: 250px } .r { display: flo)html"
      u8R"html(w-root; width: 100%; border: 2px solid; padding: 3px 0; box-sizing: border-box; )html"
      u8R"html(height: 120px })html",
      {u8R"html(<div class=c rect="0 0 100 100"><div class=h rect="0 0 25 70"></div><div class=f)html"
       u8R"html(></div><div class=r></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { columns: 4; column-ga)html"
      u8R"html(p: 0; column-fill: auto; width: 100px; height: 100px } .h { height: 70px } .f { )html"
      u8R"html(float: left; break-inside: avoid; width: 100%; height: 100px } .r { display: flo)html"
      u8R"html(w-root; width: 100%; height: 180px })html",
      {u8R"html(<div class=c rect="0 0 100 100"><div class=h rect="0 0 25 70"></div><div class=f)html"
       u8R"html( rect="25 0 25 100"></div><div class=r></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { columns: 4; column-ga)html"
      u8R"html(p: 0; column-fill: auto; width: 100px; height: 100px } .h { height: 70px } .f { )html"
      u8R"html(float: left; break-inside: avoid; width: 100%; height: 100px } .r { display: flo)html"
      u8R"html(w-root; width: 100%; height: 80px })html",
      {u8R"html(<div class=c rect="0 0 100 100"><div class=h rect="0 0 25 70"></div><div class=f)html"
       u8R"html( rect="25 0 25 100"></div><div class=r></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { columns: 4; column-ga)html"
      u8R"html(p: 0; column-fill: auto; width: 100px; height: 100px } .h { height: 70px } .f { )html"
      u8R"html(float: left; break-inside: avoid; width: 100%; height: 100px } .r { display: flo)html"
      u8R"html(w-root; width: 20px })html",
      {u8R"html(<div class=c rect="0 0 100 100"><div class=h rect="0 0 25 70"></div><div class=f)html"
       u8R"html( rect="25 0 25 100"></div><div class=r><div style="height: 40px"></div><div rect)html"
       u8R"html(="50 10 20 60" style="height: 60px"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { columns: 4; column-ga)html"
      u8R"html(p: 0; column-fill: auto; width: 100px; height: 100px } .h { height: 70px } .f { )html"
      u8R"html(float: left; break-inside: avoid; width: 100%; height: 100px } .r { display: flo)html"
      u8R"html(w-root; width: 100% })html",
      {u8R"html(<div class=c rect="0 0 100 100"><div class=h rect="0 0 25 70"></div><div class=f)html"
       u8R"html( rect="25 0 25 100"></div><div class=r>ab<br>cd<br>ef<br>gh<br>ij<br>kl<br>mn<br)html"
       u8R"html(>op</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { columns: 4; column-ga)html"
      u8R"html(p: 0; column-fill: auto; width: 100px; height: 100px } .h { height: 70px } .f { )html"
      u8R"html(float: left; break-inside: avoid; width: 100%; height: 100px } .r { display: flo)html"
      u8R"html(w-root; width: 100%; border: 2px solid; padding: 3px 0; box-sizing: border-box; )html"
      u8R"html(height: 120px })html",
      {u8R"html(<div class=c rect="0 0 100 100"><div class=h rect="0 0 25 70"></div><div class=f)html"
       u8R"html( rect="25 0 25 100"></div><div class=r></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { columns: 4; column-ga)html"
      u8R"html(p: 0; column-fill: auto; width: 100px; height: 100px } .h { height: 70px } .f { )html"
      u8R"html(float: left; break-inside: avoid; width: 100%; height: 60px } .r { display: flow)html"
      u8R"html(-root; width: 100%; height: 180px })html",
      {u8R"html(<div class=c rect="0 0 100 100"><div class=h rect="0 0 25 70"></div><div class=f)html"
       u8R"html( rect="25 0 25 60"></div><div class=r></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { columns: 4; column-ga)html"
      u8R"html(p: 0; column-fill: auto; width: 100px; height: 100px } .h { height: 70px } .f { )html"
      u8R"html(float: left; break-inside: avoid; width: 100%; height: 60px } .r { display: flow)html"
      u8R"html(-root; width: 100%; height: 80px })html",
      {u8R"html(<div class=c rect="0 0 100 100"><div class=h rect="0 0 25 70"></div><div class=f)html"
       u8R"html( rect="25 0 25 60"></div><div class=r></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { columns: 4; column-ga)html"
      u8R"html(p: 0; column-fill: auto; width: 100px; height: 100px } .h { height: 70px } .f { )html"
      u8R"html(float: left; break-inside: avoid; width: 100%; height: 60px } .r { display: flow)html"
      u8R"html(-root; width: 20px })html",
      {u8R"html(<div class=c rect="0 0 100 100"><div class=h rect="0 0 25 70"></div><div class=f)html"
       u8R"html( rect="25 0 25 60"></div><div class=r><div style="height: 40px"></div><div style)html"
       u8R"html(="height: 60px"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { columns: 4; column-ga)html"
      u8R"html(p: 0; column-fill: auto; width: 100px; height: 100px } .h { height: 70px } .f { )html"
      u8R"html(float: left; break-inside: avoid; width: 100%; height: 60px } .r { display: flow)html"
      u8R"html(-root; width: 100% })html",
      {u8R"html(<div class=c rect="0 0 100 100"><div class=h rect="0 0 25 70"></div><div class=f)html"
       u8R"html( rect="25 0 25 60"></div><div class=r>ab<br>cd<br>ef<br>gh<br>ij<br>kl<br>mn<br>)html"
       u8R"html(op</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { columns: 4; column-ga)html"
      u8R"html(p: 0; column-fill: auto; width: 100px; height: 100px } .h { height: 70px } .f { )html"
      u8R"html(float: left; break-inside: avoid; width: 100%; height: 60px } .r { display: flow)html"
      u8R"html(-root; width: 100%; border: 2px solid; padding: 3px 0; box-sizing: border-box; h)html"
      u8R"html(eight: 120px })html",
      {u8R"html(<div class=c rect="0 0 100 100"><div class=h rect="0 0 25 70"></div><div class=f)html"
       u8R"html( rect="25 0 25 60"></div><div class=r></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { columns: 4; column-ga)html"
      u8R"html(p: 0; column-fill: auto; width: 100px; height: 100px } .h { height: 70px } .f { )html"
      u8R"html(float: left; break-inside: avoid; width: 15px; height: 150px } .r { display: flo)html"
      u8R"html(w-root; width: 100%; height: 180px })html",
      {u8R"html(<div class=c rect="0 0 100 100"><div class=h rect="0 0 25 70"></div><div class=f)html"
       u8R"html(></div><div class=r></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { columns: 4; column-ga)html"
      u8R"html(p: 0; column-fill: auto; width: 100px; height: 100px } .h { height: 70px } .f { )html"
      u8R"html(float: left; break-inside: avoid; width: 15px; height: 150px } .r { display: flo)html"
      u8R"html(w-root; width: 100%; height: 80px })html",
      {u8R"html(<div class=c rect="0 0 100 100"><div class=h rect="0 0 25 70"></div><div class=f)html"
       u8R"html(></div><div class=r></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { columns: 4; column-ga)html"
      u8R"html(p: 0; column-fill: auto; width: 100px; height: 100px } .h { height: 70px } .f { )html"
      u8R"html(float: left; break-inside: avoid; width: 15px; height: 150px } .r { display: flo)html"
      u8R"html(w-root; width: 20px })html",
      {u8R"html(<div class=c rect="0 0 100 100"><div class=h rect="0 0 25 70"></div><div class=f)html"
       u8R"html(></div><div class=r><div style="height: 40px"></div><div style="height: 60px"></)html"
       u8R"html(div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { columns: 4; column-ga)html"
      u8R"html(p: 0; column-fill: auto; width: 100px; height: 100px } .h { height: 70px } .f { )html"
      u8R"html(float: left; break-inside: avoid; width: 15px; height: 150px } .r { display: flo)html"
      u8R"html(w-root; width: 100% })html",
      {u8R"html(<div class=c rect="0 0 100 100"><div class=h rect="0 0 25 70"></div><div class=f)html"
       u8R"html(></div><div class=r>ab<br>cd<br>ef<br>gh<br>ij<br>kl<br>mn<br>op</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { columns: 4; column-ga)html"
      u8R"html(p: 0; column-fill: auto; width: 100px; height: 100px } .h { height: 70px } .f { )html"
      u8R"html(float: left; break-inside: avoid; width: 15px; height: 150px } .r { display: flo)html"
      u8R"html(w-root; width: 100%; border: 2px solid; padding: 3px 0; box-sizing: border-box; )html"
      u8R"html(height: 120px })html",
      {u8R"html(<div class=c rect="0 0 100 100"><div class=h rect="0 0 25 70"></div><div class=f)html"
       u8R"html(></div><div class=r></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { columns: 4; column-ga)html"
      u8R"html(p: 0; column-fill: auto; width: 100px; height: 100px } .h { height: 70px } .f { )html"
      u8R"html(float: left; break-inside: avoid; width: 15px; height: 250px } .r { display: flo)html"
      u8R"html(w-root; width: 100%; height: 180px })html",
      {u8R"html(<div class=c rect="0 0 100 100"><div class=h rect="0 0 25 70"></div><div class=f)html"
       u8R"html(></div><div class=r></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { columns: 4; column-ga)html"
      u8R"html(p: 0; column-fill: auto; width: 100px; height: 100px } .h { height: 70px } .f { )html"
      u8R"html(float: left; break-inside: avoid; width: 15px; height: 250px } .r { display: flo)html"
      u8R"html(w-root; width: 100%; height: 80px })html",
      {u8R"html(<div class=c rect="0 0 100 100"><div class=h rect="0 0 25 70"></div><div class=f)html"
       u8R"html(></div><div class=r></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { columns: 4; column-ga)html"
      u8R"html(p: 0; column-fill: auto; width: 100px; height: 100px } .h { height: 70px } .f { )html"
      u8R"html(float: left; break-inside: avoid; width: 15px; height: 250px } .r { display: flo)html"
      u8R"html(w-root; width: 20px })html",
      {u8R"html(<div class=c rect="0 0 100 100"><div class=h rect="0 0 25 70"></div><div class=f)html"
       u8R"html(></div><div class=r><div style="height: 40px"></div><div style="height: 60px"></)html"
       u8R"html(div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { columns: 4; column-ga)html"
      u8R"html(p: 0; column-fill: auto; width: 100px; height: 100px } .h { height: 70px } .f { )html"
      u8R"html(float: left; break-inside: avoid; width: 15px; height: 250px } .r { display: flo)html"
      u8R"html(w-root; width: 100% })html",
      {u8R"html(<div class=c rect="0 0 100 100"><div class=h rect="0 0 25 70"></div><div class=f)html"
       u8R"html(></div><div class=r>ab<br>cd<br>ef<br>gh<br>ij<br>kl<br>mn<br>op</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { columns: 4; column-ga)html"
      u8R"html(p: 0; column-fill: auto; width: 100px; height: 100px } .h { height: 70px } .f { )html"
      u8R"html(float: left; break-inside: avoid; width: 15px; height: 250px } .r { display: flo)html"
      u8R"html(w-root; width: 100%; border: 2px solid; padding: 3px 0; box-sizing: border-box; )html"
      u8R"html(height: 120px })html",
      {u8R"html(<div class=c rect="0 0 100 100"><div class=h rect="0 0 25 70"></div><div class=f)html"
       u8R"html(></div><div class=r></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { columns: 4; column-ga)html"
      u8R"html(p: 0; column-fill: auto; width: 100px; height: 100px } .h { height: 70px } .f { )html"
      u8R"html(float: left; break-inside: avoid; width: 15px; height: 100px } .r { display: flo)html"
      u8R"html(w-root; width: 100%; height: 180px })html",
      {u8R"html(<div class=c rect="0 0 100 100"><div class=h rect="0 0 25 70"></div><div class=f)html"
       u8R"html( rect="25 0 15 100"></div><div class=r></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { columns: 4; column-ga)html"
      u8R"html(p: 0; column-fill: auto; width: 100px; height: 100px } .h { height: 70px } .f { )html"
      u8R"html(float: left; break-inside: avoid; width: 15px; height: 100px } .r { display: flo)html"
      u8R"html(w-root; width: 100%; height: 80px })html",
      {u8R"html(<div class=c rect="0 0 100 100"><div class=h rect="0 0 25 70"></div><div class=f)html"
       u8R"html( rect="25 0 15 100"></div><div class=r></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { columns: 4; column-ga)html"
      u8R"html(p: 0; column-fill: auto; width: 100px; height: 100px } .h { height: 70px } .f { )html"
      u8R"html(float: left; break-inside: avoid; width: 15px; height: 100px } .r { display: flo)html"
      u8R"html(w-root; width: 20px })html",
      {u8R"html(<div class=c rect="0 0 100 100"><div class=h rect="0 0 25 70"></div><div class=f)html"
       u8R"html( rect="25 0 15 100"></div><div class=r><div style="height: 40px"></div><div rect)html"
       u8R"html(="50 10 20 60" style="height: 60px"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { columns: 4; column-ga)html"
      u8R"html(p: 0; column-fill: auto; width: 100px; height: 100px } .h { height: 70px } .f { )html"
      u8R"html(float: left; break-inside: avoid; width: 15px; height: 100px } .r { display: flo)html"
      u8R"html(w-root; width: 100% })html",
      {u8R"html(<div class=c rect="0 0 100 100"><div class=h rect="0 0 25 70"></div><div class=f)html"
       u8R"html( rect="25 0 15 100"></div><div class=r>ab<br>cd<br>ef<br>gh<br>ij<br>kl<br>mn<br)html"
       u8R"html(>op</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { columns: 4; column-ga)html"
      u8R"html(p: 0; column-fill: auto; width: 100px; height: 100px } .h { height: 70px } .f { )html"
      u8R"html(float: left; break-inside: avoid; width: 15px; height: 100px } .r { display: flo)html"
      u8R"html(w-root; width: 100%; border: 2px solid; padding: 3px 0; box-sizing: border-box; )html"
      u8R"html(height: 120px })html",
      {u8R"html(<div class=c rect="0 0 100 100"><div class=h rect="0 0 25 70"></div><div class=f)html"
       u8R"html( rect="25 0 15 100"></div><div class=r></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { columns: 4; column-ga)html"
      u8R"html(p: 0; column-fill: auto; width: 100px; height: 100px } .h { height: 70px } .f { )html"
      u8R"html(float: left; break-inside: avoid; width: 15px; height: 60px } .r { display: flow)html"
      u8R"html(-root; width: 100%; height: 180px })html",
      {u8R"html(<div class=c rect="0 0 100 100"><div class=h rect="0 0 25 70"></div><div class=f)html"
       u8R"html( rect="25 0 15 60"></div><div class=r></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { columns: 4; column-ga)html"
      u8R"html(p: 0; column-fill: auto; width: 100px; height: 100px } .h { height: 70px } .f { )html"
      u8R"html(float: left; break-inside: avoid; width: 15px; height: 60px } .r { display: flow)html"
      u8R"html(-root; width: 100%; height: 80px })html",
      {u8R"html(<div class=c rect="0 0 100 100"><div class=h rect="0 0 25 70"></div><div class=f)html"
       u8R"html( rect="25 0 15 60"></div><div class=r></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { columns: 4; column-ga)html"
      u8R"html(p: 0; column-fill: auto; width: 100px; height: 100px } .h { height: 70px } .f { )html"
      u8R"html(float: left; break-inside: avoid; width: 15px; height: 60px } .r { display: flow)html"
      u8R"html(-root; width: 20px })html",
      {u8R"html(<div class=c rect="0 0 100 100"><div class=h rect="0 0 25 70"></div><div class=f)html"
       u8R"html( rect="25 0 15 60"></div><div class=r><div style="height: 40px"></div><div style)html"
       u8R"html(="height: 60px"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { columns: 4; column-ga)html"
      u8R"html(p: 0; column-fill: auto; width: 100px; height: 100px } .h { height: 70px } .f { )html"
      u8R"html(float: left; break-inside: avoid; width: 15px; height: 60px } .r { display: flow)html"
      u8R"html(-root; width: 100% })html",
      {u8R"html(<div class=c rect="0 0 100 100"><div class=h rect="0 0 25 70"></div><div class=f)html"
       u8R"html( rect="25 0 15 60"></div><div class=r>ab<br>cd<br>ef<br>gh<br>ij<br>kl<br>mn<br>)html"
       u8R"html(op</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { columns: 4; column-ga)html"
      u8R"html(p: 0; column-fill: auto; width: 100px; height: 100px } .h { height: 70px } .f { )html"
      u8R"html(float: left; break-inside: avoid; width: 15px; height: 60px } .r { display: flow)html"
      u8R"html(-root; width: 100%; border: 2px solid; padding: 3px 0; box-sizing: border-box; h)html"
      u8R"html(eight: 120px })html",
      {u8R"html(<div class=c rect="0 0 100 100"><div class=h rect="0 0 25 70"></div><div class=f)html"
       u8R"html( rect="25 0 15 60"></div><div class=r></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { columns: 4; column-ga)html"
      u8R"html(p: 0; column-fill: balance; width: 100px; height: 100px } .h { height: 70px } .f)html"
      u8R"html( { float: left; break-inside: avoid; width: 100%; height: 150px } .r { display: )html"
      u8R"html(flow-root; width: 100%; height: 180px })html",
      {u8R"html(<div class=c rect="0 0 100 100"><div class=h rect="0 0 25 70"></div><div class=f)html"
       u8R"html(></div><div class=r></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { columns: 4; column-ga)html"
      u8R"html(p: 0; column-fill: auto; width: 100px; height: 100px } .h { height: 70px } .f { )html"
      u8R"html(float: left; break-inside: avoid; width: 100%; height: 60px } .r { display: flow)html"
      u8R"html(-root; width: 100%; height: 120px; box-decoration-break: clone; border: 2px soli)html"
      u8R"html(d; box-sizing: border-box })html",
      {u8R"html(<div class=c rect="0 0 100 100"><div class=h rect="0 0 25 70"></div><div class=f)html"
       u8R"html( rect="25 0 25 60"></div><div class=r></div></div>)html"});
  }
}
