#include "catch2/catch_test_macros.hpp"
#include "catch2/generators/catch_generators.hpp"
#include "Krystal.Web.Tests/BoxLayout/BlockLayoutTestUtils.hpp"
#include "Krystal.Web.Tests/BoxLayout/LayoutTestUtils.hpp"
#include "Krystal.Web/BoxLayout/LayoutBoxTree.hpp"
#include "Krystal.Web/HTML/Elements/HTMLImageElement.hpp"
#include "Krystal.Web/Loader/Cache/CachedImage.hpp"

namespace krys::web::layout::tests
{
  TEST_CASE("BlockLayout: table cells in orthogonal flows match the render tree",
            "[Layout][BlockLayout][css-writing-modes-4:orthogonal-layout]")
  {
    // Their lines are as long as their row is high, their columns as wide as what stacks across them.
    auto table = GENERATE(as<utf8_string> {}, u8"<td class=v style='width: 50px'>a<td>b",
                          u8"<td class=v style='width: 50px; height: 40px'>a<td>b",
                          u8"<td class=v style='height: 20px'>aa bb cc<td>b",
                          u8"<td class=v style='text-align: end'>ab<td style='height: 60px'>b",
                          u8"<td class=v style='text-align: center'>ab<td style='height: 60px'>b",
                          u8"<td class=v><div style='height: 50%'>a</div><td style='height: 60px'>b",
                          u8"<td class=v colspan=2 style='width: 50px'>a<td>b<tr><td>c<td>d<td>e",
                          u8"<td class=v style='vertical-align: middle'>a<td>b<tr><td>cccccc<td>d",
                          u8"<td class=v style='vertical-align: bottom'>a<td>b<tr><td>cccccc<td>d",
                          u8"<td class=v style='width: 50%'>a<td>b",
                          u8"<td class=l>aa bb cc dd<td style='height: 60px'>b",
                          u8"<td class=s style='text-align: end'>ab<td style='height: 60px'>b",
                          u8"<td class=v><img width=10 style='height: 50%'><td style='height: 60px'>b",
                          u8"<td class=v rowspan=2 style='text-align: end'>a<td style='height: 30px'>b"
                          u8"<tr><td style='height: 40px'>c",
                          u8"<td class=v style='min-height: 50px'>a<td>b");
    CAPTURE(table);
    CheckBlockLayoutMatchesRenderTree(
      AhemDocument(u8"td { padding: 0 } .v { writing-mode: vertical-rl } .l { writing-mode: vertical-lr } "
                   u8".s { writing-mode: sideways-lr }",
                   u8"<table><tr>" + table + u8"</table>"));
  }

  TEST_CASE("BlockLayout: percentages in a vertical table cell",
            "[Layout][BlockLayout][css-writing-modes-4:orthogonal-layout]")
  {
    // Those of what's in it are of its width, once.
    ResolverFixture fixture {
      AhemDocument(u8"table { border-spacing: 0 } td { padding: 0 } .v { writing-mode: vertical-rl }",
                   u8"<table><tr><td class=v style='width: 60px; vertical-align: top'>"
                   u8"<div id=d style='width: 50%'>a</div>"
                   u8"<td style='height: 40px'>b</table>")};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);
    auto dump = DumpFragmentTree(LayoutBoxTree(tree, BlockLayoutViewportSize), tree);
    INFO(reinterpret_cast<const char *>(dump.c_str()));
    CHECK(dump.contains(u8"td at (0,0) size 60x40\n"));
    CHECK(dump.contains(u8"div#d at (30,0) size 30x40\n"));
    // Its own height gives its row its share of the table's, as another's does.
    auto cellClass = GENERATE(as<utf8_string> {}, u8"v", u8"h");
    CAPTURE(cellClass);
    CHECK(BlockLayoutCellSizes(AhemDocument(
            u8"table { border-spacing: 0; height: 100px } td { padding: 0 } .v { writing-mode: vertical-rl }",
            u8"<table><tr><td class=" + cellClass + u8" style='height: 30%'>a<td>b<tr><td>c<td>d</table>"))
          == u8"10x30 10x30 10x70 10x70");
  }

  TEST_CASE("BlockLayout: float avoiders with a block size in vertical writing modes",
            "[Layout][BlockLayout][css-writing-modes-4]")
  {
    // A block formatting context root with an auto inline size narrows beside a float, as horizontally,
    // whatever its block size; the render tree checks its physical width instead, so with `width` set it
    // takes the whole line and goes past the float (see KNOWN-ISSUES.md).
    ResolverFixture fixture {
      u8R"html(<!DOCTYPE html><style>html { writing-mode: vertical-rl } )html"
      u8R"html(body { margin: 0; font: 10px Ahem; height: 100px } )html"
      u8R"html(.f { float: left; width: 10px; height: 30px }</style>)html"
      u8R"html(<div id=f class=f></div><div id=a style="display: flow-root; width: 20px"></div>)html"};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);

    CHECK(DumpFragmentTree(LayoutBoxTree(tree, BlockLayoutViewportSize), tree)
          == u8"(initial containing block) at (0,0) size 800x600\n"
             u8"  html at (780,0) size 20x600\n"
             u8"    body at (0,0) size 20x100\n"
             u8"      div#f at (10,0) size 10x30\n"
             u8"      div#a at (0,30) size 20x70\n");
  }

  TEST_CASE("BlockLayout: positioned inline containing blocks in vertical-rl",
            "[Layout][BlockLayout][css-writing-modes-4]")
  {
    // An absolutely positioned box in a relatively positioned inline box is placed in the inline box's
    // padding box, the block axis flipped as everywhere in `vertical-rl`; the render tree places it from the
    // unflipped side (see KNOWN-ISSUES.md).
    RegisterAhem();
    ResolverFixture fixture {
      u8R"html(<!DOCTYPE html><style>html { writing-mode: vertical-rl } )html"
      u8R"html(body { margin: 5px; font: 10px Ahem } )html"
      u8R"html(#cb { position: relative; width: 150px; height: 200px }</style>)html"
      u8R"html(<div id=cb>xx <span id=i style="position: relative; padding: 2px">xx )html"
      u8R"html(<span id=a style="position: absolute; left: 0; bottom: 0">x</span> xx</span></div>)html"};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);

    CHECK(DumpFragmentTree(LayoutBoxTree(tree, BlockLayoutViewportSize), tree)
          == u8"(initial containing block) at (0,0) size 800x600\n"
             u8"  html at (640,0) size 160x600\n"
             u8"    body at (5,5) size 150x590\n"
             u8"      div#cb at (0,0) size 150x200\n"
             u8"        line at (140,0) size 10x200\n"
             u8"          \"xx \" at (140,0) size 10x30\n"
             u8"          span#i at (138,30) size 14x54\n"
             u8"          \"xx \" at (140,32) size 10x30\n"
             u8"          \"xx\" at (140,62) size 10x20\n"
             u8"        span#a at (138,74) size 10x10\n"
             u8"          line at (0,0) size 10x10\n"
             u8"            \"x\" at (0,0) size 10x10\n");
  }

  TEST_CASE("BlockLayout: content alignment in vertical flex scroll containers",
            "[Layout][BlockLayout][css-writing-modes-4]")
  {
    // A flex scroll container's items are aligned along the main axis within its content box, less its
    // scrollbars, as horizontally; in vertical writing modes the render tree doesn't lay it out again for
    // the horizontal scrollbar its vertical one brings, which is on the inline axis there, so it aligns
    // them as if that took no room (see KNOWN-ISSUES.md).
    RegisterAhem();
    ResolverFixture fixture {
      u8R"html(<!DOCTYPE html><style>html { writing-mode: vertical-lr } )html"
      u8R"html(body { margin: 0; font: 10px Ahem } .f { display: flex; overflow: auto; )html"
      u8R"html(border: 1px solid; justify-content: flex-end; height: 50px; width: 30px } )html"
      u8R"html(.f > * { border: 1px solid; flex: none }</style>)html"
      u8R"html(<div id=f class=f><div id=k>xxxxxx</div></div>)html"};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);

    CHECK(DumpFragmentTree(LayoutBoxTree(tree, BlockLayoutViewportSize), tree)
          == u8"(initial containing block) at (0,0) size 800x600\n"
             u8"  html at (0,0) size 32x600\n"
             u8"    body at (0,0) size 32x600\n"
             u8"      div#f at (0,0) size 32x52\n"
             u8"        div#k at (1,-32) size 9x62\n"
             u8"          line at (1,1) size 10x60\n"
             u8"            \"xxxxxx\" at (1,1) size 10x60\n");
  }

  TEST_CASE("BlockLayout: absolutely positioned children of sideways-lr grids",
            "[Layout][BlockLayout][css-writing-modes-4]")
  {
    // A grid's absolutely positioned child's area runs from its column lines, from the bottom in
    // `sideways-lr`, or else from the padding edges; the render tree places it from the top (see
    // KNOWN-ISSUES.md).
    RegisterAhem();
    ResolverFixture fixture {
      u8R"html(<!DOCTYPE html><style>html { writing-mode: sideways-lr } body { margin: 0; font: 10px Ahem } )html"
      u8R"html(.g { display: grid; border: 1px solid; padding: 2px 3px 4px 5px } .g > * { border: 1px solid })html"
      u8R"html(</style><div id=g class=g style="position: relative; grid-template-columns: 30px 60px; height: 110px">)html"
      u8R"html(<div id=a>xx</div><div id=b style="position: absolute; grid-column: 1; justify-self: center">x</div>)html"
      u8R"html(<div id=c style="position: absolute; grid-column: 2; top: 3px">x</div></div>)html"};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);

    CHECK(DumpFragmentTree(LayoutBoxTree(tree, BlockLayoutViewportSize), tree)
          == u8"(initial containing block) at (0,0) size 800x600\n"
             u8"  html at (0,0) size 22x600\n"
             u8"    body at (0,0) size 22x600\n"
             u8"      div#g at (0,482) size 22x118\n"
             u8"        div#a at (6,83) size 12x30\n"
             u8"          line at (1,1) size 10x28\n"
             u8"            \"xx\" at (1,9) size 10x20\n"
             u8"        div#b at (1,51) size 12x12\n"
             u8"          line at (1,1) size 10x10\n"
             u8"            \"x\" at (1,1) size 10x10\n"
             u8"        div#c at (1,4) size 12x12\n"
             u8"          line at (1,1) size 10x10\n"
             u8"            \"x\" at (1,1) size 10x10\n");
  }

  TEST_CASE(
    "BlockLayout: replaced and inline-level boxes and lists in vertical writing modes match the render tree",
    "[Layout][BlockLayout][css-writing-modes-4]")
  {
    // Images, inline-blocks and list markers sit on the lines along the inline axis; sticky boxes and scroll
    // containers follow the block axis.
    RegisterAhem();
    LoaderFixture loader;
    loader.Strategy.Resources[u8"file:///image.png"] = Span<const uint8>(BlockLayoutTestPNG);
    for (auto writingMode : {u8"vertical-rl", u8"vertical-lr", u8"sideways-lr"})
    {
      PageInFrameFixture fixture(
        utf8_string {
          u8R"html(<!DOCTYPE html><style>body { margin: 0; font: 10px Ahem } html { writing-mode: )html"}
          + writingMode
          + u8R"html( } section { margin: 5px; height: 150px }</style>)html"
            u8R"html(<section>xx <img id=natural src="file:///image.png"> yy <img src="file:///image.png" )html"
            u8R"html(style="width: 30px"> <span id=ib style="display: inline-block; padding: 2px; border: 1px )html"
            u8R"html(solid">x xx</span> z</section><section><img src="file:///image.png" style="display: block; )html"
            u8R"html(height: 25%; margin: 0 auto"><img src="file:///image.png" style="float: left; width: 20px">)html"
            u8R"html(xx xx xx</section><ul id=u><li id=l1>xx</li><li id=l2 style="list-style-position: inside">)html"
            u8R"html(x</li></ul><ol><li id=l3>xx</li></ol><section id=sc style="overflow: auto; width: 80px; )html"
            u8R"html(height: 50px"><div id=s style="position: sticky; top: 2px; left: 3px">x</div><div )html"
            u8R"html(style="width: 30px; height: 90px">xx</div></section>)html",
        SizeI(800, 600));
      (void)fixture.Document->UpdateLayout();
      RunNetworkingTasks();
      (void)fixture.Document->UpdateLayout();
      auto *cachedImage = Downcast<HTMLImageElement>(fixture.ById(u8"natural")).GetCachedImage();
      REQUIRE(cachedImage);
      REQUIRE(cachedImage->HasImage());

      auto tree = BoxTree::Build(*fixture.Document);
      auto fragments = LayoutBoxTree(tree, BlockLayoutViewportSize);
      ApplyStickyPositions(fragments);
      CheckFragmentsMatchRenderTree(fragments, LayoutPoint {}, tree);
    }
  }

  TEST_CASE("BlockLayout: orthogonal flows match the render tree", "[Layout][BlockLayout]")
  {
    RegisterAhem();
    // A vertical box in a horizontal flow: its inline size comes from its containing block's height if
    // definite, or else the viewport's; its block size from its content.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"body { margin: 0 } .v { writing-mode: vertical-rl; border: 2px solid; padding: 1px 3px; margin: 4px "
      u8"5px 6px 7px } "
      u8"#h { height: 120px }",
      u8R"html(<div class=v id=a>xx xxx x</div><div id=h><div class=v id=b>xx xxx xxxx xx xx</div></div>)html"
      u8R"html(<div class=v id=c style="height: 50px; width: 30px">xx xx</div><div class=v id=e style="margin: 0 auto">xx</div><p>after</p>)html"));
    // A horizontal box in a vertical flow.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"html { writing-mode: vertical-lr } body { margin: 0 } .h { writing-mode: horizontal-tb; border: 2px "
      u8"solid; "
      u8"padding: 1px 3px; margin: 4px 5px 6px 7px }",
      u8R"html(<div class=h id=a>xx xxx x</div><div style="width: 90px"><div class=h id=b>xx xxx xxxx</div></div>)html"
      u8R"html(<p>after</p>)html"));
    // Floats, inline-blocks, auto margins, percentages and absolutely positioned boxes. Auto margins beside
    // floats, and shrink-to-fit containers around these boxes, are the render tree's own (see "auto margins
    // of orthogonal float avoiders" and "shrink-to-fit containers around orthogonal boxes").
    for (auto writingMode : {u8"vertical-rl", u8"vertical-lr", u8"sideways-rl", u8"sideways-lr"})
    {
      CAPTURE(writingMode);
      CheckBlockLayoutMatchesRenderTree(AhemDocument(
        utf8_string(u8"body { margin: 0 } .v { writing-mode: ") + writingMode
          + u8"; border: 1px solid; padding: 2px } #w { height: 150px }",
        u8R"html(<div id=w><div class=v id=f style="float: left; margin: 3px">xx xxx</div>)html"
        u8R"html(<div class=v id=g style="float: right; height: 50%">xx xx xx</div>xxx <span class=v id=i )html"
        u8R"html(style="display: inline-block">x xx</span> xx<div class=v id=m style="margin: 0 auto; height: 40px; )html"
        u8R"html(clear: both">xx</div></div><div style="position: relative; height: 100px"><div class=v id=p )html"
        u8R"html(style="position: absolute; top: 5px; right: 6px; margin: 1px 2px 3px 4px">xx xxx</div></div>)html"));
    }
    // Horizontal boxes in a sideways-lr flow, its line-left at the bottom.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"html { writing-mode: sideways-lr } body { margin: 0 } .h { writing-mode: horizontal-tb; border: 1px "
      u8"solid; margin: 1px 2px 3px 4px }",
      u8R"html(<div class=h id=a>xx xxx</div><div class=h id=b style="float: left">xx</div>x <span class=h )html"
      u8R"html(id=c style="display: inline-block">x</span>)html"));
    // An inline-block in another writing mode sits on its bottom margin edge rounded to a whole pixel; one
    // clipping its overflow on its bottom margin edge as it is.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"",
      u8R"html(<p>xx <span id=o style="display: inline-block; writing-mode: vertical-rl; padding: 0.3px">x</span> )html"
      u8R"html(<span id=c style="display: inline-block; overflow: hidden; height: 20.4px">x</span> x</p>)html"));
  }

  TEST_CASE(
    "BlockLayout: orthogonal boxes in positioned and flex and grid and table layout match the render tree",
    "[Layout][BlockLayout][css-writing-modes-4]")
  {
    // Orthogonal boxes absolutely positioned (at their static positions or by their insets), as flex and grid
    // items, as table cells and tables, with a percentage height, in each direction across the flow.
    // Collapsed borders all alike, as the render tree pairs up an orthogonal cell's along its own axes (see
    // "collapsed borders of orthogonal table cells").
    RegisterAhem();

    struct OrthogonalPair
    {
      const char8 *Outer;
      const char8 *Inner;
    };

    for (auto [outer, inner] : {OrthogonalPair {u8"horizontal-tb", u8"vertical-rl"},
                                OrthogonalPair {u8"horizontal-tb", u8"vertical-lr"},
                                OrthogonalPair {u8"horizontal-tb", u8"sideways-rl"},
                                OrthogonalPair {u8"horizontal-tb", u8"sideways-lr"},
                                OrthogonalPair {u8"vertical-rl", u8"horizontal-tb"},
                                OrthogonalPair {u8"vertical-lr", u8"horizontal-tb"},
                                OrthogonalPair {u8"sideways-lr", u8"horizontal-tb"}})
    {
      CAPTURE(outer, inner);
      auto css = utf8_string(u8"html { writing-mode: ") + outer
                 + u8" } body { margin: 0 } .v { writing-mode: " + inner
                 + u8"; border: 1px solid; border-left-width: 3px; padding: 1px 2px 3px 4px }";
      // The render tree mirrors inline boxes in `sideways-lr` (see "inline boxes in sideways-lr"), so there
      // the inline-level one isn't in one.
      auto inlineLevel =
        utf8_string(outer) == u8"sideways-lr"
          ? utf8_string(u8"xx <span class=v id=q style=\"position: absolute\">x xx</span>")
          : utf8_string(u8"<span>xx <span class=v id=q style=\"position: absolute\">x xx</span></span>");
      CheckBlockLayoutMatchesRenderTree(AhemDocument(
        css,
        u8R"html(<div style="position: relative; block-size: 80px; padding: 5px">x<div class=v id=p )html"
        u8R"html(style="position: absolute">xx xxx</div>)html"
          + inlineLevel
          + u8R"html(<div class=v id=r style="position: absolute; inset-block-start: 3px; )html"
            u8R"html(inset-inline-end: 4px">x</div></div>)html"));
      CheckBlockLayoutMatchesRenderTree(AhemDocument(
        css,
        u8R"html(<div style="display: flex; block-size: 100px"><div class=v id=a>xx xxx</div><div class=v )html"
        u8R"html(id=b style="flex: 1">xx</div><div class=v id=s style="width: 25px; height: 40px; min-height: )html"
        u8R"html(50px">x</div><div class=v id=u style="max-width: 15px; flex: 1">xx xx</div></div><div )html"
        u8R"html(style="display: flex; flex-direction: column; )html"
        u8R"html(inline-size: 200px"><div class=v id=c>xx xxx</div></div><div style="display: flex; )html"
        u8R"html(flex-direction: column; block-size: 45px"><div class=v id=d style="flex: 1">x xx xxx</div>)html"
        u8R"html(</div><div style="display: flex; flex-direction: column; block-size: 20px"><div class=v id=w )html"
        u8R"html(style="flex: 1">xxxx</div></div>)html"));
      CheckBlockLayoutMatchesRenderTree(AhemDocument(
        css,
        u8R"html(<div style="display: grid; grid-template-columns: 50px auto; block-size: 120px"><div )html"
        u8R"html(class=v id=a>xx xxx</div><div class=v id=b>xx xx xx</div><div class=v id=g style="width: )html"
        u8R"html(30px; max-height: 50px; min-width: 40px">x xx</div></div><div style="display: grid; )html"
        u8R"html(grid-template-rows: 35px 50px; justify-content: start"><div class=v id=j>xx xxx xx</div>)html"
        u8R"html(<div class=v id=k style="grid-row: 1 / 3">x xx xxx xx</div></div><div style="display: grid; )html"
        u8R"html(grid-template-rows: min-content 10px; block-size: 150px"><div class=v id=l>xx xxx xx</div></div>)html"));
      CheckBlockLayoutMatchesRenderTree(AhemDocument(
        css,
        u8R"html(<table><tr><td class=v id=a>xx xxx</td><td>xx</td></tr></table><div style="block-size: )html"
        u8R"html(60px"><div class=v id=h style="block-size: 50%">xx xx xx</div></div><table class=v id=t><tr>)html"
        u8R"html(<td>xx xx</td><td>x</td></tr></table><table style="border-collapse: collapse; border: 4px )html"
        u8R"html(solid"><tr><td class=v id=cc style="border: 4px solid">xx xxx</td><td style="border: 4px solid">)html"
        u8R"html(xx</td></tr><tr><td style="border: 4px solid">x</td><td class=v style="border: 4px solid; overflow: auto">x xx</td>)html"
        u8R"html(</tr></table>)html"));
    }
  }

  TEST_CASE("BlockLayout: auto margins of orthogonal float avoiders",
            "[Layout][BlockLayout][css-writing-modes-4]")
  {
    // Auto margins centre a float avoider in the line beside the floats, in an orthogonal flow too; the
    // render tree centres an orthogonal one in its whole containing block and then moves it past the floats
    // (see KNOWN-ISSUES.md).
    ResolverFixture fixture {
      u8R"html(<!DOCTYPE html><style>body { margin: 0 }</style><div style="float: left; width: 22px; )html"
      u8R"html(height: 100px"></div><div style="float: right; width: 26px; height: 100px"></div><div id=n )html"
      u8R"html(style="writing-mode: vertical-rl; width: 16px; height: 46px; margin: 0 auto"></div>)html"};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);

    CHECK(DumpFragmentTree(LayoutBoxTree(tree, BlockLayoutViewportSize), tree)
          == u8"(initial containing block) at (0,0) size 800x600\n"
             u8"  html at (0,0) size 800x100\n"
             u8"    body at (0,0) size 800x46\n"
             u8"      div at (0,0) size 22x100\n"
             u8"      div at (774,0) size 26x100\n"
             u8"      div#n at (390,0) size 16x46\n");
  }

  TEST_CASE("BlockLayout: shrink-to-fit containers around orthogonal boxes",
            "[Layout][BlockLayout][css-writing-modes-4]")
  {
    // An orthogonal box's width in its flow is its height, laid out where its containing block's height
    // isn't known, so a float around it is as wide; the render tree counts only its borders and padding,
    // before it's laid out (see KNOWN-ISSUES.md).
    // @see https://drafts.csswg.org/css-writing-modes-4/#orthogonal-auto
    RegisterAhem();
    ResolverFixture fixture {
      u8R"html(<!DOCTYPE html><style>body { margin: 0; font: 10px Ahem }</style>)html"
      u8R"html(<div style="float: left; border: 1px solid"><div id=s style="writing-mode: )html"
      u8R"html(vertical-rl; border: 1px solid; padding: 2px">xx xxx xx</div></div>)html"};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);

    CHECK(DumpFragmentTree(LayoutBoxTree(tree, BlockLayoutViewportSize), tree)
          == u8"(initial containing block) at (0,0) size 800x600\n"
             u8"  html at (0,0) size 800x98\n"
             u8"    body at (0,0) size 800x0\n"
             u8"      div at (0,0) size 18x98\n"
             u8"        div#s at (1,1) size 16x96\n"
             u8"          line at (3,3) size 10x90\n"
             u8"            \"xx xxx xx\" at (3,3) size 10x90\n");
  }

  TEST_CASE("BlockLayout: inline boxes in sideways-lr", "[Layout][BlockLayout][css-writing-modes-4]")
  {
    // An inline box runs up the line in `sideways-lr`, as its text does; the render tree's bounding box for
    // it runs down from the top (see KNOWN-ISSUES.md).
    RegisterAhem();
    ResolverFixture fixture {u8R"html(<!DOCTYPE html><style>html { writing-mode: sideways-lr } )html"
                             u8R"html(body { margin: 0; font: 10px Ahem }</style><div>x<span id=s>xx )html"
                             u8R"html(<b>x</b></span></div>)html"};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);

    CHECK(DumpFragmentTree(LayoutBoxTree(tree, BlockLayoutViewportSize), tree)
          == u8"(initial containing block) at (0,0) size 800x600\n"
             u8"  html at (0,0) size 10x600\n"
             u8"    body at (0,0) size 10x600\n"
             u8"      div at (0,0) size 10x600\n"
             u8"        line at (0,0) size 10x600\n"
             u8"          \"x\" at (0,590) size 10x10\n"
             u8"          span#s at (0,550) size 10x40\n"
             u8"          \"xx \" at (0,560) size 10x30\n"
             u8"          b at (0,550) size 10x10\n"
             u8"          \"x\" at (0,550) size 10x10\n");
  }

  TEST_CASE("BlockLayout: collapsed borders of orthogonal table cells",
            "[Layout][BlockLayout][css-writing-modes-4]")
  {
    // An orthogonal cell takes its halves of the collapsed borders on its physical sides, so its column is
    // as wide as its left and right halves need and its row as high as its top and bottom ones; the render
    // tree pairs them up along the cell's own axes (see KNOWN-ISSUES.md).
    RegisterAhem();
    ResolverFixture fixture {AhemDocument(
      u8".v { writing-mode: vertical-rl; border: 1px solid; border-left-width: 3px; padding: 1px 2px 3px 4px "
      u8"}",
      u8R"html(<table style="border-collapse: collapse; border: 6px solid"><tr><td style="border: 1px solid">x</td>)html"
      u8R"html(<td class=v id=z style="border-left: 8px solid">x xx</td></tr></table>)html")};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);

    CHECK(DumpFragmentTree(LayoutBoxTree(tree, BlockLayoutViewportSize), tree)
          == u8"(initial containing block) at (0,0) size 800x600\n"
             u8"  html at (0,0) size 800x56\n"
             u8"    body at (0,0) size 800x56\n"
             u8"      table at (0,0) size 48x56\n"
             u8"        tbody at (3,3) size 42x50\n"
             u8"          tr at (0,0) size 42x50\n"
             u8"            td at (0,0) size 19x50\n"
             u8"              line at (4,20) size 10x10\n"
             u8"                \"x\" at (4,20) size 10x10\n"
             u8"            td#z at (19,0) size 23x50\n"
             u8"              line at (8,4) size 10x40\n"
             u8"                \"x xx\" at (8,4) size 10x40\n");
  }

  TEST_CASE("BlockLayout: grid containers in vertical writing modes match the render tree",
            "[Layout][BlockLayout][css-writing-modes-4]")
  {
    // Columns run along the inline axis and rows along the block axis, sized by their items, with gaps,
    // placement, alignment, baselines, subgrids and masonry.
    for (auto writingMode : {u8"vertical-rl", u8"vertical-lr", u8"sideways-lr"})
    {
      CheckBlockLayoutMatchesRenderTree(AhemDocument(
        utf8_string {u8"html { writing-mode: "} + writingMode
          + u8" } .g { display: grid; margin: 3px; border: 1px solid; padding: 2px 3px 4px 5px }"
            u8" .g > * { border: 1px solid }",
        u8R"html(<div id=g1 class=g style="grid-template-columns: 40px 1fr auto; grid-template-rows: auto 30px; )html"
        u8R"html(gap: 3px 5px; height: 160px"><div id=a>xx</div><div id=b style="grid-column: 2 / 4">x xx</div>)html"
        u8R"html(<div id=c style="justify-self: end">x</div><div id=d style="align-self: center">xx</div>)html"
        u8R"html(<div id=e style="grid-row: 1 / 3; grid-column: 3">x</div></div><div id=g2 class=g )html"
        u8R"html(style="grid-template-columns: repeat(auto-fill, 30px); grid-auto-flow: column dense; height: 100px; )html"
        u8R"html(justify-content: center; align-items: baseline"><div id=f>x</div><div id=h style="font-size: 20px">)html"
        u8R"html(x</div><div id=i style="grid-column: span 2">xx</div></div><div id=g3 class=g style="grid-template: )html"
        u8R"html(auto auto / repeat(3, auto); direction: rtl"><div id=j>x</div><div id=k class=g style="grid-column: )html"
        u8R"html(span 2; grid-template-columns: subgrid"><div id=l>xx</div><div id=m>x</div></div></div>)html"
        u8R"html(<div id=g4 class=g style="display: grid-lanes; grid-template-columns: repeat(3, 1fr); height: 120px">)html"
        u8R"html(<div id=n>xx xx</div><div id=o>x</div><div id=p>xxx</div><div id=q>x</div></div>)html"));
      // Absolutely positioned children in grid areas, which the render tree doesn't flip along the inline
      // axis in `sideways-lr` (see "absolutely positioned children of sideways-lr grids").
      auto positioned =
        utf8_stringview {writingMode} == u8"sideways-lr"
          ? u8""
          : u8R"html(<div id=f style="position: absolute; grid-area: s; justify-self: center">x</div>)html"
            u8R"html(<div id=h style="position: absolute; grid-column: 2; top: 3px">x</div>)html";
      CheckBlockLayoutMatchesRenderTree(AhemDocument(
        utf8_string {u8"html { writing-mode: "} + writingMode
          + u8" } .g { display: grid; margin: 3px; border: 1px solid; padding: 2px 3px 4px 5px }"
            u8" .g > * { border: 1px solid }",
        u8R"html(<div id=g1 class=g style="overflow: auto; height: 60px; width: 40px; grid-template-columns: )html"
        u8R"html(50px 50px; grid-auto-rows: 30px; padding: 4px"><div id=a>x</div><div id=b>x</div><div id=c>x)html"
        u8R"html(</div></div><div id=g2 class=g style="position: relative; grid-template-areas: 'h h' 's m'; )html"
        u8R"html(grid-template-columns: 30px 60px; height: 110px"><div id=d style="grid-area: h">xx</div>)html"
        u8R"html(<div id=e style="grid-area: m">x</div>)html"
          + utf8_string {positioned}
          + u8R"html(</div><div id=g3 class=g style="direction: rtl; grid-template-columns: 20px 40px; )html"
            u8R"html(justify-items: start; position: relative"><div id=i>x</div><div id=j style="margin: 0 auto">x</div>)html"
            u8R"html(</div>)html"));
    }
  }

  TEST_CASE("BlockLayout: boxes in opposed parallel writing modes match the render tree",
            "[Layout][BlockLayout][css-writing-modes-4]")
  {
    // A box whose writing mode runs its block or inline axis the other way from its container's lays out
    // its content in its own coordinates; its overflow, and the positioned boxes in it, reach its
    // container's.
    for (auto [outer, inner] :
         {std::pair {u8"vertical-rl", u8"vertical-lr"}, std::pair {u8"vertical-lr", u8"vertical-rl"},
          std::pair {u8"vertical-rl", u8"sideways-lr"}, std::pair {u8"sideways-lr", u8"vertical-rl"}})
    {
      CheckBlockLayoutMatchesRenderTree(AhemDocument(
        utf8_string {u8"html { writing-mode: "} + outer + u8" } #m { writing-mode: " + inner
          + u8"; margin: 4px 5px 6px 7px; border: 1px solid; padding: 2px; height: 100px }"
            u8" #s { overflow: auto; height: 80px; width: 60px; border: 1px solid; position: relative }",
        u8R"html(<div id=a>xx</div><div id=m><div id=b style="margin-left: 3px">xx xx</div><div id=c )html"
        u8R"html(style="width: 30px; height: 140px">x</div><div id=d style="float: left; width: 10px">x</div>)html"
        u8R"html(xx</div><div id=s><div id=e style="writing-mode: )html"
          + utf8_string {inner}
          + u8R"html(; width: 90px; height: 20px">x</div><div id=f style="position: absolute; top: 5px; )html"
            u8R"html(left: 70px">x</div></div>)html"));
      // Positioned boxes in the other writing mode, whose insets are on their containing block's sides.
      CheckBlockLayoutMatchesRenderTree(AhemDocument(
        utf8_string {u8"html { writing-mode: "} + outer + u8" } .o { writing-mode: " + inner
          + u8"; border: 1px solid } #cb { position: relative; height: 150px; width: 120px }",
        u8R"html(<div id=cb><div id=a>xx</div><div id=r class=o style="position: relative; top: 5px; )html"
        u8R"html(left: 3px; margin: 1px 2px 3px 4px">xx</div><div id=p class=o style="position: absolute; )html"
        u8R"html(right: 6px; bottom: 7px; margin: 2px 3px 4px 5px">x xx</div><div id=q class=o )html"
        u8R"html(style="position: absolute; top: 10%">xx</div></div>)html"));
    }
  }

  TEST_CASE("BlockLayout: flex containers in vertical writing modes match the render tree",
            "[Layout][BlockLayout][css-writing-modes-4]")
  {
    // Rows run along the inline axis and columns along the block axis, with wrapping, alignment, gaps,
    // auto margins, flexing and baselines, and the items' percentages against the container.
    for (auto writingMode : {u8"vertical-rl", u8"vertical-lr", u8"sideways-lr"})
    {
      CheckBlockLayoutMatchesRenderTree(AhemDocument(
        utf8_string {u8"html { writing-mode: "} + writingMode
          + u8" } .f { display: flex; margin: 3px; border: 1px solid; padding: 2px 3px 4px 5px }"
            u8" .f > * { border: 1px solid }",
        u8R"html(<div id=f1 class=f style="height: 150px; gap: 3px 5px"><div id=a style="flex: 1">xx</div>)html"
        u8R"html(<div id=b style="height: 30px; margin-left: auto">x</div><div id=c style="align-self: center">)html"
        u8R"html(xx xx</div></div><div id=f2 class=f style="flex-wrap: wrap; height: 60px; width: 50px; )html"
        u8R"html(align-content: space-between; justify-content: flex-end"><div id=d>xx xx</div><div id=e>xxx</div>)html"
        u8R"html(<div id=g>x</div></div><div id=f3 class=f style="flex-direction: column; height: 120px; )html"
        u8R"html(width: 80px"><div id=h style="flex: 1 0 20px">x</div><div id=i style="width: 50%">xx</div>)html"
        u8R"html(<div id=j style="align-self: flex-end">x</div></div><div id=f4 class=f style="align-items: baseline">)html"
        u8R"html(<div id=k style="padding-right: 7px">x</div><div id=l style="font-size: 20px">x</div></div>)html"
        u8R"html(<div id=f5 class=f style="flex-direction: row-reverse; direction: rtl; height: 100px">)html"
        u8R"html(<div id=m>x</div><div id=n style="order: -1">xx</div></div>)html"));
      CheckBlockLayoutMatchesRenderTree(AhemDocument(
        utf8_string {u8"html { writing-mode: "} + writingMode
          + u8" } .f { display: flex; margin: 3px; border: 1px solid } .f > * { border: 1px solid }",
        u8R"html(<div id=f1 class=f style="flex-direction: column-reverse; flex-wrap: wrap-reverse; )html"
        u8R"html(height: 70px; width: 40px; align-items: flex-start"><div id=a>xx xx</div><div id=b>x</div>)html"
        u8R"html(<div id=c>xxxx</div></div><div id=f2 class=f style="height: 40px"><div id=d>xxxxxx</div>)html"
        u8R"html(<div id=e style="min-height: 0; flex: 1 1 0">xxxx</div></div>x <span id=f3 class=f )html"
        u8R"html(style="display: inline-flex; align-items: baseline"><span id=g>x</span><span id=h )html"
        u8R"html(style="font-size: 20px">x</span></span> x<div id=f4 class=f style="position: relative; )html"
        u8R"html(height: 90px; justify-content: center; align-items: flex-end"><div id=i style="position: )html"
        u8R"html(absolute">xx</div><div id=j style="aspect-ratio: 2; height: 20px"></div></div>)html"));
      // A scroll container, whose items the render tree places as if its horizontal scrollbar took no room
      // (see "content alignment in vertical flex scroll containers"), which shows where it's at their start,
      // in `sideways-lr`.
      if (utf8_stringview {writingMode} != u8"sideways-lr")
      {
        CheckBlockLayoutMatchesRenderTree(AhemDocument(
          utf8_string {u8"html { writing-mode: "} + writingMode
            + u8" } .f { display: flex; margin: 3px; border: 1px solid } .f > * { border: 1px solid }",
          u8R"html(<div id=f5 class=f style="overflow: auto; height: 50px; width: 30px"><div id=k )html"
          u8R"html(style="flex: none">xxxxxx</div></div>)html"));
      }
    }
  }

  TEST_CASE("BlockLayout: tables in vertical writing modes match the render tree",
            "[Layout][BlockLayout][css-writing-modes-4]")
  {
    // Rows stack along the block axis and columns along the inline axis, sized by their cells' content,
    // with spans, captions, the collapsing border model and a table height shared between the rows.
    for (auto writingMode : {u8"vertical-rl", u8"vertical-lr", u8"sideways-lr"})
    {
      CheckBlockLayoutMatchesRenderTree(AhemDocument(
        utf8_string {u8"html { writing-mode: "} + writingMode
          + u8" } td { border: 1px solid; padding: 1px 2px 3px 4px }",
        u8R"html(<table id=t style="border-spacing: 2px 5px"><caption id=c style="caption-side: bottom">xx xx</caption><tr id=r1>)html"
        u8R"html(<td id=a>x</td><td id=b>xx xx xxx</td></tr><tr id=r2><td id=c2 colspan=2>xx</td></tr>)html"
        u8R"html(<tr><td id=d rowspan=2>x x</td><td id=e style="vertical-align: middle">x</td></tr><tr>)html"
        u8R"html(<td id=f style="width: 30px">x</td></tr></table>)html"
        u8R"html(<table id=t2 style="border-collapse: collapse; width: 80px; height: 120px"><tr><td id=g )html"
        u8R"html(style="border-width: 3px">x</td><td id=h>xx</td></tr><tr><td id=i style="height: 40px">x</td>)html"
        u8R"html(<td id=j>x</td></tr></table>)html"
        u8R"html(<table id=t3 style="table-layout: fixed; height: 150px; direction: rtl"><col style="height: 50px">)html"
        u8R"html(<tr><td id=k>x</td><td id=l>xx</td></tr></table>)html"));
      CheckBlockLayoutMatchesRenderTree(AhemDocument(
        utf8_string {u8"html { writing-mode: "} + writingMode
          + u8" } td { border: 1px solid } table { margin: 4px; border-collapse: collapse }",
        u8R"html(<table id=t1 style="border: 3px solid"><tr><td id=a style="border: 4px dashed">xx</td><td id=b>)html"
        u8R"html(x</td></tr><tr><td id=c colspan=2 style="border-left-width: 5px">xxx</td></tr></table>)html"
        u8R"html(<table id=t2 style="direction: rtl"><tr><td id=d style="border-top: 3px double">x</td>)html"
        u8R"html(<td id=e>x</td></tr></table>)html"));
    }
  }

  TEST_CASE("BlockLayout: positioned boxes in vertical writing modes match the render tree",
            "[Layout][BlockLayout][css-writing-modes-4]")
  {
    // Insets are physical, and resolve against the containing block's physical sizes; auto insets and
    // sizes resolve along the containing block's logical axes, and static positions are where the boxes
    // would be in flow.
    for (auto writingMode : {u8"horizontal-tb", u8"vertical-rl", u8"vertical-lr", u8"sideways-lr"})
    {
      CheckBlockLayoutMatchesRenderTree(AhemDocument(
        utf8_string {u8"html { writing-mode: "} + writingMode
          + u8" } body { margin: 5px } #cb { position: relative; width: 150px; height: 200px; padding: 3px "
            u8"4px 5px"
            u8" 6px; border: 1px solid } .a { position: absolute }",
        u8R"html(<div id=cb><div id=r style="position: relative; left: 7px; top: 10%; width: 30px; )html"
        u8R"html(height: 20px"></div><div id=a1 class=a style="left: 10px; top: 20px; width: 30px; height: 40px">)html"
        u8R"html(</div><div id=a2 class=a style="right: 10%; bottom: 5px">xx</div><div id=a3 class=a )html"
        u8R"html(style="left: 10px; right: 20px; top: 5px; bottom: 15px; margin: auto; width: 50px; height: 60px">)html"
        u8R"html(</div><div id=a4 class=a>x</div><div id=a5 class=a style="left: 0; right: 0; top: 0">x xx</div>)html"
        u8R"html(xx <span id=a6 class=a>x</span> xx</div><div id=a7 style="position: fixed; right: 3px; )html"
        u8R"html(top: 4px">x</div>)html"));
      // Right to left, positioned inline boxes as containing blocks, shrink-to-fit sizes, percentages and
      // sticky offsets.
      CheckBlockLayoutMatchesRenderTree(AhemDocument(
        utf8_string {u8"html { writing-mode: "} + writingMode
          + u8" } body { margin: 5px } #cb { position: relative; direction: rtl; width: 150px; height: 200px "
            u8"}"
            u8" .a { position: absolute }",
        u8R"html(<div id=cb>xx <span id=i style="position: relative; padding: 2px">xx</span> )html"
        u8R"html(<div id=a2 class=a style="top: 10%; )html"
        u8R"html(width: 20%; height: 25%">x</div><div id=a3 class=a style="right: 5px">xx xx xx</div>)html"
        u8R"html(<div id=a4 class=a style="direction: ltr">xx</div><div id=s style="position: sticky; top: 3px; )html"
        u8R"html(left: 4px">x</div></div><div id=cb2 style="position: relative; direction: rtl; padding: 0 6px">)html"
        u8R"html(<div>xx</div><div id=b1 class=a>x</div><p id=b2 class=a style="margin: 0 3px">xx</p></div>)html"));
      // A relatively positioned inline box as the containing block, which the render tree gets wrong in
      // `vertical-rl` (see "positioned inline containing blocks in vertical-rl").
      if (utf8_stringview {writingMode} != u8"vertical-rl")
      {
        CheckBlockLayoutMatchesRenderTree(AhemDocument(
          utf8_string {u8"html { writing-mode: "} + writingMode
            + u8" } body { margin: 5px } #cb { position: relative; direction: rtl; width: 150px; height: "
              u8"200px }",
          u8R"html(<div id=cb>xx <span id=i style="position: relative; padding: 2px">xx <span id=a1 )html"
          u8R"html(style="position: absolute; left: 0; bottom: 0">x</span> xx</span></div>)html"));
      }
    }
  }

  TEST_CASE("BlockLayout: floats in vertical writing modes match the render tree",
            "[Layout][BlockLayout][css-writing-modes-4]")
  {
    // Floats go to the line-left or line-right (the top or bottom, or in `sideways-lr` the bottom or top),
    // lines and blocks that establish formatting contexts avoid them, and `clear` moves boxes past them.
    for (auto writingMode : {u8"horizontal-tb", u8"vertical-rl", u8"vertical-lr", u8"sideways-lr"})
    {
      CheckBlockLayoutMatchesRenderTree(AhemDocument(
        utf8_string {u8"html { writing-mode: "} + writingMode
          + u8" } body { height: 200px } .l { float: left; width: 20px; height: 30px; margin: 2px 3px 4px "
            u8"5px }"
            u8" .r { float: right; width: 25px; height: 40px }",
        u8R"html(<div id=a><div id=f1 class=l></div><div id=f2 class=r></div>xx xx xx xx xx xx xx xx</div>)html"
        u8R"html(<div id=b style="overflow: hidden">x</div><div id=c style="clear: both">x</div>)html"
        u8R"html(<div id=d><span id=e class=l>x</span>xx xx xx</div>)html"));
      // Right to left, logical floats, shrink-to-fit floats and floats that clear others.
      CheckBlockLayoutMatchesRenderTree(AhemDocument(
        utf8_string {u8"html { writing-mode: "} + writingMode
          + u8" } body { height: 200px } div { margin: 3px } .s { float: inline-start; border: 1px solid }"
            u8" .e { float: inline-end; padding: 2px }",
        u8R"html(<div id=a style="direction: rtl"><span id=f1 class=s>xx xx</span><span id=f2 class=e>x</span>)html"
        u8R"html(xx xx xx xx xx xx</div><div id=b><span id=f3 class=s>x</span><span id=f4 class=s )html"
        u8R"html(style="clear: inline-start">xxx</span><span id=f5 style="float: left; width: 30%">x</span>)html"
        u8R"html(xx xx xx</div><div id=c style="display: flow-root"><div id=f6 class=e>x</div></div>)html"));
    }
  }

  TEST_CASE("BlockLayout: vertical block flow matches the render tree",
            "[Layout][BlockLayout][css-writing-modes-4]")
  {
    // Blocks stack along the block axis, from the right in `vertical-rl` and from the left in
    // `vertical-lr`, as tall as the inline axis allows, their margins collapsing along the block axis.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"html { writing-mode: vertical-rl } div { border: 1px solid; margin: 5px 3px 7px 2px }",
      u8R"html(<div id=a style="width: 30px; height: 100px">x</div><div id=b style="padding: 4px 6px">xx</div><div id=c style="height: 50%; margin-left: 20px">x</div>)html"));
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"html { writing-mode: vertical-lr } div { border: 1px solid; margin: 5px 3px 7px 2px }",
      u8R"html(<div id=a style="width: 30px; height: 100px">x</div><div id=b style="padding: 4px 6px">xx</div><div id=c style="height: 50%; margin-right: 20px">x</div>)html"));
    // Text wraps into lines stacked along the block axis, aligned along the inline axis; inline boxes take
    // their padding and borders along it.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"html { writing-mode: vertical-rl } p { margin: 4px; height: 60px; border: 1px solid }",
      u8R"html(<p id=a>xx xx xx xxx</p><p id=b style="text-align: center">x xx</p><p id=c style="direction: rtl">xx x</p>)html"
      u8R"html(<p id=d>x <span id=e style="padding: 2px 3px; border: 1px solid">yy y</span> z</p>)html"
      u8R"html(<p id=f style="line-height: 20px">xx xx</p><p id=g style="text-align: end; width: 50px">x</p>)html"));
    // Text combined upright takes an em along the line, in vertical typographic modes; upright text and
    // decorated text run along the line as other text does.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"html { writing-mode: vertical-rl } p { height: 100px }",
      u8R"html(<p>x <span id=t style="text-combine-upright: all">12</span> xx <span id=u style="text-orientation: )html"
      u8R"html(upright">ab</span> <span id=w style="text-decoration: underline; text-emphasis: dot">xx</span></p>)html"
      u8R"html(<p style="writing-mode: sideways-rl">x <span id=v style="text-combine-upright: all">12</span> x</p>)html"));
    for (auto writingMode : {u8"sideways-rl", u8"sideways-lr"})
    {
      CheckBlockLayoutMatchesRenderTree(AhemDocument(
        utf8_string {u8"html { writing-mode: "} + writingMode
          + u8" } p { margin: 4px; height: 60px; border: 1px solid }",
        u8R"html(<p id=a>xx xx xx</p><p id=b style="text-align: left">x xx</p><p id=c style="padding-top: 7px">xx</p>)html"));
    }
  }

  TEST_CASE("BlockLayout: a sideways line fits a button's borders and padding",
            "[Layout][BlockLayout][css-writing-modes-4][html-buttons]")
  {
    // The render tree makes the vertical box as wide along its line as the button's borders and padding.
    ResolverFixture fixture {
      u8R"html(<!DOCTYPE html><span id=a style="writing-mode: vertical-rl"><button id=b>V</button></span>)html"};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);
    auto fragments = LayoutBoxTree(tree, BlockLayoutViewportSize);
    const auto *line = FindBlockLayoutFragment(fragments, tree, *fixture.Document->GetElementById(u8"a"));
    const auto *button = FindBlockLayoutFragment(fragments, tree, *fixture.Document->GetElementById(u8"b"));
    REQUIRE(line);
    REQUIRE(button);
    CHECK(button->BorderBoxRect.Height() > 9_lu);
    CHECK(line->BorderBoxRect.Height() == button->BorderBoxRect.Height());
  }

  TEST_CASE("BlockLayout: an inline box in vertical-lr is where its text is in its line",
            "[Layout][BlockLayout][css-writing-modes-4]")
  {
    // Its line's over side is its block end, so its block offset in the line is mirrored, as its text's is.
    // (The render tree's bounding box isn't; KNOWN-ISSUES.md.)
    ResolverFixture fixture {
      u8R"html(<!DOCTYPE html><style>body { margin: 0; font: 16px/20px "Liberation Sans" })html"
      u8R"html(</style><div style="writing-mode: vertical-lr"><span>前</span></div>)html"};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);
    CHECK(DumpFragmentTree(LayoutBoxTree(tree, BlockLayoutViewportSize), tree)
          == u8"(initial containing block) at (0,0) size 800x600\n"
             u8"  html at (0,0) size 800x15.015625\n"
             u8"    body at (0,0) size 800x15.015625\n"
             u8"      div at (0,0) size 20x15.015625\n"
             u8"        line at (0,0) size 20x15.015625\n"
             u8"          span at (2,0) size 17x15.015625\n"
             u8"          \"前\" at (2,0) size 17x15.015625\n");
  }

  TEST_CASE("BlockLayout: inline boxes' edges, right to left", "[Layout][BlockLayout][css-writing-modes-4]")
  {
    // An inline box's margins, borders and padding stay on their own sides, on its first and last lines by
    // its own direction.
    CheckBlockLayoutScenes(
      u8"body { margin: 0 }",
      {u8R"html(<div dir=rtl style="width: 200px">aa <span style="padding-left: 20px; border-left: )html"
       u8R"html(3px solid; margin-left: 7px">bb</span> cc</div>)html",
       u8R"html(<div dir=rtl style="width: 200px">aa <span style="padding-right: 20px; border-right: )html"
       u8R"html(3px solid; margin-right: 7px">bb</span> cc</div>)html",
       u8R"html(<div dir=rtl style="width: 60px">aa <span style="padding-right: 20px; border-right: )html"
       u8R"html(3px solid; margin-right: 7px">bb cc dd ee</span> ff</div>)html",
       u8R"html(<div dir=rtl style="width: 60px">aa <span style="padding-left: 20px; border-left: )html"
       u8R"html(3px solid; margin-left: 7px">bb cc dd ee</span> ff</div>)html",
       u8R"html(<div style="width: 60px">aa <span dir=rtl style="padding-left: 20px; border-left: )html"
       u8R"html(3px solid; margin-left: 7px">bb cc dd ee</span> ff</div>)html",
       u8R"html(<div style="width: 200px">aa <span dir=rtl style="padding-left: 20px; border-left: )html"
       u8R"html(3px solid; margin-left: 7px">bb cc</span> ff</div>)html"});
    // So do an atomic inline-level box's, and a float's.
    CheckBlockLayoutScenes(
      u8"body { margin: 0 } i { display: inline-block; width: 10px; height: 10px }",
      {u8R"html(<div dir=rtl style="width: 200px">aa<i id=i style="margin-left: 20px; margin-right: )html"
       u8R"html(5px; padding-left: 3px"></i>bb</div>)html",
       u8R"html(<div style="width: 200px">aa<span dir=rtl>cc)html"
       u8R"html(<i id=i style="margin-left: 20px; margin-right: 5px; padding-left: 3px"></i>dd)html"
       u8R"html(</span>bb</div>)html",
       u8R"html(<div dir=rtl style="width: 200px">aa<span dir=ltr>cc)html"
       u8R"html(<i id=i style="margin-left: 20px; margin-right: 5px; padding-left: 3px"></i>dd)html"
       u8R"html(</span>bb</div>)html",
       u8R"html(<div dir=rtl style="width: 200px"><i id=i style="margin-left: 20px; margin-right: )html"
       u8R"html(5px; padding-left: 3px"></i></div>)html"});
    CheckBlockLayoutScenes(
      u8"body { margin: 0 } i { float: left; width: 10px; height: 10px }",
      {u8R"html(<div dir=rtl style="width: 200px">aa<i id=i style="margin-left: 20px; margin-right: )html"
       u8R"html(5px; padding-left: 3px"></i>bb</div>)html",
       u8R"html(<div dir=rtl style="width: 200px; display: flow-root">aa)html"
       u8R"html(<i id=i style="margin-left: 20px; margin-right: 5px; padding-left: 3px"></i>bb</div>)html",
       u8R"html(<div dir=rtl style="width: 200px"><i id=i style="margin-left: 20px; margin-right: )html"
       u8R"html(5px; padding-left: 3px"></i><p style="margin: 0">bb</p></div>)html"});
    CheckBlockLayoutScenes(
      u8"body { margin: 0 } i { float: right; width: 10px; height: 10px }",
      {u8R"html(<div dir=rtl style="width: 200px">aa<i id=i style="margin-left: 20px; margin-right: )html"
       u8R"html(5px; padding-left: 3px"></i>bb</div>)html",
       u8R"html(<div dir=rtl style="width: 200px; display: flow-root">aa)html"
       u8R"html(<i id=i style="margin-left: 20px; margin-right: 5px; padding-left: 3px"></i>bb</div>)html",
       u8R"html(<div dir=rtl style="width: 200px"><i id=i style="margin-left: 20px; margin-right: )html"
       u8R"html(5px; padding-left: 3px"></i><p style="margin: 0">bb</p></div>)html"});
    CheckBlockLayoutScenes(
      u8"body { margin: 0 }",
      {u8R"html(<div dir=rtl style="width: 200px"><span id=o style="margin-left: 20px; )html"
       u8R"html(padding-right: 5px; border-right: 2px solid">a)html"
       u8R"html(<span id=i dir=ltr style="margin-left: 7px; padding-right: 3px">b</span>c</span>)html"
       u8R"html(</div>)html",
       u8R"html(<div dir=rtl style="width: 200px; padding: 0 5px 0 15px; border-left: 3px solid">aa )html"
       u8R"html(bb<ul style="margin: 0; padding: 0 20px 0 10px"><li>aa</li></ul></div>)html"});
  }

  TEST_CASE("BlockLayout: baselines in vertical text are from the side its lines are over",
            "[Layout][BlockLayout][css-writing-modes-4:line-directions]")
  {
    CheckBlockLayoutRects(
      u8R"html(.c { writing-mode: vertical-lr; text-orientation: mixed; height: 200px; font: 16)html"
      u8R"html(px/30px 'Liberation Sans' } .b { display: inline-block; margin: 1px 2px 3px 9px;)html"
      u8R"html( padding: 4px 5px 6px 7px; font-size: 24px })html",
      {u8R"html(<div class=c rect="0 0 83 200">x<div class=b rect="9 9 72 36.703125">ab<br>cd</d)html"
       u8R"html(iv><i rect="53 48.703125 17 8">y</i></div>)html",
       u8R"html(<div class=c rect="0 0 96 200">x<table class=b rect="9 9 85 44.703125" style='di)html"
       u8R"html(splay:inline-table;border-spacing:3px'><tr><td>ab<tr><td>cd</table><i rect="42 5)html"
       u8R"html(6.703125 17 8">y</i></div>)html",
       u8R"html(<div class=c rect="0 0 63 200">x<div class=b rect="9 9 52 46.703125"><p style='m)html"
       u8R"html(argin:5px'>ab</p></div><i rect="28 58.703125 17 8">y</i></div>)html",
       u8R"html(<div class=c rect="0 0 53 200" style='display:flex;align-items:baseline'><div re)html"
       u8R"html(ct="16 0 30 15" style='font-size:30px'>x</div><div rect="9 16 42 36.703125" clas)html"
       u8R"html(s=b>ab</div><div rect="16 55.703125 30 8">y</div></div>)html",
       u8R"html(<div class=c rect="0 0 67 200" style='display:flex;align-items:last baseline'><d)html"
       u8R"html(iv rect="0 0 60 15" style='font-size:30px'>x<br>x</div><div rect="23 16 42 36.70)html"
       u8R"html(3125" class=b>ab</div><div rect="30 55.703125 30 0" style='padding-left:30px'></)html"
       u8R"html(div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { writing-mode: vertical-lr; text-orientation: sideways; height: 200px; font:)html"
      u8R"html( 16px/30px 'Liberation Sans' } .b { display: inline-block; margin: 1px 2px 3px 9)html"
      u8R"html(px; padding: 4px 5px 6px 7px; font-size: 24px })html",
      {u8R"html(<div class=c rect="0 0 83 200">x<div class=b rect="9 9 72 36.703125">ab<br>cd</d)html"
       u8R"html(iv><i rect="50 48.703125 17 8">y</i></div>)html",
       u8R"html(<div class=c rect="0 0 53 200">x<div class=b rect="9 9 42 36.703125" style='disp)html"
       u8R"html(lay:inline-flex'>ab</div><i rect="20 48.703125 17 8">y</i></div>)html",
       u8R"html(<div class=c rect="0 0 53 200">x<div class=b rect="9 9 42 36.703125" style='disp)html"
       u8R"html(lay:inline-grid'>ab</div><i rect="20 48.703125 17 8">y</i></div>)html",
       u8R"html(<div class=c rect="0 0 96 200">x<table class=b rect="9 9 85 44.703125" style='di)html"
       u8R"html(splay:inline-table;border-spacing:3px'><tr><td>ab<tr><td>cd</table><i rect="47 5)html"
       u8R"html(6.703125 17 8">y</i></div>)html",
       u8R"html(<div class=c rect="0 0 63 200">x<div class=b rect="19 9 42 36.703125" style='ove)html"
       u8R"html(rflow:hidden'>ab</div><i rect="7 48.703125 17 8">y</i></div>)html",
       u8R"html(<div class=c rect="0 0 63 200">x<div class=b rect="9 9 52 46.703125"><p style='m)html"
       u8R"html(argin:5px'>ab</p></div><i rect="25 58.703125 17 8">y</i></div>)html",
       u8R"html(<div class=c rect="0 0 53 200" style='display:flex;align-items:baseline'><div re)html"
       u8R"html(ct="18 0 30 15" style='font-size:30px'>x</div><div rect="9 16 42 36.703125" clas)html"
       u8R"html(s=b>ab</div><div rect="13 55.703125 30 8">y</div></div>)html",
       u8R"html(<div class=c rect="0 0 65 200" style='display:flex;align-items:last baseline'><d)html"
       u8R"html(iv rect="0 0 60 15" style='font-size:30px'>x<br>x</div><div rect="21 16 42 36.70)html"
       u8R"html(3125" class=b>ab</div><div rect="35 55.703125 30 0" style='padding-left:30px'></)html"
       u8R"html(div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { writing-mode: vertical-rl; text-orientation: mixed; height: 200px; font: 16)html"
      u8R"html(px/30px 'Liberation Sans' } .b { display: inline-block; margin: 1px 2px 3px 9px;)html"
      u8R"html( padding: 4px 5px 6px 7px; font-size: 24px })html",
      {u8R"html(<div class=c rect="0 0 83 200">x<div class=b rect="9 9 72 36.703125">ab<br>cd</d)html"
       u8R"html(iv><i rect="23 48.703125 17 8">y</i></div>)html",
       u8R"html(<div class=c rect="0 0 96 200">x<table class=b rect="9 9 85 44.703125" style='di)html"
       u8R"html(splay:inline-table;border-spacing:3px'><tr><td>ab<tr><td>cd</table><i rect="47 5)html"
       u8R"html(6.703125 17 8">y</i></div>)html",
       u8R"html(<div class=c rect="0 0 63 200">x<div class=b rect="9 9 52 46.703125"><p style='m)html"
       u8R"html(argin:5px'>ab</p></div><i rect="28 58.703125 17 8">y</i></div>)html",
       u8R"html(<div class=c rect="0 0 53 200" style='display:flex;align-items:baseline'><div re)html"
       u8R"html(ct="16 0 30 15" style='font-size:30px'>x</div><div rect="9 16 42 36.703125" clas)html"
       u8R"html(s=b>ab</div><div rect="16 55.703125 30 8">y</div></div>)html",
       u8R"html(<div class=c rect="0 0 76 200" style='display:flex;align-items:last baseline'><d)html"
       u8R"html(iv rect="16 0 60 15" style='font-size:30px'>x<br>x</div><div rect="9 16 42 36.70)html"
       u8R"html(3125" class=b>ab</div><div rect="16 55.703125 30 0" style='padding-left:30px'></)html"
       u8R"html(div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { writing-mode: vertical-rl; text-orientation: sideways; height: 200px; font:)html"
      u8R"html( 16px/30px 'Liberation Sans' } .b { display: inline-block; margin: 1px 2px 3px 9)html"
      u8R"html(px; padding: 4px 5px 6px 7px; font-size: 24px })html",
      {u8R"html(<div class=c rect="0 0 83 200">x<div class=b rect="9 9 72 36.703125">ab<br>cd</d)html"
       u8R"html(iv><i rect="20 48.703125 17 8">y</i></div>)html",
       u8R"html(<div class=c rect="0 0 53 200">x<div class=b rect="9 9 42 36.703125" style='disp)html"
       u8R"html(lay:inline-flex'>ab</div><i rect="20 48.703125 17 8">y</i></div>)html",
       u8R"html(<div class=c rect="0 0 53 200">x<div class=b rect="9 9 42 36.703125" style='disp)html"
       u8R"html(lay:inline-grid'>ab</div><i rect="20 48.703125 17 8">y</i></div>)html",
       u8R"html(<div class=c rect="0 0 96 200">x<table class=b rect="9 9 85 44.703125" style='di)html"
       u8R"html(splay:inline-table;border-spacing:3px'><tr><td>ab<tr><td>cd</table><i rect="52 5)html"
       u8R"html(6.703125 17 8">y</i></div>)html",
       u8R"html(<div class=c rect="0 0 63 200">x<div class=b rect="19 9 42 36.703125" style='ove)html"
       u8R"html(rflow:hidden'>ab</div><i rect="7 48.703125 17 8">y</i></div>)html",
       u8R"html(<div class=c rect="0 0 63 200">x<div class=b rect="9 9 52 46.703125"><p style='m)html"
       u8R"html(argin:5px'>ab</p></div><i rect="25 58.703125 17 8">y</i></div>)html",
       u8R"html(<div class=c rect="0 0 53 200" style='display:flex;align-items:baseline'><div re)html"
       u8R"html(ct="18 0 30 15" style='font-size:30px'>x</div><div rect="9 16 42 36.703125" clas)html"
       u8R"html(s=b>ab</div><div rect="13 55.703125 30 8">y</div></div>)html",
       u8R"html(<div class=c rect="0 0 78 200" style='display:flex;align-items:last baseline'><d)html"
       u8R"html(iv rect="18 0 60 15" style='font-size:30px'>x<br>x</div><div rect="9 16 42 36.70)html"
       u8R"html(3125" class=b>ab</div><div rect="23 55.703125 30 0" style='padding-left:30px'></)html"
       u8R"html(div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { writing-mode: sideways-lr; text-orientation: mixed; height: 200px; font: 16)html"
      u8R"html(px/30px 'Liberation Sans' } .b { display: inline-block; margin: 1px 2px 3px 9px;)html"
      u8R"html( padding: 4px 5px 6px 7px; font-size: 24px })html",
      {u8R"html(<div class=c rect="0 0 83 200">x<div class=b rect="9 152.29688 72 36.703125">ab<)html"
       u8R"html(br>cd</div><i rect="55 143.29688 17 8">y</i></div>)html",
       u8R"html(<div class=c rect="0 0 53 200">x<div class=b rect="9 152.29688 42 36.703125" sty)html"
       u8R"html(le='display:inline-flex'>ab</div><i rect="25 143.29688 17 8">y</i></div>)html",
       u8R"html(<div class=c rect="0 0 53 200">x<div class=b rect="9 152.29688 42 36.703125" sty)html"
       u8R"html(le='display:inline-grid'>ab</div><i rect="25 143.29688 17 8">y</i></div>)html",
       u8R"html(<div class=c rect="0 0 96 200">x<table class=b rect="9 144.29688 85 44.703125" s)html"
       u8R"html(tyle='display:inline-table;border-spacing:3px'><tr><td>ab<tr><td>cd</table><i re)html"
       u8R"html(ct="36 135.29688 17 8">y</i></div>)html",
       u8R"html(<div class=c rect="0 0 63 200">x<div class=b rect="9 152.29688 42 36.703125" sty)html"
       u8R"html(le='overflow:hidden'>ab</div><i rect="39 143.29688 17 8">y</i></div>)html",
       u8R"html(<div class=c rect="0 0 63 200">x<div class=b rect="9 142.29688 52 46.703125"><p )html"
       u8R"html(style='margin:5px'>ab</p></div><i rect="30 133.29688 17 8">y</i></div>)html",
       u8R"html(<div class=c rect="0 0 53 200" style='display:flex;align-items:baseline'><div re)html"
       u8R"html(ct="14 185 30 15" style='font-size:30px'>x</div><div rect="9 145.29688 42 36.703)html"
       u8R"html(125" class=b>ab</div><div rect="19 136.29688 30 8">y</div></div>)html",
       u8R"html(<div class=c rect="0 0 69 200" style='display:flex;align-items:last baseline'><d)html"
       u8R"html(iv rect="0 185 60 15" style='font-size:30px'>x<br>x</div><div rect="25 145.29688)html"
       u8R"html( 42 36.703125" class=b>ab</div><div rect="25 144.29688 30 0" style='padding-left)html"
       u8R"html(:30px'></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { writing-mode: sideways-lr; text-orientation: sideways; height: 200px; font:)html"
      u8R"html( 16px/30px 'Liberation Sans' } .b { display: inline-block; margin: 1px 2px 3px 9)html"
      u8R"html(px; padding: 4px 5px 6px 7px; font-size: 24px })html",
      {u8R"html(<div class=c rect="0 0 83 200">x<div class=b rect="9 152.29688 72 36.703125">ab<)html"
       u8R"html(br>cd</div><i rect="55 143.29688 17 8">y</i></div>)html",
       u8R"html(<div class=c rect="0 0 53 200">x<div class=b rect="9 152.29688 42 36.703125" sty)html"
       u8R"html(le='display:inline-flex'>ab</div><i rect="25 143.29688 17 8">y</i></div>)html",
       u8R"html(<div class=c rect="0 0 53 200">x<div class=b rect="9 152.29688 42 36.703125" sty)html"
       u8R"html(le='display:inline-grid'>ab</div><i rect="25 143.29688 17 8">y</i></div>)html",
       u8R"html(<div class=c rect="0 0 96 200">x<table class=b rect="9 144.29688 85 44.703125" s)html"
       u8R"html(tyle='display:inline-table;border-spacing:3px'><tr><td>ab<tr><td>cd</table><i re)html"
       u8R"html(ct="36 135.29688 17 8">y</i></div>)html",
       u8R"html(<div class=c rect="0 0 63 200">x<div class=b rect="9 152.29688 42 36.703125" sty)html"
       u8R"html(le='overflow:hidden'>ab</div><i rect="39 143.29688 17 8">y</i></div>)html",
       u8R"html(<div class=c rect="0 0 63 200">x<div class=b rect="9 142.29688 52 46.703125"><p )html"
       u8R"html(style='margin:5px'>ab</p></div><i rect="30 133.29688 17 8">y</i></div>)html",
       u8R"html(<div class=c rect="0 0 53 200" style='display:flex;align-items:baseline'><div re)html"
       u8R"html(ct="14 185 30 15" style='font-size:30px'>x</div><div rect="9 145.29688 42 36.703)html"
       u8R"html(125" class=b>ab</div><div rect="19 136.29688 30 8">y</div></div>)html",
       u8R"html(<div class=c rect="0 0 69 200" style='display:flex;align-items:last baseline'><d)html"
       u8R"html(iv rect="0 185 60 15" style='font-size:30px'>x<br>x</div><div rect="25 145.29688)html"
       u8R"html( 42 36.703125" class=b>ab</div><div rect="25 144.29688 30 0" style='padding-left)html"
       u8R"html(:30px'></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { writing-mode: sideways-rl; text-orientation: mixed; height: 200px; font: 16)html"
      u8R"html(px/30px 'Liberation Sans' } .b { display: inline-block; margin: 1px 2px 3px 9px;)html"
      u8R"html( padding: 4px 5px 6px 7px; font-size: 24px })html",
      {u8R"html(<div class=c rect="0 0 83 200">x<div class=b rect="9 9 72 36.703125">ab<br>cd</d)html"
       u8R"html(iv><i rect="20 48.703125 17 8">y</i></div>)html",
       u8R"html(<div class=c rect="0 0 53 200">x<div class=b rect="9 9 42 36.703125" style='disp)html"
       u8R"html(lay:inline-flex'>ab</div><i rect="20 48.703125 17 8">y</i></div>)html",
       u8R"html(<div class=c rect="0 0 53 200">x<div class=b rect="9 9 42 36.703125" style='disp)html"
       u8R"html(lay:inline-grid'>ab</div><i rect="20 48.703125 17 8">y</i></div>)html",
       u8R"html(<div class=c rect="0 0 96 200">x<table class=b rect="9 9 85 44.703125" style='di)html"
       u8R"html(splay:inline-table;border-spacing:3px'><tr><td>ab<tr><td>cd</table><i rect="52 5)html"
       u8R"html(6.703125 17 8">y</i></div>)html",
       u8R"html(<div class=c rect="0 0 63 200">x<div class=b rect="19 9 42 36.703125" style='ove)html"
       u8R"html(rflow:hidden'>ab</div><i rect="7 48.703125 17 8">y</i></div>)html",
       u8R"html(<div class=c rect="0 0 63 200">x<div class=b rect="9 9 52 46.703125"><p style='m)html"
       u8R"html(argin:5px'>ab</p></div><i rect="25 58.703125 17 8">y</i></div>)html",
       u8R"html(<div class=c rect="0 0 53 200" style='display:flex;align-items:baseline'><div re)html"
       u8R"html(ct="18 0 30 15" style='font-size:30px'>x</div><div rect="9 16 42 36.703125" clas)html"
       u8R"html(s=b>ab</div><div rect="13 55.703125 30 8">y</div></div>)html",
       u8R"html(<div class=c rect="0 0 78 200" style='display:flex;align-items:last baseline'><d)html"
       u8R"html(iv rect="18 0 60 15" style='font-size:30px'>x<br>x</div><div rect="9 16 42 36.70)html"
       u8R"html(3125" class=b>ab</div><div rect="23 55.703125 30 0" style='padding-left:30px'></)html"
       u8R"html(div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { writing-mode: sideways-rl; text-orientation: sideways; height: 200px; font:)html"
      u8R"html( 16px/30px 'Liberation Sans' } .b { display: inline-block; margin: 1px 2px 3px 9)html"
      u8R"html(px; padding: 4px 5px 6px 7px; font-size: 24px })html",
      {u8R"html(<div class=c rect="0 0 83 200">x<div class=b rect="9 9 72 36.703125">ab<br>cd</d)html"
       u8R"html(iv><i rect="20 48.703125 17 8">y</i></div>)html",
       u8R"html(<div class=c rect="0 0 53 200">x<div class=b rect="9 9 42 36.703125" style='disp)html"
       u8R"html(lay:inline-flex'>ab</div><i rect="20 48.703125 17 8">y</i></div>)html",
       u8R"html(<div class=c rect="0 0 53 200">x<div class=b rect="9 9 42 36.703125" style='disp)html"
       u8R"html(lay:inline-grid'>ab</div><i rect="20 48.703125 17 8">y</i></div>)html",
       u8R"html(<div class=c rect="0 0 96 200">x<table class=b rect="9 9 85 44.703125" style='di)html"
       u8R"html(splay:inline-table;border-spacing:3px'><tr><td>ab<tr><td>cd</table><i rect="52 5)html"
       u8R"html(6.703125 17 8">y</i></div>)html",
       u8R"html(<div class=c rect="0 0 63 200">x<div class=b rect="19 9 42 36.703125" style='ove)html"
       u8R"html(rflow:hidden'>ab</div><i rect="7 48.703125 17 8">y</i></div>)html",
       u8R"html(<div class=c rect="0 0 63 200">x<div class=b rect="9 9 52 46.703125"><p style='m)html"
       u8R"html(argin:5px'>ab</p></div><i rect="25 58.703125 17 8">y</i></div>)html",
       u8R"html(<div class=c rect="0 0 53 200" style='display:flex;align-items:baseline'><div re)html"
       u8R"html(ct="18 0 30 15" style='font-size:30px'>x</div><div rect="9 16 42 36.703125" clas)html"
       u8R"html(s=b>ab</div><div rect="13 55.703125 30 8">y</div></div>)html",
       u8R"html(<div class=c rect="0 0 78 200" style='display:flex;align-items:last baseline'><d)html"
       u8R"html(iv rect="18 0 60 15" style='font-size:30px'>x<br>x</div><div rect="9 16 42 36.70)html"
       u8R"html(3125" class=b>ab</div><div rect="23 55.703125 30 0" style='padding-left:30px'></)html"
       u8R"html(div></div>)html"});
  }

  TEST_CASE("BlockLayout: absolutely positioned boxes in orthogonal flows in their containing block",
            "[Layout][BlockLayout][css-writing-modes-4:orthogonal-flows]")
  {
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: horizontal-tb } .a { position: absolute; le)html"
      u8R"html(ft: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position)html"
      u8R"html(: absolute; position-anchor: --a;  } .m { border: solid; border-width: 1px 3px 5)html"
      u8R"html(px 7px; padding: 2px 4px 6px 8px; writing-mode: vertical-rl } .q { position: abs)html"
      u8R"html(olute; padding: 5%; width: 30px; height: 20px })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=m rect="24 6 32 19">x<div class=q rec)html"
       u8R"html(t="-14 9 53 43"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: horizontal-tb } .a { position: absolute; le)html"
      u8R"html(ft: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position)html"
      u8R"html(: absolute; position-anchor: --a;  } .m { border: solid; border-width: 1px 3px 5)html"
      u8R"html(px 7px; padding: 2px 4px 6px 8px; writing-mode: vertical-rl } .q { position: abs)html"
      u8R"html(olute; width: 30px; height: 20px; left: 10px; bottom: 20px })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=m rect="24 6 32 19">x<div class=q rec)html"
       u8R"html(t="14 141 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: horizontal-tb } .a { position: absolute; le)html"
      u8R"html(ft: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position)html"
      u8R"html(: absolute; position-anchor: --a; position-area: right bottom; width: 20px; heig)html"
      u8R"html(ht: 10px } .m { border: solid; border-width: 1px 3px 5px 7px; padding: 2px 4px 6)html"
      u8R"html(px 8px; writing-mode: vertical-rl } .n { anchor-name: --a; width: 20px; height: )html"
      u8R"html(10px; margin: 3px 5px 7px 9px } .a { anchor-name: none })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=m rect="24 6 56 34"><div class=n rect="48 12 20 10"></div></div><div class=p re)html"
       u8R"html(ct="68 22 20 10"></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: vertical-rl } .a { position: absolute; left)html"
      u8R"html(: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: )html"
      u8R"html(absolute; position-anchor: --a;  } .m { border: solid; border-width: 1px 3px 5px)html"
      u8R"html( 7px; padding: 2px 4px 6px 8px; writing-mode: vertical-rl } .q { position: absol)html"
      u8R"html(ute; padding: 5%; width: 30px; height: 20px })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=m rect="192 6 32 160">x<div class=q r)html"
       u8R"html(ect="159 9 48 38"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: vertical-rl } .a { position: absolute; left)html"
      u8R"html(: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: )html"
      u8R"html(absolute; position-anchor: --a;  } .m { border: solid; border-width: 1px 3px 5px)html"
      u8R"html( 7px; padding: 2px 4px 6px 8px; writing-mode: vertical-rl } .q { position: absol)html"
      u8R"html(ute; width: 30px; height: 20px; left: 10px; bottom: 20px })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=m rect="192 6 32 160">x<div class=q r)html"
       u8R"html(ect="14 141 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: vertical-rl } .a { position: absolute; left)html"
      u8R"html(: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: )html"
      u8R"html(absolute; position-anchor: --a; position-area: right bottom; width: 20px; height)html"
      u8R"html(: 10px } .m { border: solid; border-width: 1px 3px 5px 7px; padding: 2px 4px 6px)html"
      u8R"html( 8px; writing-mode: vertical-rl } .n { anchor-name: --a; width: 20px; height: 10)html"
      u8R"html(px; margin: 3px 5px 7px 9px } .a { anchor-name: none })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=m rect="168 6 56 160"><div class=n rect="192 12 20 10"></div></div><div class=p)html"
       u8R"html( rect="212 22 20 10"></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; direction: rtl } .a { position: absolute; left: 60px; top)html"
      u8R"html(: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: absolute; p)html"
      u8R"html(osition-anchor: --a;  } .m { border: solid; border-width: 1px 3px 5px 7px; paddi)html"
      u8R"html(ng: 2px 4px 6px 8px; writing-mode: vertical-rl } .q { position: absolute; paddin)html"
      u8R"html(g: 5%; width: 30px; height: 20px })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=m rect="192 6 32 19">x<div class=q re)html"
       u8R"html(ct="154 -29 53 43"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; direction: rtl } .a { position: absolute; left: 60px; top)html"
      u8R"html(: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: absolute; p)html"
      u8R"html(osition-anchor: --a;  } .m { border: solid; border-width: 1px 3px 5px 7px; paddi)html"
      u8R"html(ng: 2px 4px 6px 8px; writing-mode: vertical-rl } .q { position: absolute; width:)html"
      u8R"html( 30px; height: 20px; left: 10px; bottom: 20px })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=m rect="192 6 32 19">x<div class=q re)html"
       u8R"html(ct="14 141 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; direction: rtl } .a { position: absolute; left: 60px; top)html"
      u8R"html(: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: absolute; p)html"
      u8R"html(osition-anchor: --a; position-area: right bottom; width: 20px; height: 10px } .m)html"
      u8R"html( { border: solid; border-width: 1px 3px 5px 7px; padding: 2px 4px 6px 8px; writi)html"
      u8R"html(ng-mode: vertical-rl } .n { anchor-name: --a; width: 20px; height: 10px; margin:)html"
      u8R"html( 3px 5px 7px 9px } .a { anchor-name: none })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=m rect="168 6 56 34"><div class=n rect="192 12 20 10"></div></div><div class=p )html"
       u8R"html(rect="212 22 20 10"></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: horizontal-tb } .a { position: absolute; le)html"
      u8R"html(ft: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position)html"
      u8R"html(: absolute; position-anchor: --a;  } .m { border: solid; border-width: 1px 3px 5)html"
      u8R"html(px 7px; padding: 2px 4px 6px 8px; writing-mode: vertical-lr } .q { position: abs)html"
      u8R"html(olute; padding: 5%; width: 30px; height: 20px })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=m rect="24 6 32 19">x<div class=q rec)html"
       u8R"html(t="49 9 53 43"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: horizontal-tb } .a { position: absolute; le)html"
      u8R"html(ft: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position)html"
      u8R"html(: absolute; position-anchor: --a;  } .m { border: solid; border-width: 1px 3px 5)html"
      u8R"html(px 7px; padding: 2px 4px 6px 8px; writing-mode: vertical-lr } .q { position: abs)html"
      u8R"html(olute; width: 30px; height: 20px; left: 10px; bottom: 20px })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=m rect="24 6 32 19">x<div class=q rec)html"
       u8R"html(t="14 141 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: horizontal-tb } .a { position: absolute; le)html"
      u8R"html(ft: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position)html"
      u8R"html(: absolute; position-anchor: --a; position-area: right bottom; width: 20px; heig)html"
      u8R"html(ht: 10px } .m { border: solid; border-width: 1px 3px 5px 7px; padding: 2px 4px 6)html"
      u8R"html(px 8px; writing-mode: vertical-lr } .n { anchor-name: --a; width: 20px; height: )html"
      u8R"html(10px; margin: 3px 5px 7px 9px } .a { anchor-name: none })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=m rect="24 6 56 34"><div class=n rect="48 12 20 10"></div></div><div class=p re)html"
       u8R"html(ct="68 22 20 10"></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: vertical-rl } .a { position: absolute; left)html"
      u8R"html(: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: )html"
      u8R"html(absolute; position-anchor: --a;  } .m { border: solid; border-width: 1px 3px 5px)html"
      u8R"html( 7px; padding: 2px 4px 6px 8px; writing-mode: vertical-lr } .q { position: absol)html"
      u8R"html(ute; padding: 5%; width: 30px; height: 20px })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=m rect="192 6 32 160">x<div class=q r)html"
       u8R"html(ect="217 9 48 38"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: vertical-rl } .a { position: absolute; left)html"
      u8R"html(: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: )html"
      u8R"html(absolute; position-anchor: --a;  } .m { border: solid; border-width: 1px 3px 5px)html"
      u8R"html( 7px; padding: 2px 4px 6px 8px; writing-mode: vertical-lr } .q { position: absol)html"
      u8R"html(ute; width: 30px; height: 20px; left: 10px; bottom: 20px })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=m rect="192 6 32 160">x<div class=q r)html"
       u8R"html(ect="14 141 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: vertical-rl } .a { position: absolute; left)html"
      u8R"html(: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: )html"
      u8R"html(absolute; position-anchor: --a; position-area: right bottom; width: 20px; height)html"
      u8R"html(: 10px } .m { border: solid; border-width: 1px 3px 5px 7px; padding: 2px 4px 6px)html"
      u8R"html( 8px; writing-mode: vertical-lr } .n { anchor-name: --a; width: 20px; height: 10)html"
      u8R"html(px; margin: 3px 5px 7px 9px } .a { anchor-name: none })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=m rect="168 6 56 160"><div class=n rect="192 12 20 10"></div></div><div class=p)html"
       u8R"html( rect="212 22 20 10"></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; direction: rtl } .a { position: absolute; left: 60px; top)html"
      u8R"html(: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: absolute; p)html"
      u8R"html(osition-anchor: --a;  } .m { border: solid; border-width: 1px 3px 5px 7px; paddi)html"
      u8R"html(ng: 2px 4px 6px 8px; writing-mode: vertical-lr } .q { position: absolute; paddin)html"
      u8R"html(g: 5%; width: 30px; height: 20px })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=m rect="192 6 32 19">x<div class=q re)html"
       u8R"html(ct="217 -29 53 43"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; direction: rtl } .a { position: absolute; left: 60px; top)html"
      u8R"html(: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: absolute; p)html"
      u8R"html(osition-anchor: --a;  } .m { border: solid; border-width: 1px 3px 5px 7px; paddi)html"
      u8R"html(ng: 2px 4px 6px 8px; writing-mode: vertical-lr } .q { position: absolute; width:)html"
      u8R"html( 30px; height: 20px; left: 10px; bottom: 20px })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=m rect="192 6 32 19">x<div class=q re)html"
       u8R"html(ct="14 141 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; direction: rtl } .a { position: absolute; left: 60px; top)html"
      u8R"html(: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: absolute; p)html"
      u8R"html(osition-anchor: --a; position-area: right bottom; width: 20px; height: 10px } .m)html"
      u8R"html( { border: solid; border-width: 1px 3px 5px 7px; padding: 2px 4px 6px 8px; writi)html"
      u8R"html(ng-mode: vertical-lr } .n { anchor-name: --a; width: 20px; height: 10px; margin:)html"
      u8R"html( 3px 5px 7px 9px } .a { anchor-name: none })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=m rect="168 6 56 34"><div class=n rect="192 12 20 10"></div></div><div class=p )html"
       u8R"html(rect="212 22 20 10"></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: horizontal-tb } .a { position: absolute; le)html"
      u8R"html(ft: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position)html"
      u8R"html(: absolute; position-anchor: --a;  } .m { border: solid; border-width: 1px 3px 5)html"
      u8R"html(px 7px; padding: 2px 4px 6px 8px; writing-mode: horizontal-tb } .q { position: a)html"
      u8R"html(bsolute; padding: 5%; width: 30px; height: 20px })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=m rect="24 6 200 24">x<div class=q re)html"
       u8R"html(ct="39 19 53 43"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: horizontal-tb } .a { position: absolute; le)html"
      u8R"html(ft: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position)html"
      u8R"html(: absolute; position-anchor: --a;  } .m { border: solid; border-width: 1px 3px 5)html"
      u8R"html(px 7px; padding: 2px 4px 6px 8px; writing-mode: horizontal-tb } .q { position: a)html"
      u8R"html(bsolute; width: 30px; height: 20px; left: 10px; bottom: 20px })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=m rect="24 6 200 24">x<div class=q re)html"
       u8R"html(ct="14 141 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: horizontal-tb } .a { position: absolute; le)html"
      u8R"html(ft: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position)html"
      u8R"html(: absolute; position-anchor: --a; position-area: right bottom; width: 20px; heig)html"
      u8R"html(ht: 10px } .m { border: solid; border-width: 1px 3px 5px 7px; padding: 2px 4px 6)html"
      u8R"html(px 8px; writing-mode: horizontal-tb } .n { anchor-name: --a; width: 20px; height)html"
      u8R"html(: 10px; margin: 3px 5px 7px 9px } .a { anchor-name: none })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=m rect="24 6 200 34"><div class=n rect="48 12 20 10"></div></div><div class=p r)html"
       u8R"html(ect="68 22 20 10"></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: vertical-rl } .a { position: absolute; left)html"
      u8R"html(: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: )html"
      u8R"html(absolute; position-anchor: --a;  } .m { border: solid; border-width: 1px 3px 5px)html"
      u8R"html( 7px; padding: 2px 4px 6px 8px; writing-mode: horizontal-tb } .q { position: abs)html"
      u8R"html(olute; padding: 5%; width: 30px; height: 20px })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=m rect="197 6 27 24">x<div class=q re)html"
       u8R"html(ct="212 19 48 38"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: vertical-rl } .a { position: absolute; left)html"
      u8R"html(: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: )html"
      u8R"html(absolute; position-anchor: --a;  } .m { border: solid; border-width: 1px 3px 5px)html"
      u8R"html( 7px; padding: 2px 4px 6px 8px; writing-mode: horizontal-tb } .q { position: abs)html"
      u8R"html(olute; width: 30px; height: 20px; left: 10px; bottom: 20px })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=m rect="197 6 27 24">x<div class=q re)html"
       u8R"html(ct="14 141 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: vertical-rl } .a { position: absolute; left)html"
      u8R"html(: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: )html"
      u8R"html(absolute; position-anchor: --a; position-area: right bottom; width: 20px; height)html"
      u8R"html(: 10px } .m { border: solid; border-width: 1px 3px 5px 7px; padding: 2px 4px 6px)html"
      u8R"html( 8px; writing-mode: horizontal-tb } .n { anchor-name: --a; width: 20px; height: )html"
      u8R"html(10px; margin: 3px 5px 7px 9px } .a { anchor-name: none })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=m rect="168 6 56 34"><div class=n rect="192 12 20 10"></div></div><div class=p )html"
       u8R"html(rect="212 22 20 10"></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; direction: rtl } .a { position: absolute; left: 60px; top)html"
      u8R"html(: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: absolute; p)html"
      u8R"html(osition-anchor: --a;  } .m { border: solid; border-width: 1px 3px 5px 7px; paddi)html"
      u8R"html(ng: 2px 4px 6px 8px; writing-mode: horizontal-tb } .q { position: absolute; padd)html"
      u8R"html(ing: 5%; width: 30px; height: 20px })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=m rect="24 6 200 24">x<div class=q re)html"
       u8R"html(ct="164 19 53 43"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; direction: rtl } .a { position: absolute; left: 60px; top)html"
      u8R"html(: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: absolute; p)html"
      u8R"html(osition-anchor: --a;  } .m { border: solid; border-width: 1px 3px 5px 7px; paddi)html"
      u8R"html(ng: 2px 4px 6px 8px; writing-mode: horizontal-tb } .q { position: absolute; widt)html"
      u8R"html(h: 30px; height: 20px; left: 10px; bottom: 20px })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=m rect="24 6 200 24">x<div class=q re)html"
       u8R"html(ct="14 141 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; direction: rtl } .a { position: absolute; left: 60px; top)html"
      u8R"html(: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: absolute; p)html"
      u8R"html(osition-anchor: --a; position-area: right bottom; width: 20px; height: 10px } .m)html"
      u8R"html( { border: solid; border-width: 1px 3px 5px 7px; padding: 2px 4px 6px 8px; writi)html"
      u8R"html(ng-mode: horizontal-tb } .n { anchor-name: --a; width: 20px; height: 10px; margi)html"
      u8R"html(n: 3px 5px 7px 9px } .a { anchor-name: none })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=m rect="24 6 200 34"><div class=n rect="192 12 20 10"></div></div><div class=p )html"
       u8R"html(rect="212 22 20 10"></div></div>)html"});
  }

  TEST_CASE("BlockLayout: boxes in orthogonal flows are as wide as the nearest limit on their height",
            "[Layout][BlockLayout][css-writing-modes-4:orthogonal-auto]")
  {
    // Chrome only goes by the viewport's.
    CheckBlockLayoutRects(
      u8R"html(.scroller { font-family: Ahem;  font-size: 10px; line-height: 10px; height: 8ch;)html"
      u8R"html( width: 300px;  overflow: hidden; color: transparent; position: relative;  paddi)html"
      u8R"html(ng: 1ch 0; } .parent { padding-bottom: 2ch; }  .ortho { writing-mode: vertical-r)html"
      u8R"html(l; } span {  background: green; display: inline-block;  } .red {  position: abso)html"
      u8R"html(lute; background: red; left: 0; top: 1ch; writing-mode: vertical-rl; z-index: -1)html"
      u8R"html(; })html",
      {u8R"html(<p>Test passes if there is a <strong>green rectangle</strong> below and <strong>)html"
       u8R"html(no red</strong>. <div class=scroller rect="0 30 300 100"> <aside class=red rect=)html"
       u8R"html("0 40 10 10">0</aside> <div class=parent rect="0 40 300 100"> <div class=ortho r)html"
       u8R"html(ect="0 40 20 80">0 0 0 0 <span rect="0 40 10 10">0</span> 0 0 0</div> </div> </d)html"
       u8R"html(iv>)html"});
    CheckBlockLayoutRects(
      u8R"html(.scroller { font-family: Ahem;  font-size: 10px; line-height: 10px; height: 8ch;)html"
      u8R"html( width: 300px;  overflow: hidden; color: transparent; position: relative;  } .pa)html"
      u8R"html(rent { padding-bottom: 2ch; }  .ortho { writing-mode: vertical-rl; } span {  bac)html"
      u8R"html(kground: green; display: inline-block;  } .red {  position: absolute; background)html"
      u8R"html(: red; left: 0; writing-mode: vertical-rl; z-index: -1; top: 1ch; } .spacer {  h)html"
      u8R"html(eight: 1ch; width: 100%; })html",
      {u8R"html(<p>Test passes if there is a <strong>green rectangle</strong> below and <strong>)html"
       u8R"html(no red</strong>. <div class=scroller rect="0 30 300 80"> <aside class=red rect=")html"
       u8R"html(0 40 10 10">0</aside> <div class=parent rect="0 30 300 110"> <aside class=spacer)html"
       u8R"html( rect="0 30 300 10"></aside> <div class=ortho rect="0 40 20 80">0 0 0 0 <span re)html"
       u8R"html(ct="0 40 10 10">0</span> 0 0 0</div> </div> </div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.scroller { font-family: Ahem;  font-size: 10px; line-height: 10px; height: 4ch;)html"
      u8R"html( min-height: 8ch; width: 300px;  overflow: hidden; color: transparent; position:)html"
      u8R"html( relative;  padding: 1ch 0; } .parent { padding-bottom: 2ch; }  .ortho { writing)html"
      u8R"html(-mode: vertical-rl; } span {  background: green; display: inline-block;  } .red )html"
      u8R"html({  position: absolute; background: red; left: 0; top: 1ch; writing-mode: vertica)html"
      u8R"html(l-rl; z-index: -1; })html",
      {u8R"html(<p>Test passes if there is a <strong>green rectangle</strong> below and <strong>)html"
       u8R"html(no red</strong>. <div class=scroller rect="0 30 300 100"> <aside class=red rect=)html"
       u8R"html("0 40 10 10">0</aside> <div class=parent rect="0 40 300 100"> <div class=ortho r)html"
       u8R"html(ect="0 40 20 80">0 0 0 0 <span rect="0 40 10 10">0</span> 0 0 0</div> </div> </d)html"
       u8R"html(iv>)html"});
    CheckBlockLayoutRects(
      u8R"html(.scroller { font-family: Ahem;  font-size: 10px; line-height: 10px; height: 4ch;)html"
      u8R"html( min-height: 8ch; width: 300px;  overflow: hidden; color: transparent; position:)html"
      u8R"html( relative;  } .parent { padding-bottom: 2ch; }  .ortho { writing-mode: vertical-)html"
      u8R"html(rl; } span {  background: green; display: inline-block;  } .red {  position: abs)html"
      u8R"html(olute; background: red; left: 0; writing-mode: vertical-rl; z-index: -1; top: 1c)html"
      u8R"html(h; } .spacer {  height: 1ch; width: 100%; })html",
      {u8R"html(<p>Test passes if there is a <strong>green rectangle</strong> below and <strong>)html"
       u8R"html(no red</strong>. <div class=scroller rect="0 30 300 80"> <aside class=red rect=")html"
       u8R"html(0 40 10 10">0</aside> <div class=parent rect="0 30 300 110"> <aside class=spacer)html"
       u8R"html( rect="0 30 300 10"></aside> <div class=ortho rect="0 40 20 80">0 0 0 0 <span re)html"
       u8R"html(ct="0 40 10 10">0</span> 0 0 0</div> </div> </div>)html"});
  }

  TEST_CASE("BlockLayout: root elements wider or narrower than the viewport",
            "[Layout][BlockLayout][css-writing-modes-4:principal-flow]")
  {
    CheckBlockLayoutRects(
      u8R"html(html { direction: rtl; width: 900px } body { margin: 8px 0 } .t { position: abso)html"
      u8R"html(lute; direction: ltr; display: table; width: 900px; height: 20px })html",
      {u8R"html(<div class=t rect="-100 8 900 20"></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; direction: rtl } .c { width: 100px } .t { position: absolute; )html"
      u8R"html(direction: ltr; display: table; width: 150px; height: 20px })html",
      {u8R"html(<div class=c rect="700 0 100 0"><div class=t rect="650 0 150 20"></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(html { direction: rtl; width: 900px } body { margin: 8px 0 } .t { position: abso)html"
      u8R"html(lute; direction: ltr; display: block; width: 900px; height: 20px })html",
      {u8R"html(<div class=t rect="-100 8 900 20"></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; direction: rtl } .c { width: 100px } .t { position: absolute; )html"
      u8R"html(direction: ltr; display: block; width: 150px; height: 20px })html",
      {u8R"html(<div class=c rect="700 0 100 0"><div class=t rect="650 0 150 20"></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(html { direction: rtl; width: 900px } body { margin: 8px 0 } .t { position: abso)html"
      u8R"html(lute; direction: rtl; display: table; width: 900px; height: 20px })html",
      {u8R"html(<div class=t rect="-100 8 900 20"></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; direction: rtl } .c { width: 100px } .t { position: absolute; )html"
      u8R"html(direction: rtl; display: table; width: 150px; height: 20px })html",
      {u8R"html(<div class=c rect="700 0 100 0"><div class=t rect="650 0 150 20"></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(html { direction: rtl; width: 900px } body { margin: 8px 0 } .t { position: abso)html"
      u8R"html(lute; direction: rtl; display: block; width: 900px; height: 20px })html",
      {u8R"html(<div class=t rect="-100 8 900 20"></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; direction: rtl } .c { width: 100px } .t { position: absolute; )html"
      u8R"html(direction: rtl; display: block; width: 150px; height: 20px })html",
      {u8R"html(<div class=c rect="700 0 100 0"><div class=t rect="650 0 150 20"></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(html { direction: rtl; width: 500px; margin: 0 } body { margin: 0 } .a { height:)html"
      u8R"html( 10px })html",
      {u8R"html(<div class=a rect="300 0 500 10">ab</div>)html"});
    CheckBlockLayoutRects(
      u8R"html(html { direction: ltr; width: 500px; margin: 0 } body { margin: 0 } .a { height:)html"
      u8R"html( 10px })html",
      {u8R"html(<div class=a rect="0 0 500 10">ab</div>)html"});
    CheckBlockLayoutRects(
      u8R"html(html { direction: rtl; width: 500px; margin: 0 auto } body { margin: 0 } .a { he)html"
      u8R"html(ight: 10px })html",
      {u8R"html(<div class=a rect="150 0 500 10">ab</div>)html"});
    CheckBlockLayoutRects(
      u8R"html(html { direction: ltr; width: 500px; margin: 0 auto } body { margin: 0 } .a { he)html"
      u8R"html(ight: 10px })html",
      {u8R"html(<div class=a rect="150 0 500 10">ab</div>)html"});
    CheckBlockLayoutRects(
      u8R"html(html { direction: rtl; width: 500px; margin: 0 30px 0 10px } body { margin: 0 } )html"
      u8R"html(.a { height: 10px })html",
      {u8R"html(<div class=a rect="270 0 500 10">ab</div>)html"});
    CheckBlockLayoutRects(
      u8R"html(html { direction: ltr; width: 500px; margin: 0 30px 0 10px } body { margin: 0 } )html"
      u8R"html(.a { height: 10px })html",
      {u8R"html(<div class=a rect="10 0 500 10">ab</div>)html"});
    CheckBlockLayoutRects(
      u8R"html(html { direction: rtl; width: 900px; margin: 0 } body { margin: 0 } .a { height:)html"
      u8R"html( 10px })html",
      {u8R"html(<div class=a rect="-100 0 900 10">ab</div>)html"});
    CheckBlockLayoutRects(
      u8R"html(html { direction: ltr; width: 900px; margin: 0 } body { margin: 0 } .a { height:)html"
      u8R"html( 10px })html",
      {u8R"html(<div class=a rect="0 0 900 10">ab</div>)html"});
    CheckBlockLayoutRects(
      u8R"html(html { direction: rtl; width: 900px; margin: 0 auto } body { margin: 0 } .a { he)html"
      u8R"html(ight: 10px })html",
      {u8R"html(<div class=a rect="-100 0 900 10">ab</div>)html"});
    CheckBlockLayoutRects(
      u8R"html(html { direction: ltr; width: 900px; margin: 0 auto } body { margin: 0 } .a { he)html"
      u8R"html(ight: 10px })html",
      {u8R"html(<div class=a rect="0 0 900 10">ab</div>)html"});
    CheckBlockLayoutRects(
      u8R"html(html { direction: rtl; width: 900px; margin: 0 30px 0 10px } body { margin: 0 } )html"
      u8R"html(.a { height: 10px })html",
      {u8R"html(<div class=a rect="-130 0 900 10">ab</div>)html"});
    CheckBlockLayoutRects(
      u8R"html(html { direction: ltr; width: 900px; margin: 0 30px 0 10px } body { margin: 0 } )html"
      u8R"html(.a { height: 10px })html",
      {u8R"html(<div class=a rect="10 0 900 10">ab</div>)html"});
    CheckBlockLayoutRects(
      u8R"html(html { direction: rtl; writing-mode: vertical-rl; height: 300px } body { margin:)html"
      u8R"html( 0 } .a { width: 10px })html",
      {u8R"html(<div class=a rect="790 300 10 300">ab</div>)html"});
  }

  TEST_CASE("BlockLayout: white space beside text combined upright",
            "[Layout][BlockLayout][css-writing-modes-4:text-combine-upright]")
  {
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 20px/20px 'Liberation Sans'; writing-mode: vertical-rl })html"
      u8R"html( .a { text-combine-upright: all } .b { display: inline-block; width: 30px; heigh)html"
      u8R"html(t: 40px })html",
      {u8R"html(<div class=a rect="770 0 30 600"> <i class=b rect="770 0 30 40"></i></div>)html",
       u8R"html(<div class=a rect="770 0 30 600"><i class=b rect="770 0 30 40"></i> </div>)html",
       u8R"html(<div class=a rect="770 0 30 600"><i class=b rect="770 0 30 40"></i> <i rect="774)html"
       u8R"html( 60 22 20">12</i></div>)html",
       u8R"html(<div class=a rect="780 0 20 600"> 12 </div>)html",
       u8R"html(<div class=a rect="780 0 20 600"> <i rect="779 0 22 20">12</i></div>)html",
       u8R"html(<div class=a rect="770 0 30 600">  <i class=b rect="770 0 30 40"></i> <i rect="7)html"
       u8R"html(74 60 22 20">1</i> </div>)html",
       u8R"html(<div class=a rect="780 0 20 600">1 2</div>)html",
       u8R"html(<div class=a rect="780 0 20 600"><i rect="779 0 22 20">1 </i>2</div>)html",
       u8R"html(<div class=a rect="770 0 30 600" style="white-space:pre"> <i class=b rect="770 2)html"
       u8R"html(0 30 40"></i></div>)html"});
  }

  TEST_CASE("BlockLayout: an inline box combines the white space that it holds alone",
            "[Layout][BlockLayout][css-writing-modes-4:text-combine-upright]")
  {
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 20px/20px 'Liberation Sans'; writing-mode: vertical-rl })html"
      u8R"html( .a { white-space: normal } .b { text-combine-upright: all })html",
      {u8R"html(<div class=a rect="780 0 20 600">ab<span class=b rect="779 22.234375 22 20"> </s)html"
       u8R"html(pan>cd<span rect="779 63.359375 22 10">x</span></div>)html",
       u8R"html(<div class=a rect="780 0 20 600">ab<span class=b rect="779 22.234375 22 20"> </s)html"
       u8R"html(pan></div>)html",
       u8R"html(<div class=a rect="780 0 20 600"><span class=b rect="779 0 22 20"> </span>ab<i r)html"
       u8R"html(ect="779 42.234375 22 10">x</i></div>)html",
       u8R"html(<div class=a rect="780 0 20 600"><b class=b rect="779 0 22 40"> <i rect="779 20 )html"
       u8R"html(22 20">x</i></b></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 20px/20px 'Liberation Sans'; writing-mode: vertical-rl })html"
      u8R"html( .a { white-space: pre } .b { text-combine-upright: all })html",
      {u8R"html(<div class=a rect="780 0 20 600">ab<span class=b rect="779 22.234375 22 20"> </s)html"
       u8R"html(pan>cd<span rect="779 63.359375 22 10">x</span></div>)html",
       u8R"html(<div class=a rect="780 0 20 600">ab<span class=b rect="779 22.234375 22 20"> </s)html"
       u8R"html(pan></div>)html",
       u8R"html(<div class=a rect="780 0 20 600"><span class=b rect="779 0 22 20"> </span>ab<i r)html"
       u8R"html(ect="779 42.234375 22 10">x</i></div>)html",
       u8R"html(<div class=a rect="780 0 20 600"><b class=b rect="779 0 22 40"> <i rect="779 20 )html"
       u8R"html(22 20">x</i></b></div>)html"});
  }
}
