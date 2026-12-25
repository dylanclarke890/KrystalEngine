#pragma once

#include "Krystal.Core/Strings/String.hpp"

namespace krys::web::painting::tests
{
  /// @brief A page that the box layout and the render tree are compared on.
  struct PlacementPage
  {
    utf8_stringview Name;
    utf8_stringview Body;
  };

  /// @brief Those that cover each kind of box. Elements with the class `scroll` are to be scrolled.
  constexpr inline PlacementPage PlacementPages[] = {
    PlacementPage {
      u8"blocks and inlines",
      u8R"html(<div style='margin:7px;border:3px solid;padding:5px;width:150px'>some <span>inline text that <b>wraps</b></span> here<br>more</div>)html"},
    PlacementPage {
      u8"relative and absolute",
      u8R"html(<div style='position:relative;border:4px solid;margin:10px;height:90px'><p>in flow</p><i style='position:absolute;right:5px;bottom:6px;width:20px;height:10px'></i><b style='position:relative;left:9px;top:3px'>moved</b></div>)html"},
    PlacementPage {
      u8"a scrolled box",
      u8R"html(<div class=scroll style='width:100px;height:60px;overflow:auto;border:2px solid'><div style='width:200px;height:50px'></div><span>text</span><u style='position:absolute;top:40px;left:30px;width:9px;height:9px'></u><div style='height:100px'></div></div>)html"},
    PlacementPage {
      u8"a scrolled containing block",
      u8R"html(<div class=scroll style='position:relative;width:100px;height:60px;overflow:auto;border:2px solid'><div style='width:200px;height:150px'></div><u style='position:absolute;top:40px;left:30px;width:9px;height:9px'></u></div>)html"},
    PlacementPage {
      u8"what a scrolled box does not contain",
      u8R"html(<div class=scroll style='width:100px;height:60px;overflow:auto'><div style='opacity:.5;height:150px'><u style='position:absolute;top:40px;left:30px;width:9px;height:9px'></u></div></div>)html"},
    PlacementPage {
      u8"fixed boxes in a scrolled page",
      u8R"html(<div style='height:900px'><u style='position:fixed;top:10px;left:12px;width:9px;height:9px'></u></div>)html"},
    PlacementPage {
      u8"sticky boxes",
      u8R"html(<div style='height:900px'><div style='height:30px'></div><div style='position:sticky;top:5px;height:20px'><b>stuck</b></div></div>)html"},
    PlacementPage {
      u8"transforms",
      u8R"html(<div style='width:80px;height:40px;transform:rotate(30deg) scale(1.5);margin:40px'><div style='margin:5px;width:10px;height:10px;transform:translate(7px,3px)'></div><span>text</span></div>)html"},
    PlacementPage {
      u8"a transformed scroller",
      u8R"html(<div style='transform:scale(2);transform-origin:0 0;width:90px'><div class=scroll style='height:40px;overflow:auto'><div style='height:20px'></div><p style='margin:0'>aa</p><div style='height:90px'></div></div></div>)html"},
    PlacementPage {
      u8"a motion path",
      u8R"html(<div style='width:150px;height:100px;position:relative'><div style='width:20px;height:10px;offset-path:path(&quot;M0 0L100 50&quot;);offset-distance:40%'></div></div>)html"},
    PlacementPage {
      u8"tables",
      u8R"html(<table style='border:3px solid;border-spacing:4px;margin:6px'><caption>title</caption><colgroup><col><col></colgroup><tbody><tr><td>one</td><td rowspan=2 style='padding:5px'>two</td></tr><tr><td><b>three</b></td></tr></tbody></table>)html"},
    PlacementPage {
      u8"collapsed tables",
      u8R"html(<table style='border-collapse:collapse;border:5px solid'><tr><td style='border:3px solid'>one</td><td>two</td></tr></table>)html"},
    PlacementPage {
      u8"flex and grid",
      u8R"html(<div style='display:flex;gap:5px;padding:4px'><b>a</b><b style='flex:1'>b</b></div><div style='display:grid;grid-template-columns:1fr 2fr;border:1px solid'><i>c</i><i>d</i></div>)html"},
    PlacementPage {
      u8"floats",
      u8R"html(<div style='width:100px'><div style='float:left;width:30px;height:30px;margin:2px'></div>text around it that wraps<div style='clear:left;height:5px'></div></div>)html"},
    PlacementPage {u8"columns", u8R"html(<div style='columns:2;column-gap:10px;width:210px;height:60px;column-fill:auto'><div style='height:20px'></div><div style='height:30px;margin:3px'></div><div style='height:20px;break-inside:avoid'><b>text</b></div></div>)html"},
    PlacementPage {
      u8"vertical text",
      u8R"html(<div style='writing-mode:vertical-rl;height:90px;border:2px solid;padding:3px'>some <span>vertical text</span><p>and more</p></div>)html"},
    PlacementPage {
      u8"right to left",
      u8R"html(<div dir=rtl class=scroll style='width:90px;height:40px;overflow:auto;border:1px solid'><div style='width:150px;height:60px'></div><span>text</span></div>)html"},
    PlacementPage {
      u8"form controls",
      u8R"html(<fieldset style='width:160px'><legend>legend</legend><input value=text><button>push</button><textarea rows=2 cols=8></textarea><select><option>one</select><input type=checkbox><progress></progress></fieldset>)html"},
    PlacementPage {
      u8"overflow in columns",
      u8R"html(<div style='columns:3;width:330px;height:60px'><div style='width:50px;height:60px'><div style='width:50px;height:150px'></div></div></div>)html"},
    PlacementPage {u8"lists and generated content",
                   u8R"html(<style>q::before { content: 'xx' }</style><ul><li>one<li><q>two</q></ul>)html"},
    PlacementPage {
      u8"zoom",
      u8R"html(<div style='zoom:1.5;width:60px;border:3px solid'><p style='margin:4px'>zoomed</p><div style='position:relative;left:3px;zoom:2;width:10px;height:10px'></div></div>)html"},
    PlacementPage {
      u8"images",
      u8R"html(<img width=30 height=20 style='border:2px solid;vertical-align:middle'><canvas width=20 height=10></canvas>)html"},
    PlacementPage {
      u8"SVG",
      u8R"html(<svg width=100 height=80 viewBox='0 0 50 40' style='border:2px solid'><g transform='translate(5 3)'><rect x=2 y=4 width=10 height=8 /><circle cx=20 cy=10 r=5 transform='rotate(20)' /></g><foreignObject x=10 y=20 width=30 height=15><div style='height:5px;margin:2px'></div></foreignObject></svg>)html"},
  };
}
