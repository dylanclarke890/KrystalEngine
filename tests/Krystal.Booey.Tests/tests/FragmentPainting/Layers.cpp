#include "catch2/generators/catch_generators.hpp"
#include "Krystal.Booey.Tests/FragmentSceneTestUtils.hpp"
#include "Krystal.Core/Utils/ScopeExit.hpp"
#include "Krystal.Web/HTML/Elements/HTMLCanvasElement.hpp"
#include "Krystal.Web/Page/FrameView.hpp"
#include "Krystal.Web/Platform/Scrolling/Scrollbar.hpp"
#include "Krystal.Web/Platform/Scrolling/ScrollbarThemeAdwaita.hpp"

namespace krys::boo::tests
{
  TEST_CASE("FragmentPainting: overflow clipping matches the render tree's", "[FragmentPainting]")
  {
    // A box that clips its overflow clips its content to its padding box, rounded by its border radii, or
    // along one axis for `overflow: clip`; positioned boxes in it are clipped unless their containing block
    // is outside it. It's painted whole after the flow it's in, as the render tree paints it as a layer.
    CheckFragmentPaintingMatchesRenderTree(
      "overflow",
      u8R"html(<!DOCTYPE html><style>body { font: 14px "Liberation Sans"; margin: 8px } .o { width: 60px; height: 40px; )html"
      u8R"html(border: 3px solid teal; background: #eef; margin: 4px; display: inline-block; vertical-align: top } )html"
      u8R"html(.w { width: 90px; height: 60px; background: orange }</style>)html"
      u8R"html(<div class=o style="overflow: hidden"><div class=w>Clipped text runs on</div></div>)html"
      u8R"html(<div class=o style="overflow: hidden; border-radius: 16px"><div class=w></div></div>)html"
      u8R"html(<div class=o style="overflow-x: clip"><div class=w>Wide</div></div>)html"
      u8R"html(<div class=o style="overflow: hidden; position: relative"><div class=w style="position: absolute; left: 20px; top: 10px"></div></div>)html"
      u8R"html(<div class=o style="overflow: hidden"><div class=w style="position: absolute; margin: 10px 0 0 20px; background: rgb(0 128 0 / 50%)"></div>)html"
      u8R"html(<div class=w style="position: relative; left: 10px; background: purple"></div></div>)html"
      u8R"html(<div class=o style="contain: paint"><div class=w style="background: pink">Contained</div></div>)html"
      u8R"html(<p style="margin: 4px 0">Text under <span class=o style="overflow: hidden; margin-left: -40px">over it</span> )html"
      u8R"html(and <span style="float: right; overflow: hidden; width: 30px; height: 20px; background: gold">floated</span></p>)html");
  }

  TEST_CASE("FragmentPainting: scrollbars match the render tree's", "[FragmentPainting]")
  {
    // A scroll container's scrollbars sit inside its borders, over its background, with thumbs for how much
    // of its content shows; its content is clipped out of them, and they leave a corner between them, which
    // a resizer takes.
    CheckFragmentPaintingMatchesRenderTree(
      "scrollbars",
      u8R"html(<!DOCTYPE html><style>body { font: 12px "Liberation Sans"; margin: 6px } .s { width: 62px; height: 50px; )html"
      u8R"html(border: 2px solid teal; margin: 3px; background: lightyellow; display: inline-block; vertical-align: top; )html"
      u8R"html(line-height: 14px } .w { width: 150px; height: 8px; background: coral }</style>)html"
      u8R"html(<div class=s style="overflow: scroll">Hi</div>)html"
      u8R"html(<div class=s style="overflow: auto">One two three four five six seven</div>)html"
      u8R"html(<div class=s style="overflow: auto"><div class=w></div>x</div>)html"
      u8R"html(<div class=s style="overflow: auto"><div class=w></div><div style="height: 60px; width: 30px; background: plum"></div></div>)html"
      u8R"html(<div class=s style="overflow: auto; direction: rtl"><div class=w></div><div style="height: 60px; width: 30px; background: plum"></div></div>)html"
      u8R"html(<div class=s style="overflow: auto; scrollbar-color: navy pink"><div class=w></div><div style="height: 60px"></div></div>)html"
      u8R"html(<div class=s style="overflow: scroll; scrollbar-width: thin">Thin bars here</div>)html"
      u8R"html(<div class=s style="overflow: auto; resize: both">Resize me</div>)html"
      u8R"html(<div class=s style="overflow: hidden; resize: both">Hidden</div>)html");
  }

  TEST_CASE("FragmentPainting: scroll containers' stacking contexts match the render tree's",
            "[FragmentPainting]")
  {
    // A scroll container that's a stacking context clips the layers in it out of its scrollbars too.
    CheckFragmentPaintingMatchesRenderTree(
      "scrollbars-stacking",
      u8R"html(<!DOCTYPE html><div style="overflow: scroll; position: relative; z-index: 1; width: 80px; height: 60px; )html"
      u8R"html(border: 2px solid teal; margin: 10px; background: lightyellow"><div style="position: absolute; )html"
      u8R"html(right: -15px; bottom: -15px; width: 40px; height: 40px; background: blue"></div></div>)html");
  }

  TEST_CASE("FragmentPainting: scrolled content matches the render tree's", "[FragmentPainting]")
  {
    // Scrolling moves a scroll container's content, and the layers it contains, back within its clip, and
    // its thumbs along; layers positioned outside it stay put.
    CheckFragmentPaintingMatchesRenderTree(
      "scrolled",
      u8R"html(<!DOCTYPE html><style>body { font: 12px "Liberation Sans"; margin: 6px; position: relative } )html"
      u8R"html(.s { width: 62px; height: 50px; border: 2px solid teal; margin: 3px; background: lightyellow; )html"
      u8R"html(display: inline-block; vertical-align: top; overflow: auto; line-height: 14px } )html"
      u8R"html(.w { width: 150px; height: 8px; background: linear-gradient(90deg, coral, navy) }</style>)html"
      u8R"html(<div class=s id=v>One two three four five six seven eight nine</div>)html"
      u8R"html(<div class=s id=h><div class=w></div>x</div>)html"
      u8R"html(<div class=s id=r style="direction: rtl"><div class=w></div>x</div>)html"
      u8R"html(<div class=s id=p style="position: relative"><div style="height: 30px; background: plum"></div>)html"
      u8R"html(<div style="position: absolute; top: 40px; left: 5px; width: 20px; height: 20px; background: green"></div>)html"
      u8R"html(<div style="height: 60px"></div></div>)html"
      u8R"html(<div class=s id=o><div style="height: 70px"></div><div style="position: absolute; top: 80px; left: 20px; )html"
      u8R"html(width: 20px; height: 20px; background: red"></div></div>)html"
      u8R"html(<div class=s id=n><div class=s id=i style="width: 40px; height: 40px">a b c d e f g h</div>)html"
      u8R"html(<div style="height: 40px"></div></div>)html"
      u8R"html(<div class=s id=z style="position: relative; z-index: 1"><div style="height: 30px; background: plum"></div>)html"
      u8R"html(<div style="position: absolute; top: 45px; left: 5px; width: 20px; height: 20px; background: green"></div>)html"
      u8R"html(<div style="height: 60px"></div></div>)html",
      {{u8"v", {0, 20}},
       {u8"h", {40, 0}},
       {u8"r", {-40, 0}},
       {u8"p", {0, 25}},
       {u8"o", {0, 30}},
       {u8"n", {0, 15}},
       {u8"i", {0, 10}},
       {u8"z", {0, 25}}});
  }

  TEST_CASE("FragmentPainting: overlay scrollbars match the render tree's", "[FragmentPainting]")
  {
    // Overlay scrollbars take no room and are painted over everything else once it's painted, within the
    // clips of the boxes they're in, as far as they've faded in; they leave no corner, and a resizer is
    // painted with them.
    web::ScrollbarThemeAdwaita::SetUsesOverlayScrollbars(true);
    auto classic = MakeScopeExit([] { web::ScrollbarThemeAdwaita::SetUsesOverlayScrollbars(false); });
    CheckFragmentPaintingMatchesRenderTree(
      "overlay-scrollbars",
      u8R"html(<!DOCTYPE html><style>body { font: 12px "Liberation Sans"; margin: 6px } .s { width: 62px; height: 50px; )html"
      u8R"html(border: 2px solid teal; margin: 3px; background: lightyellow; display: inline-block; vertical-align: top; )html"
      u8R"html(line-height: 14px } .w { width: 150px; height: 8px; background: coral }</style>)html"
      u8R"html(<div class=s style="overflow: scroll">Hi</div>)html"
      u8R"html(<div class=s id=v style="overflow: auto">One two three four five six seven</div>)html"
      u8R"html(<div class=s style="overflow: auto"><div class=w></div><div style="height: 60px"></div></div>)html"
      u8R"html(<div class=s style="overflow: auto; direction: rtl"><div class=w></div>x</div>)html"
      u8R"html(<div class=s style="overflow: auto; resize: both">Resize me</div>)html"
      u8R"html(<div class=s style="overflow: hidden"><div class=s style="overflow: auto; margin-left: 30px">)html"
      u8R"html(a b c d e f g h i j</div></div>)html"
      u8R"html(<div class=s style="overflow: auto; position: relative; z-index: 2">a b c d e f g h i j k l</div>)html"
      u8R"html(<div style="position: relative; z-index: 3; margin-top: -40px; height: 30px; background: plum"></div>)html",
      {{u8"v", {0, 14}}});
  }

  TEST_CASE("FragmentPainting: viewport scrollbars match the render tree's", "[FragmentPainting]")
  {
    // A document overflowing the viewport gets the view's scrollbars, which take room from the initial
    // containing block and show the root's background under them; scrolled, everything but what's fixed to
    // the viewport moves.
    auto html =
      u8R"html(<!DOCTYPE html><style>html { background: linear-gradient(lightblue, white) } body { margin: 6px; )html"
      u8R"html(font: 12px "Liberation Sans" }</style>)html"
      u8R"html(<div style="width: 360px; height: 260px; background: repeating-linear-gradient(45deg, coral 0 10px, )html"
      u8R"html(gold 10px 20px)">Some text</div>)html"
      u8R"html(<div style="position: fixed; right: 10px; bottom: 10px; width: 40px; height: 30px; background: navy"></div>)html"
      u8R"html(<div style="position: absolute; left: 100px; top: 120px; width: 40px; height: 30px; background: green"></div>)html";
    CheckFragmentPaintingMatchesRenderTree("viewport-scrollbars", html);
    CheckFragmentPaintingMatchesRenderTree("viewport-scrolled", html, {{u8"", {30, 45}}});
  }

  TEST_CASE("FragmentPainting: boxes in positioned inline boxes match the render tree's",
            "[FragmentPainting]")
  {
    // A positioned inline box contains the absolutely positioned boxes in it, across its lines.
    CheckFragmentPaintingMatchesRenderTree(
      "positioned-inline",
      u8R"html(<!DOCTYPE html><style>body { font: 14px "Liberation Sans"; margin: 8px; width: 160px } span { )html"
      u8R"html(position: relative; background: yellow; border: 2px solid } b { position: absolute; )html"
      u8R"html(background: rgb(0 128 0 / 60%) }</style><p><span>Across two lines of the text)html"
      u8R"html(<b style="left: 0; right: 0; top: 0; bottom: 0"></b></span></p>)html"
      u8R"html(<p>More <span style="left: 10px">inline<b style="right: -20px; top: 5px; width: 30px; height: 20px">)html"
      u8R"html(</b></span></p>)html");
  }

  TEST_CASE("FragmentPainting: stacking contexts match the render tree's", "[FragmentPainting]")
  {
    // Opacity, transforms and blend modes paint a box as a layer in z-order, its content grouped; a
    // relatively positioned inline box paints over the content after it. (The render tree doesn't paint an
    // inline box with opacity at all, so there's none here.)
    CheckFragmentPaintingMatchesRenderTree(
      "stacking-contexts",
      u8R"html(<!DOCTYPE html><style>body { font: 14px "Liberation Sans"; margin: 8px } div { width: 60px; height: 20px } p { margin: 4px 0 })html"
      u8R"html(</style><div style="background: red; opacity: 0.5"><div style="background: blue; width: 30px; )html"
      u8R"html(margin-left: 20px"></div></div><div style="background: orange; margin-top: -10px"></div>)html"
      u8R"html(<div style="background: teal; transform: translate(80px, -50px) rotate(20deg); border: 2px solid">Turned</div>)html"
      u8R"html(<div style="background: rgb(0 200 0); transform: scale(0.5); transform-origin: 0 0"></div>)html"
      u8R"html(<div style="background: gold; mix-blend-mode: multiply; margin-top: -10px; width: 100px"></div>)html"
      u8R"html(<div style="position: relative; z-index: -1; background: pink; margin-top: -20px"></div>)html"
      u8R"html(<p>Text <span style="position: relative; left: 30px; background: yellow">moved over</span> after it</p>)html");
  }

  TEST_CASE("FragmentPainting: the root stacking context matches the render tree's", "[FragmentPainting]")
  {
    // The root element establishes the root stacking context: its background, on the canvas, and its borders
    // go under the boxes with negative z-indices, and the body's background over them.
    CheckFragmentPaintingMatchesRenderTree(
      "root-stacking-context",
      u8R"html(<!DOCTYPE html><style>html { background: #def; border: 8px solid navy } body { margin: 8px; )html"
      u8R"html(background: lightyellow; height: 60px } div { position: absolute; width: 60px; height: 40px }</style>)html"
      u8R"html(<div style="z-index: -1; background: rgb(255 0 0 / 70%); left: 0; top: 0"></div>)html"
      u8R"html(<div style="z-index: -2; background: green; left: 40px; top: 20px"></div>)html"
      u8R"html(<div style="z-index: 1; background: rgb(0 0 255 / 50%); left: 80px; top: 30px"></div>)html");
  }

  TEST_CASE("FragmentPainting: sticky boxes match the render tree's", "[FragmentPainting]")
  {
    // Sticky boxes move into the viewport, or their scroll container, and paint over the boxes after them.
    // (The render tree measures a sticky inline box in whole pixels, so this one starts at one.)
    CheckFragmentPaintingMatchesRenderTree(
      "sticky",
      u8R"html(<!DOCTYPE html><style>body { font: 14px "Liberation Sans"; margin: 8px } section { width: 200px; )html"
      u8R"html(height: 70px; margin-bottom: 4px; background: #eee } .s { position: sticky; height: 20px; )html"
      u8R"html(background: rgb(0 128 255 / 70%) }</style>)html"
      u8R"html(<section><div class=s style="top: 30px">Sticky</div><div style="background: orange; height: 30px">)html"
      u8R"html(After</div></section><section style="overflow: hidden; padding: 4px; height: 40px">)html"
      u8R"html(<div class=s style="top: 10px; left: 30px; width: 100px">Scroller</div></section>)html"
      u8R"html(<p style="margin: 0"><span style="position: sticky; left: 150px; background: yellow">inline</span> xx</p>)html");
  }

  TEST_CASE("FragmentPainting: scrolled sticky boxes match the render tree's", "[FragmentPainting]")
  {
    // Scrolling moves sticky boxes to keep them in their scrollports, as far as their containing blocks let
    // them: the viewport's and a scroll container's.
    CheckFragmentPaintingMatchesRenderTree(
      "sticky-scrolled",
      u8R"html(<!DOCTYPE html><style>body { font: 14px "Liberation Sans"; margin: 8px; height: 600px } )html"
      u8R"html(.s { position: sticky; height: 20px; background: rgb(0 128 255 / 70%) }</style>)html"
      u8R"html(<div style="height: 120px; background: #eee"><div class=s style="top: 5px">Page</div></div>)html"
      u8R"html(<div id=c style="overflow: auto; width: 160px; height: 80px; background: lightyellow">)html"
      u8R"html(<div style="height: 30px"></div><div class=s style="top: 0">Scroller</div>)html"
      u8R"html(<div style="height: 140px; background: linear-gradient(coral, gold)"></div></div>)html"
      u8R"html(<p style="width: 160px">Some <span style="position: sticky; top: 10px; background: yellow">inline</span></p>)html",
      {{u8"", {0, 60}}, {u8"c", {0, 50}}});
  }

  TEST_CASE("FragmentPainting: boxes that follow scrolled anchors match the render tree's",
            "[FragmentPainting][css-anchor-position-1:scroll]")
  {
    CheckFragmentPaintingMatchesRenderTree(
      "anchored-scrolled",
      u8R"html(<!DOCTYPE html><style>body { margin: 0; height: 600px } .a { background: gold; width: 40px; height: 20px } )html"
      u8R"html(.t { position: absolute; width: 30px; height: 12px; background: teal }</style>)html"
      u8R"html(<div id=c style="overflow: auto; width: 140px; height: 90px; background: #eee"><div style="height: 50px"></div>)html"
      u8R"html(<div class=a style="anchor-name: --a"></div><div style="height: 200px"></div></div>)html"
      u8R"html(<div class=t style="position-anchor: --a; left: anchor(right); top: anchor(bottom); anchor-name: --b"></div>)html"
      u8R"html(<div class=t style="position-anchor: --a; position-area: top right; background: coral"></div>)html"
      u8R"html(<div class=t style="position-anchor: --b; left: anchor(right); top: anchor(top); background: plum"></div>)html"
      u8R"html(<div class=a style="margin: 10px; anchor-name: --p"></div><div class=t style="position: fixed; )html"
      u8R"html(position-anchor: --p; left: anchor(right); top: anchor(top)"></div>)html",
      {{u8"", {0, 15}}, {u8"c", {0, 20}}});
  }

  TEST_CASE("FragmentPainting: absolutely positioned children of flex and grid containers paint in order",
            "[FragmentPainting][css-flexbox-1:order-modified-document-order]")
  {
    // In document order with the items, as if their own `order` were 0.
    CheckFragmentPaintingMatchesRenderTree(
      "out-of-flow-order",
      u8R"html(<!DOCTYPE html><style>body { margin: 6px } section { height: 30px; margin-bottom: 8px; position: relative } )html"
      u8R"html(.g { display: grid; grid: 26px / 40px } .f { display: flex } i { position: relative; width: 30px; height: 20px; grid-area: 1 / 1 } )html"
      u8R"html(b { position: absolute; width: 20px; height: 28px; left: 15px; top: 5px; background: green } i { background: gold } i + i { background: teal; left: 5px }</style>)html"
      u8R"html(<section class=g><i></i><b></b></section><section class=g><b></b><i></i></section>)html"
      u8R"html(<section class=g><i></i><b></b><i></i></section><section class=f><i></i><b></b><i></i></section>)html");
    // The render tree doesn't paint positioned items by `order` (see KNOWN-ISSUES.md).
    CheckScenesPaintLike(
      "out-of-flow-order-modified",
      {{u8R"html(<style>body{margin:6px}section{height:30px;position:relative;display:flex}i{position:relative;width:30px;)html"
        u8R"html(height:20px;background:gold}b{position:absolute;width:20px;height:28px;left:15px;top:5px;background:green})html"
        u8R"html(#t{background:teal;left:5px}</style><section><b style='order:2'></b><i style='order:1'></i><i id=t style='order:-1'></i></section>)html",
        u8R"html(<style>body{margin:6px}section{height:30px;position:relative;display:flex}i{position:relative;width:30px;)html"
        u8R"html(height:20px;background:gold}b{position:absolute;width:20px;height:28px;left:15px;top:5px;background:green})html"
        u8R"html(#t{background:teal;left:5px}</style><section><b style='z-index:2'></b><i style='order:1;z-index:3'></i><i id=t style='z-index:1'></i></section>)html"}});
  }

  TEST_CASE("FragmentPainting: scrolled flex containers match the render tree's", "[FragmentPainting]")
  {
    // A flex container clips and scrolls its items like a block, and a reversed or end-aligned one starts
    // scrolled to its start, reaching the items pushed out of it.
    CheckFragmentPaintingMatchesRenderTree(
      "flex-scrolled",
      u8R"html(<!DOCTYPE html><style>body { margin: 6px } section { display: flex; width: 70px; height: 50px; )html"
      u8R"html(border: 2px solid teal; margin: 3px; background: lightyellow; overflow: auto; float: left } )html"
      u8R"html(b { flex: none; width: 30px; height: 30px; border: 2px solid navy } )html"
      u8R"html(b:nth-child(1) { background: coral } b:nth-child(2) { background: gold } b:nth-child(3) { background: plum })html"
      u8R"html(</style><section id=a><b></b><b></b><b></b></section>)html"
      u8R"html(<section id=b style="flex-direction: row-reverse"><b></b><b></b><b></b></section>)html"
      u8R"html(<section id=c style="flex-direction: column-reverse"><b></b><b></b></section>)html"
      u8R"html(<section id=d style="justify-content: center"><b></b><b></b><b></b></section>)html"
      u8R"html(<section id=e style="flex-direction: row-reverse"><b></b><b></b><b></b></section>)html",
      {{u8"a", {20, 0}}, {u8"e", {-20, 0}}});
  }

  TEST_CASE("FragmentPainting: positioned boxes match the render tree's", "[FragmentPainting]")
  {
    // Positioned boxes paint over the block flow in tree order, unless their z-indices say otherwise: a
    // negative one goes under the blocks, and a box establishing a stacking context keeps its children in it.
    CheckFragmentPaintingMatchesRenderTree(
      "positioned",
      u8R"html(<!DOCTYPE html><style>body { font: 14px "Liberation Sans"; margin: 8px } div { width: 80px; height: 40px })html"
      u8R"html(.a { position: absolute }</style>)html"
      u8R"html(<div style="background: #ccc; position: relative; left: 20px; top: 10px; border: 2px solid">Relative)html"
      u8R"html(<div class=a style="right: -50px; bottom: -30px; background: rgb(255 0 0 / 70%)"></div></div>)html"
      u8R"html(<div style="background: orange; height: 60px">In flow</div>)html"
      u8R"html(<div class=a style="left: 60px; top: 70px; background: blue; z-index: 2"></div>)html"
      u8R"html(<div class=a style="left: 150px; top: 60px; background: green; z-index: 1">)html"
      u8R"html(<div class=a style="left: 20px; top: 20px; background: purple; z-index: 5"></div></div>)html"
      u8R"html(<div class=a style="left: 4px; top: 100px; width: 200px; background: teal; z-index: -1"></div>)html"
      u8R"html(<div style="position: fixed; right: 0; bottom: 0; width: auto; height: auto; padding: 4px; )html"
      u8R"html(background: yellow; border: 1px solid">Fixed</div>)html");
  }

  TEST_CASE("FragmentPainting: shadow trees and skipped content match the render tree's",
            "[FragmentPainting][css-scoping-1][css-contain-2]")
  {
    // A shadow host paints its shadow tree, with the nodes assigned to its slots in their place; a closed
    // `details` element and other boxes whose content is skipped paint none of it.
    CheckFragmentPaintingMatchesRenderTree(
      "shadow trees",
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 13px/18px "Liberation Sans" } div { margin-bottom: 6px })html"
      u8R"html(</style><div><template shadowrootmode=open><style>p { margin: 0; border: 2px solid #238; )html"
      u8R"html(background: #dde4ff } ::slotted(b) { color: #c35 }</style><p>Shadow <slot></slot> end</p></template>)html"
      u8R"html(light <b>slotted</b></div><details><summary>Closed</summary>Hidden content</details>)html"
      u8R"html(<details open><summary>Open</summary>Shown content</details><div style="content-visibility: )html"
      u8R"html(hidden; border: 2px solid #c35; background: #fc8; contain-intrinsic-size: 120px 20px; width: )html"
      u8R"html(max-content">Skipped</div><div style="contain: size; border: 1px solid; height: 10px">Overflowing )html"
      u8R"html(contained text</div>)html");
  }

  TEST_CASE("FragmentPainting: transformed boxes at fractional positions match the render tree's",
            "[FragmentPainting][css-transforms-1]")
  {
    CheckFragmentPaintingMatchesRenderTree(
      "transforms at fractional positions",
      u8R"html(<!DOCTYPE html><style>div { position: absolute; width: 24.5px; height: 24px; b)html"
      u8R"html(ackground: #38e } div div { background: #fc6; width: 9px; height: 9px; left: 3)html"
      u8R"html(.4px; top: 2.6px }</style><div style="left: 30.4px; top: 20px; transform: rota)html"
      u8R"html(te(20deg)"></div><div style="left: 80.6px; top: 20.7px; transform: scale(1.5)")html"
      u8R"html(></div><div style="left: 130.4px; top: 20.4px; transform: rotate(10deg)"><div>)html"
      u8R"html(</div></div><div style="left: 180.6px; top: 20.3px; transform: rotate(10deg)">)html"
      u8R"html(<div style="transform: rotate(30deg)"></div></div><div style="left: 230.3px; t)html"
      u8R"html(op: 20.6px; padding: 3.3px; transform: rotate(45deg); transform-box: content-b)html"
      u8R"html(ox; transform-origin: 0 0"></div><p style="margin-top: 80px">a <span style="di)html"
      u8R"html(splay: inline-block; width: 24px; height: 24px; background: #38e; transform: r)html"
      u8R"html(otate(20deg)"></span>)html");
  }

  TEST_CASE("FragmentPainting: boxes smaller than their scrollbars match the render tree's",
            "[FragmentPainting][css-overflow-3]")
  {
    CheckFragmentPaintingMatchesRenderTree(
      "boxes smaller than their scrollbars",
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
      u8R"html(.s { overflow: scroll; box-sizing: border-box; border: 1px solid; background: )html"
      u8R"html(lime; margin-bottom: 4px }</style><div class=s style="width: 6px; height: 40px)html"
      u8R"html(">x</div><div class=s style="width: 60px; height: 9px">x</div><div class=s sty)html"
      u8R"html(le="width: 12px; height: 12px">x</div><div class=s dir=rtl style="width: 12px;)html"
      u8R"html( height: 40px">x</div><div style="float: left; width: min-content; border: 1px)html"
      u8R"html( solid"><select multiple style="width: 50%"><option>One<option selected>Two<op)html"
      u8R"html(tion>3</select></div>)html");
  }

  TEST_CASE("FragmentPainting: a scrollable box is painted in its flow under what follows it",
            "[FragmentPainting][css-overflow-3]")
  {
    // The render tree paints it after its flow, over what follows it (KNOWN-ISSUES.md).
    auto image = PaintFragmentsAndRenderTree(
      u8R"html(<!DOCTYPE html><style>body { margin: 0 }</style><div style="overflow: auto; he)html"
      u8R"html(ight: 30px; background: lime"><p style="height: 90px; margin: 0"></p></div><di)html"
      u8R"html(v style="margin-top: -10px; height: 20px; background: blue"></div>)html");
    CHECK(image.first.Pixels[25u * image.first.Width + 10u] == Array<uint8, 4> {0, 0, 255, 255});
    CHECK(image.first.Pixels[10u * image.first.Width + 10u] == Array<uint8, 4> {0, 255, 0, 255});
  }

  TEST_CASE("FragmentPainting: boxes clipping their overflow paint with their flow, as the render tree's",
            "[FragmentPainting][css-overflow-3]")
  {
    CheckFragmentPaintingMatchesRenderTree(
      "clipping boxes under what follows",
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
      u8R"html(.o { margin: -10px 0 4px; background: pink } .c { height: 25px; width: 90px; b)html"
      u8R"html(ackground: lime; border: 2px solid }</style><div class=c style="overflow: hidd)html"
      u8R"html(en">one two <i>three</i> four five<u style="float: right; background: red">f</)html"
      u8R"html(u></div><div class=o>over</div><div class=c style="overflow: hidden; border-ra)html"
      u8R"html(dius: 9px">one two <i>three</i> four five<u style="float: right; background: r)html"
      u8R"html(ed">f</u></div><div class=o>over</div><div class=c style="float: left; overflo)html"
      u8R"html(w: hidden">one two <i>three</i> four five<u style="float: right; background: r)html"
      u8R"html(ed">f</u></div><div class=o>over</div>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "boxes with clipped overflow",
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
      u8R"html(.o { margin: -10px 0 4px; background: pink } .c { height: 25px; width: 90px; b)html"
      u8R"html(ackground: lime; border: 2px solid }</style><div class=c style="overflow: clip)html"
      u8R"html(">one two <i>three</i> four five<u style="float: right; background: red">f</u>)html"
      u8R"html(</div><div class=o>over</div><div class=c style="overflow: clip; border-radius)html"
      u8R"html(: 9px">one two <i>three</i> four five<u style="float: right; background: red">)html"
      u8R"html(f</u></div><div class=o>over</div><div style="overflow: clip; border: 2px soli)html"
      u8R"html(d">x<u style="float: left; height: 35px; background: red">f</u></div>beside<di)html"
      u8R"html(v style="overflow: hidden">avoids</div>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "clipping boxes on lines",
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
      u8R"html(.o { margin: -10px 0 4px; background: pink }</style><div>a <span style="displa)html"
      u8R"html(y: inline-block; overflow: hidden; height: 15px; background: lime">clipped<br>)html"
      u8R"html(b</span> <input value=text style="overflow: hidden; border-radius: 8px"></div>)html"
      u8R"html(<div class=o>over</div><div style="display: flex"><b style="overflow: hidden; )html"
      u8R"html(height: 12px; background: lime; outline: 2px solid red">item</b></div><div cla)html"
      u8R"html(ss=o>over</div><table style="border-collapse: collapse"><tr><td style="overflo)html"
      u8R"html(w: hidden; border: 3px solid; background: lime">cell</table><div class=o>over<)html"
      u8R"html(/div>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "scrolled clipping boxes",
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans"; orphans: 1; widows: 1 } )html"
      u8R"html(.o { margin: -10px 0 4px; background: pink } .c { height: 25px; width: 90px; b)html"
      u8R"html(ackground: lime; overflow: hidden }</style><div id=a class=c>one two three fou)html"
      u8R"html(r five<p style="overflow: hidden; background: aqua; height: 20px">in</p></div>)html"
      u8R"html(<div class=o>over</div><div id=b class=c>one <span style="position: relative; )html"
      u8R"html(background: aqua">two</span> three four<div style="overflow: auto; height: 20p)html"
      u8R"html(x">x<br>y</div></div><div class=o>over</div><div id=c class=c style="columns: )html"
      u8R"html(2; column-rule: 1px solid">one two three four five six</div><div class=o>over<)html"
      u8R"html(/div>)html",
      {{u8"a", {0, 15}}, {u8"b", {0, 15}}, {u8"c", {0, 9}}});
  }

  TEST_CASE("FragmentPainting: a clipping fieldset leaves the layers in its legend whole",
            "[FragmentPainting][html-fieldsets]")
  {
    // The render tree clips them with the fieldset's content (KNOWN-ISSUES.md).
    auto image = PaintFragmentsAndRenderTree(
      u8R"html(<!DOCTYPE html><style>body, fieldset, legend { margin: 0; padding: 0 } b { dis)html"
      u8R"html(play: block; position: relative; width: 40px; height: 30px; background: blue })html"
      u8R"html(</style><fieldset style="overflow: hidden; border: 10px solid; height: 60px"><)html"
      u8R"html(legend><b></b></legend></fieldset>)html");
    CHECK(image.first.Pixels[5u * image.first.Width + 25u] == Array<uint8, 4> {0, 0, 255, 255});
    CHECK(image.first.Pixels[25u * image.first.Width + 25u] == Array<uint8, 4> {0, 0, 255, 255});
  }

  TEST_CASE("FragmentPainting: replaced boxes clip their content to their rounded corners",
            "[FragmentPainting]")
  {
    CheckFragmentPaintingMatchesRenderTree(
      "rounded images",
      u8R"html(<!DOCTYPE html><style>body { margin: 0; font: 16px/20px "Liberation Sans" } sv)html"
      u8R"html(g { vertical-align: top }</style><img style="border-radius:20px" width=80 heig)html"
      u8R"html(ht=60 src="data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncA)html"
      u8R"html(AAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==">)html"
      u8R"html(<img style="border-radius:20px;border:5px solid blue;padding:5px;object-fit:co)html"
      u8R"html(ntain" width=80 height=60 src="data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAA)html"
      u8R"html(AgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswA)html"
      u8R"html(AAAABJRU5ErkJggg==">)html");
  }

  TEST_CASE("FragmentPainting: effects apply to the positioned boxes in them",
            "[FragmentPainting][css-position-4:painting-order]")
  {
    // A stacking context's opacity, filter, clip path, mask and blend mode are for all the layers in it.
    CheckScenesMatchRenderTree(
      "effects",
      {u8R"html(<div style="opacity:.5;background:red;width:100px;height:50px">)html"
       u8R"html(<div style="position:absolute;left:50px;top:30px;width:50px;height:50px;)html"
       u8R"html(background:blue"></div></div>)html",
       u8R"html(<div style="clip-path:inset(20px);background:red;width:100px;height:50px">)html"
       u8R"html(<div style="position:absolute;left:50px;top:30px;width:50px;height:50px;)html"
       u8R"html(background:blue"></div></div>)html",
       u8R"html(<div style="mix-blend-mode:multiply;background:red;width:100px;height:50px">)html"
       u8R"html(<div style="position:absolute;left:50px;top:30px;width:50px;height:50px;)html"
       u8R"html(background:yellow"></div></div>)html",
       u8R"html(<div style="isolation:isolate;background:red;width:100px;height:50px">)html"
       u8R"html(<div style="position:absolute;z-index:-1;left:50px;top:30px;width:50px;height:50px;)html"
       u8R"html(background:blue"></div></div>)html",
       u8R"html(<div style="opacity:.5;transform:translate(10px);width:60px;height:40px;)html"
       u8R"html(background:gold;position:relative">)html"
       u8R"html(<div style="position:fixed;left:20px;top:20px;width:60px;height:40px;background:teal">)html"
       u8R"html(</div></div>)html",
       u8R"html(<div style="will-change:transform;width:60px;height:40px;background:gold">)html"
       u8R"html(<div style="position:fixed;left:20px;top:20px;width:60px;height:40px;background:teal">)html"
       u8R"html(</div></div>)html"});
  }

  TEST_CASE("FragmentPainting: fixed backgrounds in transformed boxes scroll with them",
            "[FragmentPainting][css-backgrounds-3:background-attachment]")
  {
    // As in Chrome. (The render tree fixes them to the viewport.)
    CheckScenesPaintLike(
      "fixed-background-in-transform",
      {{u8R"html(<div style="transform:translate(50px,20px)">)html"
        u8R"html(<div style="width:100px;height:80px;background:linear-gradient(to right,red,blue) )html"
        u8R"html(fixed"></div></div>)html",
        u8R"html(<div style="transform:translate(50px,20px)">)html"
        u8R"html(<div style="width:100px;height:80px;background:linear-gradient(to right,red,blue)">)html"
        u8R"html(</div></div>)html"}});
    // So does the transformed box's own.
    CheckScenesMatchRenderTree(
      "fixed-background-with-transform",
      {u8R"html(<div style="transform:translate(50px,20px);width:100px;height:80px;)html"
       u8R"html(background:linear-gradient(to right,red,blue) fixed"></div>)html"});
  }

  TEST_CASE("FragmentPainting: individual transforms and perspective match the render tree's",
            "[FragmentPainting][css-transforms-2:individual-transforms]")
  {
    // With `transform`, `offset-path`, `perspective`, `preserve-3d` and `backface-visibility`, on blocks,
    // inline-blocks and table parts, and none on inline boxes.
    CheckScenesMatchRenderTree(
      "individual-transforms",
      {u8R"html(<div style="translate:20px 10px;width:60px;height:40px;background:gold"></div>)html",
       u8R"html(<div style="rotate:20deg;width:60px;height:40px;background:gold"></div>)html",
       u8R"html(<div style="scale:1.5;width:60px;height:40px;background:gold"></div>)html",
       u8R"html(<div style="translate:20px 10px;rotate:20deg;scale:1.5;transform:skew(10deg);)html"
       u8R"html(width:60px;height:40px;background:gold"></div>)html",
       u8R"html(<div style="offset-path:path('M50 50h100');offset-distance:50%;width:60px;height:40px;)html"
       u8R"html(background:gold"></div>)html",
       u8R"html(<div style="perspective:100px;width:100px;height:80px;background:silver">)html"
       u8R"html(<div style="transform:rotateY(45deg);width:60px;height:40px;background:gold"></div>)html"
       u8R"html(</div>)html",
       u8R"html(<div style="transform:perspective(100px) rotateY(45deg);width:60px;height:40px;)html"
       u8R"html(background:gold"></div>)html",
       u8R"html(<div style="transform-style:preserve-3d;transform:rotateY(45deg);width:100px;)html"
       u8R"html(height:80px;background:silver">)html"
       u8R"html(<div style="transform:rotateY(45deg);width:60px;height:40px;background:gold"></div>)html"
       u8R"html(</div>)html",
       u8R"html(<div style="transform:rotateY(180deg);backface-visibility:hidden;width:60px;)html"
       u8R"html(height:40px;background:gold"></div>)html",
       u8R"html(<div style="transform-box:content-box;transform-origin:0 0;padding:20px;)html"
       u8R"html(transform:rotate(20deg);width:60px;height:40px;background:gold"></div>)html",
       u8R"html(<span style="translate:20px 10px;background:gold">inline</span>)html",
       u8R"html(<div style="display:inline-block;translate:20px 10px;background:gold">inline-block)html"
       u8R"html(</div>)html",
       u8R"html(<table style="translate:20px 10px;background:gold"><tr style="translate:10px">)html"
       u8R"html(<td style="background:teal;translate:0 20px">cell</table>)html",
       u8R"html(<div style="overflow:hidden;width:60px;height:40px;background:silver">)html"
       u8R"html(<div style="translate:20px 10px;width:60px;height:40px;background:gold"></div></div>)html"});
  }

  TEST_CASE("FragmentPainting: containing blocks match the render tree's",
            "[FragmentPainting][css-position-3:def-cb]")
  {
    // Boxes with transforms, perspective, filters, paint containment or `will-change` for them contain
    // fixed boxes too.
    CheckScenesMatchRenderTree(
      "containing-blocks",
      {u8R"html(<div style="translate:20px 10px;width:100px;height:80px;background:silver">)html"
       u8R"html(<div style="position:fixed;left:20px;top:20px;width:60px;height:40px;background:teal">)html"
       u8R"html(</div></div>)html",
       u8R"html(<div style="filter:invert(1);margin:20px;width:100px;height:80px;background:silver">)html"
       u8R"html(<div style="position:fixed;left:20px;top:20px;width:60px;height:40px;background:teal">)html"
       u8R"html(</div></div>)html",
       u8R"html(<div style="filter:invert(1);margin:20px;width:100px;height:80px;background:silver">)html"
       u8R"html(<div style="position:absolute;right:20px;top:20px;width:60px;height:40px;)html"
       u8R"html(background:teal"></div></div>)html",
       u8R"html(<div style="backdrop-filter:invert(1);margin:20px;width:100px;height:80px;)html"
       u8R"html(background:silver"><div style="position:absolute;right:20px;top:20px;width:60px;)html"
       u8R"html(height:40px;background:teal"></div></div>)html",
       u8R"html(<div style="contain:paint;margin:20px;width:100px;height:80px;background:silver">)html"
       u8R"html(<div style="position:fixed;right:-20px;top:20px;width:60px;height:40px;)html"
       u8R"html(background:teal"></div></div>)html",
       u8R"html(<div style="perspective:100px;margin:20px;width:100px;height:80px;background:silver">)html"
       u8R"html(<div style="position:fixed;right:-20px;top:20px;width:60px;height:40px;)html"
       u8R"html(background:teal"></div></div>)html",
       u8R"html(<div style="transform-style:preserve-3d;margin:20px;width:100px;height:80px;)html"
       u8R"html(background:silver"><div style="position:fixed;right:-20px;top:20px;width:60px;)html"
       u8R"html(height:40px;background:teal"></div></div>)html",
       u8R"html(<div style="will-change:filter;margin:20px;width:100px;height:80px;background:silver">)html"
       u8R"html(<div style="position:fixed;right:-20px;top:20px;width:60px;height:40px;)html"
       u8R"html(background:teal"></div></div>)html",
       u8R"html(<div style="will-change:position;margin:20px;width:100px;height:80px;)html"
       u8R"html(background:silver"><div style="position:absolute;right:-20px;top:20px;width:60px;)html"
       u8R"html(height:40px;background:teal"></div></div>)html",
       u8R"html(<div style="will-change:position;margin:20px;width:100px;height:80px;)html"
       u8R"html(background:silver"><div style="position:fixed;right:-20px;top:20px;width:60px;)html"
       u8R"html(height:40px;background:teal"></div></div>)html",
       u8R"html(<div style="margin:20px">some <span style="transform:translate(9px);background:silver;)html"
       u8R"html(padding:5px">inline text)html"
       u8R"html(<b style="position:absolute;right:0;top:20px;width:60px;height:40px;background:teal">)html"
       u8R"html(</b></span></div>)html",
       u8R"html(<div style="display:flex;margin:20px;scale:.5;width:100px;height:80px;)html"
       u8R"html(background:silver"><div style="position:fixed;right:-20px;top:20px;width:60px;)html"
       u8R"html(height:40px;background:teal"></div></div>)html",
       u8R"html(<div style="display:grid;margin:20px;rotate:10deg;width:100px;height:80px;)html"
       u8R"html(background:silver"><div style="position:absolute;right:-20px;top:20px;width:60px;)html"
       u8R"html(height:40px;background:teal"></div></div>)html",
       u8R"html(<div style="columns:2;margin:20px;rotate:10deg;width:100px;height:80px;)html"
       u8R"html(background:silver">text)html"
       u8R"html(<div style="position:absolute;right:-20px;top:20px;width:60px;height:40px;)html"
       u8R"html(background:teal"></div></div>)html",
       u8R"html(<fieldset style="margin:20px;rotate:10deg;width:100px;height:80px;)html"
       u8R"html(background:silver">text)html"
       u8R"html(<div style="position:absolute;right:-20px;top:20px;width:60px;height:40px;)html"
       u8R"html(background:teal"></div></fieldset>)html",
       u8R"html(<button style="margin:20px;rotate:10deg;width:100px;height:80px;)html"
       u8R"html(background:silver">text)html"
       u8R"html(<div style="position:absolute;right:-20px;top:20px;width:60px;height:40px;)html"
       u8R"html(background:teal"></div></button>)html",
       u8R"html(<img style="margin:20px;rotate:10deg;width:100px;height:80px;background:silver">)html",
       u8R"html(<input style="margin:20px;rotate:10deg;width:100px" value="text">)html",
       u8R"html(<div style="overflow:auto;width:100px;height:80px;background:silver">)html"
       u8R"html(<div style="translate:0 60px;width:60px;height:40px;background:teal"></div></div>)html"});
    // The root element's filters don't.
    CheckScenesMatchRenderTree(
      "containing-blocks-root",
      {u8R"html(<style>html{will-change:filter;margin:20px;height:100px;background:silver}</style>)html"
       u8R"html(<div style="position:absolute;right:20px;bottom:20px;width:60px;height:40px;)html"
       u8R"html(background:teal"></div>)html"});
    // The boxes positioned by a multi-column container aren't in its columns.
    CheckScenesMatchRenderTree(
      "containing-blocks-columns",
      {u8R"html(<div style="columns:2;margin:20px;position:relative;width:100px;height:80px;)html"
       u8R"html(background:silver">text)html"
       u8R"html(<div style="position:absolute;right:-20px;top:20px;width:60px;height:40px;)html"
       u8R"html(background:teal"></div></div>)html",
       u8R"html(<div style="columns:2;margin:20px;position:relative;rotate:10deg;width:100px;)html"
       u8R"html(height:80px;background:silver">text)html"
       u8R"html(<div style="position:absolute;right:-20px;top:20px;width:60px;height:40px;)html"
       u8R"html(background:teal"></div></div>)html",
       u8R"html(<div style="columns:2;margin:20px;transform:translate(10px);width:100px;height:80px;)html"
       u8R"html(background:silver">text)html"
       u8R"html(<div style="position:absolute;right:-20px;top:20px;width:60px;height:40px;)html"
       u8R"html(background:teal"></div></div>)html",
       u8R"html(<div style="columns:2;margin:20px;opacity:.5;position:relative;width:100px;)html"
       u8R"html(height:80px;background:silver">text)html"
       u8R"html(<div style="position:absolute;right:-20px;top:20px;width:60px;height:40px;)html"
       u8R"html(background:teal"></div></div>)html",
       u8R"html(<div style="columns:2;margin:20px;contain:paint;width:100px;height:80px;)html"
       u8R"html(background:silver">text)html"
       u8R"html(<div style="position:absolute;right:-20px;top:20px;width:60px;height:40px;)html"
       u8R"html(background:teal"></div></div>)html",
       u8R"html(<div style="columns:2;margin:20px;filter:invert(1);width:100px;height:80px;)html"
       u8R"html(background:silver">text)html"
       u8R"html(<div style="position:absolute;right:-20px;top:20px;width:60px;height:40px;)html"
       u8R"html(background:teal"></div></div>)html"});
    // A table, row group, row, cell or caption contains them too, by its own box, with a table's captions.
    CheckScenesMatchRenderTree(
      "containing-blocks-tables",
      {u8R"html(<table style="margin:20px;background:silver">)html"
       u8R"html(<tr style="transform:translate(5px);background:gold"><td>one<td>two)html"
       u8R"html(<div style="position:absolute;right:-10px;top:10px;width:20px;height:20px;)html"
       u8R"html(background:teal"></div></table>)html",
       u8R"html(<table style="margin:20px;background:silver">)html"
       u8R"html(<tbody style="translate:5px;background:gold"><tr><td>one<td>two)html"
       u8R"html(<div style="position:absolute;right:-10px;top:10px;width:20px;height:20px;)html"
       u8R"html(background:teal"></div></table>)html",
       u8R"html(<table style="margin:20px;background:silver"><tr style="background:gold"><td>one)html"
       u8R"html(<td style="scale:1.5">two)html"
       u8R"html(<div style="position:absolute;right:-10px;top:10px;width:20px;height:20px;)html"
       u8R"html(background:teal"></div></table>)html",
       u8R"html(<table style="margin:20px;background:silver;translate:10px"><caption>caption</caption>)html"
       u8R"html(<tr style="background:gold"><td>one<td>two)html"
       u8R"html(<div style="position:absolute;right:-10px;top:10px;width:20px;height:20px;)html"
       u8R"html(background:teal"></div></table>)html",
       u8R"html(<table style="margin:20px;background:silver">)html"
       u8R"html(<tr style="filter:invert(1);background:gold"><td>one<td>two)html"
       u8R"html(<div style="position:fixed;right:-10px;top:10px;width:20px;height:20px;)html"
       u8R"html(background:teal"></div></table>)html",
       u8R"html(<table style="margin:20px;background:silver;position:relative"><caption>caption)html"
       u8R"html(</caption><tr style="background:gold"><td>one<td>two)html"
       u8R"html(<div style="position:absolute;right:-10px;top:10px;width:20px;height:20px;)html"
       u8R"html(background:teal"></div></table>)html",
       u8R"html(<table style="margin:20px;background:silver;transform:translate(10px)">)html"
       u8R"html(<caption>caption</caption><tr style="background:gold"><td>one<td>two)html"
       u8R"html(<div style="position:absolute;right:-10px;top:10px;width:20px;height:20px;)html"
       u8R"html(background:teal"></div></table>)html",
       u8R"html(<table style="margin:20px;background:silver;filter:invert(1)"><caption>caption)html"
       u8R"html(</caption><tr style="background:gold"><td>one<td>two)html"
       u8R"html(<div style="position:absolute;right:-10px;top:10px;width:20px;height:20px;)html"
       u8R"html(background:teal"></div></table>)html",
       u8R"html(<table style="margin:20px;background:silver;position:relative;translate:10px">)html"
       u8R"html(<caption>caption</caption><tr style="background:gold"><td>one<td>two)html"
       u8R"html(<div style="position:absolute;right:-10px;top:10px;width:20px;height:20px;)html"
       u8R"html(background:teal"></div></table>)html",
       u8R"html(<table style="margin:20px;background:silver"><tr style="background:gold"><td>one)html"
       u8R"html(<td style="translate:5px;background:pink">two)html"
       u8R"html(<div style="position:absolute;right:-10px;top:10px;width:20px;height:20px;)html"
       u8R"html(background:teal"></div></table>)html",
       u8R"html(<table style="margin:20px;background:silver">)html"
       u8R"html(<caption style="translate:5px;background:pink">caption)html"
       u8R"html(<div style="position:absolute;right:-10px;top:10px;width:20px;height:20px;)html"
       u8R"html(background:teal"></div></caption><tr style="background:gold"><td>one<td>two</table>)html",
       u8R"html(<table style="margin:20px;background:silver"><tr style="height:80px">)html"
       u8R"html(<td style="position:relative;background:gold;vertical-align:top">one)html"
       u8R"html(<div style="position:absolute;right:0;bottom:0;width:20px;height:20px;)html"
       u8R"html(background:teal"></div><td>two</table>)html",
       u8R"html(<table style="margin:20px;background:silver"><tr style="height:80px">)html"
       u8R"html(<td style="position:relative;background:gold;vertical-align:middle;width:60px">one)html"
       u8R"html(<div style="position:absolute;right:0;top:0;width:20px;height:100%;background:teal">)html"
       u8R"html(</div><td>two</table>)html",
       u8R"html(<div style="margin:20px;width:100px;height:60px;overflow:auto;background:silver">)html"
       u8R"html(<table><tr><td><div style="width:40px;height:20px;background:teal">)html"
       u8R"html(<div style="width:150px;height:90px;background:pink"></div></div></table></div>)html"});
  }

  TEST_CASE("FragmentPainting: table parts painted as layers match the render tree's",
            "[FragmentPainting][css2:table-layers]")
  {
    // A layer of a row or cell takes its own background with it, and leaves the backgrounds of what it's in
    // under it.
    CheckScenesMatchRenderTree(
      "table-part-layers",
      {u8R"html(<table style="margin:20px;background:silver"><tr style="background:gold"><td>one)html"
       u8R"html(<td style="opacity:.5">two</table>)html",
       u8R"html(<table style="margin:20px;background:silver"><tr style="background:gold"><td>one)html"
       u8R"html(<td style="filter:invert(1)">two</table>)html",
       u8R"html(<table style="margin:20px;background:silver"><tr style="background:gold;opacity:.5">)html"
       u8R"html(<td>one<td style="scale:1.5">two</table>)html",
       u8R"html(<table style="margin:20px;background:silver"><tbody style="background:gold"><tr>)html"
       u8R"html(<td>one<td style="scale:1.5">two</table>)html",
       u8R"html(<table style="margin:20px;background:silver"><col style="background:gold">)html"
       u8R"html(<col style="background:pink"><tr><td>one<td style="scale:1.5">two</table>)html",
       u8R"html(<table style="margin:20px;background:silver"><tr style="background:gold">)html"
       u8R"html(<td rowspan="2">one<td>two<tr style="background:pink"><td>three</table>)html",
       u8R"html(<table style="margin:20px;background:silver"><tr style="background:gold">)html"
       u8R"html(<td style="border-radius:8px">one)html"
       u8R"html(<td style="border-radius:8px;border:2px solid teal">two</table>)html",
       u8R"html(<table style="margin:20px;background:silver;direction:rtl">)html"
       u8R"html(<col style="background:gold"><col style="background:pink"><tr><td>one<td>two<td>three)html"
       u8R"html(</table>)html",
       u8R"html(<table style="margin:20px;background:silver"><col span="2" style="background:gold">)html"
       u8R"html(<col style="background:pink"><tr><td>one<td>two<td>three</table>)html",
       u8R"html(<table style="margin:20px;background:silver">)html"
       u8R"html(<caption style="position:relative;top:10px;left:10px;background:pink">caption)html"
       u8R"html(</caption><tr><td>one<td>two</table>)html"});
  }

  TEST_CASE("FragmentPainting: inline boxes painted as layers hold what's in them",
            "[FragmentPainting][css-position-4:painting-order]")
  {
    // An inline box's opacity, filter, blend mode or mask is for the blocks and floats in it too, and the
    // blocks' outlines. (The render tree leaves floats out, and cuts a pixel off the bottom.)
    CheckScenesPaintLike(
      "inline-layer-effects",
      {{u8R"html(<div style="background:gold;padding:10px;color:transparent">)html"
        u8R"html(<span style="opacity:.5;padding:10px">)html"
        u8R"html(<span style="mix-blend-mode:multiply;background:teal">text</span></span></div>)html",
        u8R"html(<div style="background:gold;padding:10px;color:transparent">)html"
        u8R"html(<span style="padding:10px"><span style="background:rgb(0 128 128/50%)">text</span>)html"
        u8R"html(</span></div>)html"},
       {u8R"html(<style>body{color:transparent}</style>)html"
        u8R"html(<div>some <span style="opacity:.5;background:gold">text)html"
        u8R"html(<div style="background:teal;height:20px">block</div>more</span> after</div>)html",
        u8R"html(<style>body{color:transparent}</style>)html"
        u8R"html(<div>some <span style="background:rgb(255 215 0/50%)">text)html"
        u8R"html(<div style="background:rgb(0 128 128/50%);height:20px">block</div>more</span> after)html"
        u8R"html(</div>)html"},
       {u8R"html(<style>body{color:transparent}</style>)html"
        u8R"html(<div>some <span style="filter:invert(1);background:gold">text)html"
        u8R"html(<div style="background:teal;height:20px">block</div>more</span> after</div>)html",
        u8R"html(<style>body{color:transparent}</style><div>some <span style="background:#0028ff">text)html"
        u8R"html(<div style="background:#ff7f7f;height:20px">block</div>more</span> after</div>)html"},
       {u8R"html(<style>body{color:transparent}</style>)html"
        u8R"html(<div style="background:pink">some <span style="mix-blend-mode:multiply;)html"
        u8R"html(background:gold">text<div style="background:teal;height:20px">block</div>more)html"
        u8R"html(</span> after</div>)html",
        u8R"html(<style>body{color:transparent}</style>)html"
        u8R"html(<div style="background:pink">some <span style="background:rgb(255 162 0)">text)html"
        u8R"html(<div style="background:rgb(0 96 102);height:20px">block</div>more</span> after</div>)html"},
       {u8R"html(<style>body{color:transparent}</style>)html"
        u8R"html(<div>some <span style="mask:linear-gradient(black,black);background:gold">text)html"
        u8R"html(<div style="background:teal;height:20px">block</div>more</span> after</div>)html",
        u8R"html(<style>body{color:transparent}</style><div>some <span style="background:gold">text)html"
        u8R"html(<div style="background:teal;height:20px">block</div>more</span> after</div>)html"},
       {u8R"html(<style>body{color:transparent}</style>)html"
        u8R"html(<div>some <span style="opacity:.5;background:gold">text)html"
        u8R"html(<div style="float:left;background:teal;height:20px">block</div>more</span> after)html"
        u8R"html(</div>)html",
        u8R"html(<style>body{color:transparent}</style>)html"
        u8R"html(<div>some <span style="background:rgb(255 215 0/50%)">text)html"
        u8R"html(<div style="float:left;background:rgb(0 128 128/50%);height:20px">block</div>more)html"
        u8R"html(</span> after</div>)html"},
       {u8R"html(<style>body{color:transparent}</style><div><span style="opacity:.5">)html"
        u8R"html(<div style="background:teal;height:30px;outline:2px solid red;)html"
        u8R"html(outline-offset:-4px">block)html"
        u8R"html(<div style="float:right;background:blue;width:20px;height:18px"></div></div></span>)html"
        u8R"html(</div>)html",
        u8R"html(<style>body{color:transparent}</style><div>)html"
        u8R"html(<div style="background:rgb(127 191 191);height:30px;outline:2px solid rgb(255 127 )html"
        u8R"html(127);outline-offset:-4px">block)html"
        u8R"html(<div style="float:right;background:rgb(127 127 255);width:20px;height:18px"></div>)html"
        u8R"html(</div></div>)html"}});
    // They move with a relatively positioned one. (Floats don't in the render tree.)
    CheckScenesPaintLike(
      "inline-layer-offsets",
      {{u8R"html(<div><span style="position:relative;left:20px">)html"
        u8R"html(<div style="float:left;background:teal;width:30px;height:20px"></div>x</span></div>)html",
        u8R"html(<div><span style="position:relative;left:20px">x</span>)html"
        u8R"html(<div style="position:absolute;left:28px;top:8px;background:teal;width:30px;)html"
        u8R"html(height:20px"></div></div><style>span{padding-left:30px}</style>)html"},
       {u8R"html(<div><span style="position:relative;left:20px">x)html"
        u8R"html(<div style="position:relative;left:30px;background:teal;width:30px;height:20px">)html"
        u8R"html(</div></span></div>)html",
        u8R"html(<div><span style="position:relative;left:20px">x</span>)html"
        u8R"html(<div style="margin-left:50px;background:teal;width:30px;height:20px"></div></div>)html"},
       {u8R"html(<div style="width:200px">)html"
        u8R"html(<span style="position:relative;left:10px;background:gold">text)html"
        u8R"html(<div style="background:teal;height:20px">block)html"
        u8R"html(<div style="float:right;background:blue;width:20px;height:30px"></div></div></span>)html"
        u8R"html(</div>)html",
        u8R"html(<div style="width:200px"><span style="background:gold;margin-left:10px">text</span>)html"
        u8R"html(<div style="background:teal;height:20px;margin:0 -10px 0 10px">block)html"
        u8R"html(<div style="float:right;background:blue;width:20px;height:30px"></div></div></div>)html"}});
    // One inside another that isn't a stacking context is its stacking context's. (The render tree doesn't
    // paint the first.)
    CheckScenesPaintLike(
      "nested-inline-layers",
      {{u8R"html(<style>body{color:transparent}</style><div>)html"
        u8R"html(<span style="position:relative;background:gold">aa)html"
        u8R"html(<span style="opacity:.5;background:teal">bb</span>cc</span></div>)html",
        u8R"html(<style>body{color:transparent}</style><div><span style="background:gold">aa)html"
        u8R"html(<span style="background:rgb(0 128 128/50%)">bb</span>cc</span></div>)html"},
       {u8R"html(<style>body{color:transparent}</style><div>)html"
        u8R"html(<span style="opacity:.5;background:gold">aa)html"
        u8R"html(<span style="position:relative;background:teal">bb)html"
        u8R"html(<span style="position:relative;background:red">dd</span></span>cc</span></div>)html",
        u8R"html(<style>body{color:transparent}</style><div>)html"
        u8R"html(<span style="background:rgb(255 215 0/50%)">aa)html"
        u8R"html(<span style="background:rgb(127 191 191)">bb)html"
        u8R"html(<span style="background:rgb(255 127 127)">dd</span></span>cc</span></div>)html"}});
  }

  TEST_CASE("FragmentPainting: layers on lines match the render tree's",
            "[FragmentPainting][css-position-4:painting-order]")
  {
    // Those of the inline boxes, inline-blocks, floats, blocks and absolutely positioned boxes on a block
    // container's lines are painted in tree order.
    CheckScenesMatchRenderTree(
      "line-layers",
      {u8R"html(<div><span style="display:inline-block;position:relative;background:gold">AAAA</span>)html"
       u8R"html(<span style="position:relative;left:-20px;background:teal">BBBB</span></div>)html",
       u8R"html(<div><span style="position:relative;background:teal">BBBB</span>)html"
       u8R"html(<span style="display:inline-block;position:relative;left:-20px;background:gold">AAAA)html"
       u8R"html(</span></div>)html",
       u8R"html(<div><div style="position:relative;float:left;background:gold;width:60px;height:20px">)html"
       u8R"html(</div><span style="display:inline-block;position:relative;left:-20px;)html"
       u8R"html(background:teal">BBBB</span></div>)html",
       u8R"html(<div><div style="position:absolute;background:gold;width:60px;height:20px"></div>)html"
       u8R"html(<span style="display:inline-block;position:relative;left:40px;background:teal">BBBB)html"
       u8R"html(</span></div>)html",
       u8R"html(<div><div style="position:absolute;background:gold;width:60px;height:20px"></div>)html"
       u8R"html(<span style="position:relative;left:40px;background:teal">BBBB</span></div>)html",
       u8R"html(<div><span style="position:relative;left:40px;background:teal">BBBB</span>)html"
       u8R"html(<div style="position:absolute;background:gold;width:60px;height:20px"></div></div>)html",
       u8R"html(<div><span style="display:inline-block;position:relative;background:teal">BBBB</span>)html"
       u8R"html(<div style="position:absolute;top:8px;background:gold;width:20px;height:20px"></div>)html"
       u8R"html(</div>)html",
       u8R"html(<div><span>x<div style="position:relative;background:gold;height:20px;)html"
       u8R"html(margin-bottom:-10px">block</div></span>)html"
       u8R"html(<span style="position:relative;background:teal">BBBB</span></div>)html",
       u8R"html(<div><span>x<span style="position:relative;background:teal">BBBB</span>)html"
       u8R"html(<div style="position:relative;background:gold;height:20px;margin-top:-10px">block)html"
       u8R"html(</div></span></div>)html",
       u8R"html(<div dir="rtl"><span style="display:inline-block;position:relative;)html"
       u8R"html(background:gold">AAAA</span>)html"
       u8R"html(<span style="display:inline-block;position:relative;right:-20px;background:teal">BBBB)html"
       u8R"html(</span></div>)html",
       u8R"html(<div><span style="position:relative;left:20px">x)html"
       u8R"html(<span style="position:relative;left:30px">y)html"
       u8R"html(<div style="position:absolute;background:teal;width:30px;height:20px"></div></span>)html"
       u8R"html(</span></div>)html",
       u8R"html(<div><span style="position:relative;left:20px">x)html"
       u8R"html(<div style="position:relative;left:30px;background:teal;width:30px;height:20px"></div>)html"
       u8R"html(</span></div>)html",
       u8R"html(<div><span style="position:relative;background:gold">aa)html"
       u8R"html(<span style="position:relative;background:teal">bb</span>cc</span></div>)html",
       u8R"html(<div><span style="position:relative;background:gold">aa)html"
       u8R"html(<span style="position:relative;top:5px;z-index:-1;background:teal">bb</span>cc</span>)html"
       u8R"html(</div>)html",
       u8R"html(<div><span style="position:relative;background:gold">aa)html"
       u8R"html(<span style="position:relative;background:teal">bb)html"
       u8R"html(<span style="position:relative;background:red">dd</span></span>cc</span></div>)html",
       u8R"html(<div><span style="position:relative;background:gold">aa)html"
       u8R"html(<div style="float:left;opacity:.5;background:teal">bb</div>cc</span></div>)html",
       u8R"html(<div><span style="position:relative;background:gold">aa)html"
       u8R"html(<span style="display:inline-block;position:relative;background:teal">bb</span>cc)html"
       u8R"html(</span></div>)html",
       u8R"html(<div><span style="position:relative;z-index:1;background:gold">aa)html"
       u8R"html(<span style="position:relative;z-index:-1;left:-10px;background:teal">bb</span>cc)html"
       u8R"html(</span></div>)html",
       u8R"html(<div>some <span style="position:relative;background:gold">text)html"
       u8R"html(<div style="background:teal;height:20px">block)html"
       u8R"html(<div style="position:absolute;right:0;top:0;background:blue;width:20px;height:30px">)html"
       u8R"html(</div></div>more</span> after</div>)html"});
  }

  TEST_CASE("FragmentPainting: flex and grid items' layers are painted in their order",
            "[FragmentPainting][css-flexbox-1:painting]")
  {
    // The render tree paints them in tree order.
    CheckScenesPaintLike(
      "ordered-layers",
      {{u8R"html(<div style="display:flex">)html"
        u8R"html(<div style="position:relative;order:2;background:gold;width:60px;height:20px;)html"
        u8R"html(margin-left:-20px"></div>)html"
        u8R"html(<div style="position:relative;order:1;background:teal;width:60px;height:20px"></div>)html"
        u8R"html(</div>)html",
        u8R"html(<div style="display:flex">)html"
        u8R"html(<div style="position:relative;background:teal;width:60px;height:20px"></div>)html"
        u8R"html(<div style="position:relative;background:gold;width:60px;height:20px;)html"
        u8R"html(margin-left:-20px"></div></div>)html"},
       {u8R"html(<div style="display:grid;grid:20px/60px 60px">)html"
        u8R"html(<div style="position:relative;order:2;background:gold;margin-left:-20px"></div>)html"
        u8R"html(<div style="position:relative;order:1;background:teal"></div></div>)html",
        u8R"html(<div style="display:grid;grid:20px/60px 60px">)html"
        u8R"html(<div style="position:relative;background:teal"></div>)html"
        u8R"html(<div style="position:relative;background:gold;margin-left:-20px"></div></div>)html"}});
  }

  TEST_CASE("FragmentPainting: root elements out of flow match the render tree's",
            "[FragmentPainting][css-position-3:abspos-layout]")
  {
    // Absolutely positioned, fixed and floated ones, and of every kind.
    CheckScenesMatchRenderTree(
      "root-out-of-flow",
      {u8R"html(<style>html{display:flex;position:absolute;left:10px;right:20px;top:30px;bottom:40px;)html"
       u8R"html(border:5px dashed black}</style>text)html",
       u8R"html(<style>html{display:flex}</style>text)html",
       u8R"html(<style>html{display:flex;position:relative}</style>text)html",
       u8R"html(<style>html{position:absolute;left:10px;right:20px;top:30px;bottom:40px;border:5px )html"
       u8R"html(dashed black}</style>text)html",
       u8R"html(<style>html{display:grid;position:fixed;left:10px;right:20px;top:30px;bottom:40px;)html"
       u8R"html(border:5px dashed black}</style>text)html",
       u8R"html(<style>html{display:inline-block}</style>text)html",
       u8R"html(<style>html{float:left;background:gold}</style>text)html",
       u8R"html(<style>html{display:table;background:gold}</style>text)html"});
  }

  TEST_CASE("FragmentPainting: object-fit goes by an image's own size with size containment",
            "[FragmentPainting][css-images-3:the-object-fit][css-contain-2:containment-size]")
  {
    auto fit = GENERATE(as<utf8_string> {}, u8"contain", u8"none", u8"cover", u8"scale-down");
    auto image = [&](utf8_stringview size)
    {
      return WithImage(u8R"html(<img src="$" style=")html", TurnedImageAsStored) + utf8_string(size)
             + u8";background:gray;object-fit:" + fit + u8"\">";
    };
    auto canvas = [&](utf8_stringview size)
    {
      return u8R"html(<style>canvas{background:gray;border:2px solid;object-position:0 0;object-fit:)html"
             + fit + u8R"html(}</style><canvas width=30 height=20 style=")html" + utf8_string(size)
             + u8"\"></canvas>";
    };
    CheckScenesPaintLike(
      "size-contained-image",
      {{image(u8"contain:size;width:80px;height:50px"), image(u8"width:80px;height:50px")},
       {image(u8"contain:size;contain-intrinsic-size:60px 40px"), image(u8"width:60px;height:40px")},
       {canvas(u8"contain:size;width:80px;height:50px"), canvas(u8"width:80px;height:50px")}});
  }

  TEST_CASE("FragmentPainting: a contained body keeps its background and overflow",
            "[FragmentPainting][css-contain-2:contain-property]")
  {
    // Neither the canvas nor the viewport takes them from a body, or in a root, with containment.
    CheckScenesMatchRenderTree(
      "contained-bodies",
      {u8R"html(<style>html{}body{contain:paint;background:teal}div{height:30px}</style>)html"
       u8R"html(<div>text</div>)html",
       u8R"html(<style>html{contain:layout}body{background:teal}div{height:30px}</style>)html"
       u8R"html(<div>text</div>)html",
       u8R"html(<style>html{}body{contain:size;height:60px;background:teal}div{height:30px}</style>)html"
       u8R"html(<div>text</div>)html",
       u8R"html(<style>html{contain:style}body{background:linear-gradient(teal,navy)}div{height:30px})html"
       u8R"html(</style><div>text</div>)html",
       u8R"html(<style>html{background:silver;contain:paint}body{background:teal}div{height:30px}</st)html"
       u8R"html(yle><div>text</div>)html",
       u8R"html(<style>html{}body{contain:paint;overflow:hidden;height:90px;)html"
       u8R"html(background:teal}div{height:150px}</style><div>text</div>)html",
       u8R"html(<style>html{}body{contain:style;overflow:auto;height:90px;width:200px;)html"
       u8R"html(background:teal}div{height:150px}</style><div>text</div>)html",
       u8R"html(<style>html{}body{contain:layout;overflow:clip;height:90px;)html"
       u8R"html(background:teal}div{height:150px}</style><div>text</div>)html"});
    CheckScenesPaintLike(
      "contained-body-scrollbars",
      {{u8R"html(<style>html{contain:layout}body{overflow:scroll;height:90px;width:200px;)html"
        u8R"html(background:teal}div{height:150px}</style><div>text</div>)html",
        u8R"html(<style>section{overflow:scroll;height:90px;width:200px;background:teal})html"
        u8R"html(div{height:150px}</style><section><div>text</div></section>)html"}});
  }

  TEST_CASE("FragmentPainting: a box without room for a scrollbar doesn't show one", "[FragmentPainting]")
  {
    CheckScenesPaintLike(
      "no-scrollbar-room",
      {{u8R"html(<style>body{font:20px/24px 'Liberation Sans'}.s{overflow:auto;)html"
        u8R"html(width:200px}i{position:absolute;top:0;left:0;width:300px;height:100px;)html"
        u8R"html(background:teal}</style><div class="s"><div style="position:relative"><i></i></div>)html"
        u8R"html(</div>end)html",
        u8R"html(<style>body{font:20px/24px 'Liberation Sans'}</style>end)html"},
       {u8R"html(<style>body{font:20px/24px 'Liberation Sans'}.s{overflow:auto;width:0;)html"
        u8R"html(height:50px}</style><div class="s"><div style="height:100px"></div></div>end)html",
        u8R"html(<style>body{font:20px/24px 'Liberation Sans'}</style><div style="height:50px">)html"
        u8R"html(</div>end)html"}});
  }

  TEST_CASE("FragmentPainting: boxes in absolutely positioned ones aren't clipped by what's outside those",
            "[FragmentPainting][css-overflow-3:overflow-control]")
  {
    CheckScenesPaintLike(
      "nested-out-of-flow-clips",
      {{u8R"html(<div style='overflow:hidden;height:10px;background:red'><div style='position:absolute;top:30px;width:100px;)html"
        u8R"html(height:60px;background:blue'><div style='position:absolute;top:10px;left:10px;width:50px;height:20px;)html"
        u8R"html(background:green'></div><div style='position:relative;top:35px;width:50px;height:20px;background:lime'>)html"
        u8R"html(</div></div></div>)html",
        u8R"html(<div style='height:10px;background:red'></div><div style='position:absolute;top:30px;width:100px;)html"
        u8R"html(height:60px;background:blue'></div><div style='position:absolute;top:40px;left:18px;width:50px;height:20px;)html"
        u8R"html(background:green'></div><div style='position:absolute;top:65px;width:50px;height:20px;background:lime'></div>)html"}});
  }

  TEST_CASE("FragmentPainting: backgrounds that scroll with the content",
            "[FragmentPainting][css-backgrounds-3:background-attachment]")
  {
    CheckScenesPaintAlike(
      "local-backgrounds",
      {{u8R"html(<div style='width:100px;height:50px;overflow:hidden;background:linear-gradient(red,blue) local'><div style='height:150px'></div></div>)html",
        u8R"html(<div style='width:100px;height:50px;overflow:hidden'><div style='height:150px;background:linear-gradient(red,blue)'></div></div>)html"},
       {u8R"html(<div style='width:100px;height:50px;overflow:hidden;border:5px solid;background:linear-gradient(lime,lime) 100% 100%/20px 20px no-repeat local'><div style='height:60px;width:110px'></div></div>)html",
        u8R"html(<div style='width:100px;height:50px;overflow:hidden;border:5px solid'><div style='height:60px;width:110px;background:linear-gradient(lime,lime) 100% 100%/20px 20px no-repeat'></div></div>)html"},
       {u8R"html(<div style='width:100px;height:50px;background:linear-gradient(red,blue) local'></div>)html",
        u8R"html(<div style='width:100px;height:50px;background:linear-gradient(red,blue)'></div>)html"}});
  }

  TEST_CASE("FragmentPainting: a positioned body paints the canvas",
            "[FragmentPainting][css-backgrounds-3:body-background]")
  {
    CheckScenesPaintAlike(
      "positioned-body-background",
      {{u8R"html(<!DOCTYPE html><body style='position:absolute;left:50px;top:50px;width:50px;height:50px;background:yellow;margin:0'>)html",
        u8R"html(<!DOCTYPE html><html style='background:yellow'>)html"},
       {u8R"html(<!DOCTYPE html><html style='display:table'><body style='position:absolute;left:50px;top:50px;width:50px;height:50px;background:yellow;margin:0'>)html",
        u8R"html(<!DOCTYPE html><html style='background:yellow'>)html"}});
  }

  TEST_CASE("FragmentPainting: backgrounds that scroll with their content match the render tree's",
            "[FragmentPainting][css-backgrounds-3:valdef-background-attachment-local]")
  {
    CheckScenesMatchRenderTree(
      "local-backgrounds",
      {u8R"html(<!DOCTYPE html><style>body{margin:0;font:16px 'Arial'}#a{width:120px;height:80px;overflow:hidden;border:6px dashed red;scrollbar-width:none;margin:20px;box-shadow:0 0 8px 6px blue;background:linear-gradient(lime,blue) local;}</style><div id=a><div style='height:200px;width:90px'></div></div>)html",
       u8R"html(<!DOCTYPE html><style>body{margin:0;font:16px 'Arial'}#a{width:120px;height:80px;overflow:hidden;border:6px solid rgb(255 0 0/50%);scrollbar-width:none;margin:20px;box-shadow:inset 0 0 8px 6px blue;background:linear-gradient(lime,blue) local;}</style><div id=a><div style='height:200px;width:90px'></div></div>)html",
       u8R"html(<!DOCTYPE html><style>body{margin:0;font:16px 'Arial'}#a{width:120px;height:80px;overflow:scroll;border:5px dotted navy;scrollbar-width:none;margin:20px;box-shadow:8px 8px 0 teal;background:linear-gradient(lime,blue) local, orange;}</style><div id=a><div style='height:200px;width:90px'></div></div>)html",
       u8R"html(<!DOCTYPE html><style>body{margin:0;font:16px 'Arial'}#a{width:120px;height:80px;overflow:hidden;border:9px dashed navy;scrollbar-width:none;margin:20px;box-shadow:0 0 0 9px teal;background:linear-gradient(lime,blue) local, pink;border-radius:20px;border-left-width:3px}</style><div id=a><div style='height:200px;width:90px'></div></div>)html"});
  }

  TEST_CASE("FragmentPainting: one-way clips match the render tree's in columns and around what's positioned",
            "[FragmentPainting][css-overflow-3:overflow-properties]")
  {
    CheckScenesMatchRenderTree(
      "one-way-clips",
      {u8R"html(<!DOCTYPE html><style>body{margin:0;font:16px 'Arial'}#c{columns:2;column-gap:0;column-fill:auto;width:240px;height:60px}#a{overflow-y:clip;height:90px;width:60px;background:#eee}</style><div id=c><div id=a><div style='width:100px;height:160px;background:linear-gradient(lime,blue)'></div></div></div>)html",
       u8R"html(<!DOCTYPE html><style>body{margin:0;font:16px 'Arial'}#c{columns:2;column-gap:0;column-fill:auto;width:240px;height:60px}#a{overflow-x:clip;height:90px;width:60px;background:#eee}</style><div id=c><div id=a><div style='width:100px;height:100px;background:linear-gradient(lime,blue)'></div></div></div>)html",
       u8R"html(<!DOCTYPE html><style>html{overflow:clip}body{margin:0;height:100px;overflow:clip;width:100px}</style><div style='position:absolute;left:60px;top:60px;width:90px;height:90px;background:teal'></div><div style='width:200px;height:30px;background:orange'></div>)html"});
  }
}
