#include "catch2/catch_test_macros.hpp"
#include "catch2/generators/catch_generators.hpp"
#include "Krystal.Web.Tests/BoxLayout/BlockLayoutTestUtils.hpp"
#include "Krystal.Web.Tests/BoxLayout/LayoutTestUtils.hpp"
#include "Krystal.Web/BoxLayout/LayoutBoxTree.hpp"

namespace krys::web::layout::tests
{
  TEST_CASE("BlockLayout: relatively positioned boxes match the render tree",
            "[Layout][BlockLayout][css-position-3:relpos-insets]")
  {
    // Left wins over right and top over bottom; a percentage top of an auto-height containing block doesn't
    // apply, so bottom does.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { width: 200px; margin-bottom: 10px } div { height: 10px; position: relative }",
      u8R"html(<section><div style="left: 10px; top: 5px"></div><div style="right: 20px; bottom: 3px"></div>)html"
      u8R"html(<div style="left: 10%; right: 50px; top: 50%; bottom: 4px"></div></section>)html"
      u8R"html(<section style="height: 100px"><div style="top: 10%; left: -5px"></div></section>)html"
      u8R"html(<section><div style="float: left; width: 30px; left: 15px"></div>xx</section>)html"
      u8R"html(<section>xx <span id=rel style="position: relative; left: 7px; top: -2px">yy <b>zz</b></span> ww</section>)html"));
  }

  TEST_CASE("BlockLayout: what's in a relatively positioned inline box moves with it",
            "[Layout][BlockLayout][css-position-3:relpos-insets]")
  {
    // The blocks in it too, with their own offsets.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { width: 100px; height: 60px } div { height: 10px }",
      u8R"html(<section>x <span id=a style="position: relative; left: 10%; top: 3px">y<div id=b></div>)html"
      u8R"html(<b id=c style="position: relative; right: 5px">z<div id=d style="position: relative; )html"
      u8R"html(left: 2px; bottom: 1px"></div></b></span></section>)html"));
    // And floats, and absolutely positioned boxes left where they'd be in flow, whatever contains them. (The
    // render tree doesn't move the floats, nor fixed boxes.)
    ResolverFixture fixture {AhemDocument(
      u8"section { width: 100px } b { width: 5px; height: 5px } .a { position: absolute } "
      u8".f { position: fixed }",
      u8R"html(<section>x<span style="position: relative; left: 10%; top: 3px"><b style="float: left"></b>y)html"
      u8R"html(<b class=a></b><b class=f></b><i style="position: relative; left: 2px"><b class=a></b>)html"
      u8R"html(<b class=f></b></i></span></section>)html")};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);
    auto dump = DumpFragmentTree(LayoutBoxTree(tree, BlockLayoutViewportSize), tree);
    CHECK(dump.ends_with(u8R"(          "y" at (25,3) size 10x10
          i at (37,3) size 0x10
        b at (10,3) size 5x5
        b at (35,3) size 5x5
        b at (35,3) size 5x5
        b at (37,3) size 5x5
        b at (37,3) size 5x5
)"));
  }

  TEST_CASE("BlockLayout: a sticky inline box moves the blocks and floats in it",
            "[Layout][BlockLayout][css-position-3:stickypos-insets]")
  {
    // And the absolutely positioned boxes it contains, but not those it doesn't.
    ResolverFixture fixture {AhemDocument(
      u8"section { width: 300px; height: 60px } b { width: 5px; height: 5px } div { height: 10px }",
      u8R"html(<section><span style="position: sticky; top: 50px">x<b style="float: right"></b><div></div>)html"
      u8R"html(<b style="position: absolute"></b><b style="position: fixed"></b></span></section>)html")};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);
    auto fragments = LayoutBoxTree(tree, BlockLayoutViewportSize);
    ApplyStickyPositions(fragments);
    CHECK(DumpFragmentTree(fragments, tree).ends_with(u8R"(          "x" at (0,40) size 10x10
        line at (0,10) size 300x10
          span at (0,50) size 300x10
        line at (0,20) size 300x0
          span at (0,60) size 0x0
        b at (295,40) size 5x5
        div at (0,50) size 300x10
        b at (0,60) size 5x5
        b at (0,20) size 5x5
)"));
  }

  TEST_CASE("BlockLayout: sticky boxes match the render tree",
            "[Layout][BlockLayout][css-position-3:stickypos-insets]")
  {
    // Each inset keeps the box inside the viewport, or its scroll container's content box, as far as its
    // containing block lets it (less its margins); a percentage inset is of the scrollport, and when the box
    // doesn't fit between left and right, right gives way.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { width: 200px; height: 60px; margin-bottom: 10px } div { height: 10px }"
      u8" .s { position: sticky } p { margin: 0; height: 20px }",
      u8R"html(<section><div id=j class=s style="top: 30px; height: 30px"><div id=k class=s style="top: 35px; width: 20px"></div></div></section>)html"
      u8R"html(<section><div id=a class=s style="top: 100px"></div></section>)html"
      u8R"html(<section><div id=b class=s style="top: 50%"></div></section>)html"
      u8R"html(<section style="height: 30px"><div id=c class=s style="top: 260px; margin-bottom: 5px"></div></section>)html"
      u8R"html(<section><p></p><div id=d class=s style="bottom: 450px"></div></section>)html"
      u8R"html(<section><div id=e class=s style="width: 50px; left: 100px"></div>)html"
      u8R"html(<div id=f class=s style="width: 50px; margin-left: auto; right: 700px"></div>)html"
      u8R"html(<div id=g class=s style="width: 150px; left: 400px; right: 400px"></div></section>)html"
      u8R"html(<section style="overflow: hidden; padding: 5px; height: 50px"><div id=h class=s style="top: 10px"></div>)html"
      u8R"html(<article style="height: 25px"><div id=i class=s style="top: 30px"></div></article></section>)html"));
    // A sticky inline box moves with what's in it.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { width: 300px; height: 60px }",
      u8R"html(<section>xx <span id=l style="position: sticky; left: 100px">yy <b id=m>zz</b></span> ww</section>)html"
      u8R"html(<section>xx <span id=n style="position: sticky; top: 150px">yy <img id=o width=10 height=10 style="background: red"></span></section>)html"));
  }

  TEST_CASE("BlockLayout: absolutely positioned boxes match the render tree",
            "[Layout][BlockLayout][css2:abs-non-replaced-width][css2:abs-non-replaced-height]")
  {
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { position: relative; width: 200px; height: 40px; border: 3px solid; padding: 5px;"
      u8" margin-bottom: 10px } .a { position: absolute }",
      // Insets from the padding box, with auto widths and heights from the content or between the insets.
      u8R"html(<section><div class=a style="left: 10px; top: 20px">xx xx</div></section>)html"
      u8R"html(<section><div class=a style="right: 10px; bottom: 20px; padding: 2px">xxx</div></section>)html"
      u8R"html(<section><div class=a style="left: 10px; right: 30px; top: 5%; bottom: 10%"></div></section>)html"
      u8R"html(<section><div class=a style="left: 0; right: 0; width: 50px; margin: 0 auto; top: 0; bottom: 0; height: 20px; margin-top: auto; margin-bottom: auto"></div></section>)html"
      u8R"html(<section><div class=a style="left: 0; right: 0; width: 300px; margin: 0 auto; height: 5px"></div></section>)html"
      u8R"html(<section><div class=a style="left: 10px; width: 50%; max-width: 60px; min-height: 30px; margin: 4px">xx</div></section>)html"
      u8R"html(<section><div class=a style="left: 10px; right: 10px; top: 0; bottom: 0; max-height: 20px; margin: 3px"></div></section>)html"));
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { position: relative; width: 200px; height: 60px; border: 3px solid; padding: 5px;"
      u8" margin-bottom: 10px } .a { position: absolute }",
      // Static positions: below the content so far and the margins after it.
      u8R"html(<section><div style="height: 10px; margin-bottom: 15px"></div><div class=a style="margin: 2px">xx</div>)html"
      u8R"html(<div style="margin-top: 5px; height: 5px"></div><div class=a style="left: 30px">yy</div></section>)html"
      // Nested: a positioned box contains the absolutely positioned ones in it; a fixed one goes in the view.
      u8R"html(<section><div class=a style="left: 20px; top: 20px; width: 100px; height: 50px; border: 2px solid">)html"
      u8R"html(<div class=a style="right: 0; bottom: 0; width: 10px; height: 10px"></div>)html"
      u8R"html(<div style="position: fixed; right: 5px; top: 5px; width: 10px; height: 10px"></div></div></section>)html"
      // No positioned ancestor: the initial containing block.
      u8R"html(<div><div class=a style="left: 400px; top: 300px; width: 10px; height: 10px"></div></div>)html"));
  }

  TEST_CASE("BlockLayout: absolutely positioned boxes in inline content match the render tree",
            "[Layout][BlockLayout][css2:abs-non-replaced-width]")
  {
    // Their static positions are where they'd sit on the line: after the text before them, or for a box that
    // was block-level, under the line it would have broken.
    CheckBlockLayoutMatchesRenderTree(
      AhemDocument(u8"section { position: relative; width: 150px; margin-bottom: 10px }"
                   u8" .a { position: absolute; width: 10px; height: 10px }",
                   u8R"html(<section>xx <span class=a></span>yy</section>)html"
                   u8R"html(<section><div class=a style="display: block"></div>xx yy</section>)html"
                   u8R"html(<section>xx <div class=a style="display: block"></div>yy</section>)html"
                   u8R"html(<section>xx <b>yy <i class=a style="top: 0"></i>zz</b></section>)html"));
  }

  TEST_CASE("BlockLayout: containing blocks of absolutely positioned and fixed boxes match the render tree",
            "[Layout][BlockLayout][css-position-3:def-cb]")
  {
    // Boxes with transforms, perspective, filters or containment contain fixed boxes too, as do those that
    // say they'll have one; one that says it'll be positioned contains only absolutely positioned ones.
    auto property = GENERATE(
      as<utf8_string> {}, u8"", u8"position: relative", u8"transform: translate(1px)", u8"translate: 1px",
      u8"rotate: 10deg", u8"scale: 2", u8"offset-path: path('M0 0h9')", u8"perspective: 100px",
      u8"transform-style: preserve-3d", u8"filter: opacity(50%)", u8"backdrop-filter: opacity(50%)",
      u8"contain: layout", u8"contain: paint", u8"contain: size", u8"content-visibility: auto",
      u8"will-change: transform", u8"will-change: perspective", u8"will-change: filter",
      u8"will-change: backdrop-filter", u8"will-change: contain", u8"will-change: position",
      u8"will-change: opacity", u8"opacity: .5", u8"container-type: size; width: 80px; height: 40px");
    CAPTURE(property);
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { width: 100px; height: 50px; margin: 5px; border: 2px solid; padding: 3px } "
      u8"b { right: 0; bottom: 10%; width: 50%; height: 10px } .a { position: absolute } "
      u8".f { position: fixed }",
      u8"<section><div style=\"" + property + u8"\">x<b class=a></b><b class=f></b></div></section>"));
  }

  TEST_CASE("BlockLayout: the root element contains fixed boxes only by its transforms and containment",
            "[Layout][BlockLayout][css-position-3:def-cb]")
  {
    // Not by its filters.
    // @see https://drafts.csswg.org/filter-effects-1/#FilterProperty
    auto property = GENERATE(as<utf8_string> {}, u8"filter: opacity(50%)", u8"backdrop-filter: opacity(50%)",
                             u8"will-change: filter", u8"translate: 1px", u8"contain: layout");
    CAPTURE(property);
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"html { height: 100px; margin: 20px } b { right: 0; bottom: 0; width: 50%; height: 10px } "
      u8".a { position: absolute } .f { position: fixed } html { "
        + property + u8" }",
      u8"<b class=a></b><b class=f></b>"));
  }

  TEST_CASE("BlockLayout: filtered inline boxes contain absolutely positioned and fixed boxes",
            "[Layout][BlockLayout][filter-effects-1:FilterProperty]")
  {
    // Unlike transformed ones, as transforms don't apply to inline boxes. (The render tree misplaces what
    // they contain.)
    for (auto [property, contains] :
         {Pair {u8"filter: opacity(50%)", true}, Pair {u8"backdrop-filter: opacity(50%)", true},
          Pair {u8"will-change: filter", true}, Pair {u8"translate: 1px", false},
          Pair {u8"perspective: 9px", false}, Pair {u8"will-change: transform", false},
          Pair {u8"contain: layout", false}})
    {
      INFO(css::tests::ToNarrow(property));
      ResolverFixture fixture {AhemDocument(
        u8"b { left: 0; top: 0; width: 5px; height: 5px } .a { position: absolute } .f { position: fixed }",
        utf8_string(u8"xx <span style=\"") + property
          + u8"\">yy<b id=a class=a></b><b id=f class=f></b></span>")};
      (void)fixture.Document->UpdateLayout();
      auto tree = BoxTree::Build(*fixture.Document);
      auto fragments = LayoutBoxTree(tree, BlockLayoutViewportSize);
      auto dump = DumpFragmentTree(fragments, tree);
      CHECK(dump.contains(contains ? u8"b#a at (30,0)" : u8"b#a at (0,0)"));
      CHECK(dump.contains(contains ? u8"b#f at (30,0)" : u8"b#f at (0,0)"));
    }
  }

  TEST_CASE(
    "BlockLayout: positioned inline boxes contain absolutely positioned boxes as the render tree's do",
    "[Layout][BlockLayout][css2:containing-block-details]")
  {
    // The containing block runs from the first fragment's start padding edge to the last's end padding edge;
    // a fixed box skips the inline box. A box at its static position moves with a relatively positioned
    // inline box containing it (the render tree also adds that box's borders, so this one has none).
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { width: 300px; margin-bottom: 10px } .a { position: absolute; width: 10px; height: 10px }"
      u8" .r { position: relative; padding: 2px 4px; border: 3px solid; border-left-width: 5px }",
      u8R"html(<section>xx <span id=p class=r>yy <b id=q class=a style="left: 5px; top: 4px"></b> zz</span></section>)html"
      u8R"html(<section>xx <span id=r class=r>yy<b id=s class=a style="right: 0; bottom: 0"></b></span></section>)html"
      u8R"html(<section>xx <span id=t class=r>yy <i id=u class=a style="width: 50%; left: 10%; top: 1px"></i>zz</span> ww</section>)html"
      u8R"html(<section style="width: 120px">aa <span id=v class=r>bb cc dd ee ff)html"
      u8R"html(<b id=w class=a style="width: auto; height: auto; left: 0; right: 0; top: 0; bottom: 0"></b></span></section>)html"
      u8R"html(<section>xx <span id=x class=r>yy <b id=y class=a style="position: fixed; left: 20px; top: 30px"></b></span></section>)html"
      u8R"html(<section>xx <span id=z style="position: relative; left: 7px; top: 3px">yy <em>zz <b id=aa class=a></b></em></span></section>)html"));
    // Right to left, it runs from the first fragment's right padding edge to the last's left one.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { width: 120px; direction: rtl } .a { position: absolute; left: 0; right: 0; top: 0; "
      u8"bottom: 0 }",
      u8R"html(<section>aa <span id=ab style="position: relative; border: 2px solid">bb cc dd ee ff<b id=ac class=a></b></span></section>)html"));
  }

  TEST_CASE("BlockLayout: relatively positioned table parts",
            "[Layout][BlockLayout][css-position-3:relpos-insets]")
  {
    // A caption, row group, row or cell is offset with what's in it, percentages being of the table's
    // content box, and leaves the rest where it is. (The render tree doesn't offset rows and row groups.)
    ResolverFixture fixture {AhemDocument(
      u8"table { border-spacing: 0; width: 100px; height: 60px } td, caption { padding: 0 }",
      u8R"html(<table><caption style="position: relative; left: 10%; top: 3px">c</caption>)html"
      u8R"html(<tbody style="position: relative; left: 1px; top: 2px">)html"
      u8R"html(<tr style="position: relative; left: 5%; top: 10%"><td>a</td>)html"
      u8R"html(<td style="position: relative; right: 10%; bottom: 5px">b</td></tr>)html"
      u8R"html(<tr><td>d</td><td style="position: sticky; top: 5px">e</td></tr></tbody></table>)html")};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);
    CHECK(DumpFragmentTree(LayoutBoxTree(tree, BlockLayoutViewportSize), tree)
            .ends_with(u8R"(      table at (0,0) size 100x70
        caption at (10,3) size 100x10
          line at (0,0) size 100x10
            "c" at (45,0) size 10x10
        tbody at (1,12) size 100x60
          tr at (5,6) size 100x30
            td at (0,0) size 50x30
              line at (0,10) size 50x10
                "a" at (0,10) size 10x10
            td at (40,-5) size 50x30
              line at (0,10) size 50x10
                "b" at (0,10) size 10x10
          tr at (0,30) size 100x30
            td at (0,0) size 50x30
              line at (0,10) size 50x10
                "d" at (0,10) size 10x10
            td at (50,0) size 50x30
              line at (0,10) size 50x10
                "e" at (0,10) size 10x10
)"));
  }

  TEST_CASE("BlockLayout: absolutely positioned boxes in stretched table cells match the render tree",
            "[Layout][BlockLayout][css-position-3:def-cb]")
  {
    // They're placed in the cell as its row stretches it, or where its vertical alignment moves what they're
    // in.
    auto align = GENERATE(as<utf8_string> {}, u8"top", u8"middle", u8"bottom", u8"baseline");
    auto writingMode = GENERATE(as<utf8_string> {}, u8"horizontal-tb", u8"vertical-rl");
    CAPTURE(align, writingMode);
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"td { width: 50px; border: 2px solid; padding: 3px 4px 5px 6px } .t { position: relative; "
      u8"vertical-align: "
        + align + u8"; writing-mode: " + writingMode
        + u8" } b { position: absolute; width: 5px; height: 5px }",
      u8R"html(<table style="height: 100px"><tr><td class=t>a<b id=a></b><div>x<b id=b></b></div>)html"
      u8R"html(<b id=c style="bottom: 0; right: 0"></b><b id=d style="top: 50%; left: 50%; height: 25%"></b>)html"
      u8R"html(<b id=e style="top: 0; bottom: 0; height: auto"></b><td style="font-size: 40px">y</table>)html"));
  }

  TEST_CASE("BlockLayout: table parts contain absolutely positioned boxes",
            "[Layout][BlockLayout][css-position-3:def-cb]")
  {
    // A row's or row group's containing block is its own box; a table's has its captions in it, but not its
    // borders.
    using Case = Pair<utf8_string, utf8_string>;
    auto [part, expected] = GENERATE(values<Case>({{u8"table", u8"b#b at (-20,-30) size 35x45"},
                                                   {u8"tbody", u8"b#b at (-20,-20) size 35x35"},
                                                   {u8"tr", u8"b#b at (-20,0) size 35x10"},
                                                   {u8"td", u8"b#b at (0,0) size 10x10"}}));
    auto property =
      GENERATE(as<utf8_string> {}, u8"position: relative", u8"translate: 1px", u8"will-change: transform");
    CAPTURE(part, property);
    ResolverFixture fixture {
      AhemDocument(u8"table { border-spacing: 5px; border: 3px solid } td, caption { padding: 0 } "
                   u8"b { position: absolute; inset: 0 } "
                     + part + u8" { " + property + u8" }",
                   u8"<table><caption>c</caption><tr><td>a<td>d<tr><td>f<td>g<b id=b></b></table>")};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);
    auto dump = DumpFragmentTree(LayoutBoxTree(tree, BlockLayoutViewportSize), tree);
    INFO(reinterpret_cast<const char *>(dump.c_str()));
    CHECK(dump.contains(expected));
  }

  TEST_CASE("BlockLayout: floats too wide to fit beside match the render tree",
            "[Layout][BlockLayout][css-position]")
  {
    SECTION("float avoiders that do not fit")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
        u8R"html(/style><div style="overflow: hidden"><div style="float: left; width: 50px; hei)html"
        u8R"html(ght: 50px"></div><div style="width: 20px"><div style="overflow: hidden; border)html"
        u8R"html(: 1px solid">x</div></div></div><div style="overflow: hidden"><div style="floa)html"
        u8R"html(t: left; width: 50px; height: 50px"></div><div style="width: 20px"><div style=)html"
        u8R"html("overflow: hidden">x</div></div></div><div style="overflow: hidden"><div style)html"
        u8R"html(="float: left; width: 50px; height: 50px"></div><div style="width: 70px"><div )html"
        u8R"html(style="overflow: hidden; min-width: 50px">xxxxxx</div></div></div><div style=")html"
        u8R"html(overflow: hidden"><div style="float: left; width: 50px; height: 50px"></div><d)html"
        u8R"html(iv style="width: 80px"><button style="display: block">wide button</button></di)html"
        u8R"html(v></div><div style="overflow: hidden"><div style="float: left; width: 50px; he)html"
        u8R"html(ight: 50px"></div><div style="width: 80px"><div style="display: flow-root; mar)html"
        u8R"html(gin: 0 -10px">x</div></div></div><div style="overflow: hidden"><div style="flo)html"
        u8R"html(at: left; width: 50px; height: 50px"></div><div style="width: 60px; direction:)html"
        u8R"html( rtl"><fieldset>x</fieldset></div></div>)html");
    }
    SECTION("floats in measured anonymous blocks")
    {
      CheckBlockLayoutMatchesRenderTree(
        u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
        u8R"html(/style><div style="float: left"><p>L</p><div style="float: left; width: 50px; )html"
        u8R"html(height: 50px"></div>text</div><div style="min-width: min-content"><p>L</p><div)html"
        u8R"html( style="float: left; width: 50px; height: 50px"></div>text</div><div style="fl)html"
        u8R"html(oat: left; clear: left"><div>text<div style="float: left; width: 50px; height:)html"
        u8R"html( 50px"></div></div>more<div style="float: left; width: 50px; height: 50px"></d)html"
        u8R"html(iv></div>)html");
    }
  }

  TEST_CASE("BlockLayout: absolutely positioned boxes between insets",
            "[Layout][BlockLayout][css-position-3:abspos-insets][css-position-3:abspos-margins]")
  {
    // Over-constrained, the inset on its containing block's end side gives way, and so does the auto margin
    // there if there's nothing left for them along its inline axis.
    CheckBlockLayoutScenes(
      u8R"html(.c { position: relative; width: 100px; height: 60px } .a { position: absolute; left: )html"
      u8R"html(10px; right: 30px; top: 5px; bottom: 15px; width: 20px; height: 10px })html",
      {u8R"html(<div class=c><div class=a></div></div><div class=c>)html"
       u8R"html(<div class=a style="margin: auto"></div></div><div class=c>)html"
       u8R"html(<div class=a style="margin-left: auto; margin-top: auto"></div></div><div class=c>)html"
       u8R"html(<div class=a style="margin-right: auto; margin-bottom: auto"></div></div>)html",
       u8R"html(<div class=c style="writing-mode: vertical-lr"><div class=a></div></div>)html"
       u8R"html(<div class=c style="writing-mode: vertical-rl"><div class=a></div></div>)html"
       u8R"html(<div class=c style="writing-mode: vertical-rl; direction: rtl"><div class=a></div>)html"
       u8R"html(</div><div class=c style="writing-mode: sideways-lr"><div class=a></div></div>)html"});
    CheckBlockLayoutScenes(
      u8R"html(.c { position: relative; width: 100px; height: 60px; direction: rtl } .a { position: )html"
      u8R"html(absolute; left: 10px; right: 30px; top: 5px; bottom: 15px; width: 20px; height: 10px )html"
      u8R"html(})html",
      {u8R"html(<div class=c><div class=a></div></div><div class=c>)html"
       u8R"html(<div class=a style="margin: auto"></div></div><div class=c>)html"
       u8R"html(<div class=a style="margin-left: auto"></div></div><div class=c>)html"
       u8R"html(<div class=a style="margin-right: auto"></div></div>)html"});
    CheckBlockLayoutScenes(
      u8R"html(.c { position: relative; width: 100px; height: 60px } .a { position: absolute; left: )html"
      u8R"html(10px; right: 30px; top: 5px; bottom: 15px; width: 80px; height: 50px; margin: auto })html",
      {u8R"html(<div class=c><div class=a></div></div><div class=c style="direction: rtl">)html"
       u8R"html(<div class=a></div></div><div class=c style="writing-mode: vertical-lr">)html"
       u8R"html(<div class=a></div></div><div class=c style="writing-mode: vertical-rl; direction: )html"
       u8R"html(rtl"><div class=a></div></div>)html"});
    CheckBlockLayoutScenes(
      u8R"html(.c { position: relative; width: 200px; height: 50px } .a { position: absolute; )html"
      u8R"html(height: 10px })html",
      {u8R"html(<div class=c dir=rtl><div class=a style="left: 10px; right: 10px; width: 50px">)html"
       u8R"html(</div></div>)html",
       u8R"html(<div class=c><div class=a dir=rtl style="left: 10px; right: 10px; width: 50px">)html"
       u8R"html(</div></div>)html",
       u8R"html(<div class=c style="writing-mode: vertical-rl">)html"
       u8R"html(<div class=a style="left: 10px; right: 10px; width: 50px"></div></div>)html",
       u8R"html(<div class=c><div class=a style="writing-mode: vertical-rl; left: 10px; right: 10px; )html"
       u8R"html(width: 50px"></div></div>)html",
       u8R"html(<div class=c dir=rtl><div class=a style="writing-mode: vertical-rl; left: 10px; )html"
       u8R"html(right: 10px; width: 50px"></div></div>)html"});
    // A table is as wide as its columns want in the space between, or from its static position.
    CheckBlockLayoutScenes(
      u8R"html(.c { position: relative; width: 100px; height: 60px } .t { display: table; position: )html"
      u8R"html(absolute; height: 20px } .b { width: 20px })html",
      {u8R"html(<div class=c><div class=t style="left: 10px; right: 20px"><div class=b></div></div>)html"
       u8R"html(</div><div class=c><div class=t style="left: 10px; right: 20px; margin: auto; width: )html"
       u8R"html(40px; top: 0; bottom: 0"></div></div><div class=c>)html"
       u8R"html(<div class=t style="left: 0; width: 100%; margin: 0 5px"></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { position: relative; width: 100px; height: 60px } .t { display: table; position: )html"
      u8R"html(absolute; height: 20px } .i { display: inline-block; width: 60px; height: 10px })html",
      {u8R"html(<div class=c><div class=t rect="0 0 100 24"><b class=i></b> <b class=i></b></div>)html"
       u8R"html(</div><div class=c><div class=t rect="30 60 70 24" style="left: 30px"><b class=i>)html"
       u8R"html(</b> <b class=i></b></div></div><div class=c>)html"
       u8R"html(<div class=t rect="0 120 120 20" style="width: max-content"><b class=i></b> )html"
       u8R"html(<b class=i></b></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { position: relative; width: 200px; height: 100px } table { border-spacing: 0; )html"
      u8R"html(position: absolute } td { padding: 0 })html",
      {u8R"html(<div rect="0 0 200 100" class=c><table rect="150 0 50 30" style="left: 150px">)html"
       u8R"html(<td rect="150 0 50 30">aa aa aa aa aa</table></div>)html"});
  }

  TEST_CASE("BlockLayout: static positions among blocks",
            "[Layout][BlockLayout][css-position-3:staticpos-rect]")
  {
    // An absolutely positioned box that would be inline-level goes where an empty line would start: aligned
    // and indented as its container's lines are, between its floats.
    CheckBlockLayoutScenes(
      u8R"html(#c { position: relative; width: 100px; height: 100px } #a { display: inline; )html"
      u8R"html(position: absolute; width: 50px; height: 20px } .f { width: 30px; height: 30px })html",
      {u8R"html(<div id=c style="text-align: center"><div style="height: 10px"></div>)html"
       u8R"html(<div class=f style="float: left"></div><div id=a></div></div>)html",
       u8R"html(<div id=c style="text-align: right"><div style="height: 10px"></div>)html"
       u8R"html(<div class=f style="float: right"></div><div id=a></div></div>)html",
       u8R"html(<div id=c dir=rtl><div style="height: 10px"></div><div class=f style="float: right">)html"
       u8R"html(</div><div id=a></div></div>)html",
       u8R"html(<div id=c dir=rtl style="text-align: center"><div style="height: 10px"></div>)html"
       u8R"html(<div class=f style="float: left"></div><div id=a></div></div>)html",
       u8R"html(<div id=c dir=rtl style="text-align: left"><div style="height: 10px"></div>)html"
       u8R"html(<div class=f style="float: left"></div><div id=a></div></div>)html",
       u8R"html(<div id=c style="text-indent: 15px"><div style="height: 10px"></div><div id=a></div>)html"
       u8R"html(</div>)html",
       u8R"html(<div id=c style="text-indent: 15px"><div id=a></div></div>)html",
       u8R"html(<div id=c style="text-align: center"><div id=a></div></div>)html",
       u8R"html(<div id=c style="text-align: center; writing-mode: vertical-rl">)html"
       u8R"html(<div style="width: 10px"></div><div class=f style="float: left"></div><div id=a>)html"
       u8R"html(</div></div>)html",
       u8R"html(<div id=c style="text-align: right; writing-mode: vertical-rl">)html"
       u8R"html(<div style="width: 10px"></div><div class=f style="float: right"></div><div id=a>)html"
       u8R"html(</div></div>)html",
       u8R"html(<div id=c style="text-align: justify; text-align-last: center">)html"
       u8R"html(<div style="height: 10px"></div><div id=a></div></div>)html",
       u8R"html(<div id=c style="text-align: center"><div style="height: 10px"></div>)html"
       u8R"html(<div class=f style="float: left"></div><div id=a style="display: block"></div></div>)html",
       u8R"html(<div class=f style="float: left; height: 60px"></div><div>)html"
       u8R"html(<div id=c style="text-align: center"><div style="height: 10px"></div><div id=a>)html"
       u8R"html(</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(#c { position: relative; width: 100px; height: 100px } #a { display: inline; )html"
      u8R"html(position: absolute; width: 50px; height: 20px } .f { width: 30px; height: 30px })html",
      {u8R"html(<div id=c rect="0 0 100 100" style="text-indent: 15px"><div id=a rect="15 0 50 20">)html"
       u8R"html(</div><div style="height: 10px"></div></div>)html",
       u8R"html(<div id=c rect="0 0 110 110" style="text-align: center; padding: 5px">)html"
       u8R"html(<div style="margin-bottom: 10px; height: 5px"></div>)html"
       u8R"html(<div class=f style="float: left"></div><div id=a rect="70 20 50 20"></div></div>)html"});
  }

  TEST_CASE("BlockLayout: static positions across writing modes",
            "[Layout][BlockLayout][css-position-3:staticpos-rect]")
  {
    // A box perpendicular to its parent has the corner of its margin box there that its parent's lines and
    // blocks start from, right to left as well.
    CheckBlockLayoutRects(
      u8R"html(.c { position: relative; width: 100px; height: 60px } .a { position: absolute; )html"
      u8R"html(width: 20px; height: 10px; margin: 1px 2px 3px 4px })html",
      {u8R"html(<div class=c dir=rtl><div class=a rect="78 1 20 10" style="writing-mode: )html"
       u8R"html(vertical-lr"></div></div><div class=c dir=rtl>)html"
       u8R"html(<div class=a rect="78 61 20 10" style="writing-mode: vertical-rl"></div></div>)html"
       u8R"html(<div class=c dir=rtl><div class=a rect="78 121 20 10" style="writing-mode: )html"
       u8R"html(sideways-lr"></div></div><div class=c dir=rtl><div class=a rect="78 181 20 10">)html"
       u8R"html(</div></div>)html",
       u8R"html(<div class=c dir=rtl style="writing-mode: vertical-lr">)html"
       u8R"html(<div class=a rect="4 47 20 10" style="writing-mode: horizontal-tb"></div></div>)html"
       u8R"html(<div class=c dir=rtl style="writing-mode: vertical-rl">)html"
       u8R"html(<div class=a rect="78 107 20 10" style="writing-mode: horizontal-tb"></div></div>)html"
       u8R"html(<div class=c style="writing-mode: vertical-rl">)html"
       u8R"html(<div class=a rect="78 121 20 10" style="writing-mode: horizontal-tb"></div></div>)html"
       u8R"html(<div class=c style="writing-mode: sideways-lr">)html"
       u8R"html(<div class=a rect="4 227 20 10" style="writing-mode: horizontal-tb"></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { position: relative; width: 100px; height: 60px; padding: 5px } .a { position: )html"
      u8R"html(absolute })html",
      {u8R"html(<div class=c dir=rtl><div class=a rect="0 5 105 65" style="writing-mode: )html"
       u8R"html(vertical-lr; width: stretch; height: stretch"></div></div>)html"
       u8R"html(<div class=c dir=rtl style="writing-mode: vertical-rl">)html"
       u8R"html(<div class=a rect="0 70 105 65" style="writing-mode: horizontal-tb; width: stretch; )html"
       u8R"html(height: stretch"></div></div><div class=c dir=rtl style="writing-mode: vertical-lr">)html"
       u8R"html(<div class=a rect="5 185 105 20" style="writing-mode: horizontal-tb">aa aa aa aa aa)html"
       u8R"html(</div></div>)html"});
  }

  TEST_CASE("BlockLayout: absolutely positioned boxes aligned between their insets",
            "[Layout][BlockLayout][css-position-3:abspos-layout][css-align-3:justify-abspos]")
  {
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px;  } .a { position: absolute; left: 60px; top: 50px; width:)html"
      u8R"html( 50px; height: 40px; anchor-name: --a } .p { position: absolute; position-anchor)html"
      u8R"html(: --a; inset: 10px 20px 30px 40px; margin: 1px 2px 3px 4px; place-self: center })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="117.765625 75 24.46875 10">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px;  } .a { position: absolute; left: 60px; top: 50px; width:)html"
      u8R"html( 50px; height: 40px; anchor-name: --a } .p { position: absolute; position-anchor)html"
      u8R"html(: --a; inset: 10px 20px 30px 40px; margin: 1px 2px 3px 4px; place-self: end })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="187.53125 138 24.46875 10">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px;  } .a { position: absolute; left: 60px; top: 50px; width:)html"
      u8R"html( 50px; height: 40px; anchor-name: --a } .p { position: absolute; position-anchor)html"
      u8R"html(: --a; inset: 10px 20px 30px 40px; margin: 1px 2px 3px 4px; place-self: start })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="48 12 24.46875 10">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px;  } .a { position: absolute; left: 60px; top: 50px; width:)html"
      u8R"html( 50px; height: 40px; anchor-name: --a } .p { position: absolute; position-anchor)html"
      u8R"html(: --a; inset: 10px 20px 30px 40px; margin: 1px 2px 3px 4px; place-self: self-end)html"
      u8R"html( })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="187.53125 138 24.46875 10">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px;  } .a { position: absolute; left: 60px; top: 50px; width:)html"
      u8R"html( 50px; height: 40px; anchor-name: --a } .p { position: absolute; position-anchor)html"
      u8R"html(: --a; inset: 10px 20px 30px 40px; margin: 1px 2px 3px 4px; place-self: stretch )html"
      u8R"html(})html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="48 12 164 136">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px;  } .a { position: absolute; left: 60px; top: 50px; width:)html"
      u8R"html( 50px; height: 40px; anchor-name: --a } .p { position: absolute; position-anchor)html"
      u8R"html(: --a; inset: 10px 20px 30px 40px; margin: 1px 2px 3px 4px; place-self: safe cen)html"
      u8R"html(ter })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="117.765625 75 24.46875 10">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px;  } .a { position: absolute; left: 60px; top: 50px; width:)html"
      u8R"html( 50px; height: 40px; anchor-name: --a } .p { position: absolute; position-anchor)html"
      u8R"html(: --a; inset: 10px 20px 30px 40px; justify-self: right })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="189.53125 11 24.46875 140">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px;  } .a { position: absolute; left: 60px; top: 50px; width:)html"
      u8R"html( 50px; height: 40px; anchor-name: --a } .p { position: absolute; position-anchor)html"
      u8R"html(: --a; inset: 10px 20px 30px 40px; place-self: center; width: 60px; height: 30px)html"
      u8R"html( })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="99 66 60 30">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px;  } .a { position: absolute; left: 60px; top: 50px; width:)html"
      u8R"html( 50px; height: 40px; anchor-name: --a } .p { position: absolute; position-anchor)html"
      u8R"html(: --a; inset: 10px 20px 30px 40px; place-self: end; width: 260px; height: 230px )html"
      u8R"html(})html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="4 1 260 230">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px;  } .a { position: absolute; left: 60px; top: 50px; width:)html"
      u8R"html( 50px; height: 40px; anchor-name: --a } .p { position: absolute; position-anchor)html"
      u8R"html(: --a; inset: 10px 20px auto auto; place-self: center })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="189.53125 11 24.46875 10">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px;  } .a { position: absolute; left: 60px; top: 50px; width:)html"
      u8R"html( 50px; height: 40px; anchor-name: --a } .p { position: absolute; position-anchor)html"
      u8R"html(: --a; inset: 10px 20px 30px 40px; place-self: center; margin: auto; width: 60px)html"
      u8R"html(; height: 30px })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="99 66 60 30">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; direction: rtl } .a { position: absolute; left: 60px; top)html"
      u8R"html(: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: absolute; p)html"
      u8R"html(osition-anchor: --a; inset: 10px 20px 30px 40px; margin: 1px 2px 3px 4px; place-)html"
      u8R"html(self: center })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="117.765625 75 24.46875 10">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; direction: rtl } .a { position: absolute; left: 60px; top)html"
      u8R"html(: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: absolute; p)html"
      u8R"html(osition-anchor: --a; inset: 10px 20px 30px 40px; margin: 1px 2px 3px 4px; place-)html"
      u8R"html(self: end })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="48 138 24.46875 10">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; direction: rtl } .a { position: absolute; left: 60px; top)html"
      u8R"html(: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: absolute; p)html"
      u8R"html(osition-anchor: --a; inset: 10px 20px 30px 40px; margin: 1px 2px 3px 4px; place-)html"
      u8R"html(self: start })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="187.53125 12 24.46875 10">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; direction: rtl } .a { position: absolute; left: 60px; top)html"
      u8R"html(: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: absolute; p)html"
      u8R"html(osition-anchor: --a; inset: 10px 20px 30px 40px; margin: 1px 2px 3px 4px; place-)html"
      u8R"html(self: self-end })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="48 138 24.46875 10">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; direction: rtl } .a { position: absolute; left: 60px; top)html"
      u8R"html(: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: absolute; p)html"
      u8R"html(osition-anchor: --a; inset: 10px 20px 30px 40px; margin: 1px 2px 3px 4px; place-)html"
      u8R"html(self: stretch })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="48 12 164 136">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; direction: rtl } .a { position: absolute; left: 60px; top)html"
      u8R"html(: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: absolute; p)html"
      u8R"html(osition-anchor: --a; inset: 10px 20px 30px 40px; margin: 1px 2px 3px 4px; place-)html"
      u8R"html(self: safe center })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="117.765625 75 24.46875 10">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; direction: rtl } .a { position: absolute; left: 60px; top)html"
      u8R"html(: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: absolute; p)html"
      u8R"html(osition-anchor: --a; inset: 10px 20px 30px 40px; justify-self: right })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="189.53125 11 24.46875 140">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; direction: rtl } .a { position: absolute; left: 60px; top)html"
      u8R"html(: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: absolute; p)html"
      u8R"html(osition-anchor: --a; inset: 10px 20px 30px 40px; place-self: center; width: 60px)html"
      u8R"html(; height: 30px })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="99 66 60 30">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; direction: rtl } .a { position: absolute; left: 60px; top)html"
      u8R"html(: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: absolute; p)html"
      u8R"html(osition-anchor: --a; inset: 10px 20px 30px 40px; place-self: end; width: 260px; )html"
      u8R"html(height: 230px })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="-26 1 260 230">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; direction: rtl } .a { position: absolute; left: 60px; top)html"
      u8R"html(: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: absolute; p)html"
      u8R"html(osition-anchor: --a; inset: 10px 20px auto auto; place-self: center })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="189.53125 11 24.46875 10">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; direction: rtl } .a { position: absolute; left: 60px; top)html"
      u8R"html(: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: absolute; p)html"
      u8R"html(osition-anchor: --a; inset: 10px 20px 30px 40px; place-self: center; margin: aut)html"
      u8R"html(o; width: 60px; height: 30px })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="99 66 60 30">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: vertical-rl } .a { position: absolute; left)html"
      u8R"html(: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: )html"
      u8R"html(absolute; position-anchor: --a; inset: 10px 20px 30px 40px; margin: 1px 2px 3px )html"
      u8R"html(4px; place-self: center })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="125 67.765625 10 24.46875">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: vertical-rl } .a { position: absolute; left)html"
      u8R"html(: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: )html"
      u8R"html(absolute; position-anchor: --a; inset: 10px 20px 30px 40px; margin: 1px 2px 3px )html"
      u8R"html(4px; place-self: end })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="48 123.53125 10 24.46875">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: vertical-rl } .a { position: absolute; left)html"
      u8R"html(: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: )html"
      u8R"html(absolute; position-anchor: --a; inset: 10px 20px 30px 40px; margin: 1px 2px 3px )html"
      u8R"html(4px; place-self: start })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="202 12 10 24.46875">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: vertical-rl } .a { position: absolute; left)html"
      u8R"html(: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: )html"
      u8R"html(absolute; position-anchor: --a; inset: 10px 20px 30px 40px; margin: 1px 2px 3px )html"
      u8R"html(4px; place-self: self-end })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="48 123.53125 10 24.46875">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: vertical-rl } .a { position: absolute; left)html"
      u8R"html(: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: )html"
      u8R"html(absolute; position-anchor: --a; inset: 10px 20px 30px 40px; margin: 1px 2px 3px )html"
      u8R"html(4px; place-self: stretch })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="48 12 164 136">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: vertical-rl } .a { position: absolute; left)html"
      u8R"html(: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: )html"
      u8R"html(absolute; position-anchor: --a; inset: 10px 20px 30px 40px; margin: 1px 2px 3px )html"
      u8R"html(4px; place-self: safe center })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="125 67.765625 10 24.46875">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: vertical-rl } .a { position: absolute; left)html"
      u8R"html(: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: )html"
      u8R"html(absolute; position-anchor: --a; inset: 10px 20px 30px 40px; justify-self: right )html"
      u8R"html(})html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="44 126.53125 170 24.46875">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: vertical-rl } .a { position: absolute; left)html"
      u8R"html(: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: )html"
      u8R"html(absolute; position-anchor: --a; inset: 10px 20px 30px 40px; place-self: center; )html"
      u8R"html(width: 60px; height: 30px })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="99 66 60 30">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: vertical-rl } .a { position: absolute; left)html"
      u8R"html(: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: )html"
      u8R"html(absolute; position-anchor: --a; inset: 10px 20px 30px 40px; place-self: end; wid)html"
      u8R"html(th: 260px; height: 230px })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="-26 1 260 230">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: vertical-rl } .a { position: absolute; left)html"
      u8R"html(: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: )html"
      u8R"html(absolute; position-anchor: --a; inset: 10px 20px auto auto; place-self: center })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="204 11 10 24.46875">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: vertical-rl } .a { position: absolute; left)html"
      u8R"html(: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: )html"
      u8R"html(absolute; position-anchor: --a; inset: 10px 20px 30px 40px; place-self: center; )html"
      u8R"html(margin: auto; width: 60px; height: 30px })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="99 66 60 30">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: vertical-lr } .a { position: absolute; left)html"
      u8R"html(: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: )html"
      u8R"html(absolute; position-anchor: --a; inset: 10px 20px 30px 40px; margin: 1px 2px 3px )html"
      u8R"html(4px; place-self: center })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="125 67.765625 10 24.46875">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: vertical-lr } .a { position: absolute; left)html"
      u8R"html(: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: )html"
      u8R"html(absolute; position-anchor: --a; inset: 10px 20px 30px 40px; margin: 1px 2px 3px )html"
      u8R"html(4px; place-self: end })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="202 123.53125 10 24.46875">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: vertical-lr } .a { position: absolute; left)html"
      u8R"html(: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: )html"
      u8R"html(absolute; position-anchor: --a; inset: 10px 20px 30px 40px; margin: 1px 2px 3px )html"
      u8R"html(4px; place-self: start })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="48 12 10 24.46875">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: vertical-lr } .a { position: absolute; left)html"
      u8R"html(: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: )html"
      u8R"html(absolute; position-anchor: --a; inset: 10px 20px 30px 40px; margin: 1px 2px 3px )html"
      u8R"html(4px; place-self: self-end })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="202 123.53125 10 24.46875">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: vertical-lr } .a { position: absolute; left)html"
      u8R"html(: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: )html"
      u8R"html(absolute; position-anchor: --a; inset: 10px 20px 30px 40px; margin: 1px 2px 3px )html"
      u8R"html(4px; place-self: stretch })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="48 12 164 136">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: vertical-lr } .a { position: absolute; left)html"
      u8R"html(: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: )html"
      u8R"html(absolute; position-anchor: --a; inset: 10px 20px 30px 40px; margin: 1px 2px 3px )html"
      u8R"html(4px; place-self: safe center })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="125 67.765625 10 24.46875">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: vertical-lr } .a { position: absolute; left)html"
      u8R"html(: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: )html"
      u8R"html(absolute; position-anchor: --a; inset: 10px 20px 30px 40px; justify-self: right )html"
      u8R"html(})html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="44 126.53125 170 24.46875">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: vertical-lr } .a { position: absolute; left)html"
      u8R"html(: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: )html"
      u8R"html(absolute; position-anchor: --a; inset: 10px 20px 30px 40px; place-self: center; )html"
      u8R"html(width: 60px; height: 30px })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="99 66 60 30">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: vertical-lr } .a { position: absolute; left)html"
      u8R"html(: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: )html"
      u8R"html(absolute; position-anchor: --a; inset: 10px 20px 30px 40px; place-self: end; wid)html"
      u8R"html(th: 260px; height: 230px })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="4 1 260 230">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: vertical-lr } .a { position: absolute; left)html"
      u8R"html(: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: )html"
      u8R"html(absolute; position-anchor: --a; inset: 10px 20px auto auto; place-self: center })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="204 11 10 24.46875">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: vertical-lr } .a { position: absolute; left)html"
      u8R"html(: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: )html"
      u8R"html(absolute; position-anchor: --a; inset: 10px 20px 30px 40px; place-self: center; )html"
      u8R"html(margin: auto; width: 60px; height: 30px })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="99 66 60 30">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: vertical-rl; direction: rtl } .a { position)html"
      u8R"html(: absolute; left: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a })html"
      u8R"html( .p { position: absolute; position-anchor: --a; inset: 10px 20px 30px 40px; marg)html"
      u8R"html(in: 1px 2px 3px 4px; place-self: center })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="125 67.765625 10 24.46875">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: vertical-rl; direction: rtl } .a { position)html"
      u8R"html(: absolute; left: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a })html"
      u8R"html( .p { position: absolute; position-anchor: --a; inset: 10px 20px 30px 40px; marg)html"
      u8R"html(in: 1px 2px 3px 4px; place-self: end })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="48 12 10 24.46875">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: vertical-rl; direction: rtl } .a { position)html"
      u8R"html(: absolute; left: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a })html"
      u8R"html( .p { position: absolute; position-anchor: --a; inset: 10px 20px 30px 40px; marg)html"
      u8R"html(in: 1px 2px 3px 4px; place-self: start })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="202 123.53125 10 24.46875">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: vertical-rl; direction: rtl } .a { position)html"
      u8R"html(: absolute; left: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a })html"
      u8R"html( .p { position: absolute; position-anchor: --a; inset: 10px 20px 30px 40px; marg)html"
      u8R"html(in: 1px 2px 3px 4px; place-self: self-end })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="48 12 10 24.46875">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: vertical-rl; direction: rtl } .a { position)html"
      u8R"html(: absolute; left: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a })html"
      u8R"html( .p { position: absolute; position-anchor: --a; inset: 10px 20px 30px 40px; marg)html"
      u8R"html(in: 1px 2px 3px 4px; place-self: stretch })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="48 12 164 136">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: vertical-rl; direction: rtl } .a { position)html"
      u8R"html(: absolute; left: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a })html"
      u8R"html( .p { position: absolute; position-anchor: --a; inset: 10px 20px 30px 40px; marg)html"
      u8R"html(in: 1px 2px 3px 4px; place-self: safe center })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="125 67.765625 10 24.46875">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: vertical-rl; direction: rtl } .a { position)html"
      u8R"html(: absolute; left: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a })html"
      u8R"html( .p { position: absolute; position-anchor: --a; inset: 10px 20px 30px 40px; just)html"
      u8R"html(ify-self: right })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="44 126.53125 170 24.46875">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: vertical-rl; direction: rtl } .a { position)html"
      u8R"html(: absolute; left: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a })html"
      u8R"html( .p { position: absolute; position-anchor: --a; inset: 10px 20px 30px 40px; plac)html"
      u8R"html(e-self: center; width: 60px; height: 30px })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="99 66 60 30">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: vertical-rl; direction: rtl } .a { position)html"
      u8R"html(: absolute; left: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a })html"
      u8R"html( .p { position: absolute; position-anchor: --a; inset: 10px 20px 30px 40px; plac)html"
      u8R"html(e-self: end; width: 260px; height: 230px })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="-26 -49 260 230">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: vertical-rl; direction: rtl } .a { position)html"
      u8R"html(: absolute; left: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a })html"
      u8R"html( .p { position: absolute; position-anchor: --a; inset: 10px 20px auto auto; plac)html"
      u8R"html(e-self: center })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="204 11 10 24.46875">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: vertical-rl; direction: rtl } .a { position)html"
      u8R"html(: absolute; left: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a })html"
      u8R"html( .p { position: absolute; position-anchor: --a; inset: 10px 20px 30px 40px; plac)html"
      u8R"html(e-self: center; margin: auto; width: 60px; height: 30px })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="99 66 60 30">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: sideways-lr } .a { position: absolute; left)html"
      u8R"html(: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: )html"
      u8R"html(absolute; position-anchor: --a; inset: 10px 20px 30px 40px; margin: 1px 2px 3px )html"
      u8R"html(4px; place-self: center })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="125 67.765625 10 24.46875">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: sideways-lr } .a { position: absolute; left)html"
      u8R"html(: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: )html"
      u8R"html(absolute; position-anchor: --a; inset: 10px 20px 30px 40px; margin: 1px 2px 3px )html"
      u8R"html(4px; place-self: end })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="202 12 10 24.46875">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: sideways-lr } .a { position: absolute; left)html"
      u8R"html(: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: )html"
      u8R"html(absolute; position-anchor: --a; inset: 10px 20px 30px 40px; margin: 1px 2px 3px )html"
      u8R"html(4px; place-self: start })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="48 123.53125 10 24.46875">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: sideways-lr } .a { position: absolute; left)html"
      u8R"html(: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: )html"
      u8R"html(absolute; position-anchor: --a; inset: 10px 20px 30px 40px; margin: 1px 2px 3px )html"
      u8R"html(4px; place-self: self-end })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="202 12 10 24.46875">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: sideways-lr } .a { position: absolute; left)html"
      u8R"html(: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: )html"
      u8R"html(absolute; position-anchor: --a; inset: 10px 20px 30px 40px; margin: 1px 2px 3px )html"
      u8R"html(4px; place-self: stretch })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="48 12 164 136">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: sideways-lr } .a { position: absolute; left)html"
      u8R"html(: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: )html"
      u8R"html(absolute; position-anchor: --a; inset: 10px 20px 30px 40px; margin: 1px 2px 3px )html"
      u8R"html(4px; place-self: safe center })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="125 67.765625 10 24.46875">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: sideways-lr } .a { position: absolute; left)html"
      u8R"html(: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: )html"
      u8R"html(absolute; position-anchor: --a; inset: 10px 20px 30px 40px; place-self: center; )html"
      u8R"html(width: 60px; height: 30px })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="99 66 60 30">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: sideways-lr } .a { position: absolute; left)html"
      u8R"html(: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: )html"
      u8R"html(absolute; position-anchor: --a; inset: 10px 20px 30px 40px; place-self: end; wid)html"
      u8R"html(th: 260px; height: 230px })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="4 -49 260 230">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: sideways-lr } .a { position: absolute; left)html"
      u8R"html(: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: )html"
      u8R"html(absolute; position-anchor: --a; inset: 10px 20px auto auto; place-self: center })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="204 11 10 24.46875">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: sideways-lr } .a { position: absolute; left)html"
      u8R"html(: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: )html"
      u8R"html(absolute; position-anchor: --a; inset: 10px 20px 30px 40px; place-self: center; )html"
      u8R"html(margin: auto; width: 60px; height: 30px })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="99 66 60 30">ab cd</div></div>)html"});
  }

  TEST_CASE("BlockLayout: static positions on lines that run from right to left",
            "[Layout][BlockLayout][css-position-3:static-position]")
  {
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 150px; height: 60px; direction: rtl } .p { width: 120px; height: 50px; bor)html"
      u8R"html(der: 2px solid; writing-mode: horizontal-tb } .a { position: absolute })html",
      {u8R"html(<div class=c rect="0 0 150 60"><div class=p rect="26 0 124 54"><canvas class=a r)html"
       u8R"html(ect="108 2 40 20" width=40 height=20></canvas></div></div>)html",
       u8R"html(<div class=c rect="0 0 150 60"><div class=p rect="26 0 124 54"><span class=a rec)html"
       u8R"html(t="108 2 40 20" style="width:40px;height:20px"></span></div></div>)html",
       u8R"html(<div class=c rect="0 0 150 60"><div class=p rect="26 0 124 54"><div class=a rect)html"
       u8R"html(="108 2 40 20" style="width:40px;height:20px"></div></div></div>)html",
       u8R"html(<div class=c rect="0 0 150 60"><div class=p rect="26 0 124 54"><span class=a rec)html"
       u8R"html(t="136.875 2 11.125 10">ab</span></div></div>)html",
       u8R"html(<div class=c rect="0 0 150 60"><div class=p rect="26 0 124 54">x<canvas class=a )html"
       u8R"html(rect="103 2 40 20" width=40 height=20></canvas></div></div>)html",
       u8R"html(<div class=c rect="0 0 150 60"><div class=p rect="26 0 124 54">x<span class=a re)html"
       u8R"html(ct="103 2 40 20" style="width:40px;height:20px"></span></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 150px; height: 60px; direction: rtl } .p { width: 120px; height: 50px; bor)html"
      u8R"html(der: 2px solid; writing-mode: vertical-rl } .a { position: absolute })html",
      {u8R"html(<div class=c rect="0 0 150 60"><div class=p rect="26 0 124 54"><canvas class=a r)html"
       u8R"html(ect="108 32 40 20" width=40 height=20></canvas></div></div>)html",
       u8R"html(<div class=c rect="0 0 150 60"><div class=p rect="26 0 124 54"><span class=a rec)html"
       u8R"html(t="108 32 40 20" style="width:40px;height:20px"></span></div></div>)html",
       u8R"html(<div class=c rect="0 0 150 60"><div class=p rect="26 0 124 54"><div class=a rect)html"
       u8R"html(="108 32 40 20" style="width:40px;height:20px"></div></div></div>)html",
       u8R"html(<div class=c rect="0 0 150 60"><div class=p rect="26 0 124 54"><span class=a rec)html"
       u8R"html(t="138 40.875 10 11.125">ab</span></div></div>)html",
       u8R"html(<div class=c rect="0 0 150 60"><div class=p rect="26 0 124 54">x<canvas class=a )html"
       u8R"html(rect="108 27 40 20" width=40 height=20></canvas></div></div>)html",
       u8R"html(<div class=c rect="0 0 150 60"><div class=p rect="26 0 124 54">x<span class=a re)html"
       u8R"html(ct="108 27 40 20" style="width:40px;height:20px"></span></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 150px; height: 60px; writing-mode: vertical-lr; direction: rtl } .p { widt)html"
      u8R"html(h: 120px; height: 50px; border: 2px solid; writing-mode: horizontal-tb } .a { po)html"
      u8R"html(sition: absolute })html",
      {u8R"html(<div class=c rect="0 0 150 60"><div class=p rect="0 6 124 54"><canvas class=a re)html"
       u8R"html(ct="82 8 40 20" width=40 height=20></canvas></div></div>)html",
       u8R"html(<div class=c rect="0 0 150 60"><div class=p rect="0 6 124 54"><span class=a rect)html"
       u8R"html(="82 8 40 20" style="width:40px;height:20px"></span></div></div>)html",
       u8R"html(<div class=c rect="0 0 150 60"><div class=p rect="0 6 124 54"><div class=a rect=)html"
       u8R"html("82 8 40 20" style="width:40px;height:20px"></div></div></div>)html",
       u8R"html(<div class=c rect="0 0 150 60"><div class=p rect="0 6 124 54"><span class=a rect)html"
       u8R"html(="110.875 8 11.125 10">ab</span></div></div>)html",
       u8R"html(<div class=c rect="0 0 150 60"><div class=p rect="0 6 124 54">x<canvas class=a r)html"
       u8R"html(ect="77 8 40 20" width=40 height=20></canvas></div></div>)html",
       u8R"html(<div class=c rect="0 0 150 60"><div class=p rect="0 6 124 54">x<span class=a rec)html"
       u8R"html(t="77 8 40 20" style="width:40px;height:20px"></span></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 150px; height: 60px; writing-mode: vertical-lr; direction: rtl } .p { widt)html"
      u8R"html(h: 120px; height: 50px; border: 2px solid; writing-mode: vertical-rl } .a { posi)html"
      u8R"html(tion: absolute })html",
      {u8R"html(<div class=c rect="0 0 150 60"><div class=p rect="0 6 124 54"><canvas class=a re)html"
       u8R"html(ct="82 38 40 20" width=40 height=20></canvas></div></div>)html",
       u8R"html(<div class=c rect="0 0 150 60"><div class=p rect="0 6 124 54"><span class=a rect)html"
       u8R"html(="82 38 40 20" style="width:40px;height:20px"></span></div></div>)html",
       u8R"html(<div class=c rect="0 0 150 60"><div class=p rect="0 6 124 54"><div class=a rect=)html"
       u8R"html("82 38 40 20" style="width:40px;height:20px"></div></div></div>)html",
       u8R"html(<div class=c rect="0 0 150 60"><div class=p rect="0 6 124 54"><span class=a rect)html"
       u8R"html(="112 46.875 10 11.125">ab</span></div></div>)html",
       u8R"html(<div class=c rect="0 0 150 60"><div class=p rect="0 6 124 54">x<canvas class=a r)html"
       u8R"html(ect="82 33 40 20" width=40 height=20></canvas></div></div>)html",
       u8R"html(<div class=c rect="0 0 150 60"><div class=p rect="0 6 124 54">x<span class=a rec)html"
       u8R"html(t="82 33 40 20" style="width:40px;height:20px"></span></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 150px; height: 60px; writing-mode: vertical-rl; direction: rtl } .p { widt)html"
      u8R"html(h: 120px; height: 50px; border: 2px solid; writing-mode: horizontal-tb } .a { po)html"
      u8R"html(sition: absolute })html",
      {u8R"html(<div class=c rect="0 0 150 60"><div class=p rect="26 6 124 54"><canvas class=a r)html"
       u8R"html(ect="108 8 40 20" width=40 height=20></canvas></div></div>)html",
       u8R"html(<div class=c rect="0 0 150 60"><div class=p rect="26 6 124 54"><span class=a rec)html"
       u8R"html(t="108 8 40 20" style="width:40px;height:20px"></span></div></div>)html",
       u8R"html(<div class=c rect="0 0 150 60"><div class=p rect="26 6 124 54"><div class=a rect)html"
       u8R"html(="108 8 40 20" style="width:40px;height:20px"></div></div></div>)html",
       u8R"html(<div class=c rect="0 0 150 60"><div class=p rect="26 6 124 54"><span class=a rec)html"
       u8R"html(t="136.875 8 11.125 10">ab</span></div></div>)html",
       u8R"html(<div class=c rect="0 0 150 60"><div class=p rect="26 6 124 54">x<canvas class=a )html"
       u8R"html(rect="103 8 40 20" width=40 height=20></canvas></div></div>)html",
       u8R"html(<div class=c rect="0 0 150 60"><div class=p rect="26 6 124 54">x<span class=a re)html"
       u8R"html(ct="103 8 40 20" style="width:40px;height:20px"></span></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 150px; height: 60px; writing-mode: vertical-rl; direction: rtl } .p { widt)html"
      u8R"html(h: 120px; height: 50px; border: 2px solid; writing-mode: vertical-rl } .a { posi)html"
      u8R"html(tion: absolute })html",
      {u8R"html(<div class=c rect="0 0 150 60"><div class=p rect="26 6 124 54"><canvas class=a r)html"
       u8R"html(ect="108 38 40 20" width=40 height=20></canvas></div></div>)html",
       u8R"html(<div class=c rect="0 0 150 60"><div class=p rect="26 6 124 54"><span class=a rec)html"
       u8R"html(t="108 38 40 20" style="width:40px;height:20px"></span></div></div>)html",
       u8R"html(<div class=c rect="0 0 150 60"><div class=p rect="26 6 124 54"><div class=a rect)html"
       u8R"html(="108 38 40 20" style="width:40px;height:20px"></div></div></div>)html",
       u8R"html(<div class=c rect="0 0 150 60"><div class=p rect="26 6 124 54"><span class=a rec)html"
       u8R"html(t="138 46.875 10 11.125">ab</span></div></div>)html",
       u8R"html(<div class=c rect="0 0 150 60"><div class=p rect="26 6 124 54">x<canvas class=a )html"
       u8R"html(rect="108 33 40 20" width=40 height=20></canvas></div></div>)html",
       u8R"html(<div class=c rect="0 0 150 60"><div class=p rect="26 6 124 54">x<span class=a re)html"
       u8R"html(ct="108 33 40 20" style="width:40px;height:20px"></span></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { width: 80px; padding:)html"
      u8R"html( 3px 5px 7px 9px; border: 1px solid; direction: rtl } .a { position: absolute; w)html"
      u8R"html(idth: 20px; height: 8px })html",
      {u8R"html(<div class=c rect="0 0 96 22"><i class=a rect="70 4 20 8"></i>xx</div>)html",
       u8R"html(<div class=c rect="0 0 96 22">xx<i class=a rect="60 4 20 8"></i></div>)html",
       u8R"html(<div class=c rect="0 0 96 22">xx<div class=a rect="70 14 20 8"></div>yy</div>)html",
       u8R"html(<div class=c rect="0 0 96 22"><b rect="80 3 10 11">xx<div class=a rect="70 14 20)html"
       u8R"html( 8"></div></b></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { width: 80px; padding:)html"
      u8R"html( 3px 5px 7px 9px; border: 1px solid; writing-mode: vertical-lr; direction: rtl })html"
      u8R"html( .a { position: absolute; width: 20px; height: 8px })html",
      {u8R"html(<div class=c rect="0 0 96 22"><i class=a rect="10 6 20 8"></i>xx</div>)html",
       u8R"html(<div class=c rect="0 0 96 22">xx<i class=a rect="10 -4 20 8"></i></div>)html",
       u8R"html(<div class=c rect="0 0 96 32">xx<div class=a rect="20 16 20 8"></div>yy</div>)html",
       u8R"html(<div class=c rect="0 0 96 22"><b rect="10 4 11 10">xx<div class=a rect="20 6 20 )html"
       u8R"html(8"></div></b></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { width: 80px; padding:)html"
      u8R"html( 3px 5px 7px 9px; border: 1px solid; direction: rtl; text-align: center } .a { p)html"
      u8R"html(osition: absolute; width: 20px; height: 8px })html",
      {u8R"html(<div class=c rect="0 0 96 22"><i class=a rect="35 4 20 8"></i>xx</div>)html",
       u8R"html(<div class=c rect="0 0 96 22">xx<i class=a rect="25 4 20 8"></i></div>)html",
       u8R"html(<div class=c rect="0 0 96 22">xx<div class=a rect="70 14 20 8"></div>yy</div>)html",
       u8R"html(<div class=c rect="0 0 96 22"><b rect="45 3 10 11">xx<div class=a rect="70 14 20)html"
       u8R"html( 8"></div></b></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { width: 80px; padding:)html"
      u8R"html( 3px 5px 7px 9px; border: 1px solid; direction: rtl; text-align: left } .a { pos)html"
      u8R"html(ition: absolute; width: 20px; height: 8px })html",
      {u8R"html(<div class=c rect="0 0 96 22"><i class=a rect="0 4 20 8"></i>xx</div>)html",
       u8R"html(<div class=c rect="0 0 96 22">xx<i class=a rect="-10 4 20 8"></i></div>)html",
       u8R"html(<div class=c rect="0 0 96 22">xx<div class=a rect="70 14 20 8"></div>yy</div>)html",
       u8R"html(<div class=c rect="0 0 96 22"><b rect="10 3 10 11">xx<div class=a rect="70 14 20)html"
       u8R"html( 8"></div></b></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { width: 80px; padding:)html"
      u8R"html( 3px 5px 7px 9px; border: 1px solid; direction: rtl; text-indent: 7px } .a { pos)html"
      u8R"html(ition: absolute; width: 20px; height: 8px })html",
      {u8R"html(<div class=c rect="0 0 96 22"><i class=a rect="63 4 20 8"></i>xx</div>)html",
       u8R"html(<div class=c rect="0 0 96 22">xx<i class=a rect="53 4 20 8"></i></div>)html",
       u8R"html(<div class=c rect="0 0 96 22">xx<div class=a rect="70 14 20 8"></div>yy</div>)html",
       u8R"html(<div class=c rect="0 0 96 22"><b rect="73 3 10 11">xx<div class=a rect="70 14 20)html"
       u8R"html( 8"></div></b></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { width: 80px; padding:)html"
      u8R"html( 3px 5px 7px 9px; border: 1px solid; direction: ltr; text-align: center } .a { p)html"
      u8R"html(osition: absolute; width: 20px; height: 8px })html",
      {u8R"html(<div class=c rect="0 0 96 22"><i class=a rect="45 4 20 8"></i>xx</div>)html",
       u8R"html(<div class=c rect="0 0 96 22">xx<i class=a rect="55 4 20 8"></i></div>)html",
       u8R"html(<div class=c rect="0 0 96 22">xx<i class=a rect="47.5 4 20 8"></i>yyy</div>)html",
       u8R"html(<div class=c rect="0 0 96 32">xx yyy yyy yyy yyy yyyy<i class=a rect="63.875 14 )html"
       u8R"html(20 8"></i>zz</div>)html",
       u8R"html(<div class=c rect="0 0 96 22">xx <b dir=ltr>abc<i class=a rect="56.109375 4 20 8)html"
       u8R"html("></i>de</b> f</div>)html",
       u8R"html(<div class=c rect="0 0 96 22">xx<div class=a rect="10 14 20 8"></div>yy</div>)html",
       u8R"html(<div class=c rect="0 0 96 22"><b rect="45 3 10 11">xx<div class=a rect="10 14 20)html"
       u8R"html( 8"></div></b></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { width: 80px; padding:)html"
      u8R"html( 3px 5px 7px 9px; border: 1px solid; direction: ltr; text-align: right } .a { po)html"
      u8R"html(sition: absolute; width: 20px; height: 8px })html",
      {u8R"html(<div class=c rect="0 0 96 22"><i class=a rect="80 4 20 8"></i>xx</div>)html",
       u8R"html(<div class=c rect="0 0 96 22">xx<i class=a rect="90 4 20 8"></i></div>)html",
       u8R"html(<div class=c rect="0 0 96 22">xx<i class=a rect="75 4 20 8"></i>yyy</div>)html",
       u8R"html(<div class=c rect="0 0 96 32">xx yyy yyy yyy yyy yyyy<i class=a rect="80 14 20 8)html"
       u8R"html("></i>zz</div>)html",
       u8R"html(<div class=c rect="0 0 96 22">xx <b dir=ltr>abc<i class=a rect="73.3125 4 20 8">)html"
       u8R"html(</i>de</b> f</div>)html",
       u8R"html(<div class=c rect="0 0 96 22">xx<div class=a rect="10 14 20 8"></div>yy</div>)html",
       u8R"html(<div class=c rect="0 0 96 22"><b rect="80 3 10 11">xx<div class=a rect="10 14 20)html"
       u8R"html( 8"></div></b></div>)html"});
  }
}
