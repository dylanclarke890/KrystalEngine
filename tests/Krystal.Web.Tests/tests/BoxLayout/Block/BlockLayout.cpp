#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/BoxLayout/BlockLayoutTestUtils.hpp"
#include "Krystal.Web.Tests/BoxLayout/LayoutTestUtils.hpp"
#include "Krystal.Web/BoxLayout/LayoutBoxTree.hpp"

namespace krys::web::layout::tests
{
  TEST_CASE("BlockLayout: the fragment tree", "[Layout][BlockLayout]")
  {
    ResolverFixture fixture {u8R"html(<!DOCTYPE html><style>body { margin: 0 } )html"
                             u8R"html(#a { height: 50px; padding: 5px; border: 2px solid } )html"
                             u8R"html(#b { width: 100px; height: 20px; margin-left: 10px })html"
                             u8R"html(</style><body><div id=a><div id=b></div><p hidden></p></div>)html"};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);

    // The head and the hidden paragraph generate no boxes.
    CHECK(DumpFragmentTree(LayoutBoxTree(tree, BlockLayoutViewportSize), tree)
          == u8"(initial containing block) at (0,0) size 800x600\n"
             u8"  html at (0,0) size 800x64\n"
             u8"    body at (0,0) size 800x64\n"
             u8"      div#a at (0,0) size 800x64\n"
             u8"        div#b at (17,7) size 100x20\n");
  }

  TEST_CASE("BlockLayout: display: contents matches the render tree",
            "[Layout][BlockLayout][css-display-3:contents]")
  {
    // An element with display: contents leaves its children's boxes in its place, its text styled by it.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"",
      u8R"html(<div id=a style="display: contents; border: 5px solid"><p id=a1>x</p>xx <span id=a2>y</span></div>)html"
      u8R"html(<p>a <span id=b style="display: contents; font-size: 20px">bb <b id=b1>c</b></span> d</p>)html"
      u8R"html(<ul><div style="display: contents"><li id=c1>x</li><li id=c2>x</li></div></ul>)html"
      u8R"html(<table><tbody style="display: contents"><tr><td id=d1>x</td></tr></tbody></table>)html"
      u8R"html(<section><div style="display: contents"> <p id=e1>x</p> <p id=e2>y</p> </div></section>)html"
      u8R"html(<table><tbody style="display: contents"> <tr> <td id=f1>x</td> </tr> </tbody></table>)html"));
  }

  TEST_CASE("BlockLayout: widths and horizontal margins match the render tree",
            "[Layout][BlockLayout][css2:blockwidth]")
  {
    CheckBlockLayoutMatchesRenderTree(
      u8R"html(<!DOCTYPE html><style>div { height: 10px } </style><body>)html"
      u8R"html(<div style="width: 50%"></div>)html"
      u8R"html(<div style="width: 200px; margin: 0 auto"></div>)html"
      u8R"html(<div style="width: 200px; margin-left: auto"></div>)html"
      u8R"html(<div style="width: 200px; margin-right: auto; margin-left: 30px"></div>)html"
      u8R"html(<div style="width: 900px; margin: 0 auto"></div>)html"
      u8R"html(<div style="margin: 0 5%; padding: 0 10%; border: 3px solid"></div>)html"
      u8R"html(<div style="box-sizing: border-box; width: 200px; padding: 10px; border: 5px solid"></div>)html"
      u8R"html(<div style="min-width: 900px"></div>)html"
      u8R"html(<div style="max-width: 100px; margin-left: auto"></div>)html"
      u8R"html(<div style="width: 100px; min-width: 150px; max-width: 120px"></div>)html"
      u8R"html(<div style="box-sizing: border-box; max-width: 50px; padding: 0 40px"></div>)html");
  }

  TEST_CASE("BlockLayout: heights match the render tree", "[Layout][BlockLayout][css2:normal-block]")
  {
    // Percentages resolve against a definite height, and are auto against an auto one. Nothing overflows the
    // viewport, where the render tree would make room for a scrollbar.
    CheckBlockLayoutMatchesRenderTree(
      u8R"html(<!DOCTYPE html><style>html, body { height: 100%; margin: 0 } </style><body>)html"
      u8R"html(<div style="height: 50%; padding: 4px"><div style="height: 25%"></div></div>)html"
      u8R"html(<div style="display: flow-root; min-height: 30px"><div style="height: 50%"></div></div>)html"
      u8R"html(<div style="height: 100px; max-height: 40px"></div>)html"
      u8R"html(<div style="box-sizing: border-box; height: 20px; border: 4px solid; padding: 5px"></div>)html"
      u8R"html(<div style="box-sizing: border-box; height: 5px; padding: 5px"></div>)html");
  }

  TEST_CASE("BlockLayout: nested boxes match the render tree", "[Layout][BlockLayout]")
  {
    CheckBlockLayoutMatchesRenderTree(
      u8R"html(<!DOCTYPE html><body>)html"
      u8R"html(<div style="padding: 1px; border: 2px solid"><div style="margin: 10px 20px; height: 10px"></div></div>)html"
      u8R"html(<div style="display: flow-root; padding: 3%">)html"
      u8R"html(<div style="height: 5px"></div><div style="display: none; height: 50px"></div>)html"
      u8R"html(<div style="width: 50%; padding-left: 10px"><div style="height: 7px; margin-left: 25%"></div></div>)html"
      u8R"html(</div>)html");
  }

  TEST_CASE("BlockLayout: sibling margins collapse as the render tree's do",
            "[Layout][BlockLayout][css2:collapsing-margins]")
  {
    CheckBlockLayoutMatchesRenderTree(
      u8R"html(<!DOCTYPE html><style>div { height: 10px } </style><body style="padding: 1px">)html"
      u8R"html(<div style="margin-bottom: 20px"></div><div style="margin-top: 30px"></div>)html"
      u8R"html(<div style="margin-bottom: 20px"></div><div style="margin-top: -5px"></div>)html"
      u8R"html(<div style="margin-bottom: -10px"></div><div style="margin-top: -20px"></div>)html"
      u8R"html(<div style="margin: 5% 0"></div><div style="margin: 12px 0"></div>)html");
  }

  TEST_CASE("BlockLayout: parent and child margins collapse as the render tree's do",
            "[Layout][BlockLayout][css2:collapsing-margins]")
  {
    // The first child's top margin collapses with the body's 8px, and the last one's bottom margin too.
    CheckBlockLayoutMatchesRenderTree(
      u8R"html(<!DOCTYPE html><body>)html"
      u8R"html(<div style="margin-top: 20px"><div style="margin-top: 30px; height: 10px"></div></div>)html"
      u8R"html(<div style="margin: 5px 0"><div><div style="margin: -15px 0 25px; height: 10px"></div></div></div>)html"
      u8R"html(<div style="padding-top: 1px"><div style="margin-top: 10px; height: 10px"></div></div>)html"
      u8R"html(<div style="border-bottom: 2px solid"><div style="margin-bottom: 10px; height: 10px"></div></div>)html"
      u8R"html(<div style="display: flow-root"><div style="margin: 10px 0; height: 10px"></div></div>)html"
      u8R"html(<div style="overflow: hidden"><div style="margin: 10px 0; height: 10px"></div></div>)html"
      u8R"html(<div style="height: 30px"><div style="margin: 10px 0; height: 10px"></div></div>)html"
      u8R"html(<div style="margin-bottom: 40px"><div style="margin-bottom: 15px; height: 10px"></div></div>)html");
  }

  TEST_CASE("BlockLayout: margins collapse through empty boxes as the render tree's do",
            "[Layout][BlockLayout][css2:collapsing-margins]")
  {
    CheckBlockLayoutMatchesRenderTree(
      u8R"html(<!DOCTYPE html><body style="border: 1px solid">)html"
      u8R"html(<div style="height: 10px; margin-bottom: 10px"></div><div style="margin: 15px 0 25px"></div>)html"
      u8R"html(<div style="height: 10px"></div><div style="margin: 20px 0"><div style="margin: -30px 0"></div></div>)html"
      u8R"html(<div style="height: 10px"></div><div style="margin: 10px 0; height: 0"></div>)html"
      u8R"html(<div style="height: 10px; margin-bottom: 5px"></div><div style="margin: 10px 0; min-height: 1px"></div>)html"
      u8R"html(<div style="margin-top: 7px"><div style="margin-top: 12px"></div><div style="height: 10px"></div></div>)html"
      u8R"html(<div style="padding-bottom: 3px"><div style="margin: 9px 0"></div></div>)html"
      u8R"html(<div style="height: 10px"></div>)html");
  }

  TEST_CASE("BlockLayout: anonymous blocks match the render tree", "[Layout][BlockLayout]")
  {
    // Text next to blocks is wrapped in anonymous blocks, and white space between blocks is dropped.
    CheckBlockLayoutMatchesRenderTree(
      AhemDocument(u8"div div { margin: 5px 0 }",
                   u8R"html(<div>xx <div>yy</div> zz <span>ww</span> <div>vv</div></div>)html"
                   u8R"html(<div>
  <div>x</div>
  <div>y</div>
</div>)html"
                   u8R"html(<div><span></span></div><div style="margin-top: 7px">z</div>)html"));
  }

  TEST_CASE("BlockLayout: margin trimming matches the render tree",
            "[Layout][BlockLayout][css-box-4:margin-trim]")
  {
    // A block container trims its first children's top margins, and those collapsing with them.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { width: 200px; border: 1px solid; margin-bottom: 10px } p { margin: 10px 0; height: 10px }",
      u8R"html(<section style="margin-trim: block-start"><p id=a></p><p id=b></p></section>)html"
      u8R"html(<section style="margin-trim: block-start"><div id=c style="margin-top: 5px"><p id=d></p></div><p id=e></p></section>)html"
      u8R"html(<section style="margin-trim: block-start"><div id=f style="margin: 7px 0"></div><p id=g></p></section>)html"
      u8R"html(<section style="margin-trim: block-start"><div id=k style="border-top: 1px solid"><p id=l></p></div><p id=m></p></section>)html"));
    // A flex container trims its items' margins at the start and end of each line along the main axis, and
    // at the start of its first line and the end of its last across it.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { display: flex; width: 200px; border: 1px solid; margin-bottom: 10px } div { width: 50px; "
      u8"height: 10px; margin: 5px 7px }",
      u8R"html(<section style="margin-trim: inline"><div id=a></div><div id=b></div></section>)html"
      u8R"html(<section style="margin-trim: block; align-items: flex-start"><div id=c></div><div id=d style="height: 20px"></div></section>)html"
      u8R"html(<section style="margin-trim: inline-end; flex-wrap: wrap; width: 121px"><div id=e></div><div id=f></div><div id=g></div></section>)html"
      u8R"html(<section style="margin-trim: block inline; flex-wrap: wrap; width: 130px"><div id=h></div><div id=i></div><div id=j></div></section>)html"
      u8R"html(<section style="margin-trim: block; flex-direction: column"><div id=k></div><div id=l></div></section>)html"
      u8R"html(<section style="margin-trim: inline-start; direction: rtl"><div id=m></div><div id=n></div></section>)html"
      u8R"html(<section style="margin-trim: inline; float: left; width: auto"><div id=o></div><div id=p></div></section>)html"));
  }

  TEST_CASE("BlockLayout: block-end margin trimming", "[Layout][BlockLayout][css-box-4:margin-trim-block]")
  {
    // A block container trims the margins at the end of its content: its last child's bottom margin, and
    // those collapsing with it, and what's collapsed through there goes to that end. (The render tree marks
    // them trimmed but still counts them in its height.)
    ResolverFixture fixture {
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } section { width: 200px; )html"
      u8R"html(border: 1px solid; margin-trim: block-end } p { margin: 10px 0; height: 10px })html"
      u8R"html(</style><body><section><p></p><div style="margin-bottom: 6px"><p></p></div></section>)html"
      u8R"html(<section><p></p><div></div></section>)html"};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);

    CHECK(DumpFragmentTree(LayoutBoxTree(tree, BlockLayoutViewportSize), tree)
          == u8"(initial containing block) at (0,0) size 800x600\n"
             u8"  html at (0,0) size 800x64\n"
             u8"    body at (0,0) size 800x64\n"
             u8"      section at (0,0) size 202x42\n"
             u8"        p at (1,11) size 200x10\n"
             u8"        div at (1,31) size 200x10\n"
             u8"          p at (0,0) size 200x10\n"
             u8"      section at (0,42) size 202x22\n"
             u8"        p at (1,11) size 200x10\n"
             u8"        div at (1,21) size 200x0\n");
  }

  TEST_CASE("BlockLayout: grid margin trimming matches the render tree",
            "[Layout][BlockLayout][css-box-4:margin-trim]")
  {
    // A grid container trims its items' margins on its edges: those in its first and last rows and columns.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { display: grid; width: 300px; margin-bottom: 10px; border: 1px solid; "
      u8"grid-template-columns: auto 1fr auto } div { margin: 5px 7px; border: 1px solid }",
      u8R"html(<section style="margin-trim: block"><div id=a>x</div><div id=b>x</div><div id=c>x</div><div id=d>x</div><div id=e style="grid-column: span 2">x</div></section>)html"
      u8R"html(<section style="margin-trim: inline"><div id=f>xx</div><div id=g>x</div><div id=h>xxx</div><div id=i>x</div></section>)html"
      u8R"html(<section style="margin-trim: inline-start block-end; direction: rtl"><div id=j>x</div><div id=k>x</div><div id=l>x</div><div id=m>x</div></section>)html"
      u8R"html(<section style="margin-trim: block; float: left; width: auto"><div id=p>xx xx</div><div id=q style="grid-row: 2">x</div></section>)html"));
  }

  TEST_CASE("BlockLayout: grid margin trimming after collapsed tracks",
            "[Layout][BlockLayout][css-box-4:margin-trim]")
  {
    // Collapsed `auto-fit` tracks before an item don't keep it off the grid's edge. (The render tree fails an
    // assertion measuring this, so only styles are resolved.)
    ResolverFixture fixture {
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } section { display: grid; width: 300px; margin-trim: inline-start; )html"
      u8R"html(grid-template-columns: repeat(auto-fit, 60px) } div { margin: 0 7px; height: 10px }</style>)html"
      u8R"html(<body><section><div style="grid-column: 3"></div><div style="grid-column: 4"></div></section>)html"};
    (void)fixture.Document->UpdateStyleIfNeeded();
    auto tree = BoxTree::Build(*fixture.Document);

    CHECK(DumpFragmentTree(LayoutBoxTree(tree, BlockLayoutViewportSize), tree)
          == u8"(initial containing block) at (0,0) size 800x600\n"
             u8"  html at (0,0) size 800x10\n"
             u8"    body at (0,0) size 800x10\n"
             u8"      section at (0,0) size 300x10\n"
             u8"        div at (0,0) size 53x10\n"
             u8"        div at (67,0) size 46x10\n");
  }

  TEST_CASE("BlockLayout: shadow trees match the render tree", "[Layout][BlockLayout][css-scoping-1]")
  {
    // A shadow host's boxes are its shadow tree's, with the nodes assigned to its slots in their place, as
    // the render tree builds them from the composed tree.
    constexpr auto style =
      u8R"html(<!DOCTYPE html><style>body { font: 16px/20px "Liberation Sans" }</style>)html";
    SECTION("shadow tree")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=h><template shadowrootmode=open><style>p { margin: 4px; border: 1px solid } .n { display: block; color: red }</style><p id=x>shadow <slot></slot> end</p><slot name=b class=n></slot><div>after</div></template>light <span id=s>text</span> <span id=n slot=b>named</span></div>)html");
    }
    SECTION("unslotted and fallback")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=h><template shadowrootmode=open><slot name=none>fallback <b>bold</b></slot> | <span>no slot for the light content</span></template><p>hidden light</p></div><div id=e><template shadowrootmode=open></template>never shown</div>)html");
    }
    SECTION("nested shadow trees")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=h><template shadowrootmode=open><div id=i style="border: 2px solid"><template shadowrootmode=open>[<slot></slot>]</template><slot></slot></div></template>deep</div>)html");
    }
    SECTION("details")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<details id=d><summary id=s>Summary</summary><p>Hidden</p></details><details open id=e><summary>Open</summary><p>Shown content</p></details><details id=f open><p>No summary</p></details>)html");
    }
  }

  TEST_CASE("BlockLayout: `align` on block containers", "[Layout][BlockLayout][html:align-descendants]")
  {
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .o { width: 200px; directi)html"
      u8R"html(on: ltr } .t { width: 50px } .c { margin-left: 5px })html",
      {u8R"html(<div class=o rect="0 0 200 76" align=center><div rect="75 0 50 10" class=t>x</di)html"
       u8R"html(v><div rect="75 10 50 10" class=t style='direction: rtl'>x</div><div class='t c')html"
       u8R"html( rect="77.5 20 50 10">x</div><div rect="75 30 50 10" class=t style='margin: 0 au)html"
       u8R"html(to'>x</div><table rect="94.5 40 11 16"><tr><td>x</table><p rect="90 56 20 10" st)html"
       u8R"html(yle='width: 20px; margin: 0'>y</p><div rect="75 66 50 10" class=t align=right><d)html"
       u8R"html(iv rect="115 66 10 10" style='width: 10px'>z</div></div></div>)html",
       u8R"html(<div class=o rect="0 0 200 76" align=left><div rect="0 0 50 10" class=t>x</div><)html"
       u8R"html(div rect="0 10 50 10" class=t style='direction: rtl'>x</div><div class='t c' rec)html"
       u8R"html(t="5 20 50 10">x</div><div rect="75 30 50 10" class=t style='margin: 0 auto'>x</)html"
       u8R"html(div><table rect="0 40 11 16"><tr><td>x</table><p rect="0 56 20 10" style='width:)html"
       u8R"html( 20px; margin: 0'>y</p><div rect="0 66 50 10" class=t align=right><div rect="40 )html"
       u8R"html(66 10 10" style='width: 10px'>z</div></div></div>)html",
       u8R"html(<div class=o rect="0 0 200 76" align=right><div rect="150 0 50 10" class=t>x</di)html"
       u8R"html(v><div rect="150 10 50 10" class=t style='direction: rtl'>x</div><div class='t c)html"
       u8R"html(' rect="150 20 50 10">x</div><div rect="75 30 50 10" class=t style='margin: 0 au)html"
       u8R"html(to'>x</div><table rect="189 40 11 16"><tr><td>x</table><p rect="180 56 20 10" st)html"
       u8R"html(yle='width: 20px; margin: 0'>y</p><div rect="150 66 50 10" class=t align=right><)html"
       u8R"html(div rect="190 66 10 10" style='width: 10px'>z</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .o { width: 200px; directi)html"
      u8R"html(on: rtl } .t { width: 50px } .c { margin-left: 5px })html",
      {u8R"html(<div class=o rect="0 0 200 76" align=center><div rect="75 0 50 10" class=t>x</di)html"
       u8R"html(v><div rect="75 10 50 10" class=t style='direction: rtl'>x</div><div class='t c')html"
       u8R"html( rect="77.5 20 50 10">x</div><div rect="75 30 50 10" class=t style='margin: 0 au)html"
       u8R"html(to'>x</div><table rect="94.5 40 11 16"><tr><td>x</table><p rect="90 56 20 10" st)html"
       u8R"html(yle='width: 20px; margin: 0'>y</p><div rect="75 66 50 10" class=t align=right><d)html"
       u8R"html(iv rect="115 66 10 10" style='width: 10px'>z</div></div></div>)html",
       u8R"html(<div class=o rect="0 0 200 76" align=left><div rect="0 0 50 10" class=t>x</div><)html"
       u8R"html(div rect="0 10 50 10" class=t style='direction: rtl'>x</div><div class='t c' rec)html"
       u8R"html(t="5 20 50 10">x</div><div rect="75 30 50 10" class=t style='margin: 0 auto'>x</)html"
       u8R"html(div><table rect="0 40 11 16"><tr><td>x</table><p rect="0 56 20 10" style='width:)html"
       u8R"html( 20px; margin: 0'>y</p><div rect="0 66 50 10" class=t align=right><div rect="40 )html"
       u8R"html(66 10 10" style='width: 10px'>z</div></div></div>)html",
       u8R"html(<div class=o rect="0 0 200 76" align=right><div rect="150 0 50 10" class=t>x</di)html"
       u8R"html(v><div rect="150 10 50 10" class=t style='direction: rtl'>x</div><div class='t c)html"
       u8R"html(' rect="150 20 50 10">x</div><div rect="75 30 50 10" class=t style='margin: 0 au)html"
       u8R"html(to'>x</div><table rect="189 40 11 16"><tr><td>x</table><p rect="180 56 20 10" st)html"
       u8R"html(yle='width: 20px; margin: 0'>y</p><div rect="150 66 50 10" class=t align=right><)html"
       u8R"html(div rect="190 66 10 10" style='width: 10px'>z</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .o { width: 200px })html",
      {u8R"html(<center class=o rect="0 0 200 20"><div rect="75 0 50 10" style='width: 50px'>x</)html"
       u8R"html(div><div rect="0 10 300 10" style='width: 300px'>x</div></center>)html"});
  }
}
