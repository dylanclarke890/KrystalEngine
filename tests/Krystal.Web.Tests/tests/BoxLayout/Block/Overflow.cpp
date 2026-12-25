#include "catch2/catch_test_macros.hpp"
#include "catch2/generators/catch_generators.hpp"
#include "Krystal.Web.Tests/BoxLayout/BlockLayoutTestUtils.hpp"
#include "Krystal.Web.Tests/BoxLayout/LayoutTestUtils.hpp"
#include "Krystal.Web.Tests/Editing/EditorTestUtils.hpp"
#include "Krystal.Web/BoxLayout/LayoutBoxTree.hpp"
#include "Krystal.Web/Rendering/Layers/RenderLayer.hpp"
#include "Krystal.Web/Rendering/Layers/RenderLayerScrollableArea.hpp"

namespace krys::web::layout::tests
{
  TEST_CASE("BlockLayout: what overflows a table is scrolled to as the render tree's is",
            "[Layout][BlockLayout][css-overflow-3:scrollable]")
  {
    // From its cells and captions, unless they clip it, and the absolutely positioned boxes it or a cell
    // contains.
    using Case = Pair<utf8_string, utf8_string>;
    auto [part, content] = GENERATE(values<Case>({{u8"p", u8"<td><div></div>"},
                                                  {u8"td", u8"<td><div></div>"},
                                                  {u8"td.h", u8"<td class=h><div></div>"},
                                                  {u8"p", u8"<caption><div></div></caption><td>"},
                                                  {u8"table", u8"<td>x<b></b>"},
                                                  {u8"td", u8"<td>x<b></b>"},
                                                  {u8"p", u8"<td>x<b></b>"},
                                                  {u8"td.o", u8"<td class=o>x"}}));
    CAPTURE(part, content);
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { overflow: auto; width: 60px; height: 60px; margin: 5px } table { table-layout: fixed; "
      u8"width: 30px } div { width: 90px; height: 70px } td, caption { padding: 0 } .h { overflow: hidden } "
      u8".o { left: 70px } b { position: absolute; left: 80px; top: 20px; width: 9px; height: 50px } "
        + part + u8" { position: relative; }",
      u8"<section><table>" + content + u8"</table><p style='margin: 0; width: 100%'>y</p></section>"));
  }

  TEST_CASE("BlockLayout: what overflows rows is scrolled to",
            "[Layout][BlockLayout][css-overflow-3:scrollable]")
  {
    // The render tree doesn't have rows and row groups contain absolutely positioned boxes.
    auto part = GENERATE(as<utf8_string> {}, u8"tbody", u8"tr");
    CAPTURE(part);
    ResolverFixture fixture {AhemDocument(
      u8"section { overflow: auto; width: 60px; height: 60px } td { padding: 0 } table { border-spacing: 0 } "
      u8"b { position: absolute; left: 80px; top: 20px; width: 9px; height: 50px } "
        + part + u8" { position: relative; left: 3px; top: 4px }",
      u8"<section id=a><table><tr><td>x<b></b></table></section>")};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);
    auto fragments = LayoutBoxTree(tree, BlockLayoutViewportSize);
    const auto *scroller = FindBlockLayoutFragment(fragments, tree, *fixture.Document->GetElementById(u8"a"));
    REQUIRE(scroller);
    CHECK(scroller->ScrollableOverflow == LayoutRect(0_lu, 0_lu, 92_lu, 74_lu));
  }

  TEST_CASE("BlockLayout: scroll containers match the render tree", "[Layout][BlockLayout][css-overflow-3]")
  {
    // Scrollbars take room from a scroll container's content, between its borders and its padding: always
    // for `scroll`, if the content overflows for `auto` (laid out again with them), and a vertical one's for
    // a stable gutter. The content reaches its padding below it, the absolutely positioned boxes it contains
    // and its floats, but not past its top or start.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { width: 120px; height: 60px; border: 3px solid; padding: 4px; margin: 0 5px 5px 0;"
      u8" display: inline-block; vertical-align: top }"
      u8" .wide { width: 200px; height: 10px } .tall { height: 100px }",
      u8R"html(<section id=s1 style="overflow: scroll">xx xx</section>)html"
      u8R"html(<section id=s2 style="overflow: auto">xx xx xx xx xx xx xx xx xx xx xx xx xx xx xx</section>)html"
      u8R"html(<section id=s3 style="overflow: auto"><div class=wide></div></section>)html"
      u8R"html(<section id=s4 style="overflow: auto"><div class=wide></div><div class=tall></div></section>)html"
      u8R"html(<section id=s5 style="overflow: auto; height: auto"><div class=wide></div>xx</section>)html"
      u8R"html(<section id=s6 style="overflow: hidden"><div class=wide></div><div class=tall></div></section>)html"
      u8R"html(<section id=s7 style="overflow: auto; scrollbar-gutter: stable">xx</section>)html"
      u8R"html(<section id=s9 style="overflow: scroll; box-sizing: border-box">xx</section>)html"
      u8R"html(<section id=s10 style="overflow: auto; direction: rtl"><div class=tall></div>xx</section>)html"
      u8R"html(<section id=s11 style="overflow: scroll; scrollbar-width: thin">xx</section>)html"
      u8R"html(<section id=s12 style="overflow: scroll; scrollbar-width: none">xx</section>)html"
      u8R"html(<section id=s13 style="overflow: auto; position: relative"><div style="position: absolute; )html"
      u8R"html(left: 150px; top: 80px; width: 10px; height: 10px"></div></section>)html"
      u8R"html(<section id=s14 style="overflow: auto"><div style="float: left; width: 30px; height: 90px"></div></section>)html"
      u8R"html(<section id=s15 style="overflow: auto; padding-bottom: 30px"><div style="height: 50px"></div></section>)html"
      u8R"html(<section id=s16 style="overflow: auto"><div style="position: relative; top: 70px">xx</div></section>)html"
      u8R"html(<section id=s17 style="overflow: auto"><div style="margin-left: -30px; margin-top: -20px; width: 10px; )html"
      u8R"html(height: 10px"></div></section>)html"
      u8R"html(<section id=s18 style="overflow: auto">xxxxxxxxxxxxxxxxxxxx</section>)html"
      u8R"html(<section id=s19 style="overflow: auto; direction: rtl"><div class=wide></div>xx</section>)html"
      u8R"html(<section id=s20 style="overflow: auto"><div class=wide></div>xx xx xx xx xx xx xx</section>)html"));
  }

  TEST_CASE("BlockLayout: shrink-to-fit scroll containers match the render tree",
            "[Layout][BlockLayout][css-overflow-3]")
  {
    // Floats, inline blocks and absolutely positioned boxes make room for their scrollbars beside their
    // content.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"body { position: relative } .c { overflow: scroll; border: 2px solid; padding: 3px }",
      u8R"html(<div id=a class=c style="float: left">xx xxx</div>)html"
      u8R"html(<div style="clear: both"><span id=b class=c style="display: inline-block">xxx</span> yy</div>)html"
      u8R"html(<div id=c class=c style="position: absolute; left: 300px; top: 0">xx</div>)html"
      u8R"html(<div id=d class=c style="position: absolute; left: 300px; right: 200px; top: 60px">xx</div>)html"
      u8R"html(<table><tr><td id=g class=c style="width: 60px">xx</td></tr></table>)html"));
  }

  TEST_CASE("BlockLayout: shrink-to-fit boxes widen for their auto scrollbars",
            "[Layout][BlockLayout][css-overflow-3]")
  {
    // A float or absolutely positioned box given a scrollbar for its overflow is sized again with room for
    // it, as other browsers' are; the render tree keeps the width it had without, leaving none for the
    // content.
    ResolverFixture fixture {AhemDocument(
      u8"body { margin: 0 } div { overflow: auto; height: 20px }",
      u8R"html(<div id=f style="float: left">xx<br>xx<br>xx</div>)html"
      u8R"html(<div id=a style="position: absolute; left: 300px; top: 0">x<br>x<br>x</div>)html")};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);
    CHECK(DumpFragmentTree(LayoutBoxTree(tree, BlockLayoutViewportSize), tree)
          == u8"(initial containing block) at (0,0) size 800x600\n"
             u8"  html at (0,0) size 800x20\n"
             u8"    body at (0,0) size 800x0\n"
             u8"      div#f at (0,0) size 41x20\n"
             u8"        line at (0,0) size 20x10\n"
             u8"          \"xx\" at (0,0) size 20x10\n"
             u8"          br at (20,0) size 0x10\n"
             u8"        line at (0,10) size 20x10\n"
             u8"          \"xx\" at (0,10) size 20x10\n"
             u8"          br at (20,10) size 0x10\n"
             u8"        line at (0,20) size 20x10\n"
             u8"          \"xx\" at (0,20) size 20x10\n"
             u8"      div#a at (300,0) size 31x20\n"
             u8"        line at (0,0) size 10x10\n"
             u8"          \"x\" at (0,0) size 10x10\n"
             u8"          br at (10,0) size 0x10\n"
             u8"        line at (0,10) size 10x10\n"
             u8"          \"x\" at (0,10) size 10x10\n"
             u8"          br at (10,10) size 0x10\n"
             u8"        line at (0,20) size 10x10\n"
             u8"          \"x\" at (0,20) size 10x10\n");
  }

  TEST_CASE("BlockLayout: scrollbar gutters on both edges", "[Layout][BlockLayout][css-overflow-3]")
  {
    // `scrollbar-gutter: stable both-edges` takes a scrollbar's room at the start as well as the end, from
    // the content, as other browsers' do; the render tree leaves the content where it was and narrows the
    // box (webkit.org/b/266938).
    ResolverFixture fixture {AhemDocument(
      u8"body { margin: 0 } div { overflow: auto; scrollbar-gutter: stable both-edges; width: 100px; height: "
      u8"30px; border: 2px solid; padding: 3px }",
      u8R"html(<div>xx</div>)html")};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);
    auto fragments = LayoutBoxTree(tree, BlockLayoutViewportSize);
    const auto &div = fragments.Children[0].Children[0].Children[0];
    CHECK(BlockLayoutRectText(div.BorderBoxRect) == u8"(0,0) 110x40");
    CHECK(BlockLayoutRectText(div.ContentBoxRect) == u8"(26,5) 58x30");
    CHECK(BlockLayoutRectText(div.Lines[0].Items[0].Rect) == u8"(26,5) 20x10");
  }

  TEST_CASE("BlockLayout: auto scrollbars settle", "[Layout][BlockLayout][css-overflow-3]")
  {
    // A horizontal scrollbar's room makes the content overflow vertically, and the vertical one's narrows
    // the lines: laid out again until its scrollbars stop changing, as other browsers do. The render tree
    // leaves the lines of an anonymous block beside a block at the width they had without the scrollbars,
    // running under them.
    ResolverFixture fixture {
      AhemDocument(u8"body { margin: 0 } div { overflow: auto; width: 60px; height: 40px }",
                   u8R"html(<div><p style="width: 150px; height: 8px; margin: 0"></p>xx xx xx</div>)html")};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);
    CHECK(DumpFragmentTree(LayoutBoxTree(tree, BlockLayoutViewportSize), tree)
          == u8"(initial containing block) at (0,0) size 800x600\n"
             u8"  html at (0,0) size 800x40\n"
             u8"    body at (0,0) size 800x40\n"
             u8"      div at (0,0) size 60x40\n"
             u8"        p at (0,0) size 150x8\n"
             u8"        (anonymous) at (0,8) size 39x30\n"
             u8"          line at (0,0) size 39x10\n"
             u8"            \"xx\" at (0,0) size 20x10\n"
             u8"          line at (0,10) size 39x10\n"
             u8"            \"xx\" at (0,10) size 20x10\n"
             u8"          line at (0,20) size 39x10\n"
             u8"            \"xx\" at (0,20) size 20x10\n");
  }

  TEST_CASE("BlockLayout: viewport scrollbars match the render tree", "[Layout][BlockLayout][css-overflow-3]")
  {
    // The viewport has scrollbars for the overflow propagated to it, from the root or else the body, which
    // take room from the initial containing block.
    auto check = [](const char8_t *style, const char8_t *body)
    {
      INFO(Catch::Detail::stringify(utf8_string(style))
           << " " << Catch::Detail::stringify(utf8_string(body)));
      CheckBlockLayoutMatchesRenderTree(AhemDocument(style, body));
    };
    check(u8"", u8R"html(<div style="height: 900px">xx xx</div>)html");
    check(u8"", u8R"html(<div style="width: 1000px; height: 10px"></div>xx)html");
    check(u8"", u8R"html(<div style="width: 1000px; height: 900px"></div>)html");
    check(u8"", u8R"html(<div style="width: 790px; height: 590px"></div>)html");
    check(u8"html { overflow: scroll }", u8R"html(<p>xx</p>)html");
    check(u8"body { overflow: hidden }", u8R"html(<div style="height: 900px">xx</div>)html");
    check(u8"html { overflow-y: hidden }", u8R"html(<div style="width: 1000px; height: 900px"></div>)html");
    check(u8"html { scrollbar-width: thin }", u8R"html(<div style="height: 900px">xx</div>)html");
    check(
      u8"",
      u8R"html(<div style="position: absolute; top: 700px; left: 900px; width: 10px; height: 10px"></div>)html");
    check(u8"", u8R"html(<div style="position: fixed; top: 700px; width: 10px; height: 10px"></div>)html");
    check(u8"html { direction: rtl }", u8R"html(<div style="height: 900px">xx</div>)html");
    check(u8"html { direction: rtl }", u8R"html(<div style="width: 1000px; height: 10px"></div>)html");
  }

  TEST_CASE("BlockLayout: boxes smaller than their scrollbars match the render tree",
            "[Layout][BlockLayout][css-overflow-3]")
  {
    SECTION("blocks")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
        u8R"html(/style><div style="overflow: scroll; width: 6px; height: 30px; border: 1px sol)html"
        u8R"html(id; box-sizing: border-box; padding: 0">x</div><div style="overflow: scroll; w)html"
        u8R"html(idth: 30px; height: 7px; border: 1px solid; box-sizing: border-box; padding: 0)html"
        u8R"html(">x</div><div style="overflow: scroll; width: 9px; height: 9px; border: 1px so)html"
        u8R"html(lid; box-sizing: content-box; padding: 0">x</div><div style="overflow: scroll;)html"
        u8R"html( float: left; width: 6px; height: 6px; border: 1px solid; box-sizing: border-b)html"
        u8R"html(ox; padding: 1px">x</div><div style="overflow: scroll; display: inline-block; )html"
        u8R"html(width: 0; height: 0; border: 1px solid; box-sizing: border-box; padding: 2px">)html"
        u8R"html(x</div><div style="overflow: scroll; position: absolute; right: 0; width: 8px;)html"
        u8R"html( height: 8px; border: 1px solid; box-sizing: border-box; padding: 0">x</div><d)html"
        u8R"html(iv style="overflow: scroll; max-width: 8px; max-height: 5px; width: auto; heig)html"
        u8R"html(ht: auto; border: 1px solid; box-sizing: border-box; padding: 0">x</div><div s)html"
        u8R"html(tyle="overflow: scroll; max-width: 8px; max-height: 5px; width: auto; height: )html"
        u8R"html(auto; border: 1px solid; box-sizing: content-box; padding: 0">x</div><div styl)html"
        u8R"html(e="display: flex; width: 30px"><div style="overflow: scroll; width: 5px; heigh)html"
        u8R"html(t: 5px; box-sizing: border-box">x</div><div style="overflow: scroll; flex: 1">)html"
        u8R"html(y</div></div><div style="display: grid; grid: 9px / 7px 60px"><div style="over)html"
        u8R"html(flow: scroll; min-width: 0">x</div></div>)html");
    }
    SECTION("filling and beside floats")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
        u8R"html(.s { overflow: scroll; box-sizing: border-box; border: 1px solid }</style><div)html"
        u8R"html( id=a style="width: 9px"><div id=b class=s>x</div></div><div id=c style="width)html"
        u8R"html(: 60px"><div style="float: left; width: 50px; height: 20px"></div><div id=d cl)html"
        u8R"html(ass=s style="overflow-y: scroll">x</div></div><div id=e style="position: relat)html"
        u8R"html(ive; height: 60px"><div id=f class=s style="position: absolute; left: 0; right)html"
        u8R"html(: 0; width: auto; max-width: 7px; top: 0; height: 50%; max-height: 6px">x</div)html"
        u8R"html(></div>)html");
    }
    SECTION("flex items")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
        u8R"html(.s { overflow: scroll; box-sizing: border-box; border: 1px solid }</style><div)html"
        u8R"html( id=a style="display: flex; height: 9px; width: 100px"><div id=b class=s style)html"
        u8R"html(="flex: 0 0 8px">x</div><div id=c class=s style="flex: 0 1 200px; min-width: 0)html"
        u8R"html(">y</div></div><div id=d style="display: flex; flex-direction: column; width: )html"
        u8R"html(9px"><div id=e class=s>x</div></div><div id=f style="display: flex; height: 9p)html"
        u8R"html(x"><div id=g class=s style="width: 8px; max-height: 5px">x</div><div id=h clas)html"
        u8R"html(s=s style="min-height: 12px; width: 5px">x</div></div>)html");
    }
    SECTION("grid containers and items")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
        u8R"html(.s { overflow: scroll; box-sizing: border-box; border: 1px solid }</style><div)html"
        u8R"html( id=a class=s style="display: grid; width: 9px; height: 8px"><div id=b>x</div>)html"
        u8R"html(</div><div id=c style="display: grid; grid: 9px 8px / 7px 60px"><div id=d clas)html"
        u8R"html(s=s style="min-width: 0">x</div><div id=e class=s style="min-width: 0; min-hei)html"
        u8R"html(ght: 0">x</div><div id=f class=s style="width: 5px; height: 4px">y</div></div>)html");
    }
    SECTION("ratios and percentages")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
        u8R"html(.s { overflow: scroll; box-sizing: border-box; border: 1px solid }</style><div)html"
        u8R"html( id=a class=s style="aspect-ratio: 1; width: 9px">x</div><div id=b class=s sty)html"
        u8R"html(le="aspect-ratio: 2; height: 6px">x</div><div id=c class=s style="width: 9px; )html"
        u8R"html(height: 9px"><div id=d style="width: 50%; height: 50%">z</div></div><div id=e )html"
        u8R"html(class=s style="aspect-ratio: 1; width: 9px; min-height: 11px">x</div><div id=f)html"
        u8R"html( class=s style="aspect-ratio: 1; width: 90px; max-height: 8px">x</div><div id=)html"
        u8R"html(g class=s style="aspect-ratio: 1; height: 9px; min-width: 12px">x</div>)html");
    }
    SECTION("limits")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
        u8R"html(.s { overflow: scroll; box-sizing: border-box; border: 1px solid }</style><div)html"
        u8R"html( id=a class=s style="aspect-ratio: 1; max-height: 8px">x</div><div id=b class=)html"
        u8R"html(s style="width: 60px; min-height: 12px; max-height: 5px">x</div><div id=c clas)html"
        u8R"html(s=s style="aspect-ratio: 4; width: 40px; padding: 10px">x</div>)html");
    }
    SECTION("on a line")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
        u8R"html(.s { overflow: scroll; box-sizing: border-box; border: 1px solid; display: inl)html"
        u8R"html(ine-block }</style>text <div id=a class=s style="width: 9px; height: 6px">x</d)html"
        u8R"html(iv> <div id=b class=s style="width: 9px; aspect-ratio: 1">x</div> <div id=c cl)html"
        u8R"html(ass=s style="width: 60px; height: 9px; vertical-align: top">x</div> text)html");
    }
    SECTION("shrunk to fit")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
        u8R"html(.s { overflow: scroll; box-sizing: border-box; border: 1px solid }</style><div)html"
        u8R"html( id=a style="float: left; width: min-content; border: 1px solid"><div id=b cla)html"
        u8R"html(ss=s style="width: 50%">x</div></div><div id=c style="float: left; border: 1px)html"
        u8R"html( solid"><div id=d class=s style="width: 6px">x</div></div><div id=e style="flo)html"
        u8R"html(at: left; width: min-content"><select id=f multiple style="width: 50%"><option)html"
        u8R"html(>One<option selected>Second option<option>3</select></div><div id=g style="flo)html"
        u8R"html(at: left; width: min-content"><select id=h multiple style="width: calc(20px + )html"
        u8R"html(10%)"><option>One<option selected>Second option<option>3</select></div>)html");
    }
    SECTION("table cells")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
        u8R"html(.s { overflow: scroll; box-sizing: border-box; border: 1px solid }</style><tab)html"
        u8R"html(le id=a style="table-layout: fixed; width: 30px; border-spacing: 0"><tr><td id)html"
        u8R"html(=b class=s style="padding: 0; width: 8px">x<td id=c>y</table>)html");
    }
    SECTION("right-to-left")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
        u8R"html(.s { overflow: scroll; box-sizing: border-box; border: 1px solid }</style><div)html"
        u8R"html( id=b class=s dir=rtl style="width: 8px; height: 30px">x</div><div id=c class=)html"
        u8R"html(s dir=rtl style="width: 8px; height: 6px">x</div>)html");
    }
  }

  TEST_CASE("BlockLayout: scrollbars don't grow the boxes they don't fit in",
            "[Layout][BlockLayout][css-overflow-3]")
  {
    // The render tree makes a column's items at least as high as their scrollbars, though not a row's as
    // wide, starts a vertical box's content outside it, by what its scrollbar doesn't fit by, and gives
    // `both-edges` no room at the start.
    ResolverFixture fixture {AhemDocument(
      u8"body { margin: 0 } .s { overflow: scroll; box-sizing: border-box; border: 1px solid }",
      u8R"html(<div style="display: flex; flex-direction: column; width: 9px; height: 40px"><)html"
      u8R"html(div class=s style="flex: 0 0 7px"></div><div class=s style="flex: 1 0 0; min-h)html"
      u8R"html(eight: 0"></div></div><div class=s style="writing-mode: vertical-rl; width: 8p)html"
      u8R"html(x; height: 7px"></div><div class=s style="scrollbar-gutter: stable both-edges;)html"
      u8R"html( overflow: hidden; width: 20px">x</div>)html")};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);
    auto fragments = LayoutBoxTree(tree, BlockLayoutViewportSize);
    const auto &body = fragments.Children[0].Children[0];
    const auto &column = body.Children[0];
    CHECK(BlockLayoutRectText(column.Children[0].BorderBoxRect) == u8"(0,0) 9x7");
    CHECK(BlockLayoutRectText(column.Children[1].BorderBoxRect) == u8"(0,7) 9x33");
    const auto &vertical = body.Children[1];
    CHECK(BlockLayoutRectText(vertical.BorderBoxRect) == u8"(0,40) 8x7");
    CHECK(BlockLayoutRectText(vertical.ContentBoxRect) == u8"(7,1) 0x0");
    const auto &bothEdges = body.Children[2];
    CHECK(BlockLayoutRectText(bothEdges.BorderBoxRect) == u8"(0,47) 20x12");
    CHECK(BlockLayoutRectText(bothEdges.ContentBoxRect) == u8"(22,1) 0x10");
  }

  TEST_CASE("BlockLayout: clipping overflow makes no block formatting context and matches the render tree",
            "[Layout][BlockLayout][css-overflow-3]")
  {
    SECTION("floats leaving clipped overflow")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
        u8R"html(/style><div style="overflow: clip">x<u style="float: left; width: 30px; height)html"
        u8R"html(: 40px"></u></div>beside<div style="overflow: hidden">avoids</div>)html");
    }
    SECTION("margins through clipped overflow")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
        u8R"html(/style><div style="overflow: clip"><p>one</p></div><div style="overflow: clip;)html"
        u8R"html( border: 1px solid"><p>two</p></div><div style="overflow: hidden"><p>three</p>)html"
        u8R"html(</div>)html");
    }
    SECTION("clipped overflow beside floats")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
        u8R"html(/style><u style="float: left; width: 30px; height: 40px"></u><div style="overf)html"
        u8R"html(low: clip; border: 1px solid">text</div><div style="overflow: clip; width: 50p)html"
        u8R"html(x; float: left"><u style="float: left; width: 30px; height: 40px"></u>f</div><)html"
        u8R"html(span style="display: inline-block"><u style="float: left; widt)html"
        u8R"html(h: 30px; height: 40px"></u>i</span>)html");
    }
    SECTION("clipped overflow of the body")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
        u8R"html(/style><body style="overflow: clip"><p>one</p><u style="float: left; width: 30)html"
        u8R"html(px; height: 40px"></u></body>)html");
    }
  }

  TEST_CASE("BlockLayout: a box around a menu or button doesn't scroll to its text",
            "[BlockLayout][css-overflow-3:scrollable]")
  {
    CheckBlockLayoutScenes(
      u8".s { overflow: auto; width: 150px } select, input { width: 60px }",
      {u8R"html(<div class=s id=a><select id=b><option>Some text that's longer than it</option>)html"
       u8R"html(</select></div><div class=s id=c><input type=button value="Some text that's longer )html"
       u8R"html(than it" id=d></div><div class=s id=e><select id=f style="contain:size">)html"
       u8R"html(<option>Some text that's longer than it</option></select></div>)html"});
  }

  TEST_CASE("BlockLayout: a box without room across a scrollbar doesn't show it",
            "[BlockLayout][css-overflow-3:overflow-control]")
  {
    CheckBlockLayoutRects(
      u8".s { overflow: auto } i { position: absolute; width: 300px; height: 100px }",
      {u8R"html(<div style="width:200px"><div class=s id=a rect="0 0 200 0">)html"
       u8R"html(<div style="position:relative"><i></i></div></div></div><div style="width:200px">)html"
       u8R"html(<div class=s id=b rect="0 0 200 0"><div style="width:300px" id=c rect="0 0 300 0">)html"
       u8R"html(</div></div></div><div style="width:200px"><div class=s id=d rect="0 0 200 22">)html"
       u8R"html(<div style="width:300px;height:1px" id=e rect="0 0 300 1"></div></div></div>)html",
       u8R"html(<div class=s style="width:0;height:50px"><div id=a rect="0 0 50 90" )html"
       u8R"html(style="width:50px;height:90px"></div></div>)html"
       u8R"html(<div class=s style="width:0;height:50px;padding:1px">)html"
       u8R"html(<div id=b rect="1 51 50 90" style="width:50px;height:90px"></div></div>)html"
       u8R"html(<div class=s style="writing-mode:vertical-lr;height:200px">)html"
       u8R"html(<div id=c rect="0 102 0 300" style="height:300px"></div></div>)html"
       u8R"html(<div style="overflow:scroll;width:200px" id=d rect="0 302 200 21"></div>)html"});
  }

  TEST_CASE("BlockLayout: a flex container's end padding goes after its items where they were laid out",
            "[Layout][BlockLayout][css-overflow-3:scrollable]")
  {
    // A relatively positioned item moves over it, and doesn't move it.
    RegisterAhem();
    for (const auto *style : {u8"flex-direction: row", u8"flex-direction: column"})
    {
      ResolverFixture fixture {utf8_string(u8"<!DOCTYPE html><style>body { margin: 0 } .f { display: flex; "
                                           u8"overflow: auto; padding: 10px; width: "
                                           u8"60px; height: 60px } .f > * { position: relative; flex: none; "
                                           u8"width: 60px; height: 60px; bottom: "
                                           u8"-10px; right: -10px }</style><div class=f style='")
                               + style + u8"'><div></div></div>"};
      (void)fixture.Document->UpdateLayout();
      auto tree = BoxTree::Build(*fixture.Document);
      auto root = LayoutBoxTree(tree, BlockLayoutViewportSize);
      const auto &container = root.Children[0].Children[0].Children[0];
      CAPTURE(utf8_string(style));
      CHECK_FALSE(container.HasVerticalScrollbar);
      CHECK_FALSE(container.HasHorizontalScrollbar);
    }
  }

  TEST_CASE("BlockLayout: boxes in columns that clip along one axis",
            "[Layout][BlockLayout][css-overflow-3:overflow-control]")
  {
    CheckBlockLayoutRects(
      u8R"html(.m { columns: 4; width: 100px; height: 100px; column-gap: 0; column-fill: auto })html",
      {u8R"html(<div class=m rect="0 0 100 100"><div style='overflow-x:clip;height:200px'><div s)html"
       u8R"html(tyle='width:100px'><div style='width:25px;height:400px'></div></div></div></div>)html"});
  }
}
