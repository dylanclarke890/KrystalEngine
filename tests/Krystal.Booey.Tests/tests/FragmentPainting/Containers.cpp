#include "Krystal.Booey.Tests/FragmentSceneTestUtils.hpp"
#include "Krystal.Web/Platform/Events/PlatformKeyboardEvent.hpp"

namespace krys::boo::tests
{
  TEST_CASE("FragmentPainting: floats match the render tree's", "[FragmentPainting]")
  {
    // The floats paint over the following blocks' backgrounds, and under the text around them.
    CheckFragmentPaintingMatchesRenderTree(
      "floats",
      u8R"html(<!DOCTYPE html><style>body { font: 14px "Liberation Sans"; margin: 8px })html"
      u8R"html(.l { float: left; background: orange; border: 2px solid brown; padding: 4px; margin: 0 6px 4px 0 })html"
      u8R"html(.r { float: right; width: 60px; height: 50px; background: rgb(0 128 255 / 60%) }</style>)html"
      u8R"html(<div class=l>Left float</div><div class=r></div>)html"
      u8R"html(<p style="background: #eee; margin: 0">Text that wraps around the floats on both sides of it, )html"
      u8R"html(and carries on under them.</p>)html"
      u8R"html(<div style="clear: both; background: pink; border: 1px solid">Cleared <span style="float: right; )html"
      u8R"html(color: white; background: green">inline float</span>block.</div>)html");
  }

  TEST_CASE("FragmentPainting: inline-blocks match the render tree's", "[FragmentPainting]")
  {
    // Each inline-block paints whole where its line puts it, over the text before it and under the text
    // after.
    CheckFragmentPaintingMatchesRenderTree(
      "inline-blocks",
      u8R"html(<!DOCTYPE html><style>body { font: 14px "Liberation Sans"; margin: 8px })html"
      u8R"html(.ib { display: inline-block; background: orange; border: 2px solid brown; padding: 3px }</style>)html"
      u8R"html(<p style="background: #eee">Text with <span class=ib>an inline<br>block</span> on its baseline, )html"
      u8R"html(<span class=ib style="width: 60px; height: 30px; background: teal; overflow: hidden"></span> and )html"
      u8R"html(<span class=ib style="margin-left: -20px; background: rgb(0 0 255 / 50%)">over<span )html"
      u8R"html(style="float: right; background: pink">float</span></span> the rest.</p>)html");
  }

  TEST_CASE("FragmentPainting: tables match the render tree's", "[FragmentPainting]")
  {
    // A table's and its cells' backgrounds and borders, with the spacing between the cells, and their
    // content aligned in them.
    CheckFragmentPaintingMatchesRenderTree(
      "tables",
      u8R"html(<!DOCTYPE html><style>body { font: 14px "Liberation Sans"; margin: 8px } td { border: 1px solid })html"
      u8R"html(</style><table style="border: 3px solid navy; background: #eef; border-spacing: 4px">)html"
      u8R"html(<thead><tr><td style="background: #fc8">Head</td><td style="background: #8cf">Second</td></tr>)html"
      u8R"html(</thead><tr style="height: 40px"><td style="vertical-align: top">Top</td>)html"
      u8R"html(<td style="border-color: green">Middle<br>two</td></tr>)html"
      u8R"html(<tr><td style="vertical-align: bottom; height: 30px">Bottom</td><td></td></tr></table>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "table-spans",
      u8R"html(<!DOCTYPE html><style>body { font: 14px "Liberation Sans"; margin: 8px } td { border: 1px solid })html"
      u8R"html(</style><table><tr><td rowspan=2 style="background: #fc8">Tall<br>cell</td>)html"
      u8R"html(<td colspan=2 style="background: #8cf">Wide cell</td></tr><tr><td>A</td><td>B</td></tr>)html"
      u8R"html(<tr><td colspan=3 style="text-align: center">All three</td></tr></table>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "table-collapsed-borders",
      u8R"html(<!DOCTYPE html><style>body { font: 14px "Liberation Sans"; margin: 8px })html"
      u8R"html(table { border-collapse: collapse; border: 4px solid navy } td { border: 1px solid gray; padding: 3px })html"
      u8R"html(</style><table><tr style="background: #eef"><td style="border-right: 5px solid red">One</td>)html"
      u8R"html(<td style="background: #fc8">Two</td><td>Three</td></tr><tr><td colspan=2 style="border-top: 3px solid green">)html"
      u8R"html(Wide</td><td style="border-style: hidden">Hidden</td></tr></table>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "table-backgrounds",
      u8R"html(<!DOCTYPE html><style>body { font: 14px "Liberation Sans"; margin: 8px } td { border: 1px solid })html"
      u8R"html(</style><p>Before <table style="display: inline-table; background: #eee"><tr><td>Inline</td></tr></table> after</p>)html"
      u8R"html(<table style="border: 2px solid; background: #ddf"><caption style="background: #ffc">Caption</caption>)html"
      u8R"html(<colgroup style="background: #fcc"><col><col style="background: #cfc"></colgroup>)html"
      u8R"html(<tbody style="background: #ccf"><tr><td>One</td><td>Two</td><td>Three</td></tr>)html"
      u8R"html(<tr style="background: #fcf"><td>Four</td><td style="background: #fff">Five</td><td>Six</td></tr></tbody>)html"
      u8R"html(<caption style="caption-side: bottom">Below</caption></table>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "text-transform",
      u8R"html(<!DOCTYPE html><style>body { font: 14px "Liberation Sans"; margin: 8px }</style>)html"
      u8R"html(<p style="text-transform: uppercase">upper <span>case</span></p><p style="text-transform: capitalize">)html"
      u8R"html(each word be<b>gins</b> big</p><p style="text-transform: lowercase">QUIET Please</p>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "table-right-to-left",
      u8R"html(<!DOCTYPE html><style>body { font: 14px "Liberation Sans"; margin: 8px } table { direction: rtl; )html"
      u8R"html(margin-bottom: 6px } td { border: 1px solid #357; padding: 3px }</style><table><col style="background: #fc8">)html"
      u8R"html(<tr><td>One</td><td colspan=2>Two wide</td></tr><tr><td>A</td><td>B</td><td>C</td></tr></table>)html"
      u8R"html(<table style="border-collapse: collapse; border: 4px solid #a33"><tr><td style="border-right: 6px solid #3a3">)html"
      u8R"html(Start</td><td style="border-left: 5px solid #33a">Middle</td><td>End</td></tr></table>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "table-visibility",
      u8R"html(<!DOCTYPE html><style>body { font: 14px "Liberation Sans"; margin: 8px } td { border: 2px solid #357; )html"
      u8R"html(background: #fc8 } table { margin-bottom: 6px }</style><table><tr><td>One</td><td>Two</td></tr>)html"
      u8R"html(<tr style="visibility: collapse; background: #8cf"><td>Gone</td><td>Too</td></tr><tr><td>Three</td>)html"
      u8R"html(<td style="visibility: hidden">Hidden</td></tr></table>)html"
      u8R"html(<table style="border-collapse: collapse"><tr><td>A</td><td style="visibility: hidden">B</td><td>C</td></tr></table>)html"
      u8R"html(<div style="visibility: hidden; border: 3px solid red; background: pink">Hidden <span )html"
      u8R"html(style="visibility: visible; border: 1px solid">shown</span> <img style="width: 10px; height: 10px; )html"
      u8R"html(background: blue"></div><ul style="visibility: hidden"><li>item</li></ul>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "table-empty-cells",
      u8R"html(<!DOCTYPE html><style>body { font: 14px "Liberation Sans"; margin: 8px } td { border: 2px solid #357; )html"
      u8R"html(background: #fc8; width: 40px; height: 20px } table { empty-cells: hide; margin-bottom: 6px })html"
      u8R"html(</style><table><tr style="background: #8cf"><td>A</td><td></td><td> </td><td><span></span></td></tr></table>)html"
      u8R"html(<table style="border-collapse: collapse"><tr><td>A</td><td></td></tr></table>)html"
      u8R"html(<table style="empty-cells: show"><tr><td></td><td>B</td></tr></table>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "table-fixed-layout",
      u8R"html(<!DOCTYPE html><style>body { font: 14px "Liberation Sans"; margin: 8px } td { border: 1px solid })html"
      u8R"html(</style><table style="table-layout: fixed; width: 260px; background: #eef"><col style="width: 60px">)html"
      u8R"html(<tr><td style="background: #fc8">A long first cell</td><td style="width: 30%">Second</td><td>Third</td></tr>)html"
      u8R"html(<tr><td colspan=2>Wide</td><td style="background: #8cf">Last</td></tr></table>)html");
  }

  TEST_CASE("FragmentPainting: flex items match the render tree's", "[FragmentPainting]")
  {
    // Flex items paint whole, in their order, over the container's block flow; one with a z-index is a
    // stacking context of its own, painted with the positioned boxes, though it isn't positioned.
    CheckFragmentPaintingMatchesRenderTree(
      "flex",
      u8R"html(<!DOCTYPE html><style>body { font: 13px "Liberation Sans"; margin: 8px } section { display: flex; )html"
      u8R"html(width: 260px; margin-bottom: 6px; padding: 4px; background: #eee; gap: 6px } )html"
      u8R"html(section > div { border: 2px solid navy; padding: 3px }</style>)html"
      u8R"html(<section style="height: 50px; align-items: center"><div style="flex: 1; background: coral">One</div>)html"
      u8R"html(<div style="order: -1; background: gold; height: 30px">Two</div><div style="background: lightgreen; )html"
      u8R"html(margin-left: -30px; align-self: stretch">Three, overlapping</div></section>)html"
      u8R"html(<section style="flex-wrap: wrap; justify-content: space-between">)html"
      u8R"html(<div style="width: 100px; background: plum; outline: 2px dashed purple">Wrapped</div>)html"
      u8R"html(<div style="width: 100px; background: skyblue; z-index: 1; margin-bottom: -25px">Over</div>)html"
      u8R"html(<div style="width: 180px; background: wheat; overflow: hidden; height: 20px">Clipped text in a box that is short</div>)html"
      u8R"html(text in an anonymous item</section>)html");
  }

  TEST_CASE("FragmentPainting: flex columns and baselines match the render tree's", "[FragmentPainting]")
  {
    // A column's items, reversed and stretched across it; items aligned by their baselines; and inline flex
    // containers sitting on their lines by their first baselines.
    CheckFragmentPaintingMatchesRenderTree(
      "flex-columns",
      u8R"html(<!DOCTYPE html><style>body { font: 13px "Liberation Sans"; margin: 8px } b { padding: 2px 4px; )html"
      u8R"html(border: 1px solid navy; font-weight: normal }</style>)html"
      u8R"html(<div style="display: flex; flex-direction: column-reverse; height: 70px; width: 120px; )html"
      u8R"html(justify-content: space-between; background: #eee; float: left; margin-right: 8px">)html"
      u8R"html(<b style="background: coral">First</b><b style="background: gold; align-self: center">Second</b>)html"
      u8R"html(<b style="background: plum; flex: 1">Third</b></div>)html"
      u8R"html(<div style="display: flex; align-items: baseline; width: 150px; background: #def; overflow: hidden">)html"
      u8R"html(<b style="background: lightgreen; font-size: 22px">Big</b><b style="background: wheat; padding-top: 12px">)html"
      u8R"html(small</b><b style="background: skyblue; align-self: last baseline">two<br>lines</b></div>)html"
      u8R"html(<p style="clear: left">Text <span style="display: inline-flex; gap: 4px; background: #fdd">)html"
      u8R"html(<b style="background: white; font-size: 18px">in</b><b style="background: white">flex</b></span> text )html"
      u8R"html(<span style="display: inline-flex; flex-direction: column; background: #dfd"><b>one</b><b>two</b></span>)html"
      u8R"html( after</p>)html");
  }

  TEST_CASE("FragmentPainting: grid containers match the render tree's", "[FragmentPainting]")
  {
    // A grid container's items paint whole in their `order`, overlapping where their areas do, and an item
    // with a z-index stacks without being positioned.
    CheckFragmentPaintingMatchesRenderTree(
      "grid",
      u8R"html(<!DOCTYPE html><style>body { font: 13px "Liberation Sans"; margin: 8px } b { padding: 2px 4px; )html"
      u8R"html(border: 1px solid navy; font-weight: normal }</style>)html"
      u8R"html(<div style="display: grid; grid-template-columns: 60px 1fr 2fr; gap: 6px; width: 300px; )html"
      u8R"html(background: #eee; padding: 4px"><b style="background: coral">One</b><b style="background: gold; )html"
      u8R"html(justify-self: center">Two</b><b style="background: plum; grid-row: span 2">Three<br>tall</b>)html"
      u8R"html(<b style="background: skyblue; grid-column: 1 / 3; order: -1">Four, first</b>)html"
      u8R"html(<b style="background: rgb(0 128 0 / 60%); grid-area: 1 / 2 / 3 / 4; margin: 10px; z-index: 1">)html"
      u8R"html(over</b><b style="background: wheat; grid-area: 1 / 1 / 3 / 3; margin: 16px 20px">under</b></div>)html");
    // A masonry container's items paint whole in their `order`, each below those before it in its track.
    CheckFragmentPaintingMatchesRenderTree(
      "masonry",
      u8R"html(<!DOCTYPE html><style>body { font: 13px "Liberation Sans"; margin: 8px } b { padding: 2px 4px; )html"
      u8R"html(border: 1px solid navy; font-weight: normal }</style>)html"
      u8R"html(<div style="display: grid-lanes; grid-template-columns: repeat(3, 1fr); gap: 6px; width: 300px; )html"
      u8R"html(background: #eee; padding: 4px"><b style="background: coral; height: 50px">One</b>)html"
      u8R"html(<b style="background: gold">Two</b><b style="background: plum; grid-column: span 2">Three, wide</b>)html"
      u8R"html(<b style="background: skyblue; order: -1">Four, first</b><b style="background: wheat; )html"
      u8R"html(grid-column: 3">Five<br>placed</b></div>)html");
  }

  TEST_CASE("FragmentPainting: vertical writing modes match the render tree's", "[FragmentPainting]")
  {
    // Blocks stack along the block axis, right to left in `vertical-rl`, their text running down in lines
    // around floats, and borders, backgrounds and decorations follow them.
    CheckFragmentPaintingMatchesRenderTree(
      "vertical block flow",
      u8R"html(<!DOCTYPE html><style>html { writing-mode: vertical-rl } body { font: 13px "Liberation Sans"; )html"
      u8R"html(margin: 8px } p { margin: 6px; padding: 4px 2px; border: 2px solid navy; height: 140px }</style>)html"
      u8R"html(<p style="background: gold">Some text that wraps across lines</p><p style="text-align: center; )html"
      u8R"html(background: plum">Centred <span style="background: coral; border: 1px solid">inline</span> box</p>)html"
      u8R"html(<p style="writing-mode: vertical-lr; text-decoration: underline">Left to right</p>)html"
      u8R"html(<p style="writing-mode: sideways-lr; background: skyblue">Sideways up</p>)html"
      u8R"html(<p style="background: linear-gradient(red, blue); background-clip: text; color: transparent; )html"
      u8R"html(font-size: 20px">Clipped</p><p><a href="#" style="outline: 2px solid green">A link</a></p>)html"
      u8R"html(<p>Year <span style="text-combine-upright: all">12</span> and <span style="text-combine-upright: )html"
      u8R"html(all; text-decoration: underline">2025</span> <span style="text-orientation: upright">ab</span></p>)html"
      u8R"html(<p><span style="float: left; width: 20px; height: 30px; background: coral"></span>Text by a )html"
      u8R"html(float</p>)html");
  }

  TEST_CASE("FragmentPainting: vertical flex and grid containers match the render tree's",
            "[FragmentPainting]")
  {
    // Flex items and grid items laid out along the vertical axes, painted in their order.
    CheckFragmentPaintingMatchesRenderTree(
      "vertical flex and grid",
      u8R"html(<!DOCTYPE html><style>html { writing-mode: vertical-rl } body { font: 13px "Liberation Sans"; )html"
      u8R"html(margin: 8px } b { padding: 2px 4px; border: 1px solid navy; font-weight: normal }</style>)html"
      u8R"html(<div style="display: flex; gap: 6px; height: 180px; background: #eee; padding: 4px"><b )html"
      u8R"html(style="background: coral; flex: 1">One</b><b style="background: gold; order: -1">Two</b><b )html"
      u8R"html(style="background: plum; align-self: center">Three</b></div><div style="display: grid; )html"
      u8R"html(grid-template-columns: 60px 1fr; gap: 4px; height: 180px; background: #ddd; margin-top: 6px">)html"
      u8R"html(<b style="background: skyblue">Four</b><b style="background: wheat; grid-row: span 2">Five</b>)html"
      u8R"html(<b style="background: coral">Six</b></div>)html");
  }

  TEST_CASE("FragmentPainting: vertical tables match the render tree's", "[FragmentPainting]")
  {
    // Rows stack along the block axis, right to left in `vertical-rl`, below a caption at its block start,
    // with their cells' backgrounds and borders, separated or collapsed.
    CheckFragmentPaintingMatchesRenderTree(
      "vertical tables",
      u8R"html(<!DOCTYPE html><style>html { writing-mode: vertical-rl } body { font: 13px "Liberation Sans"; )html"
      u8R"html(margin: 8px } td { background: gold; border: 1px solid navy } table { margin: 4px }</style>)html"
      u8R"html(<table><caption style="background: plum">Caption</caption><tr><td>One</td><td>Two</td></tr>)html"
      u8R"html(<tr><td style="background: skyblue">Three</td><td>Four</td></tr></table>)html"
      u8R"html(<table style="border-collapse: collapse; border: 3px solid coral"><tr><td style="border: 4px )html"
      u8R"html(dashed green">Wide</td><td>Two</td></tr><tr><td colspan=2 style="border-left-width: 5px">)html"
      u8R"html(Spanning</td></tr></table><table style="direction: rtl; border-collapse: collapse"><tr><td )html"
      u8R"html(style="border-top: 3px double red">Start</td><td>End</td></tr></table>)html");
  }

  TEST_CASE("FragmentPainting: orthogonal flows match the render tree's", "[FragmentPainting]")
  {
    // Vertical boxes in a horizontal page, laid out in their own writing modes with their text turned, in
    // flow, floated and as an inline-block, and a horizontal box in a vertical one.
    CheckFragmentPaintingMatchesRenderTree(
      "orthogonal flows",
      u8R"html(<!DOCTYPE html><style>body { font: 13px "Liberation Sans"; margin: 8px } .v { writing-mode: )html"
      u8R"html(vertical-rl; border: 1px solid navy; padding: 2px 4px }</style><div class=v style="background: )html"
      u8R"html(gold; height: 60px; text-decoration: underline">Vertical text</div><div class=v style="float: )html"
      u8R"html(left; background: plum; margin: 4px">Floated</div><p>Text beside the float that wraps <span )html"
      u8R"html(class=v style="display: inline-block; background: skyblue">up</span> along.</p><div class=v )html"
      u8R"html(style="height: 50px; background: #eef"><div style="writing-mode: horizontal-tb; border: 1px solid )html"
      u8R"html(green; background: white">Horizontal</div></div>)html");
  }

  TEST_CASE("FragmentPainting: orthogonal flex and grid items match the render tree's", "[FragmentPainting]")
  {
    // Vertical and sideways items in a horizontal flex row and grid, sized along their own axes.
    CheckFragmentPaintingMatchesRenderTree(
      "orthogonal flex and grid items",
      u8R"html(<!DOCTYPE html><style>body { font: 13px "Liberation Sans"; margin: 8px } .v { writing-mode: )html"
      u8R"html(vertical-rl; border: 1px solid navy; padding: 2px 4px } .s { writing-mode: sideways-lr }</style>)html"
      u8R"html(<div style="display: flex; gap: 4px; height: 80px; background: #eee"><div class=v style="background: )html"
      u8R"html(coral">One</div><div class="v s" style="background: wheat; flex: 1">Two</div></div><div )html"
      u8R"html(style="display: grid; grid-template-columns: auto 1fr; grid-template-rows: 60px; background: #ddd; )html"
      u8R"html(margin-top: 4px"><div class=v style="background: coral">Grid item text</div><div class="v s" )html"
      u8R"html(style="background: wheat">Three</div></div>)html");
  }

  TEST_CASE("FragmentPainting: fieldsets match the render tree's", "[FragmentPainting][html-fieldsets]")
  {
    CheckFragmentPaintingMatchesRenderTree(
      "fieldsets",
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
      u8R"html(/style><fieldset><legend>Legend</legend>text</fieldset><fieldset style="border)html"
      u8R"html(: 3px solid red; border-radius: 12px; background: lime"><legend style="backgro)html"
      u8R"html(und: aqua; color: blue">Leg</legend>text</fieldset><fieldset style="border: 14)html"
      u8R"html(px solid rgba(0, 0, 255, .5); padding: 2px"><legend style="line-height: 8px; f)html"
      u8R"html(ont-size: 8px">short</legend>x</fieldset>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "fieldset decorations",
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
      u8R"html(fieldset { background: gold; margin: 4px } legend { padding: 0; height: 24px; )html"
      u8R"html(background: rgba(255, 0, 0, .4) }</style><fieldset style="border: 8px dashed; )html"
      u8R"html(background: linear-gradient(red, blue) padding-box"><legend>Legend</legend></f)html"
      u8R"html(ieldset><fieldset style="box-shadow: 3px 3px 2px, inset 0 0 6px red; outline: )html"
      u8R"html(2px solid green"><legend>Legend</legend>x</fieldset><fieldset style="border: 6)html"
      u8R"html(px double; background: linear-gradient(red, blue) content-box; padding: 4px"><)html"
      u8R"html(legend>Legend</legend>x</fieldset>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "fieldset border images",
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
      u8R"html(fieldset { background: gold; margin: 4px }</style><fieldset style="border: 10p)html"
      u8R"html(x solid; border-image: linear-gradient(red, blue) 10"><legend>Legend</legend>x)html"
      u8R"html(</fieldset><fieldset style="border: 10px solid rgba(0, 0, 0, .3); border-radiu)html"
      u8R"html(s: 15px; background: url(data:,) lime"><legend>Legend</legend>x</fieldset>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "fieldset legends across",
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
      u8R"html(fieldset { background: gold; margin: 4px } fieldset { width: 90px; float: left)html"
      u8R"html( }</style><fieldset><legend style="text-align: center">Leg</legend>x</fieldset)html"
      u8R"html(><fieldset><legend style="text-align: right">Leg</legend>x</fieldset><fieldset)html"
      u8R"html( dir=rtl><legend style="">Leg</legend>x</fieldset><fieldset><legend style="pos)html"
      u8R"html(ition: relative; left: 9px; top: 6px; background: aqua">Leg</legend>x</fieldse)html"
      u8R"html(t><fieldset><legend style="overflow: hidden; height: 9px; background: aqua">Le)html"
      u8R"html(g</legend>x</fieldset><fieldset><legend style="opacity: .5; background: aqua">)html"
      u8R"html(Leg</legend>x</fieldset>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "hidden fieldsets",
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
      u8R"html(fieldset { background: gold; margin: 4px }</style><fieldset style="visibility:)html"
      u8R"html( hidden"><legend style="visibility: visible">Leg</legend>text</fieldset><field)html"
      u8R"html(set><legend style="visibility: hidden">Leg</legend>text</fieldset><fieldset st)html"
      u8R"html(yle="content-visibility: hidden"><legend>Legend</legend>text</fieldset><fields)html"
      u8R"html(et style="opacity: .5"><legend>Legend</legend>text</fieldset>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "fieldset legend contents",
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
      u8R"html(fieldset { background: gold; margin: 4px }</style><fieldset style="height: 40p)html"
      u8R"html(x"><legend style="outline: 2px solid red">a<i style="float: left; width: 9px; )html"
      u8R"html(height: 9px; background: blue"></i><b style="position: relative; top: 5px; bac)html"
      u8R"html(kground: aqua">b</b><span style="display: inline-block; overflow: hidden; heig)html"
      u8R"html(ht: 9px; background: lime">cc</span></legend><p style="margin: -14px 0; backgr)html"
      u8R"html(ound: pink">over</p></fieldset><fieldset style="display: flex"><legend>flex</l)html"
      u8R"html(egend><i style="background: pink; margin-top: -9px">item</i></fieldset><fields)html"
      u8R"html(et style="display: grid"><legend>grid</legend><i style="background: pink">item)html"
      u8R"html(</i></fieldset>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "vertical fieldsets",
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
      u8R"html(fieldset { background: gold; margin: 4px } fieldset { height: 70px; float: lef)html"
      u8R"html(t; border: 6px solid rgba(255, 0, 0, .5) }</style><fieldset style="writing-mod)html"
      u8R"html(e: vertical-rl"><legend style="background: aqua">Leg</legend><i style="display)html"
      u8R"html(: block; width: 15px; height: 20px; background: blue"></i></fieldset><fieldset)html"
      u8R"html( style="writing-mode: vertical-lr"><legend style="background: aqua">Leg</legen)html"
      u8R"html(d><i style="display: block; width: 15px; height: 20px; background: blue"></i><)html"
      u8R"html(/fieldset><fieldset style="writing-mode: sideways-lr"><legend style="backgroun)html"
      u8R"html(d: aqua">Leg</legend><i style="display: block; width: 15px; height: 20px; back)html"
      u8R"html(ground: blue"></i></fieldset>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "clipping fieldsets",
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
      u8R"html(fieldset { background: gold; margin: 4px } fieldset { height: 30px; width: 90p)html"
      u8R"html(x; float: left; border: 4px solid rgba(255, 0, 0, .5); padding: 3px }</style><)html"
      u8R"html(fieldset style="overflow: hidden"><legend style="">Legend</legend><p style="ma)html"
      u8R"html(rgin: 0; background: pink">one two three four five</p></fieldset><fieldset sty)html"
      u8R"html(le="overflow: hidden; border-radius: 12px"><legend style="">Legend</legend><p )html"
      u8R"html(style="margin: 0; background: pink">one two three four five</p></fieldset><fie)html"
      u8R"html(ldset style="overflow: scroll; height: 48px"><legend style="">Legend</legend><)html"
      u8R"html(p style="margin: 0; background: pink">one two three four five</p></fieldset><f)html"
      u8R"html(ieldset style="overflow: hidden; height: 48px"><legend style="overflow: hidden)html"
      u8R"html(; background: aqua">Legend</legend><p style="margin: 0; background: pink">one )html"
      u8R"html(two three four five</p></fieldset><fieldset style="overflow: clip"><legend sty)html"
      u8R"html(le="position: relative; background: aqua">Legend</legend><p style="margin: 0; )html"
      u8R"html(background: pink">one two three four five</p></fieldset><fieldset style="overf)html"
      u8R"html(low: hidden; position: relative; z-index: 0"><legend style="width: 80px; backg)html"
      u8R"html(round: aqua">Legend</legend><p style="margin: 0; background: pink">one two thr)html"
      u8R"html(ee four five</p></fieldset>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "fieldset columns",
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans"; orphans: 1; widows: 1 } )html"
      u8R"html(fieldset { background: gold; margin: 4px } fieldset { columns: 3; column-rule:)html"
      u8R"html( 2px solid red; width: 220px }</style><fieldset><legend>Legend</legend>one two)html"
      u8R"html( three four five six seven eight nine ten eleven</fieldset><fieldset style="ov)html"
      u8R"html(erflow: hidden; height: 40px"><legend style="overflow: hidden; background: aqu)html"
      u8R"html(a">Legend</legend>one two three four five six seven eight nine ten eleven</fie)html"
      u8R"html(ldset>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "scrolled fieldsets",
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
      u8R"html(fieldset { background: gold; margin: 4px } fieldset { height: 40px; width: 90p)html"
      u8R"html(x; float: left; overflow: auto }</style><fieldset id=a><legend style="backgrou)html"
      u8R"html(nd: aqua; ">Leg</legend><p style="margin: 0; background: pink">one two three f)html"
      u8R"html(our five six seven</p></fieldset><fieldset id=b><legend style="background: aqu)html"
      u8R"html(a; overflow: hidden">Leg</legend><p style="margin: 0; background: pink">one tw)html"
      u8R"html(o three four five six seven</p></fieldset><fieldset id=c><legend style="backgr)html"
      u8R"html(ound: aqua; position: relative">Leg</legend><p style="margin: 0; background: p)html"
      u8R"html(ink">one two three four five six seven</p></fieldset><fieldset id=d><legend st)html"
      u8R"html(yle="background: aqua; opacity: .5">Leg</legend><p style="margin: 0; backgroun)html"
      u8R"html(d: pink">one two three four five six seven</p></fieldset>)html",
      {{u8"a", {0, 17}}, {u8"b", {0, 17}}, {u8"c", {0, 17}}, {u8"d", {0, 17}}});
  }

  TEST_CASE("FragmentPainting: fieldsets with uncommon legends match the render tree's",
            "[FragmentPainting][html-fieldsets]")
  {
    CheckFragmentPaintingMatchesRenderTree(
      "fieldset legends after content",
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
      u8R"html(fieldset { background: gold; margin: 4px } p { margin: 0; background: pink }</)html"
      u8R"html(style><fieldset style="border-width: 6px"><p style="position: relative; top: -)html"
      u8R"html(14px; left: 9px">before</p><legend style="position: relative; background: aqua)html"
      u8R"html(">Legend</legend>text</fieldset><fieldset style="border-width: 6px"><legend st)html"
      u8R"html(yle="margin-bottom: -20px; background: aqua">Up</legend>text</fieldset>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "fieldset columns with positioned legends",
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
      u8R"html(fieldset { background: gold; margin: 4px } p { margin: 0; background: pink } f)html"
      u8R"html(ieldset { columns: 2 }</style><fieldset><legend style="position: relative; bac)html"
      u8R"html(kground: aqua">Legend</legend>one two three four five six seven eight nine ten)html"
      u8R"html(</fieldset><fieldset><legend>a <b style="position: relative; top: 4px; backgro)html"
      u8R"html(und: aqua">Legend</b></legend>one two three four five six seven eight nine ten)html"
      u8R"html(</fieldset>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "fieldset legends past its columns",
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
      u8R"html(fieldset { background: gold; margin: 4px; columns: 2; margin-bottom: 30px }</s)html"
      u8R"html(tyle><fieldset><legend style="position: relative; top: 62px; background: aqua")html"
      u8R"html(>Legend</legend>one two three four five six seven eight nine ten</fieldset><fi)html"
      u8R"html(eldset><legend>a <b style="position: relative; top: 62px; background: aqua">Le)html"
      u8R"html(gend</b></legend>one two three four five six seven eight nine ten</fieldset>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "columns clipped by fieldsets",
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
      u8R"html(fieldset { background: gold; margin: 4px } fieldset { height: 30px; width: 110)html"
      u8R"html(px; float: left } div { columns: 2; background: pink }</style><fieldset style=)html"
      u8R"html("overflow: hidden"><legend>Legend</legend><div>a b c d e f g h i j k l m n o p)html"
      u8R"html( q r s t u v w x y z</div></fieldset><fieldset style="overflow: hidden; positi)html"
      u8R"html(on: relative"><legend>Legend</legend><div>a b c d e f g h i j k l m n o p q r )html"
      u8R"html(s t u v w x y z</div></fieldset>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "fieldset legends with columns",
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans";)html"
      u8R"html( orphans: 1; widows: 1 } fieldset { background: gold; margin: 4px } p { margin: 0;)html"
      u8R"html( background: pink } fieldset { height: 60px; width: 110px; float: left;)html"
      u8R"html( padding: 3px }</style><fieldset id=a style="overflow: hidden">)html"
      u8R"html(<legend style="columns: 2; width: 90px; background: aqua">a b c d e f g h i</legend>)html"
      u8R"html(<p>one two three four five six seven eight nine</p></fieldset>)html"
      u8R"html(<fieldset id=b style="overflow: hidden; position: relative">)html"
      u8R"html(<legend style="columns: 2; width: 90px; background: aqua">a b c d e f g h i</legend>)html"
      u8R"html(<p>one two three four five six seven eight nine</p></fieldset>)html"
      u8R"html(<fieldset id=c style="overflow: clip"><legend style="columns: 2; width: 90px;)html"
      u8R"html( background: aqua">a b c d e f g h i</legend><p>one two three four five six seven )html"
      u8R"html(eight nine</p></fieldset><fieldset id=d style="">)html"
      u8R"html(<legend style="columns: 2; width: 90px; background: aqua">a b c d e f g h i</legend>)html"
      u8R"html(<p>one two three four five six seven eight nine</p></fieldset>)html",
      {{u8"a", {0, 11}}, {u8"b", {0, 11}}});
  }

  TEST_CASE("FragmentPainting: table parts where the render tree is wrong",
            "[FragmentPainting][css2:table-layers]")
  {
    // Rows and row groups are offset by `position: relative`, and a cell offset by it takes its row's
    // background with it.
    CheckScenesPaintLike(
      "relative-rows",
      {{u8R"html(<table style="margin:20px;background:silver">)html"
        u8R"html(<tr style="background:gold;position:relative;top:10px;left:10px"><td>one<td>two<tr>)html"
        u8R"html(<td>three<td>four</table>)html",
        u8R"html(<table style="margin:20px;background:silver"><tr>)html"
        u8R"html(<td style="position:relative;background:gold;top:10px;left:10px">one)html"
        u8R"html(<td style="position:relative;background:gold;top:10px;left:10px">two<tr><td>three)html"
        u8R"html(<td>four</table>)html"},
       {u8R"html(<table style="margin:20px;background:silver"><tr style="background:gold"><td>one)html"
        u8R"html(<td style="position:relative;left:10px">two</table>)html",
        u8R"html(<table style="margin:20px;background:silver"><tr><td style="background:gold">one)html"
        u8R"html(<td style="position:relative;left:10px;background:gold">two</table>)html"}});
    // A hidden row has no background in its visible cells.
    CheckScenesPaintLike(
      "hidden-rows",
      {{u8R"html(<table style="margin:20px;background:silver">)html"
        u8R"html(<tr style="visibility:hidden;background:gold"><td>one)html"
        u8R"html(<td style="visibility:visible">two<tr style="background:pink"><td>three)html"
        u8R"html(<td style="visibility:hidden">four</table>)html",
        u8R"html(<table style="margin:20px;background:silver"><tr style="color:transparent"><td>one)html"
        u8R"html(<td style="color:black">two<tr><td style="background:pink">three)html"
        u8R"html(<td style="color:transparent">four</table>)html"}});
    // An image is positioned once in the whole of a row, row group, column or column group.
    CheckScenesPaintLike(
      "row-and-column-images",
      {{u8R"html(<style>td{width:50px;height:20px;padding:0}table{border-spacing:10px}</style>)html"
        u8R"html(<table style="background:silver">)html"
        u8R"html(<tr style="background:linear-gradient(90deg,red,blue)"><td><td><td>)html"
        u8R"html(<tr style="background:linear-gradient(45deg,red,blue)"><td colspan=2><td></table>)html",
        u8R"html(<style>b{position:absolute;width:50px;height:20px}</style>)html"
        u8R"html(<div style="position:relative;background:silver;width:190px;height:70px">)html"
        u8R"html(<b style="left:10px;top:10px;width:50px;background:linear-gradient(90deg,red,blue) )html"
        u8R"html(0px 0px/170px 20px no-repeat"></b>)html"
        u8R"html(<b style="left:70px;top:10px;width:50px;background:linear-gradient(90deg,red,blue) )html"
        u8R"html(-60px 0px/170px 20px no-repeat"></b>)html"
        u8R"html(<b style="left:130px;top:10px;width:50px;background:linear-gradient(90deg,red,blue) )html"
        u8R"html(-120px 0px/170px 20px no-repeat"></b>)html"
        u8R"html(<b style="left:10px;top:40px;width:110px;background:linear-gradient(45deg,red,blue) )html"
        u8R"html(0 0/170px 20px"></b><b style="left:130px;top:40px;)html"
        u8R"html(background:linear-gradient(45deg,red,blue) -120px 0/170px 20px"></b></div>)html"},
       {u8R"html(<style>td{width:50px;height:20px;padding:0}table{border-spacing:10px}</style>)html"
        u8R"html(<table style="background:silver">)html"
        u8R"html(<tbody style="background:linear-gradient(45deg,red,blue)"><tr><td><td><tr>)html"
        u8R"html(<td colspan=2></table>)html",
        u8R"html(<style>b{position:absolute;width:50px;height:20px}</style>)html"
        u8R"html(<div style="position:relative;background:silver;width:130px;height:70px">)html"
        u8R"html(<b style="left:10px;top:10px;width:50px;background:linear-gradient(45deg,red,blue) )html"
        u8R"html(0px 0px/110px 50px no-repeat"></b>)html"
        u8R"html(<b style="left:70px;top:10px;width:50px;background:linear-gradient(45deg,red,blue) )html"
        u8R"html(-60px 0px/110px 50px no-repeat"></b>)html"
        u8R"html(<b style="left:10px;top:40px;width:110px;background:linear-gradient(45deg,red,blue) )html"
        u8R"html(0px -30px/110px 50px no-repeat"></b></div>)html"},
       {u8R"html(<style>td{width:50px;height:20px;padding:0}table{border-spacing:10px}</style>)html"
        u8R"html(<table style="background:silver">)html"
        u8R"html(<col style="background:linear-gradient(45deg,red,blue)">)html"
        u8R"html(<col style="background:linear-gradient(red,blue)"><tr><td><td><tr><td><td></table>)html",
        u8R"html(<style>b{position:absolute;width:50px;height:20px}</style>)html"
        u8R"html(<div style="position:relative;background:silver;width:130px;height:70px">)html"
        u8R"html(<b style="left:10px;top:10px;width:50px;background:linear-gradient(45deg,red,blue) )html"
        u8R"html(0px 0px/50px 50px no-repeat"></b>)html"
        u8R"html(<b style="left:10px;top:40px;width:50px;background:linear-gradient(45deg,red,blue) )html"
        u8R"html(0px -30px/50px 50px no-repeat"></b>)html"
        u8R"html(<b style="left:70px;top:10px;background:linear-gradient(red,blue) 0 0/50px 50px"></b>)html"
        u8R"html(<b style="left:70px;top:40px;background:linear-gradient(red,blue) 0 -30px/50px 50px">)html"
        u8R"html(</b></div>)html"},
       {u8R"html(<style>td{width:50px;height:20px;padding:0}table{border-spacing:10px}</style>)html"
        u8R"html(<table style="background:silver">)html"
        u8R"html(<colgroup style="background:linear-gradient(45deg,red,blue)"><col><col></colgroup>)html"
        u8R"html(<tr><td><td><tr><td><td></table>)html",
        u8R"html(<style>b{position:absolute;width:50px;height:20px}</style>)html"
        u8R"html(<div style="position:relative;background:silver;width:130px;height:70px">)html"
        u8R"html(<b style="left:10px;top:10px;width:50px;background:linear-gradient(45deg,red,blue) )html"
        u8R"html(0px 0px/110px 50px no-repeat"></b>)html"
        u8R"html(<b style="left:70px;top:10px;width:50px;background:linear-gradient(45deg,red,blue) )html"
        u8R"html(-60px 0px/110px 50px no-repeat"></b>)html"
        u8R"html(<b style="left:10px;top:40px;width:50px;background:linear-gradient(45deg,red,blue) )html"
        u8R"html(0px -30px/110px 50px no-repeat"></b>)html"
        u8R"html(<b style="left:70px;top:40px;width:50px;background:linear-gradient(45deg,red,blue) )html"
        u8R"html(-60px -30px/110px 50px no-repeat"></b></div>)html"}});
  }

  TEST_CASE("FragmentPainting: tables painted on their own have their collapsed borders",
            "[FragmentPainting][css-tables-3:drawing-collapsed-borders]")
  {
    CheckScenesMatchRenderTree(
      "collapsed-layers",
      {u8R"html(<table style="border-collapse:collapse;margin:20px"><tr>)html"
       u8R"html(<td style="border:5px solid teal;width:40px;height:20px"></td>)html"
       u8R"html(<td style="border:9px solid gold;width:40px"></td></tr></table>)html",
       u8R"html(<table style="filter:drop-shadow(5px 5px 0 red);border-collapse:collapse;margin:20px;)html"
       u8R"html(background:silver"><tr><td style="border:5px solid teal;width:40px;)html"
       u8R"html(height:20px">x</td><td style="border:9px solid gold;width:40px">y</td></tr></table>)html",
       u8R"html(<table style="opacity:.5;border-collapse:collapse;margin:20px"><tr>)html"
       u8R"html(<td style="border:5px solid teal;width:40px;height:20px"></td>)html"
       u8R"html(<td style="border:9px solid gold;width:40px"></td></tr></table>)html",
       u8R"html(<table style="position:relative;border-collapse:collapse;margin:20px"><tr>)html"
       u8R"html(<td style="border:5px solid teal;width:40px;height:20px"></td>)html"
       u8R"html(<td style="border:9px solid gold;width:40px"></td></tr></table>)html",
       u8R"html(<table style="border-collapse:collapse;position:absolute;left:30px;top:20px"><tr>)html"
       u8R"html(<td style="border:5px solid teal;width:40px;height:20px"></td>)html"
       u8R"html(<td style="border:9px solid gold;width:40px"></td></tr></table>)html",
       u8R"html(<table style="border-collapse:collapse;float:left"><tr>)html"
       u8R"html(<td style="border:5px solid teal;width:40px;height:20px"></td>)html"
       u8R"html(<td style="border:9px solid gold;width:40px"></td></tr></table>)html"
       u8R"html(<table style="border-collapse:collapse;float:right"><tr>)html"
       u8R"html(<td style="border:5px solid teal;width:40px;height:20px"></td>)html"
       u8R"html(<td style="border:9px solid gold;width:40px"></td></tr></table>)html",
       u8R"html(text <table style="border-collapse:collapse;display:inline-table"><tr>)html"
       u8R"html(<td style="border:5px solid teal;width:40px;height:20px"></td>)html"
       u8R"html(<td style="border:9px solid gold;width:40px"></td></tr></table> text)html",
       u8R"html(<div style="display:flex;align-items:start"><table style="border-collapse:collapse;)html"
       u8R"html(margin:5px"><tr><td style="border:5px solid teal;width:40px;height:20px"></td>)html"
       u8R"html(<td style="border:9px solid gold;width:40px"></td></tr></table>)html"
       u8R"html(<table style="border-collapse:collapse;"><tr><td style="border:5px solid teal;)html"
       u8R"html(width:40px;height:20px"></td><td style="border:9px solid gold;width:40px"></td></tr>)html"
       u8R"html(</table></div>)html",
       u8R"html(<div style="display:grid;grid:auto/1fr 1fr;align-items:start">)html"
       u8R"html(<table style="border-collapse:collapse;margin:5px"><tr>)html"
       u8R"html(<td style="border:5px solid teal;width:40px;height:20px"></td>)html"
       u8R"html(<td style="border:9px solid gold;width:40px"></td></tr></table>)html"
       u8R"html(<table style="border-collapse:collapse;"><tr><td style="border:5px solid teal;)html"
       u8R"html(width:40px;height:20px"></td><td style="border:9px solid gold;width:40px"></td></tr>)html"
       u8R"html(</table></div>)html"});
    // Stretched, they're as high as their container. (The render tree makes them their borders higher.)
    CheckScenesPaintLike(
      "collapsed-stretched-items",
      {{u8R"html(<div style="display:flex;height:80px"><table style="border-collapse:collapse;"><tr>)html"
        u8R"html(<td style="border:5px solid teal;width:40px;height:20px"></td>)html"
        u8R"html(<td style="border:9px solid gold;width:40px"></td></tr></table></div>)html",
        u8R"html(<div style="display:flex"><table style="border-collapse:collapse;height:80px"><tr>)html"
        u8R"html(<td style="border:5px solid teal;width:40px;height:20px"></td>)html"
        u8R"html(<td style="border:9px solid gold;width:40px"></td></tr></table></div>)html"},
       {u8R"html(<div style="display:grid;height:80px"><table style="border-collapse:collapse;"><tr>)html"
        u8R"html(<td style="border:5px solid teal;width:40px;height:20px"></td>)html"
        u8R"html(<td style="border:9px solid gold;width:40px"></td></tr></table></div>)html",
        u8R"html(<table style="border-collapse:collapse;width:100%;height:80px"><tr>)html"
        u8R"html(<td style="border:5px solid teal;width:40px;height:20px"></td>)html"
        u8R"html(<td style="border:9px solid gold;width:40px"></td></tr></table>)html"}});
  }

  TEST_CASE("FragmentPainting: outlines and ellipses move with a cell's content",
            "[FragmentPainting][css2:height-layout]")
  {
    CheckScenesMatchRenderTree(
      "aligned-cell-lines",
      {u8R"html(<table style="margin:10px"><tr><td style="height:80px;width:100px;background:gold;)html"
       u8R"html(font:16px 'Liberation Sans'"><span style="outline:3px solid red">middle</span></td>)html"
       u8R"html(</tr></table>)html",
       u8R"html(<table style="margin:10px"><tr><td style="height:80px;width:100px;background:gold;)html"
       u8R"html(font:16px 'Liberation Sans';vertical-align:bottom">)html"
       u8R"html(<div style="width:60px;overflow:hidden;text-overflow:ellipsis;)html"
       u8R"html(white-space:nowrap">cut off text</div></td></tr></table>)html"});
  }

  TEST_CASE("FragmentPainting: backgrounds in collapsed borders",
            "[FragmentPainting][css-tables-3:drawing-backgrounds-and-borders]")
  {
    CheckScenesPaintAlike(
      "collapsed-cell-backgrounds",
      {{u8R"html(<table style='border-collapse:collapse'><td style='border:20px solid transparent;padding:0;width:40px;height:40px;background:lime content-box'><div style='width:40px;height:40px'></div></table>)html",
        u8R"html(<div style='position:absolute;left:28px;top:28px;width:40px;height:40px;background:lime'></div>)html"},
       {u8R"html(<table style='border-collapse:collapse'><td style='border:20px solid transparent;padding:0;width:40px;height:40px;background:linear-gradient(lime,lime) 0 0/15px 15px no-repeat'></table>)html",
        u8R"html(<div style='position:absolute;left:28px;top:28px;width:15px;height:15px;background:lime'></div>)html"}});
  }

  TEST_CASE("FragmentPainting: blocks at a trimmed end", "[FragmentPainting][css-box-4:margin-trim-block]")
  {
    CheckScenesPaintAlike(
      "margin-trim-end",
      {{u8R"html(<!DOCTYPE html><style>body{margin:0}div{width:50px}.a{height:50px;background:lime}.o{outline:2px solid blue}</style><div style='margin-trim:block'><div class=a></div><div class=o style='margin:20px 0 40px'></div></div>)html",
        u8R"html(<!DOCTYPE html><style>body{margin:0}div{width:50px}.a{height:50px;background:lime}.o{outline:2px solid blue}</style><div class=a></div><div class=o style='position:absolute;top:50px;left:0'></div>)html"},
       {u8R"html(<!DOCTYPE html><style>body{margin:0}div{width:50px}.a{height:50px;background:lime}.o{outline:2px solid blue}</style><div style='margin-trim:block'><div><div class=a></div><div class=o style='margin:20px 0 40px'></div></div></div>)html",
        u8R"html(<!DOCTYPE html><style>body{margin:0}div{width:50px}.a{height:50px;background:lime}.o{outline:2px solid blue}</style><div class=a></div><div class=o style='position:absolute;top:50px;left:0'></div>)html"},
       {u8R"html(<!DOCTYPE html><style>body{margin:0}div{width:50px}.a{height:50px;background:lime}.o{outline:2px solid blue}</style><div style='margin-trim:block'><div class=a></div><div style='margin:10px 0'><div class=o style='margin:-40px 0 50px'></div></div></div>)html",
        u8R"html(<!DOCTYPE html><style>body{margin:0}div{width:50px}.a{height:50px;background:lime}.o{outline:2px solid blue}</style><div class=a></div><div class=o style='position:absolute;top:50px;left:0'></div>)html"},
       {u8R"html(<!DOCTYPE html><style>body{margin:0}div{width:50px}.a{height:50px;background:lime}.o{outline:2px solid blue}</style><div style='margin-trim:block'><div class=a></div><div style='padding-bottom:1px'><div style='height:9px'></div><div class=o style='margin:20px 0'></div></div></div>)html",
        u8R"html(<!DOCTYPE html><style>body{margin:0}div{width:50px}.a{height:50px;background:lime}.o{outline:2px solid blue}</style><div class=a></div><div class=o style='position:absolute;top:79px;left:0'></div>)html"}});
  }

  TEST_CASE("FragmentPainting: blocks whose heights go in steps",
            "[FragmentPainting][css-rhythm-1:block-step-size]")
  {
    CheckScenesPaintAlike(
      "block-steps",
      {{u8R"html(<!DOCTYPE html><style>body{margin:0}div{width:50px}.a{height:50px;background:lime}.o{outline:2px solid blue}</style><div style='block-step-size:80px;display:flow-root' class=a></div><div class=o></div>)html",
        u8R"html(<!DOCTYPE html><style>body{margin:0}div{width:50px}.a{height:50px;background:lime}.o{outline:2px solid blue}</style><div class=a style='margin-top:15px'></div><div class=o style='margin-top:15px'></div>)html"},
       {u8R"html(<!DOCTYPE html><style>body{margin:0}div{width:50px}.a{height:50px;background:lime}.o{outline:2px solid blue}</style><div class=a style='block-step-size:25px'></div><div class=o></div>)html",
        u8R"html(<!DOCTYPE html><style>body{margin:0}div{width:50px}.a{height:50px;background:lime}.o{outline:2px solid blue}</style><div class=a></div><div class=o style='position:absolute;top:50px;left:0'></div>)html"},
       {u8R"html(<!DOCTYPE html><style>body{margin:0}div{width:50px}.a{height:50px;background:lime}.o{outline:2px solid blue}</style><canvas width=20 height=20 style='display:block;block-step-size:100px;background:lime'></canvas><div class=o></div>)html",
        u8R"html(<!DOCTYPE html><style>body{margin:0}div{width:50px}.a{height:50px;background:lime}.o{outline:2px solid blue}</style><div style='margin:40px 0;width:20px;height:20px;background:lime'></div><div class=o></div>)html"}});
  }

  TEST_CASE("FragmentPainting: column rules move with aligned columns",
            "[FragmentPainting][css-align-3:distribution-block]")
  {
    CheckScenesPaintAlike(
      "aligned-column-rules",
      {{u8R"html(<!DOCTYPE html><style>body{margin:0}</style><div style='height:80px;align-content:unsafe end;column-span:none;columns:2;column-gap:10px;column-rule:4px solid red;width:110px'><div style='height:40px;background:lime'></div><div style='column-span:all;height:20px'></div></div>)html",
        u8R"html(<!DOCTYPE html><style>body{margin:0}</style><div style='margin-top:40px;columns:2;column-gap:10px;column-rule:4px solid red;width:110px'><div style='height:40px;background:lime'></div></div>)html"},
       {u8R"html(<!DOCTYPE html><style>body{margin:0}</style><table style='border-spacing:0'><td style='padding:0;height:80px;vertical-align:bottom'><div style='columns:2;column-gap:10px;column-rule:4px solid red;width:110px'><div style='height:40px;background:lime'></div></div></table>)html",
        u8R"html(<!DOCTYPE html><style>body{margin:0}</style><div style='margin-top:60px;columns:2;column-gap:10px;column-rule:4px solid red;width:110px'><div style='height:40px;background:lime'></div></div>)html"}});
  }

  TEST_CASE("FragmentPainting: subgrids in a `<foreignObject>` match the render tree's",
            "[FragmentPainting][css-grid-2:subgrid-box-alignment]")
  {
    CheckScenesMatchRenderTree(
      "subgrids-in-foreign-objects",
      {u8R"html(<!DOCTYPE html><style>body{margin:0}#g{display:grid;grid-template:40px 50px/60px 70px;background:#eee}#s{display:grid;grid-area:1/1/3/3;grid-template:subgrid/subgrid;background:pink;width:20px;height:300px}#s div{background:teal;margin:3px}</style><svg width=200 height=150><foreignObject x=5 y=6 width=180 height=130><div id=g><div id=s><div></div><div></div><div></div><div></div></div></div></foreignObject></svg>)html",
       u8R"html(<!DOCTYPE html><style>body{margin:0}#g{display:grid;grid-template:40px 50px/60px 70px;background:#eee}#s{display:grid;grid-area:1/1/3/3;grid-template:subgrid/subgrid;background:pink;align-self:end;justify-self:center;max-height:5px}#s div{background:teal;margin:3px}</style><svg width=200 height=150><foreignObject x=5 y=6 width=180 height=130><div id=g><div id=s><div></div><div></div><div></div><div></div></div></div></foreignObject></svg>)html"});
  }
}
