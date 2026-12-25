#include "Krystal.Booey.Tests/FragmentSceneTestUtils.hpp"
#include "Krystal.Web/Platform/Events/PlatformKeyboardEvent.hpp"

namespace krys::boo::tests
{
  TEST_CASE("FragmentPainting: multi-column containers match the render tree's",
            "[FragmentPainting][css-multicol-1]")
  {
    // Blocks and text; layers, clipped overflow and spanners, painted outside the columns; blocks and
    // spanners inside inline boxes; floats and absolutely positioned boxes in the flow; and other
    // writing modes and directions, scrolling and shrinking to fit.
    constexpr utf8_stringview style =
      u8R"html(<!DOCTYPE html><style>body { font: 12px/16px "Liberation Sans"; orphans: 1;)html"
      u8R"html( widows: 1 } .m { width: 200px; padding: 4px; float: left; border: 2px solid #238;)html"
      u8R"html( background: #dde4ff; columns: 3; column-gap: 12px;)html"
      u8R"html( column-rule: 4px solid #c35 } .two { columns: 2;)html"
      u8R"html( column-rule: 6px dashed #284 } .b { height: 20px;)html"
      u8R"html( background: #3a6 } .alt { background: #e83 } .t { height: 70px;)html"
      u8R"html( background: #64a } .avoid { break-inside: avoid; height: 30px;)html"
      u8R"html( background: #29b } .break { break-before: column } .clip { overflow: hidden;)html"
      u8R"html( height: 50px } .fixed { height: 60px; column-fill: auto }</style>)html";
    constexpr utf8_stringview scenes[] = {
      u8R"html(<div class=m><div class=b></div><div class="b alt"></div><div class=t></div>)html"
      u8R"html(<div class=b></div><div class="b alt"></div></div>)html",
      u8R"html(<div class="m two"><div class=b></div><div class=avoid></div>)html"
      u8R"html(<div class="b alt break"></div></div>)html",
      u8R"html(<div class="m clip"><div class=t></div><div class="t alt"></div><div class=t></div>)html"
      u8R"html(<div class="t alt"></div></div>)html",
      u8R"html(<div class="m fixed"><div class=t></div><div class="b alt"></div><div class=t></div>)html"
      u8R"html(</div>)html",
      u8R"html(<div class=m><p style="margin: 0">Text across the columns, as many lines as it takes )html"
      u8R"html(to fill them with words, <b>bold</b> and <u>underlined</u>.</p></div>)html",
      u8R"html(<div class="m two" style="column-rule-style: double;)html"
      u8R"html( column-rule-width: 7px">Text right in the container, <span style="background: #fc8;)html"
      u8R"html( outline: 1px solid">over lines</span> that break across columns.</div>)html",
      u8R"html(<div class="m two"><div style="position: relative; left: 4px; top: 4px; height: 20px;)html"
      u8R"html( background: #d26"></div><div class=b></div><div class="b alt"></div>)html"
      u8R"html(<div style="transform: rotate(10deg); height: 20px; background: #36c"></div></div>)html",
      u8R"html(<div class=m><div class=b></div><div style="position: relative; height: 62px;)html"
      u8R"html( background: #d26; opacity: 0.7; z-index: 1"></div><div class=b></div></div>)html",
      u8R"html(<div class=m>Text right in the columns, over lines and lines of them, long enough to )html"
      u8R"html(reach the last column with <span style="background: #fc8">an inline box</span> )html"
      u8R"html(at its end.</div>)html",
      u8R"html(<div class=m><div class=b></div><div style="height: 50px; max-height: 50px;)html"
      u8R"html( overflow: hidden; background: #9c6"><div class=t></div></div><div class=b></div>)html"
      u8R"html(</div>)html",
      u8R"html(<div class=m><div class=b></div><div class="b alt" style="height: 22px"></div>)html"
      u8R"html(<h3 style="column-span: all; margin: 4px 0; background: #fd6;)html"
      u8R"html( outline: 2px solid #a40">Spanning</h3><div class=t></div><div class=b></div></div>)html",
      u8R"html(<div class="m two"><div class=b></div><div style="column-span: all; height: 16px;)html"
      u8R"html( position: relative; left: 6px; background: #d26; opacity: 0.8"></div>)html"
      u8R"html(<div class="b alt"></div><div class=b></div><div style="column-span: all;)html"
      u8R"html( height: 14px; overflow: hidden; background: #9c6"><div class=t></div></div>)html"
      u8R"html(<div class=b></div></div>)html",
      u8R"html(<div class=m><span style="background: #fc8">Text <div class=b style="height: 22px">)html"
      u8R"html(</div>more <div style="column-span: all; height: 12px; background: #d26">)html"
      u8R"html(</div>after</span></div>)html",
      u8R"html(<div class="m two"><span style="outline: 1px solid #a40">x<div class=t></div>)html"
      u8R"html(<div class="t alt"></div>y</span></div>)html",
      u8R"html(<div class=m style="position: relative"><div class=b></div>)html"
      u8R"html(<div style="float: left; width: 30px; height: 40px; background: #36c"></div>)html"
      u8R"html(<div class="b alt"></div><div style="position: absolute; top: 10px; left: 30px;)html"
      u8R"html( width: 20px; height: 20px; background: #d26"></div><div class=b></div>)html"
      u8R"html(<p style="margin: 0">Text beside the float, a few lines.</p></div>)html",
      u8R"html(<div class=m style="writing-mode: vertical-rl; width: auto; height: 150px">)html"
      u8R"html(<div class=b style="width: 21px; height: auto"></div>)html"
      u8R"html(<div class="b alt" style="width: 30px; height: auto"></div>)html"
      u8R"html(<div style="column-span: all; width: 10px; background: #36c"></div>)html"
      u8R"html(<div class=b style="width: 44px; height: auto"></div>Text after it in the )html"
      u8R"html(columns.</div>)html",
      u8R"html(<div class="m two" style="writing-mode: vertical-lr; width: auto; height: 120px">)html"
      u8R"html(<div class=b style="width: 30px; height: auto"></div>)html"
      u8R"html(<div class="b alt" style="width: 30px; height: auto"></div>)html"
      u8R"html(<div class=b style="width: 20px; height: auto"></div></div>)html",
      u8R"html(<div class=m style="direction: rtl"><div class=b></div>)html"
      u8R"html(<div class="b alt" style="width: 40px"></div><div class=t style="height: 72px"></div>)html"
      u8R"html(<div class=b></div></div>)html",
      u8R"html(<div class=m style="height: 40px; overflow: auto; column-fill: auto"><div class=t>)html"
      u8R"html(</div><div class="t alt"></div><div class=t></div><div class="t alt"></div>)html"
      u8R"html(<div class=t></div></div>)html",
      u8R"html(<div class=m style="width: auto; float: left; columns: 2">)html"
      u8R"html(<p style="margin: 0">Some words</p><div class="b alt" style="width: 50px"></div></div>)html"};
    for (size_t index = 0; index < std::size(scenes); ++index)
    {
      CheckFragmentPaintingMatchesRenderTree("multicol " + std::to_string(index + 1),
                                             utf8_string(style) + utf8_string(scenes[index]));
    }
  }

  TEST_CASE("FragmentPainting: lines aren't cut at the edges of their columns",
            "[FragmentPainting][css-break-3:monolithic]")
  {
    // A line is in a column by its line box, and what of it reaches past the column is painted there, not in
    // the next.
    CheckScenesPaintLike(
      "column-lines",
      {{u8R"html(<style>body{font:20px/24px 'Liberation Sans'}.c{position:relative;width:200px;)html"
        u8R"html(border:1px solid}.k{position:absolute;top:0;width:90px}.c{line-height:10px}</style>)html"
        u8R"html(<div class="c" style="columns:2;column-gap:20px">jq <u>gp</u>)html"
        u8R"html(<br>pj Áq<br>Áj gq<br>qj pg</div>)html",
        u8R"html(<style>body{font:20px/24px 'Liberation Sans'}.c{position:relative;width:200px;)html"
        u8R"html(border:1px solid}.k{position:absolute;top:0;width:90px}.c{line-height:10px}</style>)html"
        u8R"html(<div class="c" style="height:20px"><div class="k" style="left:0px">jq <u>gp</u>)html"
        u8R"html(<br>pj Áq</div><div class="k" style="left:110px">Áj gq<br>qj pg</div></div>)html"},
       {u8R"html(<style>body{font:20px/24px 'Liberation Sans'}.c{position:relative;width:200px;)html"
        u8R"html(border:1px solid}.k{position:absolute;top:0;width:90px}.c{line-height:1}</style>)html"
        u8R"html(<div class="c" style="columns:2;column-gap:20px">jq <u>gp</u>)html"
        u8R"html(<br>pj Áq<br>Áj gq<br>qj pg</div>)html",
        u8R"html(<style>body{font:20px/24px 'Liberation Sans'}.c{position:relative;width:200px;)html"
        u8R"html(border:1px solid}.k{position:absolute;top:0;width:90px}.c{line-height:1}</style>)html"
        u8R"html(<div class="c" style="height:40px"><div class="k" style="left:0px">jq <u>gp</u>)html"
        u8R"html(<br>pj Áq</div><div class="k" style="left:110px">Áj gq<br>qj pg</div></div>)html"},
       {u8R"html(<style>body{font:20px/24px 'Liberation Sans'}.c{position:relative;width:200px;)html"
        u8R"html(border:1px solid}.k{position:absolute;top:0;width:90px}.c{line-height:.7}</style>)html"
        u8R"html(<div class="c" style="columns:2;column-gap:20px;column-fill:auto;)html"
        u8R"html(height:28px">jq <u>gp</u><br>pj Áq<br>Áj gq<br>qj pg</div>)html",
        u8R"html(<style>body{font:20px/24px 'Liberation Sans'}.c{position:relative;width:200px;)html"
        u8R"html(border:1px solid}.k{position:absolute;top:0;width:90px}.c{line-height:.7}</style>)html"
        u8R"html(<div class="c" style="height:28px"><div class="k" style="left:0px">jq <u>gp</u>)html"
        u8R"html(<br>pj Áq</div><div class="k" style="left:110px">Áj gq<br>qj pg</div></div>)html"},
       {u8R"html(<style>body{font:20px/24px 'Liberation Sans'}.c{position:relative;width:200px;)html"
        u8R"html(border:1px solid}.k{position:absolute;top:0;width:90px}.c{line-height:.7}.s{backgrou)html"
        u8R"html(nd:#cdf;padding:3px}</style><div class="c" style="columns:2;column-gap:20px;)html"
        u8R"html(column-fill:auto;height:28px"><span class="s">jq</span><br>pj<br>)html"
        u8R"html(<span class="s">Áj</span><br>qj</div>)html",
        u8R"html(<style>body{font:20px/24px 'Liberation Sans'}.c{position:relative;width:200px;)html"
        u8R"html(border:1px solid}.k{position:absolute;top:0;width:90px}.c{line-height:.7}.s{backgrou)html"
        u8R"html(nd:#cdf;padding:3px}</style><div class="c" style="height:28px">)html"
        u8R"html(<div class="k" style="left:0px"><span class="s">jq</span><br>pj</div>)html"
        u8R"html(<div class="k" style="left:110px"><span class="s">Áj</span><br>qj</div></div>)html"},
       {u8R"html(<style>body{font:20px/24px 'Liberation Sans'}.c{position:relative;width:200px;)html"
        u8R"html(border:1px solid}.k{position:absolute;top:0;width:90px}.c{line-height:30px}</style>)html"
        u8R"html(<div class="c" style="columns:2;column-gap:20px;column-fill:auto;)html"
        u8R"html(height:20px">jq <u>gp</u><br>pj Áq<br>Áj gq</div>)html",
        u8R"html(<style>body{font:20px/24px 'Liberation Sans'}.c{position:relative;width:200px;)html"
        u8R"html(border:1px solid}.k{position:absolute;top:0;width:90px}.c{line-height:30px}</style>)html"
        u8R"html(<div class="c" style="height:20px"><div class="k" style="left:0px">jq <u>gp</u>)html"
        u8R"html(</div><div class="k" style="left:110px">pj Áq</div>)html"
        u8R"html(<div class="k" style="left:220px">Áj gq</div></div>)html"},
       {u8R"html(<style>body{font:20px/24px 'Liberation Sans'}.c{position:relative;width:200px;)html"
        u8R"html(border:1px solid}.k{position:absolute;top:0;width:90px}.c{opacity:.5;)html"
        u8R"html(line-height:.7}</style><div class="c" style="columns:2;column-gap:20px;)html"
        u8R"html(column-fill:auto;height:28px">jq <u>gp</u><br>pj Áq<br>Áj gq<br>qj pg</div>)html",
        u8R"html(<style>body{font:20px/24px 'Liberation Sans'}.c{position:relative;width:200px;)html"
        u8R"html(border:1px solid}.k{position:absolute;top:0;width:90px}.c{opacity:.5;)html"
        u8R"html(line-height:.7}</style><div class="c" style="height:28px">)html"
        u8R"html(<div class="k" style="left:0px">jq <u>gp</u><br>pj Áq</div>)html"
        u8R"html(<div class="k" style="left:110px">Áj gq<br>qj pg</div></div>)html"},
       {u8R"html(<style>body{font:20px/24px 'Liberation Sans'}.c{position:relative;width:200px;)html"
        u8R"html(border:1px solid}.k{position:absolute;top:0;width:90px}.c{}</style>)html"
        u8R"html(<div class="c" style="columns:2;column-gap:20px;column-fill:auto;height:30px">a<br>)html"
        u8R"html(<img width=20 height=40 style="background:teal"><br>b</div>)html",
        u8R"html(<style>body{font:20px/24px 'Liberation Sans'}.c{position:relative;width:200px;)html"
        u8R"html(border:1px solid}.k{position:absolute;top:0;width:90px}.c{}</style>)html"
        u8R"html(<div class="c" style="height:30px"><div class="k" style="left:0px">a</div>)html"
        u8R"html(<div class="k" style="left:110px"><img width=20 height=40 style="background:teal">)html"
        u8R"html(</div><div class="k" style="left:220px">b</div></div>)html"},
       {u8R"html(<style>body{font:20px/24px 'Liberation Sans'}.c{position:relative;width:200px;)html"
        u8R"html(border:1px solid}.k{position:absolute;top:0;width:90px}.c{line-height:.7;)html"
        u8R"html(direction:rtl}</style><div class="c" style="columns:2;column-gap:20px;)html"
        u8R"html(column-fill:auto;height:28px">jq <u>gp</u><br>pj Áq<br>Áj gq<br>qj pg</div>)html",
        u8R"html(<style>body{font:20px/24px 'Liberation Sans'}.c{position:relative;width:200px;)html"
        u8R"html(border:1px solid}.k{position:absolute;top:0;width:90px}.c{line-height:.7;)html"
        u8R"html(direction:rtl}</style><div class="c" style="height:28px">)html"
        u8R"html(<div class="k" style="left:110px">jq <u>gp</u><br>pj Áq</div>)html"
        u8R"html(<div class="k" style="left:0px">Áj gq<br>qj pg</div></div>)html"},
       {u8R"html(<style>body{font:20px/24px 'Liberation Sans'}.c{position:relative;width:200px;)html"
        u8R"html(border:1px solid}.k{position:absolute;top:0;width:90px}.c{line-height:.7;orphans:1;)html"
        u8R"html(widows:1}p{margin:0;)html"
        u8R"html(background:#cdf}</style><div class="c" style="columns:2;column-gap:20px;)html"
        u8R"html(column-fill:auto;height:28px"><p>jq<br>pj<br>Áj</p>)html"
        u8R"html(<p style="background:#fdc">gq<br>jj</p></div>)html",
        u8R"html(<style>body{font:20px/24px 'Liberation Sans'}.c{position:relative;width:200px;)html"
        u8R"html(border:1px solid}.k{position:absolute;top:0;width:90px}.c{line-height:.7}p{margin:0;)html"
        u8R"html(background:#cdf}</style><div class="c" style="height:28px">)html"
        u8R"html(<div class="k" style="left:0"><p>jq<br>pj</p></div>)html"
        u8R"html(<div class="k" style="left:110px"><p>Áj</p><p style="background:#fdc">gq</p></div>)html"
        u8R"html(<div class="k" style="left:220px"><p style="background:#fdc">jj</p></div></div>)html"}});
  }

  TEST_CASE("FragmentPainting: a column shows nothing of what comes after a spanner",
            "[FragmentPainting][css-multicol-1:spanning-columns]")
  {
    CheckScenesPaintLike(
      "column-set-ends",
      {{u8R"html(<style>body{font:20px/24px 'Liberation Sans'}.c{columns:2;column-gap:0;width:90px;)html"
        u8R"html(position:absolute;top:0;left:0}.c div{height:20px;break-inside:avoid}</style>)html"
        u8R"html(<div class="c"><div style="background:green"></div><div style="background:blue">)html"
        u8R"html(</div><div style="background:teal"></div><div style="column-span:all;height:10px;)html"
        u8R"html(background:silver"></div><div style="height:30px;background:red"></div></div>)html",
        u8R"html(<style>body{font:20px/24px 'Liberation Sans'}div{position:absolute;width:45px;)html"
        u8R"html(height:20px}</style><div style="left:0;top:0;background:green"></div>)html"
        u8R"html(<div style="left:0;top:20px;background:blue"></div>)html"
        u8R"html(<div style="left:45px;top:0;background:teal"></div>)html"
        u8R"html(<div style="left:0;top:40px;width:90px;height:10px;background:silver"></div>)html"
        u8R"html(<div style="left:0;top:50px;width:45px;height:30px;background:red"></div>)html"}});
  }

  TEST_CASE("FragmentPainting: boxes that columns break match the render tree's",
            "[FragmentPainting][css-break-3:break-decoration]")
  {
    // Their borders, backgrounds, corners and inset shadows are the whole box's, sliced where it breaks.
    CheckScenesMatchRenderTree(
      "broken-boxes",
      {u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
       u8R"html(widows:1}p{margin:0}.c{width:290px;columns:3;column-gap:10px;height:60px;)html"
       u8R"html(column-fill:auto}</style><div class="c"><div style="height:20px;background:#3a6">)html"
       u8R"html(</div><div style="height:100px;border:6px solid #238;background:#dde4ff;)html"
       u8R"html(box-sizing:border-box"></div><div style="height:20px;background:#3a6"></div></div>)html",
       u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
       u8R"html(widows:1}p{margin:0}.c{width:290px;columns:3;column-gap:10px;height:60px;)html"
       u8R"html(column-fill:auto}</style><div class="c"><div style="height:20px;background:#3a6">)html"
       u8R"html(</div><div style="height:100px;border-radius:24px;background:#9c6;)html"
       u8R"html(border:3px solid #a40;box-sizing:border-box"></div>)html"
       u8R"html(<div style="height:20px;background:#3a6"></div></div>)html",
       u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
       u8R"html(widows:1}p{margin:0}.c{width:290px;columns:3;column-gap:10px;height:60px;)html"
       u8R"html(column-fill:auto}</style><div class="c"><div style="height:20px;background:#3a6">)html"
       u8R"html(</div><div style="height:100px;box-shadow:inset 5px 5px 3px 2px #a40;)html"
       u8R"html(background:#fff"></div><div style="height:20px;background:#3a6"></div></div>)html",
       u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
       u8R"html(widows:1}p{margin:0}.c{width:290px;columns:3;column-gap:10px;height:60px;)html"
       u8R"html(column-fill:auto}</style><div class="c"><div style="height:20px;background:#3a6">)html"
       u8R"html(</div><div style="height:100px;border:12px solid;)html"
       u8R"html(border-image:linear-gradient(135deg,#c35,#fd6 50%,#238) 12;box-sizing:border-box">)html"
       u8R"html(</div><div style="height:20px;background:#3a6"></div></div>)html",
       u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
       u8R"html(widows:1}p{margin:0}.c{width:290px;columns:3;column-gap:10px;height:60px;)html"
       u8R"html(column-fill:auto}</style><div class="c"><div style="height:20px;background:#3a6">)html"
       u8R"html(</div><div style="height:100px;background:linear-gradient(135deg,#c35,#fd6 )html"
       u8R"html(50%,#238)"></div><div style="height:20px;background:#3a6"></div></div>)html",
       u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
       u8R"html(widows:1}p{margin:0}.c{width:290px;columns:3;column-gap:10px;height:60px;)html"
       u8R"html(column-fill:auto}</style><div class="c"><div style="height:20px;background:#3a6">)html"
       u8R"html(</div><div style="height:100px;background:linear-gradient(135deg,#c35,#fd6 50%,#238);)html"
       u8R"html(padding:9px 5px;border:3px dashed #238;background-clip:content-box;)html"
       u8R"html(background-origin:content-box;box-sizing:border-box"></div>)html"
       u8R"html(<div style="height:20px;background:#3a6"></div></div>)html",
       u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
       u8R"html(widows:1}p{margin:0}.c{width:290px;columns:3;column-gap:10px;height:60px;)html"
       u8R"html(column-fill:auto}</style><div class="c"><div style="height:20px;background:#3a6">)html"
       u8R"html(</div><div style="overflow:clip;border-radius:20px;height:90px;background:#dde4ff;)html"
       u8R"html(border:2px solid #238"><div style="height:130px;width:110%;)html"
       u8R"html(background:linear-gradient(135deg,#c35,#fd6 50%,#238)"></div></div>)html"
       u8R"html(<div style="height:20px;background:#3a6"></div></div>)html",
       u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
       u8R"html(widows:1}p{margin:0}.c{width:290px;columns:3;column-gap:10px;height:60px;)html"
       u8R"html(column-fill:auto}</style><div class="c"><div style="height:20px;background:#3a6">)html"
       u8R"html(</div><div style="overflow:hidden;border-radius:20px;max-height:90px;)html"
       u8R"html(background:#dde4ff;border:2px solid #238"><p style="height:60px;background:#fd6;)html"
       u8R"html(width:110%">one</p><p style="height:60px;background:#9cf;width:110%">two</p></div>)html"
       u8R"html(<div style="height:20px;background:#3a6"></div></div>)html",
       u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
       u8R"html(widows:1}p{margin:0}.c{width:290px;columns:3;column-gap:10px;height:60px;)html"
       u8R"html(column-fill:auto}</style><div class="c" style="direction:rtl;border:1px solid">)html"
       u8R"html(<div style="height:20px;background:#3a6"></div>)html"
       u8R"html(<div style="height:100px;border:6px solid #238;)html"
       u8R"html(background:linear-gradient(135deg,#c35,#fd6 50%,#238);box-sizing:border-box;)html"
       u8R"html(border-radius:12px"></div><div style="height:20px;background:#3a6"></div></div>)html",
       u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
       u8R"html(widows:1}p{margin:0}.c{width:290px;columns:3;column-gap:10px;height:60px;)html"
       u8R"html(column-fill:auto}</style><div class="c" style="writing-mode:vertical-rl;height:170px;)html"
       u8R"html(width:60px"><div style="width:20px;background:#3a6"></div>)html"
       u8R"html(<div style="width:100px;border:6px solid #238;background:linear-gradient(135deg,#c35,)html"
       u8R"html(#fd6 50%,#238);box-sizing:border-box;border-radius:12px"></div>)html"
       u8R"html(<div style="width:20px;background:#3a6"></div></div>)html",
       u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
       u8R"html(widows:1}p{margin:0}.c{width:290px;columns:3;column-gap:10px;height:60px;)html"
       u8R"html(column-fill:auto}</style><div class="c"><div style="height:20px;background:#3a6">)html"
       u8R"html(</div><p style="background:#fd6;border:2px solid #a40;)html"
       u8R"html(padding:3px">Text in a paragraph with borders that breaks between its lines.</p>)html"
       u8R"html(</div>)html"});
    // A spanner isn't in the layer of a box that it's in.
    CheckScenesMatchRenderTree(
      "broken-box-spanners",
      {u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
       u8R"html(widows:1}p{margin:0}.c{width:290px;columns:3;column-gap:10px;height:60px;)html"
       u8R"html(column-fill:auto}</style><div class="c" style="height:auto;column-fill:balance">)html"
       u8R"html(<div style="opacity:.5;background:#d26">Text <div style="column-span:all;)html"
       u8R"html(background:#238;color:#fff">Spanner</div>after it</div></div>)html",
       u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
       u8R"html(widows:1}p{margin:0}.c{width:290px;columns:3;column-gap:10px;height:60px;)html"
       u8R"html(column-fill:auto}</style><div class="c" style="height:auto;column-fill:balance">)html"
       u8R"html(<div style="position:relative;left:12px;background:#dde4ff">Text <div )html"
       u8R"html(style="column-span:all;background:#238;color:#fff">Spanner</div>after it</div></div>)html",
       u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
       u8R"html(widows:1}p{margin:0}.c{width:290px;columns:3;column-gap:10px;height:60px;)html"
       u8R"html(column-fill:auto}</style><div class="c" style="height:auto;column-fill:balance">)html"
       u8R"html(<div style="position:relative;z-index:-1;background:#dde4ff">Text <div )html"
       u8R"html(style="column-span:all;background:#238;color:#fff;)html"
       u8R"html(margin-top:-6px">Spanner</div>after it</div></div>)html"});
  }

  TEST_CASE("FragmentPainting: boxes that columns break where the render tree is wrong",
            "[FragmentPainting][css-break-3:break-decoration][css-break-3:transforms]")
  {
    // The whole box's, sliced: outer shadows, clip paths and masks.
    CheckScenesPaintLike(
      "broken-box-slices",
      {{u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}.c{width:290px;columns:3;column-gap:10px;height:60px;)html"
        u8R"html(column-fill:auto}</style><div class="c"><div style="height:20px;background:#3a6">)html"
        u8R"html(</div><div style="height:100px;box-shadow:5px 5px 3px 2px #888;background:#fff">)html"
        u8R"html(</div><div style="height:20px;background:#3a6"></div></div>)html",
        u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}.k{position:absolute;width:90px}</style>)html"
        u8R"html(<div class="k" style="left:8px;top:8px;height:20px;background:#3a6"></div>)html"
        u8R"html(<div class="k" style="left:8px;top:28px;height:40px;)html"
        u8R"html(clip-path:inset(-30px -30px 0 -30px)"><div style="height:100px;)html"
        u8R"html(box-shadow:5px 5px 3px 2px #888;background:#fff"></div></div>)html"
        u8R"html(<div class="k" style="left:108px;top:8px;height:60px;)html"
        u8R"html(clip-path:inset(0 -30px -30px -30px)"><div style="margin-top:-40px;height:100px;)html"
        u8R"html(box-shadow:5px 5px 3px 2px #888;background:#fff"></div></div>)html"
        u8R"html(<div class="k" style="left:208px;top:8px;height:20px;background:#3a6"></div>)html"},
       {u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}.c{width:290px;columns:3;column-gap:10px;height:60px;)html"
        u8R"html(column-fill:auto}</style><div class="c"><div style="height:20px;background:#3a6">)html"
        u8R"html(</div><div style="height:100px;clip-path:circle(38px);background:#36c"></div>)html"
        u8R"html(<div style="height:20px;background:#3a6"></div></div>)html",
        u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}.k{position:absolute;width:90px}</style>)html"
        u8R"html(<div class="k" style="left:8px;top:8px;height:20px;background:#3a6"></div>)html"
        u8R"html(<div class="k" style="left:208px;top:8px;height:20px;background:#3a6"></div>)html"
        u8R"html(<div class="k" style="left:8px;top:28px;height:40px;overflow:hidden">)html"
        u8R"html(<div style="height:100px;clip-path:circle(38px);background:#36c"></div></div>)html"
        u8R"html(<div class="k" style="left:108px;top:8px;height:60px;overflow:hidden">)html"
        u8R"html(<div style="margin-top:-40px;height:100px;clip-path:circle(38px);background:#36c">)html"
        u8R"html(</div></div>)html"},
       {u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}.c{width:290px;columns:3;column-gap:10px;height:60px;)html"
        u8R"html(column-fill:auto}</style><div class="c"><div style="height:20px;background:#3a6">)html"
        u8R"html(</div><div style="height:100px;clip-path:inset(4px 6px round 14px);)html"
        u8R"html(background:#36c"></div><div style="height:20px;background:#3a6"></div></div>)html",
        u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}.k{position:absolute;width:90px}</style>)html"
        u8R"html(<div class="k" style="left:8px;top:8px;height:20px;background:#3a6"></div>)html"
        u8R"html(<div class="k" style="left:208px;top:8px;height:20px;background:#3a6"></div>)html"
        u8R"html(<div class="k" style="left:8px;top:28px;height:40px;overflow:hidden">)html"
        u8R"html(<div style="height:100px;clip-path:inset(4px 6px round 14px);background:#36c">)html"
        u8R"html(</div></div><div class="k" style="left:108px;top:8px;height:60px;overflow:hidden">)html"
        u8R"html(<div style="margin-top:-40px;height:100px;clip-path:inset(4px 6px round 14px);)html"
        u8R"html(background:#36c"></div></div>)html"},
       {u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}.c{width:290px;columns:3;column-gap:10px;height:60px;)html"
        u8R"html(column-fill:auto}</style><div class="c"><div style="height:20px;background:#3a6">)html"
        u8R"html(</div><div style="height:100px;mask-image:linear-gradient(#000,transparent);)html"
        u8R"html(background:#36c"></div><div style="height:20px;background:#3a6"></div></div>)html",
        u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}.k{position:absolute;width:90px}</style>)html"
        u8R"html(<div class="k" style="left:8px;top:8px;height:20px;background:#3a6"></div>)html"
        u8R"html(<div class="k" style="left:208px;top:8px;height:20px;background:#3a6"></div>)html"
        u8R"html(<div class="k" style="left:8px;top:28px;height:40px;overflow:hidden">)html"
        u8R"html(<div style="height:100px;mask-image:linear-gradient(#000,transparent);)html"
        u8R"html(background:#36c"></div></div><div class="k" style="left:108px;top:8px;height:60px;)html"
        u8R"html(overflow:hidden"><div style="margin-top:-40px;height:100px;)html"
        u8R"html(mask-image:linear-gradient(#000,transparent);background:#36c"></div></div>)html"},
       {u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}.c{width:290px;columns:3;column-gap:10px;height:60px;)html"
        u8R"html(column-fill:auto}</style><div class="c"><div style="height:20px;background:#3a6">)html"
        u8R"html(</div><div style="height:100px;border:6px solid #238;background:#fd6;)html"
        u8R"html(box-sizing:border-box;border-radius:14px;clip-path:inset(4px round 9px)"></div>)html"
        u8R"html(<div style="height:20px;background:#3a6"></div></div>)html",
        u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}.k{position:absolute;width:90px}</style>)html"
        u8R"html(<div class="k" style="left:8px;top:8px;height:20px;background:#3a6"></div>)html"
        u8R"html(<div class="k" style="left:208px;top:8px;height:20px;background:#3a6"></div>)html"
        u8R"html(<div class="k" style="left:8px;top:28px;height:40px;overflow:hidden">)html"
        u8R"html(<div style="height:100px;border:6px solid #238;background:#fd6;)html"
        u8R"html(box-sizing:border-box;border-radius:14px;clip-path:inset(4px round 9px)"></div>)html"
        u8R"html(</div><div class="k" style="left:108px;top:8px;height:60px;overflow:hidden">)html"
        u8R"html(<div style="margin-top:-40px;height:100px;border:6px solid #238;background:#fd6;)html"
        u8R"html(box-sizing:border-box;border-radius:14px;clip-path:inset(4px round 9px)"></div>)html"
        u8R"html(</div>)html"}});
    // Each fragment's own: outlines, offsets, transforms and filters; a box with no height has them in each
    // column that its content is in.
    CheckScenesPaintLike(
      "broken-box-effects",
      {{u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}.c{width:290px;columns:3;column-gap:10px;height:60px;)html"
        u8R"html(column-fill:auto}</style><div class="c"><div style="height:20px;background:#3a6">)html"
        u8R"html(</div><div style="height:100px;outline:3px solid #a40;background:#dde4ff;)html"
        u8R"html(outline-offset:-4px"></div><div style="height:20px;background:#3a6"></div></div>)html",
        u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}.k{position:absolute;width:90px}</style>)html"
        u8R"html(<div class="k" style="left:8px;top:8px;height:20px;background:#3a6"></div>)html"
        u8R"html(<div class="k" style="left:208px;top:8px;height:20px;background:#3a6"></div>)html"
        u8R"html(<div class="k" style="left:8px;top:28px;height:40px;outline:3px solid #a40;)html"
        u8R"html(background:#dde4ff;outline-offset:-4px"></div><div class="k" style="left:108px;)html"
        u8R"html(top:8px;height:60px;outline:3px solid #a40;background:#dde4ff;outline-offset:-4px">)html"
        u8R"html(</div>)html"},
       {u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}.c{width:290px;columns:3;column-gap:10px;height:60px;)html"
        u8R"html(column-fill:auto}</style><div class="c"><div style="height:20px;background:#3a6">)html"
        u8R"html(</div><div style="height:100px;position:relative;left:5px;top:7px;background:#d26;)html"
        u8R"html(opacity:.7"></div><div style="height:20px;background:#3a6"></div></div>)html",
        u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}.k{position:absolute;width:90px}</style>)html"
        u8R"html(<div class="k" style="left:8px;top:8px;height:20px;background:#3a6"></div>)html"
        u8R"html(<div class="k" style="left:208px;top:8px;height:20px;background:#3a6"></div>)html"
        u8R"html(<div class="k" style="left:13px;top:35px;height:40px;background:#d26;opacity:.7">)html"
        u8R"html(</div><div class="k" style="left:113px;top:15px;height:60px;background:#d26;)html"
        u8R"html(opacity:.7"></div>)html"},
       {u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}.c{width:290px;columns:3;column-gap:10px;height:60px;)html"
        u8R"html(column-fill:auto}</style><div class="c"><div style="height:20px;background:#3a6">)html"
        u8R"html(</div><div style="height:100px;transform:rotate(8deg);background:#36c"></div>)html"
        u8R"html(<div style="height:20px;background:#3a6"></div></div>)html",
        u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}.k{position:absolute;width:90px}</style>)html"
        u8R"html(<div class="k" style="left:8px;top:8px;height:20px;background:#3a6"></div>)html"
        u8R"html(<div class="k" style="left:208px;top:8px;height:20px;background:#3a6"></div>)html"
        u8R"html(<div class="k" style="left:8px;top:28px;height:40px;transform:rotate(8deg);)html"
        u8R"html(background:#36c"></div><div class="k" style="left:108px;top:8px;height:60px;)html"
        u8R"html(transform:rotate(8deg);background:#36c"></div>)html"},
       {u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}.c{width:290px;columns:3;column-gap:10px;height:60px;)html"
        u8R"html(column-fill:auto}</style><div class="c"><div style="height:20px;background:#3a6">)html"
        u8R"html(</div><div style="height:100px;transform:scale(.8);transform-origin:0 100%;)html"
        u8R"html(background:#36c"></div><div style="height:20px;background:#3a6"></div></div>)html",
        u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}.k{position:absolute;width:90px}</style>)html"
        u8R"html(<div class="k" style="left:8px;top:8px;height:20px;background:#3a6"></div>)html"
        u8R"html(<div class="k" style="left:208px;top:8px;height:20px;background:#3a6"></div>)html"
        u8R"html(<div class="k" style="left:8px;top:28px;height:40px;transform:scale(.8);)html"
        u8R"html(transform-origin:0 100%;background:#36c"></div>)html"
        u8R"html(<div class="k" style="left:108px;top:8px;height:60px;transform:scale(.8);)html"
        u8R"html(transform-origin:0 100%;background:#36c"></div>)html"},
       {u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}.c{width:290px;columns:3;column-gap:10px;height:60px;)html"
        u8R"html(column-fill:auto}</style><div class="c"><div style="height:20px;background:#3a6">)html"
        u8R"html(</div><div style="height:100px;filter:blur(2px);background:#36c"></div>)html"
        u8R"html(<div style="height:20px;background:#3a6"></div></div>)html",
        u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}.k{position:absolute;width:90px}</style>)html"
        u8R"html(<div class="k" style="left:8px;top:8px;height:20px;background:#3a6"></div>)html"
        u8R"html(<div class="k" style="left:208px;top:8px;height:20px;background:#3a6"></div>)html"
        u8R"html(<div class="k" style="left:8px;top:28px;height:40px;filter:blur(2px);)html"
        u8R"html(background:#36c"></div><div class="k" style="left:108px;top:8px;height:60px;)html"
        u8R"html(filter:blur(2px);background:#36c"></div>)html"},
       {u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}.c{width:290px;columns:3;column-gap:10px;height:60px;)html"
        u8R"html(column-fill:auto}</style><div class="c"><div style="height:20px;background:#3a6">)html"
        u8R"html(</div><div style="height:0;outline:2px solid #a40;position:relative">)html"
        u8R"html(<p style="height:70px;background:#fd6">over</p></div>)html"
        u8R"html(<div style="height:20px;background:#3a6"></div></div>)html",
        u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}.k{position:absolute;width:90px}</style>)html"
        u8R"html(<div class="k" style="left:8px;top:8px;height:20px;background:#3a6"></div>)html"
        u8R"html(<div class="k" style="left:8px;top:28px;height:20px;background:#3a6"></div>)html"
        u8R"html(<div class="k" style="left:8px;top:28px;height:0px;outline:2px solid #a40">)html"
        u8R"html(<p style="height:40px;background:#fd6">over</p></div>)html"
        u8R"html(<div class="k" style="left:108px;top:8px;height:0px;outline:2px solid #a40">)html"
        u8R"html(<p style="height:30px;background:#fd6"></p></div>)html"}});
    // All of a box's fragments are under those of a box after it.
    CheckScenesPaintLike(
      "broken-layer-order",
      {{u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}.c{width:290px;columns:3;column-gap:10px;height:60px;)html"
        u8R"html(column-fill:auto}</style><div class="c"><div style="height:0">)html"
        u8R"html(<div style="position:relative;height:100px;background:#36c"></div></div>)html"
        u8R"html(<div style="position:relative;left:80px;top:5px;height:30px;background:#c35"></div>)html"
        u8R"html(</div>)html",
        u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}.k{position:absolute;width:90px}</style>)html"
        u8R"html(<div class="k" style="left:8px;top:8px;height:60px;background:#36c"></div>)html"
        u8R"html(<div class="k" style="left:108px;top:8px;height:40px;background:#36c"></div>)html"
        u8R"html(<div class="k" style="left:88px;top:13px;height:30px;background:#c35"></div>)html"},
       {u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}.c{width:290px;columns:3;column-gap:10px;height:60px;)html"
        u8R"html(column-fill:auto}</style><div class="c"><div style="height:0">ab <span )html"
        u8R"html(style="position:relative">cd<b style="display:block;height:100px;background:#36c">)html"
        u8R"html(</b></span></div><div style="position:relative;left:80px;top:15px;height:30px;)html"
        u8R"html(background:#c35"></div></div>)html",
        u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}.k{position:absolute;width:90px}</style>)html"
        u8R"html(<div class="k" style="left:8px;top:8px;height:60px">ab cd</div>)html"
        u8R"html(<div class="k" style="left:8px;top:28px;height:40px;background:#36c"></div>)html"
        u8R"html(<div class="k" style="left:108px;top:8px;height:60px;background:#36c"></div>)html"
        u8R"html(<div class="k" style="left:88px;top:23px;height:30px;background:#c35"></div>)html"}});
  }

  TEST_CASE("FragmentPainting: lines that columns break apart",
            "[FragmentPainting][css-break-3:break-decoration]")
  {
    // An inline box is sliced along its lines from column to column, and outlined in each; one that's
    // positioned is painted in all of them.
    CheckScenesPaintLike(
      "broken-lines",
      {{u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}.c{width:290px;columns:3;column-gap:10px;height:60px;)html"
        u8R"html(column-fill:auto}</style><div class="c"><p>Some text with <span style="border:2px )html"
        u8R"html(solid #a40;background:linear-gradient(135deg,#c35,#fd6 50%,#238);padding:0 3px;)html"
        u8R"html(color:#fff">an inline box that goes over several lines and columns of it</span> and )html"
        u8R"html(more.</p></div>)html",
        u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}.k{position:absolute;width:90px}</style>)html"
        u8R"html(<div class="k" style="left:8px;top:8px;height:60px;overflow:hidden">)html"
        u8R"html(<p>Some text with <span style="border:2px solid #a40;)html"
        u8R"html(background:linear-gradient(135deg,#c35,#fd6 50%,#238);padding:0 3px;)html"
        u8R"html(color:#fff">an inline box that goes over several lines and columns of it</span> and )html"
        u8R"html(more.</p></div><div class="k" style="left:108px;top:8px;height:60px;)html"
        u8R"html(overflow:hidden"><p style="margin-top:-60px">Some text with <span style="border:2px )html"
        u8R"html(solid #a40;background:linear-gradient(135deg,#c35,#fd6 50%,#238);padding:0 3px;)html"
        u8R"html(color:#fff">an inline box that goes over several lines and columns of it</span> and )html"
        u8R"html(more.</p></div>)html"},
       {u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}.c{width:290px;columns:3;column-gap:10px;height:60px;)html"
        u8R"html(column-fill:auto}</style><div class="c">Some text with <span style="border:2px )html"
        u8R"html(solid #a40;background:linear-gradient(135deg,#c35,#fd6 50%,#238);padding:0 3px;)html"
        u8R"html(color:#fff">an inline box that goes over several lines and columns of it</span> and )html"
        u8R"html(more.</div>)html",
        u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}.k{position:absolute;width:90px}</style>)html"
        u8R"html(<div class="k" style="left:8px;top:8px;height:60px;overflow:hidden">)html"
        u8R"html(<p>Some text with <span style="border:2px solid #a40;)html"
        u8R"html(background:linear-gradient(135deg,#c35,#fd6 50%,#238);padding:0 3px;)html"
        u8R"html(color:#fff">an inline box that goes over several lines and columns of it</span> and )html"
        u8R"html(more.</p></div><div class="k" style="left:108px;top:8px;height:60px;)html"
        u8R"html(overflow:hidden"><p style="margin-top:-60px">Some text with <span style="border:2px )html"
        u8R"html(solid #a40;background:linear-gradient(135deg,#c35,#fd6 50%,#238);padding:0 3px;)html"
        u8R"html(color:#fff">an inline box that goes over several lines and columns of it</span> and )html"
        u8R"html(more.</p></div>)html"},
       {u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}.c{width:290px;columns:3;column-gap:10px;height:60px;)html"
        u8R"html(column-fill:auto}</style><div class="c"><p>ab <span style="outline:2px solid )html"
        u8R"html(#a40">cd ef<br>gh ij<br>kl mn<br>op qr</span> st</p></div>)html",
        u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}.k{position:absolute;width:90px}</style>)html"
        u8R"html(<div class="k" style="left:8px;top:8px;height:60px">)html"
        u8R"html(<p>ab <span style="outline:2px solid #a40">cd ef<br>gh ij<br>kl mn</span></p></div>)html"
        u8R"html(<div class="k" style="left:108px;top:8px;height:60px"><p>)html"
        u8R"html(<span style="outline:2px solid #a40">op qr</span> st</p></div>)html"},
       {u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}.c{width:290px;columns:3;column-gap:10px;height:60px;)html"
        u8R"html(column-fill:auto}</style><div class="c">ab <span style="outline:2px solid #a40">cd )html"
        u8R"html(ef<br>gh ij<br>kl mn<br>op qr</span> st</div>)html",
        u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}.k{position:absolute;width:90px}</style>)html"
        u8R"html(<div class="k" style="left:8px;top:8px;height:60px">)html"
        u8R"html(<p>ab <span style="outline:2px solid #a40">cd ef<br>gh ij<br>kl mn</span></p></div>)html"
        u8R"html(<div class="k" style="left:108px;top:8px;height:60px"><p>)html"
        u8R"html(<span style="outline:2px solid #a40">op qr</span> st</p></div>)html"},
       {u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}.c{width:290px;columns:3;column-gap:10px;height:60px;)html"
        u8R"html(column-fill:auto}</style><div class="c">ab cd<br>ef gh<br>ij kl<br>mn <span )html"
        u8R"html(style="position:relative;top:2px;background:#fc8">op qr<br>st uv</span> wx</div>)html",
        u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}.k{position:absolute;width:90px}</style>)html"
        u8R"html(<div class="k" style="left:8px;top:8px;height:60px">ab cd<br>ef gh<br>ij kl</div>)html"
        u8R"html(<div class="k" style="left:108px;top:8px;height:60px">mn <span )html"
        u8R"html(style="position:relative;top:2px;background:#fc8">op qr<br>st uv</span> wx</div>)html"},
       {u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}.c{width:290px;columns:3;column-gap:10px;height:60px;)html"
        u8R"html(column-fill:auto}</style><div class="c"><p>ab cd<br>ef gh<br>ij kl<br>mn <span )html"
        u8R"html(style="position:relative;top:2px;background:#fc8">op qr<br>st uv</span> wx</p></div>)html",
        u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}.k{position:absolute;width:90px}</style>)html"
        u8R"html(<div class="k" style="left:8px;top:8px;height:60px">ab cd<br>ef gh<br>ij kl</div>)html"
        u8R"html(<div class="k" style="left:108px;top:8px;height:60px">mn <span )html"
        u8R"html(style="position:relative;top:2px;background:#fc8">op qr<br>st uv</span> wx</div>)html"}});
    // Only the first line takes the first line's style.
    CheckScenesPaintLike(
      "broken-first-line",
      {{u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}.c{width:290px;columns:3;column-gap:10px;height:60px;)html"
        u8R"html(column-fill:auto}.f::first-line{background:#fd6;color:#a40}</style><div class="c">)html"
        u8R"html(<p class="f" style="padding-top:50px">ab cd<br>ef gh<br>ij kl<br>mn</p></div>)html",
        u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}.k{position:absolute;width:90px}.f::first-line{background:#fd6;)html"
        u8R"html(color:#a40}</style><div class="k" style="left:108px;top:8px;height:60px">)html"
        u8R"html(<p class="f">ab cd<br>ef gh<br>ij kl</p></div><div class="k" style="left:208px;)html"
        u8R"html(top:8px;height:60px"><p>mn</p></div>)html"}});
    // What can't break is whole in the column it starts in.
    CheckScenesPaintLike(
      "tall-image",
      {{u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}.c{width:290px;columns:3;column-gap:10px;height:60px;)html"
        u8R"html(column-fill:auto}</style><div class="c"><img style="display:block;)html"
        u8R"html(border:5px solid #238;background:#fd6;width:40px;height:80px"><p>after</p></div>)html",
        u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}.k{position:absolute;width:90px}</style>)html"
        u8R"html(<div class="k" style="left:8px;top:8px;height:60px">)html"
        u8R"html(<img style="display:block;border:5px solid #238;background:#fd6;width:40px;)html"
        u8R"html(height:80px"></div><div class="k" style="left:108px;top:8px;height:60px">)html"
        u8R"html(<p>after</p></div>)html"}});
  }

  TEST_CASE("FragmentPainting: tables, flex containers and grids that columns break",
            "[FragmentPainting][css-break-3:break-decoration]")
  {
    // Each part has its own share of their items' and rows' backgrounds, and of a table's columns'.
    CheckScenesPaintLike(
      "broken-items",
      {{u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}table{border-spacing:0;table-layout:fixed;width:90px}td{padding:0}.c{width:290px;)html"
        u8R"html(columns:3;column-gap:10px;height:60px;column-fill:auto}</style><div class="c">)html"
        u8R"html(<table style=""><col><col style="background:#fd6"><tr style="background:#8cf">)html"
        u8R"html(<td>one<td>two<tr><td style="background:#c35">a<br>b<td>c<br>d<tr )html"
        u8R"html(style="background:#6a4"><td>three<td>four</table></div>)html",
        u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}table{border-spacing:0;table-layout:fixed;width:90px}td{padding:0}.k{position:absol)html"
        u8R"html(ute;top:8px;width:90px;height:60px;overflow:hidden}</style>)html"
        u8R"html(<div class="k" style="left:8px"><table style=""><col><col style="background:#fd6">)html"
        u8R"html(<tr style="background:#8cf"><td>one<td>two<tr><td )html"
        u8R"html(style="background:#c35">a<br>b<td>c<br>d</table></div>)html"
        u8R"html(<div class="k" style="left:108px"><table style=""><col>)html"
        u8R"html(<col style="background:#fd6"><tr style="background:#6a4"><td>three<td>four</table>)html"
        u8R"html(</div>)html"},
       {u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}table{border-spacing:0;table-layout:fixed;width:90px}td{padding:0}.c{width:290px;)html"
        u8R"html(columns:3;column-gap:10px;height:60px;column-fill:auto}</style><div class="c">)html"
        u8R"html(<table style=""><col><col style="background:#fd6"><tr style="background:#8cf">)html"
        u8R"html(<td>a<br>b<br>c<br>d<td style="background:#c35">x<br>y<br>z</table></div>)html",
        u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}table{border-spacing:0;table-layout:fixed;width:90px}td{padding:0}.k{position:absol)html"
        u8R"html(ute;top:8px;width:90px;height:60px;overflow:hidden}</style>)html"
        u8R"html(<div class="k" style="left:8px"><table style=""><col><col style="background:#fd6">)html"
        u8R"html(<tr style="background:#8cf"><td>a<br>b<br>c<td )html"
        u8R"html(style="background:#c35">x<br>y<br>z</table></div><div class="k" style="left:108px">)html"
        u8R"html(<table style=""><col><col style="background:#fd6"><tr style="background:#8cf">)html"
        u8R"html(<td>d<td style="background:#c35"></table></div>)html"},
       {u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}table{border-spacing:0;table-layout:fixed;width:90px}td{padding:0}.c{width:290px;)html"
        u8R"html(columns:3;column-gap:10px;height:60px;column-fill:auto}</style><div class="c">)html"
        u8R"html(<div style="display:flex;background:#fd6"><div style="background:#8cf;)html"
        u8R"html(width:40px">a<br>b<br>c<br>d</div><div style="background:#c35;)html"
        u8R"html(width:20px">x<br>y</div></div></div>)html",
        u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}table{border-spacing:0;table-layout:fixed;width:90px}td{padding:0}.k{position:absol)html"
        u8R"html(ute;top:8px;width:90px;height:60px;overflow:hidden}</style>)html"
        u8R"html(<div class="k" style="left:8px"><div style="display:flex;background:#fd6">)html"
        u8R"html(<div style="background:#8cf;width:40px">a<br>b<br>c</div>)html"
        u8R"html(<div style="background:#c35;width:20px">x<br>y</div></div></div>)html"
        u8R"html(<div class="k" style="left:108px"><div style="display:flex;background:#fd6">)html"
        u8R"html(<div style="background:#8cf;width:40px">d</div>)html"
        u8R"html(<div style="background:#c35;width:20px"></div></div></div>)html"},
       {u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}table{border-spacing:0;table-layout:fixed;width:90px}td{padding:0}.c{width:290px;)html"
        u8R"html(columns:3;column-gap:10px;height:60px;column-fill:auto}</style><div class="c">)html"
        u8R"html(<div style="display:grid;grid-template-columns:40px 20px;background:#fd6">)html"
        u8R"html(<div style="background:#8cf">a<br>b</div><div style="background:#c35">x</div>)html"
        u8R"html(<div style="background:#6a4">c<br>d</div><div style="background:#a4c">y</div></div>)html"
        u8R"html(</div>)html",
        u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}table{border-spacing:0;table-layout:fixed;width:90px}td{padding:0}.k{position:absol)html"
        u8R"html(ute;top:8px;width:90px;height:60px;overflow:hidden}</style>)html"
        u8R"html(<div class="k" style="left:8px"><div style="display:grid;)html"
        u8R"html(grid-template-columns:40px 20px;background:#fd6">)html"
        u8R"html(<div style="background:#8cf">a<br>b</div><div style="background:#c35">x</div>)html"
        u8R"html(<div style="background:#6a4">c</div><div style="background:#a4c">y</div></div>)html"
        u8R"html(</div><div class="k" style="left:108px"><div style="display:grid;)html"
        u8R"html(grid-template-columns:40px 20px;background:#fd6">)html"
        u8R"html(<div style="background:#6a4">d</div><div style="background:#a4c"></div></div></div>)html"}});
  }

  TEST_CASE("FragmentPainting: columns that the columns around them break",
            "[FragmentPainting][css-multicol-1:pagination-and-overflow-outside-multicol]")
  {
    // Each row of them has its own rules.
    CheckScenesPaintLike(
      "nested-columns",
      {{u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;widows:1}p{margin:0}.c{width:290px;)html"
        u8R"html(columns:3;column-gap:10px;height:60px;column-fill:auto}</style><div class=c><p style='back)html"
        u8R"html(ground:#fd6'>one</p><div style='columns:2;column-gap:10px;column-rule:2px solid #c35;backg)html"
        u8R"html(round:#8cf'><p style='background:#6a4'>a<br>b<br>c<br>d<br>e<br>f</p></div></div>)html",
        u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;widows:1}p{margin:0}div{position:ab)html"
        u8R"html(solute}</style><div style='left:8px;top:8px;width:90px;height:20px;background:#fd6'>one</d)html"
        u8R"html(iv><div style='left:8px;top:28px;width:90px;height:40px;background:#8cf'></div><div style=)html"
        u8R"html('left:52px;top:28px;width:2px;height:40px;background:#c35'></div><div style='left:8px;top:)html"
        u8R"html(28px;width:40px;height:40px;background:#6a4'>a<br>b</div><div style='left:58px;top:28px;wi)html"
        u8R"html(dth:40px;height:40px;background:#6a4'>c<br>d</div><div style='left:108px;top:8px;width:90p)html"
        u8R"html(x;height:20px;background:#8cf'></div><div style='left:152px;top:8px;width:2px;height:20px;)html"
        u8R"html(background:#c35'></div><div style='left:108px;top:8px;width:40px;height:20px;background:#6)html"
        u8R"html(a4'>e</div><div style='left:158px;top:8px;width:40px;height:20px;background:#6a4'>f</div>)html"}});
  }

  TEST_CASE("FragmentPainting: the rules between columns that end above their container's bottom",
            "[FragmentPainting][css-multicol-1:column-rule]")
  {
    // They reach down to it, but not next to columns with only what's clipped.
    CheckScenesPaintLike(
      "column-rules",
      {{u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;widows:1}p{margin:0}.c{width:190px;)html"
        u8R"html(columns:2;column-gap:10px;column-rule:2px solid #c35;height:60px}</style><div class=c><p>a)html"
        u8R"html(<br>b</p></div>)html",
        u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;widows:1}p{margin:0}.k{position:abs)html"
        u8R"html(olute}</style><div class=k style='left:8px;top:8px;width:90px;height:20px;background:none')html"
        u8R"html(>a</div><div class=k style='left:108px;top:8px;width:90px;height:20px;background:none'>b</)html"
        u8R"html(div><div class=k style='left:102px;top:8px;width:2px;height:60px;background:#c35'></div>)html"},
       {u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;widows:1}p{margin:0}.c{width:190px;)html"
        u8R"html(columns:2;column-gap:10px;column-rule:2px solid #c35;height:90px}</style><div class=c><p>a)html"
        u8R"html(<br>b</p><p style='column-span:all'>s</p><p>c<br>d</p></div>)html",
        u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;widows:1}p{margin:0}.k{position:abs)html"
        u8R"html(olute}</style><div class=k style='left:8px;top:8px;width:90px;height:20px;background:none')html"
        u8R"html(>a</div><div class=k style='left:108px;top:8px;width:90px;height:20px;background:none'>b</)html"
        u8R"html(div><div class=k style='left:8px;top:28px;width:90px;height:20px;background:none'>s</div><)html"
        u8R"html(div class=k style='left:8px;top:48px;width:90px;height:20px;background:none'>c</div><div c)html"
        u8R"html(lass=k style='left:108px;top:48px;width:90px;height:20px;background:none'>d</div><div clas)html"
        u8R"html(s=k style='left:102px;top:8px;width:2px;height:20px;background:#c35'></div><div class=k st)html"
        u8R"html(yle='left:102px;top:48px;width:2px;height:50px;background:#c35'></div>)html"},
       {u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;widows:1}p{margin:0}.c{width:190px;)html"
        u8R"html(columns:2;column-gap:10px;column-rule:2px solid #c35;height:40px;column-fill:auto}</style>)html"
        u8R"html(<div class=c><div style='overflow:clip'><div style='height:40px'><div style='height:300px;)html"
        u8R"html(background:#6a4'></div></div></div></div>)html",
        u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;widows:1}p{margin:0}.k{position:abs)html"
        u8R"html(olute}</style><div class=k style='left:8px;top:8px;width:90px;height:40px;background:#6a4')html"
        u8R"html(></div>)html"}});
  }

  TEST_CASE("FragmentPainting: rules next to columns with only absolutely positioned boxes",
            "[FragmentPainting][css-multicol-1:column-rule]")
  {
    CheckScenesPaintLike(
      "column-rules-positioned",
      {{u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;widows:1}p{margin:0}.c{width:190px;)html"
        u8R"html(columns:2;column-gap:10px;column-rule:2px solid #c35;height:40px;column-fill:auto}</style>)html"
        u8R"html(<div class=c><div style='position:relative'><p>a</p><div style='position:absolute;top:0;wi)html"
        u8R"html(dth:20px;height:80px;background:#6a4'></div></div></div>)html",
        u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;widows:1}p{margin:0}.k{position:abs)html"
        u8R"html(olute}</style><div class=k style='left:102px;top:8px;width:2px;height:40px;background:#c35)html"
        u8R"html('></div><div class=k style='left:8px;top:8px;width:20px;height:40px;background:#6a4'></div)html"
        u8R"html(><div class=k style='left:108px;top:8px;width:20px;height:40px;background:#6a4'></div>)html"}});
  }

  TEST_CASE("FragmentPainting: cloned decorations in columns",
            "[FragmentPainting][css-break-3:break-decoration]")
  {
    // Each fragment is painted like a box of its own.
    CheckScenesPaintLike(
      "column-clones",
      {{u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;widows:1}p{margin:0}.c{width:190px;)html"
        u8R"html(columns:2;column-gap:10px;height:60px;column-fill:auto}</style><div class=c><div style='bo)html"
        u8R"html(x-decoration-break:clone;border:5px solid #c35;border-radius:12px;background:#8cf;padding:)html"
        u8R"html(5px 0'><p>a<br>b<br>c<br>d</p></div></div>)html",
        u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;widows:1}p{margin:0}.k{position:abs)html"
        u8R"html(olute;box-sizing:border-box;width:90px;height:60px;top:8px}</style><div class=k style='lef)html"
        u8R"html(t:8px;border:5px solid #c35;border-radius:12px;background:#8cf;padding:5px 0'><p>a<br>b</p)html"
        u8R"html(></div><div class=k style='left:108px;border:5px solid #c35;border-radius:12px;background:)html"
        u8R"html(#8cf;padding:5px 0'><p>c<br>d</p></div>)html"},
       {u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;widows:1}p{margin:0}.c{width:190px;)html"
        u8R"html(columns:2;column-gap:10px;height:60px;column-fill:auto}</style><div class=c><div style='bo)html"
        u8R"html(x-decoration-break:clone;border:10px solid #c35;background:linear-gradient(#8cf,#fd6);box-)html"
        u8R"html(shadow:inset 0 0 0 4px #284'><p>a<br>b<br>c<br>d</p></div></div>)html",
        u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;widows:1}p{margin:0}.k{position:abs)html"
        u8R"html(olute;box-sizing:border-box;width:90px;height:60px;top:8px}</style><div class=k style='lef)html"
        u8R"html(t:8px;border:10px solid #c35;background:linear-gradient(#8cf,#fd6);box-shadow:inset 0 0 0 )html"
        u8R"html(4px #284'><p>a<br>b</p></div><div class=k style='left:108px;border:10px solid #c35;backgro)html"
        u8R"html(und:linear-gradient(#8cf,#fd6);box-shadow:inset 0 0 0 4px #284'><p>c<br>d</p></div>)html"},
       {u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;widows:1}p{margin:0}.c{width:190px;)html"
        u8R"html(columns:2;column-gap:10px;height:60px;column-fill:auto}</style><div class=c><div style='bo)html"
        u8R"html(x-decoration-break:clone;border:10px solid;border-image:linear-gradient(#c35,#36c) 10;outl)html"
        u8R"html(ine:2px solid #284;outline-offset:-4px'><p>a<br>b<br>c<br>d</p></div></div>)html",
        u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;widows:1}p{margin:0}.k{position:abs)html"
        u8R"html(olute;box-sizing:border-box;width:90px;height:60px;top:8px}</style><div class=k style='lef)html"
        u8R"html(t:8px;border:10px solid;border-image:linear-gradient(#c35,#36c) 10;outline:2px solid #284;)html"
        u8R"html(outline-offset:-4px'><p>a<br>b</p></div><div class=k style='left:108px;border:10px solid;b)html"
        u8R"html(order-image:linear-gradient(#c35,#36c) 10;outline:2px solid #284;outline-offset:-4px'><p>c)html"
        u8R"html(<br>d</p></div>)html"}});
  }

  TEST_CASE("FragmentPainting: cloned decorations around legends, captions and content boxes in columns",
            "[FragmentPainting][css-break-3:break-decoration]")
  {
    CheckScenesPaintLike(
      "column-clones-around",
      {{u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;widows:1}p,fieldset{margin:0}fields)html"
        u8R"html(et,legend,td{padding:0}td{vertical-align:top}table{border-spacing:0}.c{width:190px;columns)html"
        u8R"html(:2;column-gap:10px;height:60px;column-fill:auto}.k{position:absolute;box-sizing:border-box)html"
        u8R"html(;width:90px;height:60px;top:8px;left:8px}.l{left:108px}.b{box-decoration-break:clone}</sty)html"
        u8R"html(le><div class=c><fieldset class=b style='border:5px solid #c35;background:#8cf'><legend>L<)html"
        u8R"html(/legend>a<br>b<br>c</fieldset></div>)html",
        u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;widows:1}p,fieldset{margin:0}fields)html"
        u8R"html(et,legend,td{padding:0}td{vertical-align:top}table{border-spacing:0}.c{width:190px;columns)html"
        u8R"html(:2;column-gap:10px;height:60px;column-fill:auto}.k{position:absolute;box-sizing:border-box)html"
        u8R"html(;width:90px;height:60px;top:8px;left:8px}.l{left:108px}.b{box-decoration-break:clone}</sty)html"
        u8R"html(le><fieldset class=k style='border:5px solid #c35;background:#8cf'><legend>L</legend>a</fi)html"
        u8R"html(eldset><div class='k l' style='border:5px solid #c35;background:#8cf;height:auto'>b<br>c</div>)html"},
       {u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;widows:1}p,fieldset{margin:0}fields)html"
        u8R"html(et,legend,td{padding:0}td{vertical-align:top}table{border-spacing:0}.c{width:190px;columns)html"
        u8R"html(:2;column-gap:10px;height:60px;column-fill:auto}.k{position:absolute;box-sizing:border-box)html"
        u8R"html(;width:90px;height:60px;top:8px;left:8px}.l{left:108px}.b{box-decoration-break:clone}</sty)html"
        u8R"html(le><div class=c><table class=b style='border:5px solid #c35;background:#8cf;width:90px'><c)html"
        u8R"html(aption style='caption-side:bottom'>T<tr><td>a<br>b<br>c</table></div>)html",
        u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;widows:1}p,fieldset{margin:0}fields)html"
        u8R"html(et,legend,td{padding:0}td{vertical-align:top}table{border-spacing:0}.c{width:190px;columns)html"
        u8R"html(:2;column-gap:10px;height:60px;column-fill:auto}.k{position:absolute;box-sizing:border-box)html"
        u8R"html(;width:90px;height:60px;top:8px;left:8px}.l{left:108px}.b{box-decoration-break:clone}</sty)html"
        u8R"html(le><table class=k style='border:5px solid #c35;background:#8cf;width:90px'><tr><td>a<br>b<)html"
        u8R"html(/table><table class='k l' style='border:5px solid #c35;background:#8cf;width:90px;height:a)html"
        u8R"html(uto'><caption style='caption-side:bottom'>T<tr><td>c</table>)html"},
       {u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;widows:1}p,fieldset{margin:0}fields)html"
        u8R"html(et,legend,td{padding:0}td{vertical-align:top}table{border-spacing:0}.c{width:190px;columns)html"
        u8R"html(:2;column-gap:10px;height:60px;column-fill:auto}.k{position:absolute;box-sizing:border-box)html"
        u8R"html(;width:90px;height:60px;top:8px;left:8px}.l{left:108px}.b{box-decoration-break:clone}</sty)html"
        u8R"html(le><div class=c><div class=b style='border:5px solid #c35;padding:5px;background:#8cf cont)html"
        u8R"html(ent-box'>a<br>b<br>c</div></div>)html",
        u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;widows:1}p,fieldset{margin:0}fields)html"
        u8R"html(et,legend,td{padding:0}td{vertical-align:top}table{border-spacing:0}.c{width:190px;columns)html"
        u8R"html(:2;column-gap:10px;height:60px;column-fill:auto}.k{position:absolute;box-sizing:border-box)html"
        u8R"html(;width:90px;height:60px;top:8px;left:8px}.l{left:108px}.b{box-decoration-break:clone}</sty)html"
        u8R"html(le><div class=k style='border:5px solid #c35;padding:5px;background:#8cf content-box'>a<br)html"
        u8R"html(>b</div><div class='k l' style='border:5px solid #c35;padding:5px;background:#8cf content-)html"
        u8R"html(box;height:auto'>c</div>)html"},
       {u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;widows:1}p,fieldset{margin:0}fields)html"
        u8R"html(et,legend,td{padding:0}td{vertical-align:top}table{border-spacing:0}.c{width:190px;columns)html"
        u8R"html(:2;column-gap:10px;height:60px;column-fill:auto}.k{position:absolute;box-sizing:border-box)html"
        u8R"html(;width:90px;height:60px;top:8px;left:8px}.l{left:108px}.b{box-decoration-break:clone}</sty)html"
        u8R"html(le><div class=c><fieldset class=b style='border:8px solid #c35;background:#8cf'><legend st)html"
        u8R"html(yle='height:4px;width:20px'></legend>a<br>b<br>c</fieldset></div>)html",
        u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;widows:1}p,fieldset{margin:0}fields)html"
        u8R"html(et,legend,td{padding:0}td{vertical-align:top}table{border-spacing:0}.c{width:190px;columns)html"
        u8R"html(:2;column-gap:10px;height:60px;column-fill:auto}.k{position:absolute;box-sizing:border-box)html"
        u8R"html(;width:90px;height:60px;top:8px;left:8px}.l{left:108px}.b{box-decoration-break:clone}</sty)html"
        u8R"html(le><fieldset class=k style='border:8px solid #c35;background:#8cf'><legend style='height:4px;width:20px'></legend>a<br>b</fieldset><div class='k l' style='border:8px solid #c35;background:#8c)html"
        u8R"html(f;height:auto'>c</div>)html"}});
  }

  TEST_CASE("FragmentPainting: layers, clips and rules in columns",
            "[FragmentPainting][css-multicol-1:the-multi-column-model]")
  {
    // Layers that start in different columns are painted in tree order; what clips along one axis does in
    // columns past its end too; and rules reach as far as absolutely positioned boxes make columns go on.
    CheckScenesPaintLike(
      "column-layers",
      {{u8R"html(<style>.c{width:100px;height:100px;gap:0;column-fill:auto}.a{position:absolute}</style><di)html"
        u8R"html(v class=c style='columns:2;background:red'><div style='position:relative;height:200px'><di)html"
        u8R"html(v class=a style='width:50px;height:200px;background:red'></div><div class=a style='top:100)html"
        u8R"html(px;width:50px;height:100px;background:red'></div><div class=a style='width:50px;height:200)html"
        u8R"html(px;background:green'></div></div></div>)html",
        u8R"html(<style>.c{width:100px;height:100px;gap:0;column-fill:auto}.a{position:absolute}</style><di)html"
        u8R"html(v style='width:100px;height:100px;background:green'></div>)html"},
       {u8R"html(<style>.c{width:100px;height:100px;gap:0;column-fill:auto}.a{position:absolute}</style><di)html"
        u8R"html(v class=c style='columns:4;background:red'><div style='overflow-x:clip;height:200px'><div )html"
        u8R"html(style='width:100px;background:red'><div style='width:25px;height:400px;background:green'><)html"
        u8R"html(/div></div></div></div>)html",
        u8R"html(<style>.c{width:100px;height:100px;gap:0;column-fill:auto}.a{position:absolute}</style><di)html"
        u8R"html(v style='width:100px;height:100px;background:green'></div>)html"},
       {u8R"html(<style>.c{width:100px;height:100px;gap:0;column-fill:auto}.a{position:absolute}</style><di)html"
        u8R"html(v class=c style='columns:2;background:red'><div style='position:relative;height:100px'><di)html"
        u8R"html(v class=a style='width:25px;height:200px;background:red'></div><div style='height:100px'><)html"
        u8R"html(/div></div><div style='position:relative;margin-top:-100px;height:200px;background:green'>)html"
        u8R"html(</div></div>)html",
        u8R"html(<style>.c{width:100px;height:100px;gap:0;column-fill:auto}.a{position:absolute}</style><di)html"
        u8R"html(v style='width:100px;height:100px;background:green'></div>)html"},
       {u8R"html(<style>.c{width:100px;height:100px;gap:0;column-fill:auto}.a{position:absolute}</style><di)html"
        u8R"html(v class=c style='columns:2;column-gap:4px;column-rule:4px solid green;background:red'><div)html"
        u8R"html( style='columns:4;column-gap:4px;column-rule:4px solid green;column-fill:auto'><div style=)html"
        u8R"html('position:relative;height:450px'><div class=a style='width:9px;height:800px;background:gre)html"
        u8R"html(en'></div></div></div></div>)html",
        u8R"html(<style>.c{width:100px;height:100px;gap:0;column-fill:auto}.a{position:absolute}</style><di)html"
        u8R"html(v style='width:100px;height:100px;background:green'></div>)html"}});
  }
}
