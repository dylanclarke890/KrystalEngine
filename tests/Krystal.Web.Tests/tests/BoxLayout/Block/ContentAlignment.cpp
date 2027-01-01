#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/BoxLayout/BlockLayoutTestUtils.hpp"

namespace krys::web::layout::tests
{
  TEST_CASE("BlockLayout: the baselines of items match the render tree",
            "[Layout][BlockLayout][css-align-3][html-buttons]")
  {
    constexpr auto style =
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }</style>)html";
    SECTION("last baselines of tables")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=a style="display: flex; align-items: last baseline"><div id=c><table i)html"
          u8R"html(d=b><tr><td>1<br>2</td></tr><tr><td style="">3</td><td>4<br>5</td></tr></table)html"
          u8R"html(></div><div id=z style="font-size: 40px; line-height: 90px">x</div></div>)html");
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=a style="display: flex; align-items: last baseline"><div id=c><table i)html"
          u8R"html(d=b><tr><td>1<br>2</td></tr><tr><td style="vertical-align: baseline">3</td><td)html"
          u8R"html(>4<br>5</td></tr></table></div><div id=z style="font-size: 40px; line-height: )html"
          u8R"html(90px">x</div></div>)html");
    }
    SECTION("last baselines of tables in grids")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=a style="display: grid; grid-auto-flow: column; align-items: last base)html"
          u8R"html(line"><div id=c><table id=b><tr><td>1<br>2</td></tr><tr><td style="">3</td><td)html"
          u8R"html(>4<br>5</td></tr></table></div><div id=z style="font-size: 40px; line-height: )html"
          u8R"html(90px">x</div></div>)html");
    }
    SECTION("last baselines of row groups")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=a style="display: flex; align-items: last baseline"><table id=b><tfoot)html"
          u8R"html(><tr><td>f</td></tr></tfoot><tr><td rowspan=2>1</td><td>a</td></tr><tr><td>b</)html"
          u8R"html(td></tr></table><div id=z style="font-size: 40px; line-height: 90px">x</div></)html"
          u8R"html(div>)html");
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=a style="display: flex; align-items: last baseline"><table id=c><tr><t)html"
          u8R"html(d rowspan=2 style="vertical-align: bottom; padding-bottom: 0">1</td><td>a</td>)html"
          u8R"html(</tr><tr><td style="padding-bottom: 9px">b</td></tr></table><div id=z style="f)html"
          u8R"html(ont-size: 40px; line-height: 90px">x</div></div>)html");
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=a style="display: flex; align-items: last baseline"><table id=d><tr><t)html"
          u8R"html(d>1</td></tr><tr><td></td></tr></table><div id=z style="font-size: 40px; line-)html"
          u8R"html(height: 90px">x</div></div>)html");
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=a style="display: flex; align-items: last baseline"><table id=e><tr><t)html"
          u8R"html(d>1</td></tr><tbody></tbody></table><div id=z style="font-size: 40px; line-hei)html"
          u8R"html(ght: 90px">x</div></div>)html");
    }
    SECTION("baselines with layout containment")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=a style="display: flex; align-items: baseline"><div id=b style="contai)html"
          u8R"html(n: layout">a<br>b</div><div id=z style="font-size: 40px; line-height: 90px">x<)html"
          u8R"html(/div></div>)html");
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=a style="display: flex; align-items: last baseline"><div id=c style="c)html"
          u8R"html(ontain: layout">a<br>b</div><div id=z style="font-size: 40px; line-height: 90p)html"
          u8R"html(x">x</div></div>)html");
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=a style="display: flex; align-items: last baseline"><div id=d><div sty)html"
          u8R"html(le="contain: layout">a<br>b</div></div><div id=z style="font-size: 40px; line-)html"
          u8R"html(height: 90px">x</div></div>)html");
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=a style="display: flex; align-items: baseline"><table id=e style="cont)html"
          u8R"html(ain: layout"><tr><td>1</td></tr></table><div id=z style="font-size: 40px; line)html"
          u8R"html(-height: 90px">x</div></div>)html");
    }
    SECTION("baselines at fractional positions")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=a style="display: flex; align-items: baseline"><div id=b><div style="m)html"
          u8R"html(argin-top: 5.7px">a<br>b</div></div><div id=z style="font-size: 40px; line-hei)html"
          u8R"html(ght: 90px">x</div></div>)html");
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=a style="display: flex; align-items: last baseline"><div id=c><div sty)html"
          u8R"html(le="padding-top: .1px"><div style="margin-top: 5.7px">a<br>b</div></div></div>)html"
          u8R"html(<div id=z style="font-size: 40px; line-height: 90px">x</div></div>)html");
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<table id=d><tr><td style="vertical-align: baseline"><div style="padding-top: )html"
          u8R"html(3.6px"><div>a</div></div></td><td style="vertical-align: baseline; font-size: )html"
          u8R"html(30px">b</td></tr></table>)html");
    }
    SECTION("last baselines of tall text fields")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=a style="display: flex; align-items: last baseline"><input id=b value=)html"
          u8R"html(x style="height: 60px"><input id=c type=search value=x style="height: 50px"><d)html"
          u8R"html(iv style="font-size: 40px; line-height: 90px">x</div></div>)html");
    }
    SECTION("last baselines of controls")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=a style="display: flex; align-items: last baseline"><textarea id=b row)html"
          u8R"html(s=3>a
b</textarea><input id=c value=x><button id=d>a<br>b</button><button id=e)html"
          u8R"html(><table><tr><td>1</td></tr></table></button><div id=z style="font-size: 40px; )html"
          u8R"html(line-height: 90px">x</div></div>)html");
    }
  }

  TEST_CASE("BlockLayout: inline-blocks that clip sit on their text's baseline",
            "[Layout][BlockLayout][css-align-3:baseline-export]")
  {
    // The render tree has them on their bottom edge, as if they were scroll containers (KNOWN-ISSUES.md).
    CheckBlockLayoutRects(
      u8R"html(body { margin: 8px; font: 16px/20px "Liberation Sans" } .u { float: left; width:)html"
      u8R"html( 30px; height: 40px } .a { overflow: clip; border: 1px solid } .b { overflow: cl)html"
      u8R"html(ip; width: 50px; float: left } .v { float: left; width: 30px; height: 40px } .s )html"
      u8R"html({ display: inline-block; overflow: clip } .w { float: left; width: 30px; height:)html"
      u8R"html( 40px })html",
      {u8R"html(<div rect="8 8 784 62"><u class=u rect="8 8 30 40"></u><div class=a rect="8 8 78)html"
       u8R"html(4 22">text</div><div class=b rect="38 30 50 40"><u class=v rect="38 30 30 40"></)html"
       u8R"html(u>f</div><span class=s rect="88 30 33.5625 40"><u class=w rect="88 30 30 40"></u)html"
       u8R"html(>i</span></div>)html"});
  }

  TEST_CASE("BlockLayout: grid items align by their baselines along both axes",
            "[Layout][BlockLayout][css-align-3:baseline-align-self][css-align-3:synthesize-baseline]")
  {
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: horizontal-tb; direction: ltr;)html"
      u8R"html( place-items: baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; bor)html"
      u8R"html(der-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; line)html"
      u8R"html(-height: 30px } .d { font-size: 8px } .g > div { writing-mode: horizontal-tb; di)html"
      u8R"html(rection: ltr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="5 10 35.796875 29">ab</div><div class)html"
       u8R"html(=b rect="115 2 43.359375 39">cd</div><div rect="5 102 31.34375 29">ef</div><div )html"
       u8R"html(class=d rect="115 105 26.90625 29">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: horizontal-tb; direction: ltr;)html"
      u8R"html( place-items: last baseline } .g > div { padding: 3px 5px 2px 7px; border: solid)html"
      u8R"html(; border-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px;)html"
      u8R"html( line-height: 30px } .d { font-size: 8px } .g > div { writing-mode: horizontal-t)html"
      u8R"html(b; direction: ltr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="71.203125 65 35.796875 29">ab</div><d)html"
       u8R"html(iv class=b rect="183.64062 57 43.359375 39">cd</div><div rect="71.203125 154 31.)html"
       u8R"html(34375 29">ef</div><div class=d rect="183.64062 157 26.90625 29">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: horizontal-tb; direction: ltr;)html"
      u8R"html( place-items: baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; bor)html"
      u8R"html(der-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; line)html"
      u8R"html(-height: 30px } .d { font-size: 8px } .b, .c { writing-mode: horizontal-tb })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="5 10 35.796875 29">ab</div><div class)html"
       u8R"html(=b rect="115 2 43.359375 39">cd</div><div class=c rect="5 102 31.34375 29">ef</d)html"
       u8R"html(iv><div class=d rect="115 105 26.90625 29">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: horizontal-tb; direction: ltr;)html"
      u8R"html( place-items: baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; bor)html"
      u8R"html(der-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; line)html"
      u8R"html(-height: 30px } .d { font-size: 8px } .g > div { writing-mode: vertical-rl; dire)html"
      u8R"html(ction: ltr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="69 9.5625 38 26.796875">ab</div><div )html"
       u8R"html(class=b rect="179 2 48 34.359375">cd</div><div rect="69 102 38 22.34375">ef</div)html"
       u8R"html(><div class=d rect="184 106.4375 38 17.90625">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: horizontal-tb; direction: ltr;)html"
      u8R"html( place-items: last baseline } .g > div { padding: 3px 5px 2px 7px; border: solid)html"
      u8R"html(; border-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px;)html"
      u8R"html( line-height: 30px } .d { font-size: 8px } .g > div { writing-mode: vertical-rl;)html"
      u8R"html( direction: ltr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="5 69.203125 38 26.796875">ab</div><di)html"
       u8R"html(v class=b rect="115 61.640625 48 34.359375">cd</div><div rect="5 163.65625 38 22)html"
       u8R"html(.34375">ef</div><div class=d rect="120 168.09375 38 17.90625">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: horizontal-tb; direction: ltr;)html"
      u8R"html( place-items: baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; bor)html"
      u8R"html(der-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; line)html"
      u8R"html(-height: 30px } .d { font-size: 8px } .b, .c { writing-mode: vertical-rl })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="5 17.359375 35.796875 29">ab</div><di)html"
       u8R"html(v class=b rect="179 2 48 34.359375">cd</div><div class=c rect="69 102 38 22.3437)html"
       u8R"html(5">ef</div><div class=d rect="115 108.34375 26.90625 29">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: horizontal-tb; direction: ltr;)html"
      u8R"html( place-items: baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; bor)html"
      u8R"html(der-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; line)html"
      u8R"html(-height: 30px } .d { font-size: 8px } .g > div { writing-mode: vertical-lr; dire)html"
      u8R"html(ction: ltr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="5 9.5625 38 26.796875">ab</div><div c)html"
       u8R"html(lass=b rect="115 2 48 34.359375">cd</div><div rect="5 102 38 22.34375">ef</div><)html"
       u8R"html(div class=d rect="120 106.4375 38 17.90625">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: horizontal-tb; direction: ltr;)html"
      u8R"html( place-items: last baseline } .g > div { padding: 3px 5px 2px 7px; border: solid)html"
      u8R"html(; border-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px;)html"
      u8R"html( line-height: 30px } .d { font-size: 8px } .g > div { writing-mode: vertical-lr;)html"
      u8R"html( direction: ltr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="69 69.203125 38 26.796875">ab</div><d)html"
       u8R"html(iv class=b rect="179 61.640625 48 34.359375">cd</div><div rect="69 163.65625 38 )html"
       u8R"html(22.34375">ef</div><div class=d rect="184 168.09375 38 17.90625">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: horizontal-tb; direction: ltr;)html"
      u8R"html( place-items: baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; bor)html"
      u8R"html(der-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; line)html"
      u8R"html(-height: 30px } .d { font-size: 8px } .b, .c { writing-mode: vertical-lr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="26 17.359375 35.796875 29">ab</div><d)html"
       u8R"html(iv class=b rect="115 2 48 34.359375">cd</div><div class=c rect="5 102 38 22.3437)html"
       u8R"html(5">ef</div><div class=d rect="141 108.34375 26.90625 29">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: horizontal-tb; direction: ltr;)html"
      u8R"html( place-items: baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; bor)html"
      u8R"html(der-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; line)html"
      u8R"html(-height: 30px } .d { font-size: 8px } .g > div { writing-mode: sideways-lr; dire)html"
      u8R"html(ction: ltr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="5 9.5625 38 26.796875">ab</div><div c)html"
       u8R"html(lass=b rect="115 2 48 34.359375">cd</div><div rect="5 102 38 22.34375">ef</div><)html"
       u8R"html(div class=d rect="126 106.4375 38 17.90625">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: horizontal-tb; direction: ltr;)html"
      u8R"html( place-items: last baseline } .g > div { padding: 3px 5px 2px 7px; border: solid)html"
      u8R"html(; border-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px;)html"
      u8R"html( line-height: 30px } .d { font-size: 8px } .g > div { writing-mode: sideways-lr;)html"
      u8R"html( direction: ltr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="69 69.203125 38 26.796875">ab</div><d)html"
       u8R"html(iv class=b rect="178 61.640625 48 34.359375">cd</div><div rect="69 163.65625 38 )html"
       u8R"html(22.34375">ef</div><div class=d rect="189 168.09375 38 17.90625">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: horizontal-tb; direction: ltr;)html"
      u8R"html( place-items: baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; bor)html"
      u8R"html(der-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; line)html"
      u8R"html(-height: 30px } .d { font-size: 8px } .b, .c { writing-mode: sideways-lr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="31 17.359375 35.796875 29">ab</div><d)html"
       u8R"html(iv class=b rect="115 2 48 34.359375">cd</div><div class=c rect="5 102 38 22.3437)html"
       u8R"html(5">ef</div><div class=d rect="149 108.34375 26.90625 29">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: horizontal-tb; direction: rtl;)html"
      u8R"html( place-items: baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; bor)html"
      u8R"html(der-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; line)html"
      u8R"html(-height: 30px } .d { font-size: 8px } .b, .c { writing-mode: horizontal-tb })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="221.20312 10 35.796875 29">ab</div><d)html"
       u8R"html(iv class=b rect="103.640625 2 43.359375 39">cd</div><div class=c rect="221.20312)html"
       u8R"html( 102 31.34375 29">ef</div><div class=d rect="103.640625 105 26.90625 29">gh</div)html"
       u8R"html(></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: horizontal-tb; direction: rtl;)html"
      u8R"html( place-items: baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; bor)html"
      u8R"html(der-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; line)html"
      u8R"html(-height: 30px } .d { font-size: 8px } .g > div { writing-mode: vertical-rl; dire)html"
      u8R"html(ction: ltr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="219 9.5625 38 26.796875">ab</div><div)html"
       u8R"html( class=b rect="99 2 48 34.359375">cd</div><div rect="219 102 38 22.34375">ef</di)html"
       u8R"html(v><div class=d rect="104 106.4375 38 17.90625">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: horizontal-tb; direction: rtl;)html"
      u8R"html( place-items: last baseline } .g > div { padding: 3px 5px 2px 7px; border: solid)html"
      u8R"html(; border-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px;)html"
      u8R"html( line-height: 30px } .d { font-size: 8px } .g > div { writing-mode: vertical-rl;)html"
      u8R"html( direction: ltr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="155 69.203125 38 26.796875">ab</div><)html"
       u8R"html(div class=b rect="35 61.640625 48 34.359375">cd</div><div rect="155 163.65625 38)html"
       u8R"html( 22.34375">ef</div><div class=d rect="40 168.09375 38 17.90625">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: horizontal-tb; direction: rtl;)html"
      u8R"html( place-items: baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; bor)html"
      u8R"html(der-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; line)html"
      u8R"html(-height: 30px } .d { font-size: 8px } .b, .c { writing-mode: vertical-rl })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="221.20312 17.359375 35.796875 29">ab<)html"
       u8R"html(/div><div class=b rect="94.09375 2 48 34.359375">cd</div><div class=c rect="200.)html"
       u8R"html(20312 102 38 22.34375">ef</div><div class=d rect="120.09375 108.34375 26.90625 2)html"
       u8R"html(9">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: horizontal-tb; direction: rtl;)html"
      u8R"html( place-items: baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; bor)html"
      u8R"html(der-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; line)html"
      u8R"html(-height: 30px } .d { font-size: 8px } .g > div { writing-mode: vertical-lr; dire)html"
      u8R"html(ction: ltr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="155 9.5625 38 26.796875">ab</div><div)html"
       u8R"html( class=b rect="35 2 48 34.359375">cd</div><div rect="155 102 38 22.34375">ef</di)html"
       u8R"html(v><div class=d rect="40 106.4375 38 17.90625">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: horizontal-tb; direction: rtl;)html"
      u8R"html( place-items: last baseline } .g > div { padding: 3px 5px 2px 7px; border: solid)html"
      u8R"html(; border-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px;)html"
      u8R"html( line-height: 30px } .d { font-size: 8px } .g > div { writing-mode: vertical-lr;)html"
      u8R"html( direction: ltr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="219 69.203125 38 26.796875">ab</div><)html"
       u8R"html(div class=b rect="99 61.640625 48 34.359375">cd</div><div rect="219 163.65625 38)html"
       u8R"html( 22.34375">ef</div><div class=d rect="104 168.09375 38 17.90625">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: horizontal-tb; direction: rtl;)html"
      u8R"html( place-items: baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; bor)html"
      u8R"html(der-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; line)html"
      u8R"html(-height: 30px } .d { font-size: 8px } .b, .c { writing-mode: vertical-lr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="221.20312 17.359375 35.796875 29">ab<)html"
       u8R"html(/div><div class=b rect="35 2 48 34.359375">cd</div><div class=c rect="155 102 38)html"
       u8R"html( 22.34375">ef</div><div class=d rect="120.09375 108.34375 26.90625 29">gh</div><)html"
       u8R"html(/div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: horizontal-tb; direction: rtl;)html"
      u8R"html( place-items: baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; bor)html"
      u8R"html(der-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; line)html"
      u8R"html(-height: 30px } .d { font-size: 8px } .g > div { writing-mode: sideways-lr; dire)html"
      u8R"html(ction: ltr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="155 9.5625 38 26.796875">ab</div><div)html"
       u8R"html( class=b rect="35 2 48 34.359375">cd</div><div rect="155 102 38 22.34375">ef</di)html"
       u8R"html(v><div class=d rect="46 106.4375 38 17.90625">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: horizontal-tb; direction: rtl;)html"
      u8R"html( place-items: last baseline } .g > div { padding: 3px 5px 2px 7px; border: solid)html"
      u8R"html(; border-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px;)html"
      u8R"html( line-height: 30px } .d { font-size: 8px } .g > div { writing-mode: sideways-lr;)html"
      u8R"html( direction: ltr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="219 69.203125 38 26.796875">ab</div><)html"
       u8R"html(div class=b rect="98 61.640625 48 34.359375">cd</div><div rect="219 163.65625 38)html"
       u8R"html( 22.34375">ef</div><div class=d rect="109 168.09375 38 17.90625">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: horizontal-tb; direction: rtl;)html"
      u8R"html( place-items: baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; bor)html"
      u8R"html(der-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; line)html"
      u8R"html(-height: 30px } .d { font-size: 8px } .b, .c { writing-mode: sideways-lr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="221.20312 17.359375 35.796875 29">ab<)html"
       u8R"html(/div><div class=b rect="35 2 48 34.359375">cd</div><div class=c rect="155 102 38)html"
       u8R"html( 22.34375">ef</div><div class=d rect="120.09375 108.34375 26.90625 29">gh</div><)html"
       u8R"html(/div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: vertical-rl; direction: ltr; p)html"
      u8R"html(lace-items: baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; borde)html"
      u8R"html(r-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; line-h)html"
      u8R"html(eight: 30px } .d { font-size: 8px } .g > div { writing-mode: horizontal-tb; dire)html"
      u8R"html(ction: ltr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="217.42188 2 35.796875 29">ab</div><di)html"
       u8R"html(v class=b rect="213.64062 112 43.359375 39">cd</div><div rect="125.65625 2 31.34)html"
       u8R"html(375 29">ef</div><div class=d rect="127.875 123 26.90625 29">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: vertical-rl; direction: ltr; p)html"
      u8R"html(lace-items: last baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; )html"
      u8R"html(border-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; l)html"
      u8R"html(ine-height: 30px } .d { font-size: 8px } .g > div { writing-mode: horizontal-tb;)html"
      u8R"html( direction: ltr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="168.78125 77 35.796875 29">ab</div><d)html"
       u8R"html(iv class=b rect="165 186 43.359375 39">cd</div><div rect="75 77 31.34375 29">ef<)html"
       u8R"html(/div><div class=d rect="77.21875 197 26.90625 29">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: vertical-rl; direction: ltr; p)html"
      u8R"html(lace-items: baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; borde)html"
      u8R"html(r-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; line-h)html"
      u8R"html(eight: 30px } .d { font-size: 8px } .b, .c { writing-mode: horizontal-tb })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="214.32812 7.609375 38 26.796875">ab</)html"
       u8R"html(div><div class=b rect="213.64062 112 43.359375 39">cd</div><div class=c rect="12)html"
       u8R"html(4.328125 2 31.34375 29">ef</div><div class=d rect="119 130.04688 38 17.90625">gh)html"
       u8R"html(</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: vertical-rl; direction: ltr; p)html"
      u8R"html(lace-items: baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; borde)html"
      u8R"html(r-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; line-h)html"
      u8R"html(eight: 30px } .d { font-size: 8px } .g > div { writing-mode: vertical-rl; direct)html"
      u8R"html(ion: ltr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="214 2 38 26.796875">ab</div><div clas)html"
       u8R"html(s=b rect="209 112 48 34.359375">cd</div><div rect="119 4.21875 38 22.34375">ef</)html"
       u8R"html(div><div class=d rect="119 120.21875 38 17.90625">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: vertical-rl; direction: ltr; p)html"
      u8R"html(lace-items: last baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; )html"
      u8R"html(border-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; l)html"
      u8R"html(ine-height: 30px } .d { font-size: 8px } .g > div { writing-mode: vertical-rl; d)html"
      u8R"html(irection: ltr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="170 79.203125 38 26.796875">ab</div><)html"
       u8R"html(div class=b rect="165 191.64062 48 34.359375">cd</div><div rect="75 81.421875 38)html"
       u8R"html( 22.34375">ef</div><div class=d rect="75 199.85938 38 17.90625">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: vertical-rl; direction: ltr; p)html"
      u8R"html(lace-items: baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; borde)html"
      u8R"html(r-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; line-h)html"
      u8R"html(eight: 30px } .d { font-size: 8px } .b, .c { writing-mode: vertical-rl })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="214 2 38 26.796875">ab</div><div clas)html"
       u8R"html(s=b rect="209 112 48 34.359375">cd</div><div class=c rect="119 4.21875 38 22.343)html"
       u8R"html(75">ef</div><div class=d rect="119 120.21875 38 17.90625">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: vertical-rl; direction: ltr; p)html"
      u8R"html(lace-items: baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; borde)html"
      u8R"html(r-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; line-h)html"
      u8R"html(eight: 30px } .d { font-size: 8px } .g > div { writing-mode: vertical-lr; direct)html"
      u8R"html(ion: ltr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="170 2 38 26.796875">ab</div><div clas)html"
       u8R"html(s=b rect="165 112 48 34.359375">cd</div><div rect="75 4.21875 38 22.34375">ef</d)html"
       u8R"html(iv><div class=d rect="75 120.21875 38 17.90625">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: vertical-rl; direction: ltr; p)html"
      u8R"html(lace-items: last baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; )html"
      u8R"html(border-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; l)html"
      u8R"html(ine-height: 30px } .d { font-size: 8px } .g > div { writing-mode: vertical-lr; d)html"
      u8R"html(irection: ltr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="214 79.203125 38 26.796875">ab</div><)html"
       u8R"html(div class=b rect="209 191.64062 48 34.359375">cd</div><div rect="119 81.421875 3)html"
       u8R"html(8 22.34375">ef</div><div class=d rect="119 199.85938 38 17.90625">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: vertical-rl; direction: ltr; p)html"
      u8R"html(lace-items: baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; borde)html"
      u8R"html(r-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; line-h)html"
      u8R"html(eight: 30px } .d { font-size: 8px } .b, .c { writing-mode: vertical-lr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="219 2 38 26.796875">ab</div><div clas)html"
       u8R"html(s=b rect="165 112 48 34.359375">cd</div><div class=c rect="75 4.21875 38 22.3437)html"
       u8R"html(5">ef</div><div class=d rect="119 120.21875 38 17.90625">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: vertical-rl; direction: ltr; p)html"
      u8R"html(lace-items: baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; borde)html"
      u8R"html(r-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; line-h)html"
      u8R"html(eight: 30px } .d { font-size: 8px } .g > div { writing-mode: sideways-lr; direct)html"
      u8R"html(ion: ltr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="173 2 38 26.796875">ab</div><div clas)html"
       u8R"html(s=b rect="165 112 48 34.359375">cd</div><div rect="75 4.21875 38 22.34375">ef</d)html"
       u8R"html(iv><div class=d rect="78 120.21875 38 17.90625">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: vertical-rl; direction: ltr; p)html"
      u8R"html(lace-items: last baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; )html"
      u8R"html(border-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; l)html"
      u8R"html(ine-height: 30px } .d { font-size: 8px } .g > div { writing-mode: sideways-lr; d)html"
      u8R"html(irection: ltr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="217 79.203125 38 26.796875">ab</div><)html"
       u8R"html(div class=b rect="209 191.64062 48 34.359375">cd</div><div rect="116 81.421875 3)html"
       u8R"html(8 22.34375">ef</div><div class=d rect="119 199.85938 38 17.90625">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: vertical-rl; direction: ltr; p)html"
      u8R"html(lace-items: baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; borde)html"
      u8R"html(r-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; line-h)html"
      u8R"html(eight: 30px } .d { font-size: 8px } .b, .c { writing-mode: sideways-lr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="219 2 38 26.796875">ab</div><div clas)html"
       u8R"html(s=b rect="165 112 48 34.359375">cd</div><div class=c rect="75 4.21875 38 22.3437)html"
       u8R"html(5">ef</div><div class=d rect="119 120.21875 38 17.90625">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: vertical-rl; direction: rtl; p)html"
      u8R"html(lace-items: baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; borde)html"
      u8R"html(r-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; line-h)html"
      u8R"html(eight: 30px } .d { font-size: 8px } .g > div { writing-mode: horizontal-tb; dire)html"
      u8R"html(ction: ltr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="217.42188 112 35.796875 29">ab</div><)html"
       u8R"html(div class=b rect="213.64062 -8 43.359375 39">cd</div><div rect="125.65625 112 31)html"
       u8R"html(.34375 29">ef</div><div class=d rect="127.875 3 26.90625 29">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: vertical-rl; direction: rtl; p)html"
      u8R"html(lace-items: last baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; )html"
      u8R"html(border-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; l)html"
      u8R"html(ine-height: 30px } .d { font-size: 8px } .g > div { writing-mode: horizontal-tb;)html"
      u8R"html( direction: ltr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="168.78125 187 35.796875 29">ab</div><)html"
       u8R"html(div class=b rect="165 66 43.359375 39">cd</div><div rect="75 187 31.34375 29">ef)html"
       u8R"html(</div><div class=d rect="77.21875 77 26.90625 29">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: vertical-rl; direction: rtl; p)html"
      u8R"html(lace-items: baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; borde)html"
      u8R"html(r-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; line-h)html"
      u8R"html(eight: 30px } .d { font-size: 8px } .b, .c { writing-mode: horizontal-tb })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="214.32812 117.59375 38 26.796875">ab<)html"
       u8R"html(/div><div class=b rect="213.64062 -8 43.359375 39">cd</div><div class=c rect="12)html"
       u8R"html(4.328125 112 31.34375 29">ef</div><div class=d rect="119 10.046875 38 17.90625">)html"
       u8R"html(gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: vertical-rl; direction: rtl; p)html"
      u8R"html(lace-items: baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; borde)html"
      u8R"html(r-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; line-h)html"
      u8R"html(eight: 30px } .d { font-size: 8px } .g > div { writing-mode: vertical-rl; direct)html"
      u8R"html(ion: ltr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="214 112 38 26.796875">ab</div><div cl)html"
       u8R"html(ass=b rect="209 -8 48 34.359375">cd</div><div rect="119 114.234375 38 22.34375">)html"
       u8R"html(ef</div><div class=d rect="119 0.234375 38 17.90625">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: vertical-rl; direction: rtl; p)html"
      u8R"html(lace-items: last baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; )html"
      u8R"html(border-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; l)html"
      u8R"html(ine-height: 30px } .d { font-size: 8px } .g > div { writing-mode: vertical-rl; d)html"
      u8R"html(irection: ltr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="170 189.20312 38 26.796875">ab</div><)html"
       u8R"html(div class=b rect="165 71.640625 48 34.359375">cd</div><div rect="75 191.4375 38 )html"
       u8R"html(22.34375">ef</div><div class=d rect="75 79.875 38 17.90625">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: vertical-rl; direction: rtl; p)html"
      u8R"html(lace-items: baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; borde)html"
      u8R"html(r-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; line-h)html"
      u8R"html(eight: 30px } .d { font-size: 8px } .b, .c { writing-mode: vertical-rl })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="214 112 38 26.796875">ab</div><div cl)html"
       u8R"html(ass=b rect="209 -8 48 34.359375">cd</div><div class=c rect="119 114.234375 38 22)html"
       u8R"html(.34375">ef</div><div class=d rect="119 0.234375 38 17.90625">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: vertical-rl; direction: rtl; p)html"
      u8R"html(lace-items: baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; borde)html"
      u8R"html(r-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; line-h)html"
      u8R"html(eight: 30px } .d { font-size: 8px } .g > div { writing-mode: vertical-lr; direct)html"
      u8R"html(ion: ltr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="170 112 38 26.796875">ab</div><div cl)html"
       u8R"html(ass=b rect="165 -8 48 34.359375">cd</div><div rect="75 114.234375 38 22.34375">e)html"
       u8R"html(f</div><div class=d rect="75 0.234375 38 17.90625">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: vertical-rl; direction: rtl; p)html"
      u8R"html(lace-items: last baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; )html"
      u8R"html(border-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; l)html"
      u8R"html(ine-height: 30px } .d { font-size: 8px } .g > div { writing-mode: vertical-lr; d)html"
      u8R"html(irection: ltr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="214 189.20312 38 26.796875">ab</div><)html"
       u8R"html(div class=b rect="209 71.640625 48 34.359375">cd</div><div rect="119 191.4375 38)html"
       u8R"html( 22.34375">ef</div><div class=d rect="119 79.875 38 17.90625">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: vertical-rl; direction: rtl; p)html"
      u8R"html(lace-items: baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; borde)html"
      u8R"html(r-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; line-h)html"
      u8R"html(eight: 30px } .d { font-size: 8px } .b, .c { writing-mode: vertical-lr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="219 112 38 26.796875">ab</div><div cl)html"
       u8R"html(ass=b rect="165 -8 48 34.359375">cd</div><div class=c rect="75 114.234375 38 22.)html"
       u8R"html(34375">ef</div><div class=d rect="119 0.234375 38 17.90625">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: vertical-rl; direction: rtl; p)html"
      u8R"html(lace-items: baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; borde)html"
      u8R"html(r-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; line-h)html"
      u8R"html(eight: 30px } .d { font-size: 8px } .g > div { writing-mode: sideways-lr; direct)html"
      u8R"html(ion: ltr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="173 112 38 26.796875">ab</div><div cl)html"
       u8R"html(ass=b rect="165 -8 48 34.359375">cd</div><div rect="75 114.234375 38 22.34375">e)html"
       u8R"html(f</div><div class=d rect="78 0.234375 38 17.90625">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: vertical-rl; direction: rtl; p)html"
      u8R"html(lace-items: last baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; )html"
      u8R"html(border-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; l)html"
      u8R"html(ine-height: 30px } .d { font-size: 8px } .g > div { writing-mode: sideways-lr; d)html"
      u8R"html(irection: ltr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="217 189.20312 38 26.796875">ab</div><)html"
       u8R"html(div class=b rect="209 71.640625 48 34.359375">cd</div><div rect="116 191.4375 38)html"
       u8R"html( 22.34375">ef</div><div class=d rect="119 79.875 38 17.90625">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: vertical-rl; direction: rtl; p)html"
      u8R"html(lace-items: baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; borde)html"
      u8R"html(r-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; line-h)html"
      u8R"html(eight: 30px } .d { font-size: 8px } .b, .c { writing-mode: sideways-lr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="219 112 38 26.796875">ab</div><div cl)html"
       u8R"html(ass=b rect="165 -8 48 34.359375">cd</div><div class=c rect="75 114.234375 38 22.)html"
       u8R"html(34375">ef</div><div class=d rect="119 0.234375 38 17.90625">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: vertical-lr; direction: ltr; p)html"
      u8R"html(lace-items: baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; borde)html"
      u8R"html(r-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; line-h)html"
      u8R"html(eight: 30px } .d { font-size: 8px } .g > div { writing-mode: horizontal-tb; dire)html"
      u8R"html(ction: ltr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="8.78125 2 35.796875 29">ab</div><div )html"
       u8R"html(class=b rect="5 112 43.359375 39">cd</div><div rect="105 2 31.34375 29">ef</div>)html"
       u8R"html(<div class=d rect="107.21875 123 26.90625 29">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: vertical-lr; direction: ltr; p)html"
      u8R"html(lace-items: last baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; )html"
      u8R"html(border-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; l)html"
      u8R"html(ine-height: 30px } .d { font-size: 8px } .g > div { writing-mode: horizontal-tb;)html"
      u8R"html( direction: ltr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="57.421875 77 35.796875 29">ab</div><d)html"
       u8R"html(iv class=b rect="53.640625 186 43.359375 39">cd</div><div rect="155.65625 77 31.)html"
       u8R"html(34375 29">ef</div><div class=d rect="157.875 197 26.90625 29">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: vertical-lr; direction: ltr; p)html"
      u8R"html(lace-items: baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; borde)html"
      u8R"html(r-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; line-h)html"
      u8R"html(eight: 30px } .d { font-size: 8px } .b, .c { writing-mode: horizontal-tb })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="5.671875 7.609375 38 26.796875">ab</d)html"
       u8R"html(iv><div class=b rect="5 112 43.359375 39">cd</div><div class=c rect="110.328125 )html"
       u8R"html(2 31.34375 29">ef</div><div class=d rect="105 130.04688 38 17.90625">gh</div></d)html"
       u8R"html(iv>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: vertical-lr; direction: ltr; p)html"
      u8R"html(lace-items: baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; borde)html"
      u8R"html(r-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; line-h)html"
      u8R"html(eight: 30px } .d { font-size: 8px } .g > div { writing-mode: vertical-rl; direct)html"
      u8R"html(ion: ltr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="54 2 38 26.796875">ab</div><div class)html"
       u8R"html(=b rect="49 112 48 34.359375">cd</div><div rect="149 4.21875 38 22.34375">ef</di)html"
       u8R"html(v><div class=d rect="149 120.21875 38 17.90625">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: vertical-lr; direction: ltr; p)html"
      u8R"html(lace-items: last baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; )html"
      u8R"html(border-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; l)html"
      u8R"html(ine-height: 30px } .d { font-size: 8px } .g > div { writing-mode: vertical-rl; d)html"
      u8R"html(irection: ltr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="10 79.203125 38 26.796875">ab</div><d)html"
       u8R"html(iv class=b rect="5 191.64062 48 34.359375">cd</div><div rect="105 81.421875 38 2)html"
       u8R"html(2.34375">ef</div><div class=d rect="105 199.85938 38 17.90625">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: vertical-lr; direction: ltr; p)html"
      u8R"html(lace-items: baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; borde)html"
      u8R"html(r-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; line-h)html"
      u8R"html(eight: 30px } .d { font-size: 8px } .b, .c { writing-mode: vertical-rl })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="5 2 38 26.796875">ab</div><div class=)html"
       u8R"html(b rect="49 112 48 34.359375">cd</div><div class=c rect="149 4.21875 38 22.34375")html"
       u8R"html(>ef</div><div class=d rect="105 120.21875 38 17.90625">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: vertical-lr; direction: ltr; p)html"
      u8R"html(lace-items: baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; borde)html"
      u8R"html(r-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; line-h)html"
      u8R"html(eight: 30px } .d { font-size: 8px } .g > div { writing-mode: vertical-lr; direct)html"
      u8R"html(ion: ltr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="10 2 38 26.796875">ab</div><div class)html"
       u8R"html(=b rect="5 112 48 34.359375">cd</div><div rect="105 4.21875 38 22.34375">ef</div)html"
       u8R"html(><div class=d rect="105 120.21875 38 17.90625">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: vertical-lr; direction: ltr; p)html"
      u8R"html(lace-items: last baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; )html"
      u8R"html(border-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; l)html"
      u8R"html(ine-height: 30px } .d { font-size: 8px } .g > div { writing-mode: vertical-lr; d)html"
      u8R"html(irection: ltr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="54 79.203125 38 26.796875">ab</div><d)html"
       u8R"html(iv class=b rect="49 191.64062 48 34.359375">cd</div><div rect="149 81.421875 38 )html"
       u8R"html(22.34375">ef</div><div class=d rect="149 199.85938 38 17.90625">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: vertical-lr; direction: ltr; p)html"
      u8R"html(lace-items: baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; borde)html"
      u8R"html(r-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; line-h)html"
      u8R"html(eight: 30px } .d { font-size: 8px } .b, .c { writing-mode: vertical-lr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="10 2 38 26.796875">ab</div><div class)html"
       u8R"html(=b rect="5 112 48 34.359375">cd</div><div class=c rect="105 4.21875 38 22.34375")html"
       u8R"html(>ef</div><div class=d rect="105 120.21875 38 17.90625">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: vertical-lr; direction: rtl; p)html"
      u8R"html(lace-items: baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; borde)html"
      u8R"html(r-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; line-h)html"
      u8R"html(eight: 30px } .d { font-size: 8px } .g > div { writing-mode: horizontal-tb; dire)html"
      u8R"html(ction: ltr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="8.78125 112 35.796875 29">ab</div><di)html"
       u8R"html(v class=b rect="5 -8 43.359375 39">cd</div><div rect="105 112 31.34375 29">ef</d)html"
       u8R"html(iv><div class=d rect="107.21875 3 26.90625 29">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: vertical-lr; direction: rtl; p)html"
      u8R"html(lace-items: last baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; )html"
      u8R"html(border-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; l)html"
      u8R"html(ine-height: 30px } .d { font-size: 8px } .g > div { writing-mode: horizontal-tb;)html"
      u8R"html( direction: ltr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="57.421875 187 35.796875 29">ab</div><)html"
       u8R"html(div class=b rect="53.640625 66 43.359375 39">cd</div><div rect="155.65625 187 31)html"
       u8R"html(.34375 29">ef</div><div class=d rect="157.875 77 26.90625 29">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: vertical-lr; direction: rtl; p)html"
      u8R"html(lace-items: baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; borde)html"
      u8R"html(r-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; line-h)html"
      u8R"html(eight: 30px } .d { font-size: 8px } .b, .c { writing-mode: horizontal-tb })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="5.671875 117.59375 38 26.796875">ab</)html"
       u8R"html(div><div class=b rect="5 -8 43.359375 39">cd</div><div class=c rect="110.328125 )html"
       u8R"html(112 31.34375 29">ef</div><div class=d rect="105 10.046875 38 17.90625">gh</div><)html"
       u8R"html(/div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: vertical-lr; direction: rtl; p)html"
      u8R"html(lace-items: baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; borde)html"
      u8R"html(r-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; line-h)html"
      u8R"html(eight: 30px } .d { font-size: 8px } .g > div { writing-mode: vertical-rl; direct)html"
      u8R"html(ion: ltr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="54 112 38 26.796875">ab</div><div cla)html"
       u8R"html(ss=b rect="49 -8 48 34.359375">cd</div><div rect="149 114.234375 38 22.34375">ef)html"
       u8R"html(</div><div class=d rect="149 0.234375 38 17.90625">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: vertical-lr; direction: rtl; p)html"
      u8R"html(lace-items: last baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; )html"
      u8R"html(border-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; l)html"
      u8R"html(ine-height: 30px } .d { font-size: 8px } .g > div { writing-mode: vertical-rl; d)html"
      u8R"html(irection: ltr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="10 189.20312 38 26.796875">ab</div><d)html"
       u8R"html(iv class=b rect="5 71.640625 48 34.359375">cd</div><div rect="105 191.4375 38 22)html"
       u8R"html(.34375">ef</div><div class=d rect="105 79.875 38 17.90625">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: vertical-lr; direction: rtl; p)html"
      u8R"html(lace-items: baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; borde)html"
      u8R"html(r-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; line-h)html"
      u8R"html(eight: 30px } .d { font-size: 8px } .b, .c { writing-mode: vertical-rl })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="5 112 38 26.796875">ab</div><div clas)html"
       u8R"html(s=b rect="49 -8 48 34.359375">cd</div><div class=c rect="149 114.234375 38 22.34)html"
       u8R"html(375">ef</div><div class=d rect="105 0.234375 38 17.90625">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: vertical-lr; direction: rtl; p)html"
      u8R"html(lace-items: baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; borde)html"
      u8R"html(r-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; line-h)html"
      u8R"html(eight: 30px } .d { font-size: 8px } .g > div { writing-mode: vertical-lr; direct)html"
      u8R"html(ion: ltr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="10 112 38 26.796875">ab</div><div cla)html"
       u8R"html(ss=b rect="5 -8 48 34.359375">cd</div><div rect="105 114.234375 38 22.34375">ef<)html"
       u8R"html(/div><div class=d rect="105 0.234375 38 17.90625">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: vertical-lr; direction: rtl; p)html"
      u8R"html(lace-items: last baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; )html"
      u8R"html(border-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; l)html"
      u8R"html(ine-height: 30px } .d { font-size: 8px } .g > div { writing-mode: vertical-lr; d)html"
      u8R"html(irection: ltr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="54 189.20312 38 26.796875">ab</div><d)html"
       u8R"html(iv class=b rect="49 71.640625 48 34.359375">cd</div><div rect="149 191.4375 38 2)html"
       u8R"html(2.34375">ef</div><div class=d rect="149 79.875 38 17.90625">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: vertical-lr; direction: rtl; p)html"
      u8R"html(lace-items: baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; borde)html"
      u8R"html(r-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; line-h)html"
      u8R"html(eight: 30px } .d { font-size: 8px } .b, .c { writing-mode: vertical-lr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="10 112 38 26.796875">ab</div><div cla)html"
       u8R"html(ss=b rect="5 -8 48 34.359375">cd</div><div class=c rect="105 114.234375 38 22.34)html"
       u8R"html(375">ef</div><div class=d rect="105 0.234375 38 17.90625">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; place-items: baseline } .g > div { padding: )html"
      u8R"html(3px 5px 2px 7px; border: solid; border-width: 1px 2px 3px 4px; margin: 2px 3px 4)html"
      u8R"html(px 5px } .b { font-size: 24px; line-height: 30px } .d { font-size: 8px } .a { ju)html"
      u8R"html(stify-self: last baseline; align-self: last baseline })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div class=a rect="71.203125 67 35.796875 29">ab)html"
       u8R"html(</div><div class=b rect="115 2 43.359375 39">cd</div><div rect="5 102 31.34375 2)html"
       u8R"html(9">ef</div><div class=d rect="115 105 26.90625 29">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; grid: auto auto / auto auto; place-items: ba)html"
      u8R"html(seline } .g > div { padding: 3px 5px 2px 7px; border: solid; border-width: 1px 2)html"
      u8R"html(px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; line-height: 30px } )html"
      u8R"html(.d { font-size: 8px } .b, .c { writing-mode: vertical-rl } .d { writing-mode: ve)html"
      u8R"html(rtical-lr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="5 17.359375 35.796875 29">ab</div><di)html"
       u8R"html(v class=b rect="209 2 48 34.359375">cd</div><div class=c rect="84 123 38 22.3437)html"
       u8R"html(5">ef</div><div class=d rect="130 127.4375 38 17.90625">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; grid: auto auto / auto auto; text-orientatio)html"
      u8R"html(n: sideways; place-items: baseline } .g > div { padding: 3px 5px 2px 7px; border)html"
      u8R"html(: solid; border-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size)html"
      u8R"html(: 24px; line-height: 30px } .d { font-size: 8px } .b, .c { writing-mode: vertica)html"
      u8R"html(l-rl } .d { writing-mode: vertical-lr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="5 17.359375 35.796875 29">ab</div><di)html"
       u8R"html(v class=b rect="209 2 48 34.359375">cd</div><div class=c rect="84 123 38 22.3437)html"
       u8R"html(5">ef</div><div class=d rect="130 127.4375 38 17.90625">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; place-items: baseline } .g > div { padding: )html"
      u8R"html(3px 5px 2px 7px; border: solid; border-width: 1px 2px 3px 4px; margin: 2px 3px 4)html"
      u8R"html(px 5px } .b { font-size: 24px; line-height: 30px } .d { font-size: 8px } .a { gr)html"
      u8R"html(id-area: 1 / 1 / 3 / 3; writing-mode: vertical-rl })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div class=a rect="189 2 38 26.796875">ab</div><)html"
       u8R"html(div class=b rect="5 192 43.359375 39">cd</div><div rect="115 200 31.34375 29">ef)html"
       u8R"html(</div><div class=d rect="5 237 26.90625 29">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; place-items: last baseline } .g > div { padd)html"
      u8R"html(ing: 3px 5px 2px 7px; border: solid; border-width: 1px 2px 3px 4px; margin: 2px )html"
      u8R"html(3px 4px 5px } .b { font-size: 24px; line-height: 30px } .d { font-size: 8px } .a)html"
      u8R"html( { justify-self: last baseline; align-self: last baseline })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div class=a rect="71.203125 65 35.796875 29">ab)html"
       u8R"html(</div><div class=b rect="183.64062 57 43.359375 39">cd</div><div rect="71.203125)html"
       u8R"html( 154 31.34375 29">ef</div><div class=d rect="183.64062 157 26.90625 29">gh</div>)html"
       u8R"html(</div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; grid: auto auto / auto auto; place-items: la)html"
      u8R"html(st baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; border-width: )html"
      u8R"html(1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; line-height: 30)html"
      u8R"html(px } .d { font-size: 8px } .b, .c { writing-mode: vertical-rl } .d { writing-mod)html"
      u8R"html(e: vertical-lr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="86.203125 88 35.796875 29">ab</div><d)html"
       u8R"html(iv class=b rect="130 72.640625 48 34.359375">cd</div><div class=c rect="5 193.64)html"
       u8R"html(062 38 22.34375">ef</div><div class=d rect="219 198.07812 38 17.90625">gh</div><)html"
       u8R"html(/div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; grid: auto auto / auto auto; text-orientatio)html"
      u8R"html(n: sideways; place-items: last baseline } .g > div { padding: 3px 5px 2px 7px; b)html"
      u8R"html(order: solid; border-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font)html"
      u8R"html(-size: 24px; line-height: 30px } .d { font-size: 8px } .b, .c { writing-mode: ve)html"
      u8R"html(rtical-rl } .d { writing-mode: vertical-lr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="86.203125 88 35.796875 29">ab</div><d)html"
       u8R"html(iv class=b rect="130 72.640625 48 34.359375">cd</div><div class=c rect="5 193.64)html"
       u8R"html(062 38 22.34375">ef</div><div class=d rect="219 198.07812 38 17.90625">gh</div><)html"
       u8R"html(/div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; place-items: last baseline } .g > div { padd)html"
      u8R"html(ing: 3px 5px 2px 7px; border: solid; border-width: 1px 2px 3px 4px; margin: 2px )html"
      u8R"html(3px 4px 5px } .b { font-size: 24px; line-height: 30px } .d { font-size: 8px } .a)html"
      u8R"html( { grid-area: 1 / 1 / 3 / 3; writing-mode: vertical-rl })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div class=a rect="5 159.20312 38 26.796875">ab<)html"
       u8R"html(/div><div class=b rect="63.640625 192 43.359375 39">cd</div><div rect="195.65625)html"
       u8R"html( 200 31.34375 29">ef</div><div class=d rect="63.640625 237 26.90625 29">gh</div>)html"
       u8R"html(</div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; text-orientation: sideways; writing-mode: vertical-lr; width)html"
      u8R"html(: 260px; height: 220px; grid: 100px 90px / 110px 120px; font: 16px/20px 'Liberat)html"
      u8R"html(ion Sans'; place-items: baseline } .g > div { writing-mode: horizontal-tb; paddi)html"
      u8R"html(ng: 3px 5px 2px 7px; border: solid; border-width: 1px 2px 3px 4px; margin: 2px 3)html"
      u8R"html(px 4px 5px } .b { font-size: 24px; line-height: 30px } .d { font-size: 8px; writ)html"
      u8R"html(ing-mode: vertical-lr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="5 2 35.796875 29">ab</div><div class=)html"
       u8R"html(b rect="5 112 43.359375 39">cd</div><div rect="105 2 31.34375 29">ef</div><div c)html"
       u8R"html(lass=d rect="105 123 26.90625 29">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; text-orientation: sideways; writing-mode: vertical-lr; width)html"
      u8R"html(: 260px; height: 220px; grid: 100px 90px / 110px 120px; font: 16px/20px 'Liberat)html"
      u8R"html(ion Sans'; place-items: baseline } .g > div { writing-mode: vertical-lr; padding)html"
      u8R"html(: 3px 5px 2px 7px; border: solid; border-width: 1px 2px 3px 4px; margin: 2px 3px)html"
      u8R"html( 4px 5px } .b { font-size: 24px; line-height: 30px } .d { font-size: 8px; writin)html"
      u8R"html(g-mode: vertical-lr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="7 2 38 26.796875">ab</div><div class=)html"
       u8R"html(b rect="5 112 48 34.359375">cd</div><div rect="108 6.453125 38 22.34375">ef</div)html"
       u8R"html(><div class=d rect="105 128.45312 38 17.90625">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; text-orientation: sideways; writing-mode: vertical-lr; width)html"
      u8R"html(: 260px; height: 220px; grid: 100px 90px / 110px 120px; font: 16px/20px 'Liberat)html"
      u8R"html(ion Sans'; place-items: baseline } .g > div { writing-mode: vertical-rl; padding)html"
      u8R"html(: 3px 5px 2px 7px; border: solid; border-width: 1px 2px 3px 4px; margin: 2px 3px)html"
      u8R"html( 4px 5px } .b { font-size: 24px; line-height: 30px } .d { font-size: 8px; writin)html"
      u8R"html(g-mode: vertical-lr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="51 2 38 26.796875">ab</div><div class)html"
       u8R"html(=b rect="49 112 48 34.359375">cd</div><div rect="149 6.453125 38 22.34375">ef</d)html"
       u8R"html(iv><div class=d rect="146 128.45312 38 17.90625">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; text-orientation: sideways; writing-mode: vertical-rl; width)html"
      u8R"html(: 260px; height: 220px; grid: 100px 90px / 110px 120px; font: 16px/20px 'Liberat)html"
      u8R"html(ion Sans'; place-items: baseline } .g > div { writing-mode: horizontal-tb; paddi)html"
      u8R"html(ng: 3px 5px 2px 7px; border: solid; border-width: 1px 2px 3px 4px; margin: 2px 3)html"
      u8R"html(px 4px 5px } .b { font-size: 24px; line-height: 30px } .d { font-size: 8px; writ)html"
      u8R"html(ing-mode: vertical-lr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="213.64062 2 35.796875 29">ab</div><di)html"
       u8R"html(v class=b rect="213.64062 112 43.359375 39">cd</div><div rect="125.65625 2 31.34)html"
       u8R"html(375 29">ef</div><div class=d rect="125.65625 123 26.90625 29">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; text-orientation: sideways; writing-mode: vertical-rl; width)html"
      u8R"html(: 260px; height: 220px; grid: 100px 90px / 110px 120px; font: 16px/20px 'Liberat)html"
      u8R"html(ion Sans'; place-items: baseline } .g > div { writing-mode: vertical-lr; padding)html"
      u8R"html(: 3px 5px 2px 7px; border: solid; border-width: 1px 2px 3px 4px; margin: 2px 3px)html"
      u8R"html( 4px 5px } .b { font-size: 24px; line-height: 30px } .d { font-size: 8px; writin)html"
      u8R"html(g-mode: vertical-lr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="167 2 38 26.796875">ab</div><div clas)html"
       u8R"html(s=b rect="165 112 48 34.359375">cd</div><div rect="78 6.453125 38 22.34375">ef</)html"
       u8R"html(div><div class=d rect="75 128.45312 38 17.90625">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; text-orientation: sideways; writing-mode: vertical-rl; width)html"
      u8R"html(: 260px; height: 220px; grid: 100px 90px / 110px 120px; font: 16px/20px 'Liberat)html"
      u8R"html(ion Sans'; place-items: baseline } .g > div { writing-mode: vertical-rl; padding)html"
      u8R"html(: 3px 5px 2px 7px; border: solid; border-width: 1px 2px 3px 4px; margin: 2px 3px)html"
      u8R"html( 4px 5px } .b { font-size: 24px; line-height: 30px } .d { font-size: 8px; writin)html"
      u8R"html(g-mode: vertical-lr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="211 2 38 26.796875">ab</div><div clas)html"
       u8R"html(s=b rect="209 112 48 34.359375">cd</div><div rect="119 6.453125 38 22.34375">ef<)html"
       u8R"html(/div><div class=d rect="116 128.45312 38 17.90625">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; text-orientation: sideways; writing-mode: horizontal-tb; wid)html"
      u8R"html(th: 260px; height: 220px; grid: 100px 90px / 110px 120px; font: 16px/20px 'Liber)html"
      u8R"html(ation Sans'; place-items: baseline } .g > div { writing-mode: horizontal-tb; pad)html"
      u8R"html(ding: 3px 5px 2px 7px; border: solid; border-width: 1px 2px 3px 4px; margin: 2px)html"
      u8R"html( 3px 4px 5px } .b { font-size: 24px; line-height: 30px } .d { font-size: 8px; wr)html"
      u8R"html(iting-mode: vertical-lr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="5 10 35.796875 29">ab</div><div class)html"
       u8R"html(=b rect="115 2 43.359375 39">cd</div><div rect="5 102 31.34375 29">ef</div><div )html"
       u8R"html(class=d rect="115 105 26.90625 29">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; text-orientation: sideways; writing-mode: horizontal-tb; wid)html"
      u8R"html(th: 260px; height: 220px; grid: 100px 90px / 110px 120px; font: 16px/20px 'Liber)html"
      u8R"html(ation Sans'; place-items: baseline } .g > div { writing-mode: vertical-lr; paddi)html"
      u8R"html(ng: 3px 5px 2px 7px; border: solid; border-width: 1px 2px 3px 4px; margin: 2px 3)html"
      u8R"html(px 4px 5px } .b { font-size: 24px; line-height: 30px } .d { font-size: 8px; writ)html"
      u8R"html(ing-mode: vertical-lr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="5 9.5625 38 26.796875">ab</div><div c)html"
       u8R"html(lass=b rect="116 2 48 34.359375">cd</div><div rect="5 102 38 22.34375">ef</div><)html"
       u8R"html(div class=d rect="115 106.4375 38 17.90625">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; text-orientation: sideways; writing-mode: horizontal-tb; wid)html"
      u8R"html(th: 260px; height: 220px; grid: 100px 90px / 110px 120px; font: 16px/20px 'Liber)html"
      u8R"html(ation Sans'; place-items: baseline } .g > div { writing-mode: vertical-rl; paddi)html"
      u8R"html(ng: 3px 5px 2px 7px; border: solid; border-width: 1px 2px 3px 4px; margin: 2px 3)html"
      u8R"html(px 4px 5px } .b { font-size: 24px; line-height: 30px } .d { font-size: 8px; writ)html"
      u8R"html(ing-mode: vertical-lr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="69 9.5625 38 26.796875">ab</div><div )html"
       u8R"html(class=b rect="179 2 48 34.359375">cd</div><div rect="69 102 38 22.34375">ef</div)html"
       u8R"html(><div class=d rect="178 106.4375 38 17.90625">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; text-orientation: sideways; writing-mode: vertical-lr; width)html"
      u8R"html(: 260px; height: 220px; grid: 100px 90px / 110px 120px; font: 16px/20px 'Liberat)html"
      u8R"html(ion Sans'; place-items: last baseline } .g > div { writing-mode: horizontal-tb; )html"
      u8R"html(padding: 3px 5px 2px 7px; border: solid; border-width: 1px 2px 3px 4px; margin: )html"
      u8R"html(2px 3px 4px 5px } .b { font-size: 24px; line-height: 30px } .d { font-size: 8px;)html"
      u8R"html( writing-mode: vertical-lr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="53.640625 77 35.796875 29">ab</div><d)html"
       u8R"html(iv class=b rect="53.640625 186 43.359375 39">cd</div><div rect="155.65625 77 31.)html"
       u8R"html(34375 29">ef</div><div class=d rect="155.65625 197 26.90625 29">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; text-orientation: sideways; writing-mode: vertical-lr; width)html"
      u8R"html(: 260px; height: 220px; grid: 100px 90px / 110px 120px; font: 16px/20px 'Liberat)html"
      u8R"html(ion Sans'; place-items: last baseline } .g > div { writing-mode: vertical-lr; pa)html"
      u8R"html(dding: 3px 5px 2px 7px; border: solid; border-width: 1px 2px 3px 4px; margin: 2p)html"
      u8R"html(x 3px 4px 5px } .b { font-size: 24px; line-height: 30px } .d { font-size: 8px; w)html"
      u8R"html(riting-mode: vertical-lr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="51 79.203125 38 26.796875">ab</div><d)html"
       u8R"html(iv class=b rect="49 191.64062 48 34.359375">cd</div><div rect="149 83.65625 38 2)html"
       u8R"html(2.34375">ef</div><div class=d rect="146 208.09375 38 17.90625">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; text-orientation: sideways; writing-mode: vertical-lr; width)html"
      u8R"html(: 260px; height: 220px; grid: 100px 90px / 110px 120px; font: 16px/20px 'Liberat)html"
      u8R"html(ion Sans'; place-items: last baseline } .g > div { writing-mode: vertical-rl; pa)html"
      u8R"html(dding: 3px 5px 2px 7px; border: solid; border-width: 1px 2px 3px 4px; margin: 2p)html"
      u8R"html(x 3px 4px 5px } .b { font-size: 24px; line-height: 30px } .d { font-size: 8px; w)html"
      u8R"html(riting-mode: vertical-lr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="7 79.203125 38 26.796875">ab</div><di)html"
       u8R"html(v class=b rect="5 191.64062 48 34.359375">cd</div><div rect="108 83.65625 38 22.)html"
       u8R"html(34375">ef</div><div class=d rect="105 208.09375 38 17.90625">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; text-orientation: sideways; writing-mode: vertical-rl; width)html"
      u8R"html(: 260px; height: 220px; grid: 100px 90px / 110px 120px; font: 16px/20px 'Liberat)html"
      u8R"html(ion Sans'; place-items: last baseline } .g > div { writing-mode: horizontal-tb; )html"
      u8R"html(padding: 3px 5px 2px 7px; border: solid; border-width: 1px 2px 3px 4px; margin: )html"
      u8R"html(2px 3px 4px 5px } .b { font-size: 24px; line-height: 30px } .d { font-size: 8px;)html"
      u8R"html( writing-mode: vertical-lr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="165 77 35.796875 29">ab</div><div cla)html"
       u8R"html(ss=b rect="165 186 43.359375 39">cd</div><div rect="75 77 31.34375 29">ef</div><)html"
       u8R"html(div class=d rect="75 197 26.90625 29">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; text-orientation: sideways; writing-mode: vertical-rl; width)html"
      u8R"html(: 260px; height: 220px; grid: 100px 90px / 110px 120px; font: 16px/20px 'Liberat)html"
      u8R"html(ion Sans'; place-items: last baseline } .g > div { writing-mode: vertical-lr; pa)html"
      u8R"html(dding: 3px 5px 2px 7px; border: solid; border-width: 1px 2px 3px 4px; margin: 2p)html"
      u8R"html(x 3px 4px 5px } .b { font-size: 24px; line-height: 30px } .d { font-size: 8px; w)html"
      u8R"html(riting-mode: vertical-lr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="211 79.203125 38 26.796875">ab</div><)html"
       u8R"html(div class=b rect="209 191.64062 48 34.359375">cd</div><div rect="119 83.65625 38)html"
       u8R"html( 22.34375">ef</div><div class=d rect="116 208.09375 38 17.90625">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; text-orientation: sideways; writing-mode: vertical-rl; width)html"
      u8R"html(: 260px; height: 220px; grid: 100px 90px / 110px 120px; font: 16px/20px 'Liberat)html"
      u8R"html(ion Sans'; place-items: last baseline } .g > div { writing-mode: vertical-rl; pa)html"
      u8R"html(dding: 3px 5px 2px 7px; border: solid; border-width: 1px 2px 3px 4px; margin: 2p)html"
      u8R"html(x 3px 4px 5px } .b { font-size: 24px; line-height: 30px } .d { font-size: 8px; w)html"
      u8R"html(riting-mode: vertical-lr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="167 79.203125 38 26.796875">ab</div><)html"
       u8R"html(div class=b rect="165 191.64062 48 34.359375">cd</div><div rect="78 83.65625 38 )html"
       u8R"html(22.34375">ef</div><div class=d rect="75 208.09375 38 17.90625">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; text-orientation: sideways; writing-mode: horizontal-tb; wid)html"
      u8R"html(th: 260px; height: 220px; grid: 100px 90px / 110px 120px; font: 16px/20px 'Liber)html"
      u8R"html(ation Sans'; place-items: last baseline } .g > div { writing-mode: horizontal-tb)html"
      u8R"html(; padding: 3px 5px 2px 7px; border: solid; border-width: 1px 2px 3px 4px; margin)html"
      u8R"html(: 2px 3px 4px 5px } .b { font-size: 24px; line-height: 30px } .d { font-size: 8p)html"
      u8R"html(x; writing-mode: vertical-lr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="71.203125 65 35.796875 29">ab</div><d)html"
       u8R"html(iv class=b rect="183.64062 57 43.359375 39">cd</div><div rect="71.203125 154 31.)html"
       u8R"html(34375 29">ef</div><div class=d rect="183.64062 157 26.90625 29">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; text-orientation: sideways; writing-mode: horizontal-tb; wid)html"
      u8R"html(th: 260px; height: 220px; grid: 100px 90px / 110px 120px; font: 16px/20px 'Liber)html"
      u8R"html(ation Sans'; place-items: last baseline } .g > div { writing-mode: vertical-lr; )html"
      u8R"html(padding: 3px 5px 2px 7px; border: solid; border-width: 1px 2px 3px 4px; margin: )html"
      u8R"html(2px 3px 4px 5px } .b { font-size: 24px; line-height: 30px } .d { font-size: 8px;)html"
      u8R"html( writing-mode: vertical-lr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="69 69.203125 38 26.796875">ab</div><d)html"
       u8R"html(iv class=b rect="179 61.640625 48 34.359375">cd</div><div rect="69 163.65625 38 )html"
       u8R"html(22.34375">ef</div><div class=d rect="178 168.09375 38 17.90625">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; text-orientation: sideways; writing-mode: horizontal-tb; wid)html"
      u8R"html(th: 260px; height: 220px; grid: 100px 90px / 110px 120px; font: 16px/20px 'Liber)html"
      u8R"html(ation Sans'; place-items: last baseline } .g > div { writing-mode: vertical-rl; )html"
      u8R"html(padding: 3px 5px 2px 7px; border: solid; border-width: 1px 2px 3px 4px; margin: )html"
      u8R"html(2px 3px 4px 5px } .b { font-size: 24px; line-height: 30px } .d { font-size: 8px;)html"
      u8R"html( writing-mode: vertical-lr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="5 69.203125 38 26.796875">ab</div><di)html"
       u8R"html(v class=b rect="116 61.640625 48 34.359375">cd</div><div rect="5 163.65625 38 22)html"
       u8R"html(.34375">ef</div><div class=d rect="115 168.09375 38 17.90625">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(section { display: grid; width: 290px; font: 10px/10px 'Liberation Sans' } secti)html"
      u8R"html(on > div { border: 1px solid } section { grid-template-columns: auto auto; justi)html"
      u8R"html(fy-items: baseline } .s { direction: ltr; margin-right: 6px })html",
      {u8R"html(<section><div rect="20 0 7 12" style='margin-left: 20px'>x</div><div rect="150 0)html"
       u8R"html( 17 12">xxx</div><div rect="20 12 7 12">x</div><div class=s rect="150 12 7 12">x)html"
       u8R"html(</div></section>)html"});
    CheckBlockLayoutRects(
      u8R"html(section { display: grid; width: 290px; font: 10px/10px 'Liberation Sans' } secti)html"
      u8R"html(on > div { border: 1px solid } section { direction: rtl; grid-template-columns: )html"
      u8R"html(100px 100px; justify-items: baseline } .s { direction: rtl })html",
      {u8R"html(<section rect="0 0 290 24"><div rect="283 0 7 12">x</div><div rect="173 0 17 12")html"
       u8R"html(>xxx</div><div rect="283 12 7 12">x</div><div class=s rect="173 12 7 12">x</div>)html"
       u8R"html(</section>)html"});
    CheckBlockLayoutRects(
      u8R"html(section { display: grid; width: 290px; font: 10px/10px 'Liberation Sans' } secti)html"
      u8R"html(on > div { border: 1px solid } section { direction: rtl; grid-template-columns: )html"
      u8R"html(100px 100px; justify-items: last baseline } .s { direction: rtl })html",
      {u8R"html(<section rect="0 0 290 24"><div rect="190 0 7 12">x</div><div rect="90 0 17 12">)html"
       u8R"html(xxx</div><div rect="190 12 7 12">x</div><div class=s rect="90 12 7 12">x</div></)html"
       u8R"html(section>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; place-items: baseline; font: 16px/20px 'Liberation Sa)html"
      u8R"html(ns'; border: 2px solid } .b { font-size: 30px; line-height: 40px; padding: 6px })html"
      u8R"html( .g { grid: auto / auto } .b, .c {  })html",
      {u8R"html(<div rect="0 0 800 96"><div class=g rect="0 0 47.6875 96"><div rect="2 2 17.7968)html"
       u8R"html(75 20">ab</div><div class=b rect="2 22 43.6875 52">cd</div><div class=c rect="2 )html"
       u8R"html(74 13.34375 20">ef</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; place-items: baseline; font: 16px/20px 'Liberation Sa)html"
      u8R"html(ns'; border: 2px solid } .b { font-size: 30px; line-height: 40px; padding: 6px })html"
      u8R"html( .g { grid: 30px 30px / auto } .b, .c {  })html",
      {u8R"html(<div rect="0 0 800 84"><div class=g rect="0 0 47.6875 84"><div rect="2 2 17.7968)html"
       u8R"html(75 20">ab</div><div class=b rect="2 32 43.6875 52">cd</div><div class=c rect="2 )html"
       u8R"html(62 13.34375 20">ef</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; place-items: baseline; font: 16px/20px 'Liberation Sa)html"
      u8R"html(ns'; border: 2px solid } .b { font-size: 30px; line-height: 40px; padding: 6px })html"
      u8R"html( .g { grid: auto auto / 1fr } .b, .c {  })html",
      {u8R"html(<div rect="0 0 800 96"><div class=g rect="0 0 47.6875 96"><div rect="2 2 17.7968)html"
       u8R"html(75 20">ab</div><div class=b rect="2 22 43.6875 52">cd</div><div class=c rect="2 )html"
       u8R"html(74 13.34375 20">ef</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; place-items: baseline; font: 16px/20px 'Liberation Sa)html"
      u8R"html(ns'; border: 2px solid } .b { font-size: 30px; line-height: 40px; padding: 6px })html"
      u8R"html( .g { grid: auto auto / minmax(min-content,50px) } .b, .c {  })html",
      {u8R"html(<div rect="0 0 800 96"><div class=g rect="0 0 54 96"><div rect="2 2 17.796875 20)html"
       u8R"html(">ab</div><div class=b rect="2 22 43.6875 52">cd</div><div class=c rect="2 74 13)html"
       u8R"html(.34375 20">ef</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; place-items: baseline; font: 16px/20px 'Liberation Sa)html"
      u8R"html(ns'; border: 2px solid } .b { font-size: 30px; line-height: 40px; padding: 6px })html"
      u8R"html( .g { grid: auto auto / auto auto; place-items: last baseline } .b, .c {  })html",
      {u8R"html(<div rect="0 0 800 76"><div class=g rect="0 0 65.484375 76"><div rect="2 23 17.7)html"
       u8R"html(96875 20">ab</div><div class=b rect="19.796875 2 43.6875 52">cd</div><div class=)html"
       u8R"html(c rect="2 54 13.34375 20">ef</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; place-items: baseline; font: 16px/20px 'Liberation Sa)html"
      u8R"html(ns'; border: 2px solid } .b { font-size: 30px; line-height: 40px; padding: 6px })html"
      u8R"html( .g { grid: auto / auto } .b, .c { writing-mode: vertical-lr })html",
      {u8R"html(<div rect="0 0 800 81.03125"><div class=g rect="0 0 56 81.03125"><div rect="28 2)html"
       u8R"html( 17.796875 20">ab</div><div class=b rect="2 22 52 43.6875">cd</div><div class=c )html"
       u8R"html(rect="18 65.6875 20 13.34375">ef</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; place-items: baseline; font: 16px/20px 'Liberation Sa)html"
      u8R"html(ns'; border: 2px solid } .b { font-size: 30px; line-height: 40px; padding: 6px })html"
      u8R"html( .g { grid: 30px 30px / auto } .b, .c { writing-mode: vertical-lr })html",
      {u8R"html(<div rect="0 0 800 77.34375"><div class=g rect="0 0 56 77.34375"><div rect="28 2)html"
       u8R"html( 17.796875 20">ab</div><div class=b rect="2 32 52 43.6875">cd</div><div class=c )html"
       u8R"html(rect="18 62 20 13.34375">ef</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; place-items: baseline; font: 16px/20px 'Liberation Sa)html"
      u8R"html(ns'; border: 2px solid } .b { font-size: 30px; line-height: 40px; padding: 6px })html"
      u8R"html( .g { grid: auto auto / 1fr } .b, .c { writing-mode: vertical-lr })html",
      {u8R"html(<div rect="0 0 800 81.03125"><div class=g rect="0 0 56 81.03125"><div rect="28 2)html"
       u8R"html( 17.796875 20">ab</div><div class=b rect="2 22 52 43.6875">cd</div><div class=c )html"
       u8R"html(rect="18 65.6875 20 13.34375">ef</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; place-items: baseline; font: 16px/20px 'Liberation Sa)html"
      u8R"html(ns'; border: 2px solid } .b { font-size: 30px; line-height: 40px; padding: 6px })html"
      u8R"html( .g { grid: auto auto / minmax(min-content,50px) } .b, .c { writing-mode: vertic)html"
      u8R"html(al-lr })html",
      {u8R"html(<div rect="0 0 800 81.03125"><div class=g rect="0 0 56 81.03125"><div rect="28 2)html"
       u8R"html( 17.796875 20">ab</div><div class=b rect="2 22 52 43.6875">cd</div><div class=c )html"
       u8R"html(rect="18 65.6875 20 13.34375">ef</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; place-items: baseline; font: 16px/20px 'Liberation Sa)html"
      u8R"html(ns'; border: 2px solid } .b { font-size: 30px; line-height: 40px; padding: 6px })html"
      u8R"html( .g { grid: auto auto / auto auto; place-items: last baseline } .b, .c { writing)html"
      u8R"html(-mode: vertical-lr })html",
      {u8R"html(<div rect="0 0 800 66.03125"><div class=g rect="0 0 83.796875 66.03125"><div rec)html"
       u8R"html(t="12 30.6875 17.796875 20">ab</div><div class=b rect="29.796875 2 52 43.6875">c)html"
       u8R"html(d</div><div class=c rect="2 50.6875 20 13.34375">ef</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; place-items: baseline; font: 16px/20px 'Liberation Sa)html"
      u8R"html(ns'; border: 2px solid } .b { font-size: 30px; line-height: 40px; padding: 6px })html"
      u8R"html( .g { grid: auto / auto } .b, .c { writing-mode: vertical-rl })html",
      {u8R"html(<div rect="0 0 800 81.03125"><div class=g rect="0 0 56 81.03125"><div rect="2 2 )html"
       u8R"html(17.796875 20">ab</div><div class=b rect="2 22 52 43.6875">cd</div><div class=c r)html"
       u8R"html(ect="18 65.6875 20 13.34375">ef</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; place-items: baseline; font: 16px/20px 'Liberation Sa)html"
      u8R"html(ns'; border: 2px solid } .b { font-size: 30px; line-height: 40px; padding: 6px })html"
      u8R"html( .g { grid: 30px 30px / auto } .b, .c { writing-mode: vertical-rl })html",
      {u8R"html(<div rect="0 0 800 77.34375"><div class=g rect="0 0 56 77.34375"><div rect="2 2 )html"
       u8R"html(17.796875 20">ab</div><div class=b rect="2 32 52 43.6875">cd</div><div class=c r)html"
       u8R"html(ect="18 62 20 13.34375">ef</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; place-items: baseline; font: 16px/20px 'Liberation Sa)html"
      u8R"html(ns'; border: 2px solid } .b { font-size: 30px; line-height: 40px; padding: 6px })html"
      u8R"html( .g { grid: auto auto / 1fr } .b, .c { writing-mode: vertical-rl })html",
      {u8R"html(<div rect="0 0 800 81.03125"><div class=g rect="0 0 56 81.03125"><div rect="2 2 )html"
       u8R"html(17.796875 20">ab</div><div class=b rect="2 22 52 43.6875">cd</div><div class=c r)html"
       u8R"html(ect="18 65.6875 20 13.34375">ef</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; place-items: baseline; font: 16px/20px 'Liberation Sa)html"
      u8R"html(ns'; border: 2px solid } .b { font-size: 30px; line-height: 40px; padding: 6px })html"
      u8R"html( .g { grid: auto auto / minmax(min-content,50px) } .b, .c { writing-mode: vertic)html"
      u8R"html(al-rl })html",
      {u8R"html(<div rect="0 0 800 81.03125"><div class=g rect="0 0 56 81.03125"><div rect="2 2 )html"
       u8R"html(17.796875 20">ab</div><div class=b rect="2 22 52 43.6875">cd</div><div class=c r)html"
       u8R"html(ect="18 65.6875 20 13.34375">ef</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; place-items: baseline; font: 16px/20px 'Liberation Sa)html"
      u8R"html(ns'; border: 2px solid } .b { font-size: 30px; line-height: 40px; padding: 6px })html"
      u8R"html( .g { grid: auto auto / auto auto; place-items: last baseline } .b, .c { writing)html"
      u8R"html(-mode: vertical-rl })html",
      {u8R"html(<div rect="0 0 800 66.03125"><div class=g rect="0 0 76 66.03125"><div rect="4.20)html"
       u8R"html(3125 30.6875 17.796875 20">ab</div><div class=b rect="22 2 52 43.6875">cd</div><)html"
       u8R"html(div class=c rect="2 50.6875 20 13.34375">ef</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.item { border-width: 2px 5px 3px 4px; border-style: solid; padding: 6px 3px 7px)html"
      u8R"html( 8px; margin: 10px 6px 4px 12px } .a { font-size: 24px } .b { font-size: 32px } )html"
      u8R"html(.d { font-size: 48px } .e { font-size: 64px } .g { display: grid; float: left; t)html"
      u8R"html(ext-orientation: sideways; font-family: 'Liberation Sans'; line-height: 1; align)html"
      u8R"html(-items: baseline; justify-items: baseline; place-content: start; writing-mode: v)html"
      u8R"html(ertical-lr; width: 350px } .b, .e { writing-mode: horizontal-tb })html",
      {u8R"html(<div rect="0 0 800 0"><div class=g rect="0 0 350 96"><div class='item a' rect="1)html"
       u8R"html(2 40.640625 44 31.359375">e</div><div class='item b' rect="74 37 37.796875 50">e)html"
       u8R"html(</div><div class='item d' rect="129.79688 27.296875 68 44.703125">e</div><div cl)html"
       u8R"html(ass='item e' rect="215.79688 10 55.59375 82">e</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.item { border-width: 2px 5px 3px 4px; border-style: solid; padding: 6px 3px 7px)html"
      u8R"html( 8px; margin: 10px 6px 4px 12px } .a { font-size: 24px } .b { font-size: 32px } )html"
      u8R"html(.d { font-size: 48px } .e { font-size: 64px } .g { display: grid; float: left; t)html"
      u8R"html(ext-orientation: sideways; font-family: 'Liberation Sans'; line-height: 1; align)html"
      u8R"html(-items: baseline; justify-items: baseline; place-content: start; writing-mode: v)html"
      u8R"html(ertical-rl; width: 350px } .b, .e { writing-mode: horizontal-tb })html",
      {u8R"html(<div rect="0 0 800 0"><div class=g rect="0 0 350 96"><div class='item a' rect="3)html"
       u8R"html(00 40.640625 44 31.359375">e</div><div class='item b' rect="244.20312 37 37.7968)html"
       u8R"html(75 50">e</div><div class='item d' rect="158.20312 27.296875 68 44.703125">e</div)html"
       u8R"html(><div class='item e' rect="84.609375 10 55.59375 82">e</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.item { border-width: 2px 5px 3px 4px; border-style: solid; padding: 6px 3px 7px)html"
      u8R"html( 8px; margin: 10px 6px 4px 12px } .a { font-size: 24px } .b { font-size: 32px } )html"
      u8R"html(.d { font-size: 48px } .e { font-size: 64px } .g { display: grid; float: left; t)html"
      u8R"html(ext-orientation: sideways; font-family: 'Liberation Sans'; line-height: 1; align)html"
      u8R"html(-items: baseline; justify-items: baseline; place-content: start; writing-mode: h)html"
      u8R"html(orizontal-tb; height: 350px } .b, .e { writing-mode: vertical-rl })html",
      {u8R"html(<div rect="0 0 800 0"><div class=g rect="0 0 102 350"><div class='item a' rect=")html"
       u8R"html(12 10 33.359375 42">e</div><div class='item b' rect="17 66 52 35.796875">e</div>)html"
       u8R"html(<div class='item d' rect="12 115.796875 46.703125 66">e</div><div class='item e')html"
       u8R"html( rect="12 195.79688 84 53.59375">e</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.item { border-width: 2px 5px 3px 4px; border-style: solid; padding: 6px 3px 7px)html"
      u8R"html( 8px; margin: 10px 6px 4px 12px } .a { font-size: 24px } .b { font-size: 32px } )html"
      u8R"html(.d { font-size: 48px } .e { font-size: 64px } .g { display: grid; float: left; t)html"
      u8R"html(ext-orientation: sideways; font-family: 'Liberation Sans'; line-height: 1; align)html"
      u8R"html(-items: baseline; justify-items: baseline; place-content: start; writing-mode: h)html"
      u8R"html(orizontal-tb; height: 350px } .b, .e { writing-mode: vertical-lr })html",
      {u8R"html(<div rect="0 0 800 0"><div class=g rect="0 0 102 350"><div class='item a' rect=")html"
       u8R"html(34 10 33.359375 42">e</div><div class='item b' rect="17 66 52 35.796875">e</div>)html"
       u8R"html(<div class='item d' rect="34 115.796875 46.703125 66">e</div><div class='item e')html"
       u8R"html( rect="12 195.79688 84 53.59375">e</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; writing-mode: horizontal-tb; direction: ltr; place-items: ba)html"
      u8R"html(seline; grid: 100px / 120px; width: 150px; height: 150px; font: 16px/20px 'Liber)html"
      u8R"html(ation Sans' } .a { writing-mode: horizontal-tb; direction: ltr; padding: 3px 5px)html"
      u8R"html( 6px 8px })html",
      {u8R"html(<div class=g rect="0 0 150 150"><div class=a rect="0 0 30.796875 29">ab</div></d)html"
       u8R"html(iv>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; writing-mode: horizontal-tb; direction: ltr; place-items: ba)html"
      u8R"html(seline; grid: 100px / 120px; width: 150px; height: 150px; font: 16px/20px 'Liber)html"
      u8R"html(ation Sans' } .a { writing-mode: vertical-lr; direction: ltr; padding: 3px 5px 6)html"
      u8R"html(px 8px })html",
      {u8R"html(<div class=g rect="0 0 150 150"><div class=a rect="0 0 33 26.796875">ab</div></d)html"
       u8R"html(iv>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; writing-mode: horizontal-tb; direction: ltr; place-items: ba)html"
      u8R"html(seline; grid: 100px / 120px; width: 150px; height: 150px; font: 16px/20px 'Liber)html"
      u8R"html(ation Sans' } .a { writing-mode: vertical-rl; direction: ltr; padding: 3px 5px 6)html"
      u8R"html(px 8px })html",
      {u8R"html(<div class=g rect="0 0 150 150"><div class=a rect="87 0 33 26.796875">ab</div></)html"
       u8R"html(div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; writing-mode: horizontal-tb; direction: rtl; place-items: ba)html"
      u8R"html(seline; grid: 100px / 120px; width: 150px; height: 150px; font: 16px/20px 'Liber)html"
      u8R"html(ation Sans' } .a { writing-mode: horizontal-tb; direction: rtl; padding: 3px 5px)html"
      u8R"html( 6px 8px })html",
      {u8R"html(<div class=g rect="0 0 150 150"><div class=a rect="119.203125 0 30.796875 29">ab)html"
       u8R"html(</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; writing-mode: horizontal-tb; direction: rtl; place-items: ba)html"
      u8R"html(seline; grid: 100px / 120px; width: 150px; height: 150px; font: 16px/20px 'Liber)html"
      u8R"html(ation Sans' } .a { writing-mode: vertical-lr; direction: ltr; padding: 3px 5px 6)html"
      u8R"html(px 8px })html",
      {u8R"html(<div class=g rect="0 0 150 150"><div class=a rect="30 0 33 26.796875">ab</div></)html"
       u8R"html(div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; writing-mode: horizontal-tb; direction: rtl; place-items: ba)html"
      u8R"html(seline; grid: 100px / 120px; width: 150px; height: 150px; font: 16px/20px 'Liber)html"
      u8R"html(ation Sans' } .a { writing-mode: vertical-rl; direction: ltr; padding: 3px 5px 6)html"
      u8R"html(px 8px })html",
      {u8R"html(<div class=g rect="0 0 150 150"><div class=a rect="117 0 33 26.796875">ab</div><)html"
       u8R"html(/div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; writing-mode: vertical-lr; direction: ltr; place-items: base)html"
      u8R"html(line; grid: 100px / 120px; width: 150px; height: 150px; font: 16px/20px 'Liberat)html"
      u8R"html(ion Sans' } .a { writing-mode: horizontal-tb; direction: ltr; padding: 3px 5px 6)html"
      u8R"html(px 8px })html",
      {u8R"html(<div class=g rect="0 0 150 150"><div class=a rect="0 0 30.796875 29">ab</div></d)html"
       u8R"html(iv>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; writing-mode: vertical-lr; direction: ltr; place-items: base)html"
      u8R"html(line; grid: 100px / 120px; width: 150px; height: 150px; font: 16px/20px 'Liberat)html"
      u8R"html(ion Sans' } .a { writing-mode: vertical-lr; direction: ltr; padding: 3px 5px 6px)html"
      u8R"html( 8px })html",
      {u8R"html(<div class=g rect="0 0 150 150"><div class=a rect="0 0 33 26.796875">ab</div></d)html"
       u8R"html(iv>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; writing-mode: vertical-lr; direction: ltr; place-items: base)html"
      u8R"html(line; grid: 100px / 120px; width: 150px; height: 150px; font: 16px/20px 'Liberat)html"
      u8R"html(ion Sans' } .a { writing-mode: vertical-rl; direction: ltr; padding: 3px 5px 6px)html"
      u8R"html( 8px })html",
      {u8R"html(<div class=g rect="0 0 150 150"><div class=a rect="67 0 33 26.796875">ab</div></)html"
       u8R"html(div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; writing-mode: vertical-lr; direction: rtl; place-items: base)html"
      u8R"html(line; grid: 100px / 120px; width: 150px; height: 150px; font: 16px/20px 'Liberat)html"
      u8R"html(ion Sans' } .a { writing-mode: horizontal-tb; direction: ltr; padding: 3px 5px 6)html"
      u8R"html(px 8px })html",
      {u8R"html(<div class=g rect="0 0 150 150"><div class=a rect="0 30 30.796875 29">ab</div></)html"
       u8R"html(div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; writing-mode: vertical-lr; direction: rtl; place-items: base)html"
      u8R"html(line; grid: 100px / 120px; width: 150px; height: 150px; font: 16px/20px 'Liberat)html"
      u8R"html(ion Sans' } .a { writing-mode: vertical-lr; direction: ltr; padding: 3px 5px 6px)html"
      u8R"html( 8px })html",
      {u8R"html(<div class=g rect="0 0 150 150"><div class=a rect="0 30 33 26.796875">ab</div></)html"
       u8R"html(div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; writing-mode: vertical-lr; direction: rtl; place-items: base)html"
      u8R"html(line; grid: 100px / 120px; width: 150px; height: 150px; font: 16px/20px 'Liberat)html"
      u8R"html(ion Sans' } .a { writing-mode: vertical-rl; direction: ltr; padding: 3px 5px 6px)html"
      u8R"html( 8px })html",
      {u8R"html(<div class=g rect="0 0 150 150"><div class=a rect="67 30 33 26.796875">ab</div><)html"
       u8R"html(/div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; writing-mode: vertical-rl; direction: ltr; place-items: base)html"
      u8R"html(line; grid: 100px / 120px; width: 150px; height: 150px; font: 16px/20px 'Liberat)html"
      u8R"html(ion Sans' } .a { writing-mode: horizontal-tb; direction: rtl; padding: 3px 5px 6)html"
      u8R"html(px 8px })html",
      {u8R"html(<div class=g rect="0 0 150 150"><div class=a rect="119.203125 0 30.796875 29">ab)html"
       u8R"html(</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; writing-mode: vertical-rl; direction: ltr; place-items: base)html"
      u8R"html(line; grid: 100px / 120px; width: 150px; height: 150px; font: 16px/20px 'Liberat)html"
      u8R"html(ion Sans' } .a { writing-mode: vertical-lr; direction: ltr; padding: 3px 5px 6px)html"
      u8R"html( 8px })html",
      {u8R"html(<div class=g rect="0 0 150 150"><div class=a rect="50 0 33 26.796875">ab</div></)html"
       u8R"html(div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; writing-mode: vertical-rl; direction: ltr; place-items: base)html"
      u8R"html(line; grid: 100px / 120px; width: 150px; height: 150px; font: 16px/20px 'Liberat)html"
      u8R"html(ion Sans' } .a { writing-mode: vertical-rl; direction: ltr; padding: 3px 5px 6px)html"
      u8R"html( 8px })html",
      {u8R"html(<div class=g rect="0 0 150 150"><div class=a rect="117 0 33 26.796875">ab</div><)html"
       u8R"html(/div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; writing-mode: vertical-rl; direction: rtl; place-items: base)html"
      u8R"html(line; grid: 100px / 120px; width: 150px; height: 150px; font: 16px/20px 'Liberat)html"
      u8R"html(ion Sans' } .a { writing-mode: horizontal-tb; direction: rtl; padding: 3px 5px 6)html"
      u8R"html(px 8px })html",
      {u8R"html(<div class=g rect="0 0 150 150"><div class=a rect="119.203125 30 30.796875 29">a)html"
       u8R"html(b</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; writing-mode: vertical-rl; direction: rtl; place-items: base)html"
      u8R"html(line; grid: 100px / 120px; width: 150px; height: 150px; font: 16px/20px 'Liberat)html"
      u8R"html(ion Sans' } .a { writing-mode: vertical-lr; direction: ltr; padding: 3px 5px 6px)html"
      u8R"html( 8px })html",
      {u8R"html(<div class=g rect="0 0 150 150"><div class=a rect="50 30 33 26.796875">ab</div><)html"
       u8R"html(/div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; writing-mode: vertical-rl; direction: rtl; place-items: base)html"
      u8R"html(line; grid: 100px / 120px; width: 150px; height: 150px; font: 16px/20px 'Liberat)html"
      u8R"html(ion Sans' } .a { writing-mode: vertical-rl; direction: ltr; padding: 3px 5px 6px)html"
      u8R"html( 8px })html",
      {u8R"html(<div class=g rect="0 0 150 150"><div class=a rect="117 30 33 26.796875">ab</div>)html"
       u8R"html(</div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; writing-mode: horizontal-tb; direction: ltr; place-items: la)html"
      u8R"html(st baseline; grid: 100px / 120px; width: 150px; height: 150px; font: 16px/20px ')html"
      u8R"html(Liberation Sans' } .a { writing-mode: horizontal-tb; direction: ltr; padding: 3p)html"
      u8R"html(x 5px 6px 8px })html",
      {u8R"html(<div class=g rect="0 0 150 150"><div class=a rect="89.203125 71 30.796875 29">ab)html"
       u8R"html(</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; writing-mode: horizontal-tb; direction: ltr; place-items: la)html"
      u8R"html(st baseline; grid: 100px / 120px; width: 150px; height: 150px; font: 16px/20px ')html"
      u8R"html(Liberation Sans' } .a { writing-mode: vertical-lr; direction: ltr; padding: 3px )html"
      u8R"html(5px 6px 8px })html",
      {u8R"html(<div class=g rect="0 0 150 150"><div class=a rect="87 73.203125 33 26.796875">ab)html"
       u8R"html(</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; writing-mode: horizontal-tb; direction: ltr; place-items: la)html"
      u8R"html(st baseline; grid: 100px / 120px; width: 150px; height: 150px; font: 16px/20px ')html"
      u8R"html(Liberation Sans' } .a { writing-mode: vertical-rl; direction: ltr; padding: 3px )html"
      u8R"html(5px 6px 8px })html",
      {u8R"html(<div class=g rect="0 0 150 150"><div class=a rect="0 73.203125 33 26.796875">ab<)html"
       u8R"html(/div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; writing-mode: horizontal-tb; direction: rtl; place-items: la)html"
      u8R"html(st baseline; grid: 100px / 120px; width: 150px; height: 150px; font: 16px/20px ')html"
      u8R"html(Liberation Sans' } .a { writing-mode: horizontal-tb; direction: rtl; padding: 3p)html"
      u8R"html(x 5px 6px 8px })html",
      {u8R"html(<div class=g rect="0 0 150 150"><div class=a rect="30 71 30.796875 29">ab</div><)html"
       u8R"html(/div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; writing-mode: horizontal-tb; direction: rtl; place-items: la)html"
      u8R"html(st baseline; grid: 100px / 120px; width: 150px; height: 150px; font: 16px/20px ')html"
      u8R"html(Liberation Sans' } .a { writing-mode: vertical-lr; direction: ltr; padding: 3px )html"
      u8R"html(5px 6px 8px })html",
      {u8R"html(<div class=g rect="0 0 150 150"><div class=a rect="117 73.203125 33 26.796875">a)html"
       u8R"html(b</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; writing-mode: horizontal-tb; direction: rtl; place-items: la)html"
      u8R"html(st baseline; grid: 100px / 120px; width: 150px; height: 150px; font: 16px/20px ')html"
      u8R"html(Liberation Sans' } .a { writing-mode: vertical-rl; direction: ltr; padding: 3px )html"
      u8R"html(5px 6px 8px })html",
      {u8R"html(<div class=g rect="0 0 150 150"><div class=a rect="30 73.203125 33 26.796875">ab)html"
       u8R"html(</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; writing-mode: vertical-lr; direction: ltr; place-items: last)html"
      u8R"html( baseline; grid: 100px / 120px; width: 150px; height: 150px; font: 16px/20px 'Li)html"
      u8R"html(beration Sans' } .a { writing-mode: horizontal-tb; direction: ltr; padding: 3px )html"
      u8R"html(5px 6px 8px })html",
      {u8R"html(<div class=g rect="0 0 150 150"><div class=a rect="69.203125 91 30.796875 29">ab)html"
       u8R"html(</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; writing-mode: vertical-lr; direction: ltr; place-items: last)html"
      u8R"html( baseline; grid: 100px / 120px; width: 150px; height: 150px; font: 16px/20px 'Li)html"
      u8R"html(beration Sans' } .a { writing-mode: vertical-lr; direction: ltr; padding: 3px 5p)html"
      u8R"html(x 6px 8px })html",
      {u8R"html(<div class=g rect="0 0 150 150"><div class=a rect="67 93.203125 33 26.796875">ab)html"
       u8R"html(</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; writing-mode: vertical-lr; direction: ltr; place-items: last)html"
      u8R"html( baseline; grid: 100px / 120px; width: 150px; height: 150px; font: 16px/20px 'Li)html"
      u8R"html(beration Sans' } .a { writing-mode: vertical-rl; direction: ltr; padding: 3px 5p)html"
      u8R"html(x 6px 8px })html",
      {u8R"html(<div class=g rect="0 0 150 150"><div class=a rect="0 93.203125 33 26.796875">ab<)html"
       u8R"html(/div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; writing-mode: vertical-lr; direction: rtl; place-items: last)html"
      u8R"html( baseline; grid: 100px / 120px; width: 150px; height: 150px; font: 16px/20px 'Li)html"
      u8R"html(beration Sans' } .a { writing-mode: horizontal-tb; direction: ltr; padding: 3px )html"
      u8R"html(5px 6px 8px })html",
      {u8R"html(<div class=g rect="0 0 150 150"><div class=a rect="69.203125 121 30.796875 29">a)html"
       u8R"html(b</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; writing-mode: vertical-lr; direction: rtl; place-items: last)html"
      u8R"html( baseline; grid: 100px / 120px; width: 150px; height: 150px; font: 16px/20px 'Li)html"
      u8R"html(beration Sans' } .a { writing-mode: vertical-lr; direction: ltr; padding: 3px 5p)html"
      u8R"html(x 6px 8px })html",
      {u8R"html(<div class=g rect="0 0 150 150"><div class=a rect="67 123.203125 33 26.796875">a)html"
       u8R"html(b</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; writing-mode: vertical-lr; direction: rtl; place-items: last)html"
      u8R"html( baseline; grid: 100px / 120px; width: 150px; height: 150px; font: 16px/20px 'Li)html"
      u8R"html(beration Sans' } .a { writing-mode: vertical-rl; direction: ltr; padding: 3px 5p)html"
      u8R"html(x 6px 8px })html",
      {u8R"html(<div class=g rect="0 0 150 150"><div class=a rect="0 123.203125 33 26.796875">ab)html"
       u8R"html(</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; writing-mode: vertical-rl; direction: ltr; place-items: last)html"
      u8R"html( baseline; grid: 100px / 120px; width: 150px; height: 150px; font: 16px/20px 'Li)html"
      u8R"html(beration Sans' } .a { writing-mode: horizontal-tb; direction: rtl; padding: 3px )html"
      u8R"html(5px 6px 8px })html",
      {u8R"html(<div class=g rect="0 0 150 150"><div class=a rect="50 91 30.796875 29">ab</div><)html"
       u8R"html(/div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; writing-mode: vertical-rl; direction: ltr; place-items: last)html"
      u8R"html( baseline; grid: 100px / 120px; width: 150px; height: 150px; font: 16px/20px 'Li)html"
      u8R"html(beration Sans' } .a { writing-mode: vertical-lr; direction: ltr; padding: 3px 5p)html"
      u8R"html(x 6px 8px })html",
      {u8R"html(<div class=g rect="0 0 150 150"><div class=a rect="117 93.203125 33 26.796875">a)html"
       u8R"html(b</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; writing-mode: vertical-rl; direction: ltr; place-items: last)html"
      u8R"html( baseline; grid: 100px / 120px; width: 150px; height: 150px; font: 16px/20px 'Li)html"
      u8R"html(beration Sans' } .a { writing-mode: vertical-rl; direction: ltr; padding: 3px 5p)html"
      u8R"html(x 6px 8px })html",
      {u8R"html(<div class=g rect="0 0 150 150"><div class=a rect="50 93.203125 33 26.796875">ab)html"
       u8R"html(</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; writing-mode: vertical-rl; direction: rtl; place-items: last)html"
      u8R"html( baseline; grid: 100px / 120px; width: 150px; height: 150px; font: 16px/20px 'Li)html"
      u8R"html(beration Sans' } .a { writing-mode: horizontal-tb; direction: rtl; padding: 3px )html"
      u8R"html(5px 6px 8px })html",
      {u8R"html(<div class=g rect="0 0 150 150"><div class=a rect="50 121 30.796875 29">ab</div>)html"
       u8R"html(</div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; writing-mode: vertical-rl; direction: rtl; place-items: last)html"
      u8R"html( baseline; grid: 100px / 120px; width: 150px; height: 150px; font: 16px/20px 'Li)html"
      u8R"html(beration Sans' } .a { writing-mode: vertical-lr; direction: ltr; padding: 3px 5p)html"
      u8R"html(x 6px 8px })html",
      {u8R"html(<div class=g rect="0 0 150 150"><div class=a rect="117 123.203125 33 26.796875">)html"
       u8R"html(ab</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; writing-mode: vertical-rl; direction: rtl; place-items: last)html"
      u8R"html( baseline; grid: 100px / 120px; width: 150px; height: 150px; font: 16px/20px 'Li)html"
      u8R"html(beration Sans' } .a { writing-mode: vertical-rl; direction: ltr; padding: 3px 5p)html"
      u8R"html(x 6px 8px })html",
      {u8R"html(<div class=g rect="0 0 150 150"><div class=a rect="50 123.203125 33 26.796875">a)html"
       u8R"html(b</div></div>)html"});
    // An item running the other way from the grid starts at its own start side, and shares its baseline with
    // others that do; Chrome goes by the grid's.
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: horizontal-tb; direction: rtl;)html"
      u8R"html( place-items: baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; bor)html"
      u8R"html(der-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; line)html"
      u8R"html(-height: 30px } .d { font-size: 8px } .g > div { writing-mode: horizontal-tb; di)html"
      u8R"html(rection: ltr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="155 10 35.796875 29">ab</div><div cla)html"
       u8R"html(ss=b rect="35 2 43.359375 39">cd</div><div rect="155 102 31.34375 29">ef</div><d)html"
       u8R"html(iv class=d rect="35 105 26.90625 29">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: horizontal-tb; direction: rtl;)html"
      u8R"html( place-items: last baseline } .g > div { padding: 3px 5px 2px 7px; border: solid)html"
      u8R"html(; border-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px;)html"
      u8R"html( line-height: 30px } .d { font-size: 8px } .g > div { writing-mode: horizontal-t)html"
      u8R"html(b; direction: ltr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="221.20312 65 35.796875 29">ab</div><d)html"
       u8R"html(iv class=b rect="103.640625 57 43.359375 39">cd</div><div rect="221.20312 154 31)html"
       u8R"html(.34375 29">ef</div><div class=d rect="103.640625 157 26.90625 29">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; place-items: baseline } .g > div { padding: )html"
      u8R"html(3px 5px 2px 7px; border: solid; border-width: 1px 2px 3px 4px; margin: 2px 3px 4)html"
      u8R"html(px 5px } .b { font-size: 24px; line-height: 30px } .d { font-size: 8px } .b { di)html"
      u8R"html(rection: rtl } .c { margin-left: auto })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="5 10 35.796875 29">ab</div><div class)html"
       u8R"html(=b rect="183.64062 2 43.359375 39">cd</div><div class=c rect="5 102 31.34375 29")html"
       u8R"html(>ef</div><div class=d rect="115 105 26.90625 29">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; place-items: last baseline } .g > div { padd)html"
      u8R"html(ing: 3px 5px 2px 7px; border: solid; border-width: 1px 2px 3px 4px; margin: 2px )html"
      u8R"html(3px 4px 5px } .b { font-size: 24px; line-height: 30px } .d { font-size: 8px } .b)html"
      u8R"html( { direction: rtl } .c { margin-left: auto })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="71.203125 65 35.796875 29">ab</div><d)html"
       u8R"html(iv class=b rect="115 57 43.359375 39">cd</div><div class=c rect="71.203125 154 3)html"
       u8R"html(1.34375 29">ef</div><div class=d rect="200.09375 157 26.90625 29">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(section { display: grid; width: 290px; font: 10px/10px 'Liberation Sans' } secti)html"
      u8R"html(on > div { border: 1px solid } section { grid-template-columns: auto auto; justi)html"
      u8R"html(fy-items: baseline } .s { direction: rtl; margin-right: 6px })html",
      {u8R"html(<section><div rect="20 0 7 12" style='margin-left: 20px'>x</div><div rect="150 0)html"
       u8R"html( 17 12">xxx</div><div rect="20 12 7 12">x</div><div class=s rect="277 12 7 12">x)html"
       u8R"html(</div></section>)html"});
    CheckBlockLayoutRects(
      u8R"html(section { display: grid; width: 290px; font: 10px/10px 'Liberation Sans' } secti)html"
      u8R"html(on > div { border: 1px solid } section { grid-template-columns: 100px 100px; jus)html"
      u8R"html(tify-items: baseline } .s { direction: rtl })html",
      {u8R"html(<section rect="0 0 290 24"><div rect="0 0 7 12">x</div><div rect="100 0 17 12">x)html"
       u8R"html(xx</div><div rect="0 12 7 12">x</div><div class=s rect="193 12 7 12">x</div></se)html"
       u8R"html(ction>)html"});
    CheckBlockLayoutRects(
      u8R"html(section { display: grid; width: 290px; font: 10px/10px 'Liberation Sans' } secti)html"
      u8R"html(on > div { border: 1px solid } section { grid-template-columns: 100px 100px; jus)html"
      u8R"html(tify-items: last baseline } .s { direction: rtl })html",
      {u8R"html(<section rect="0 0 290 24"><div rect="93 0 7 12">x</div><div rect="183 0 17 12">)html"
       u8R"html(xxx</div><div rect="93 12 7 12">x</div><div class=s rect="100 12 7 12">x</div></)html"
       u8R"html(section>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; writing-mode: horizontal-tb; direction: ltr; place-items: ba)html"
      u8R"html(seline; grid: 100px / 120px; width: 150px; height: 150px; font: 16px/20px 'Liber)html"
      u8R"html(ation Sans' } .a { writing-mode: horizontal-tb; direction: rtl; padding: 3px 5px)html"
      u8R"html( 6px 8px })html",
      {u8R"html(<div class=g rect="0 0 150 150"><div class=a rect="89.203125 0 30.796875 29">ab<)html"
       u8R"html(/div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; writing-mode: horizontal-tb; direction: ltr; place-items: ba)html"
      u8R"html(seline; grid: 100px / 120px; width: 150px; height: 150px; font: 16px/20px 'Liber)html"
      u8R"html(ation Sans' } .a { writing-mode: vertical-lr; direction: rtl; padding: 3px 5px 6)html"
      u8R"html(px 8px })html",
      {u8R"html(<div class=g rect="0 0 150 150"><div class=a rect="0 73.203125 33 26.796875">ab<)html"
       u8R"html(/div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; writing-mode: horizontal-tb; direction: ltr; place-items: ba)html"
      u8R"html(seline; grid: 100px / 120px; width: 150px; height: 150px; font: 16px/20px 'Liber)html"
      u8R"html(ation Sans' } .a { writing-mode: vertical-rl; direction: rtl; padding: 3px 5px 6)html"
      u8R"html(px 8px })html",
      {u8R"html(<div class=g rect="0 0 150 150"><div class=a rect="87 73.203125 33 26.796875">ab)html"
       u8R"html(</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; writing-mode: horizontal-tb; direction: rtl; place-items: ba)html"
      u8R"html(seline; grid: 100px / 120px; width: 150px; height: 150px; font: 16px/20px 'Liber)html"
      u8R"html(ation Sans' } .a { writing-mode: horizontal-tb; direction: ltr; padding: 3px 5px)html"
      u8R"html( 6px 8px })html",
      {u8R"html(<div class=g rect="0 0 150 150"><div class=a rect="30 0 30.796875 29">ab</div></)html"
       u8R"html(div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; writing-mode: horizontal-tb; direction: rtl; place-items: ba)html"
      u8R"html(seline; grid: 100px / 120px; width: 150px; height: 150px; font: 16px/20px 'Liber)html"
      u8R"html(ation Sans' } .a { writing-mode: vertical-lr; direction: rtl; padding: 3px 5px 6)html"
      u8R"html(px 8px })html",
      {u8R"html(<div class=g rect="0 0 150 150"><div class=a rect="30 73.203125 33 26.796875">ab)html"
       u8R"html(</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; writing-mode: horizontal-tb; direction: rtl; place-items: ba)html"
      u8R"html(seline; grid: 100px / 120px; width: 150px; height: 150px; font: 16px/20px 'Liber)html"
      u8R"html(ation Sans' } .a { writing-mode: vertical-rl; direction: rtl; padding: 3px 5px 6)html"
      u8R"html(px 8px })html",
      {u8R"html(<div class=g rect="0 0 150 150"><div class=a rect="117 73.203125 33 26.796875">a)html"
       u8R"html(b</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; writing-mode: vertical-lr; direction: ltr; place-items: base)html"
      u8R"html(line; grid: 100px / 120px; width: 150px; height: 150px; font: 16px/20px 'Liberat)html"
      u8R"html(ion Sans' } .a { writing-mode: horizontal-tb; direction: rtl; padding: 3px 5px 6)html"
      u8R"html(px 8px })html",
      {u8R"html(<div class=g rect="0 0 150 150"><div class=a rect="69.203125 0 30.796875 29">ab<)html"
       u8R"html(/div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; writing-mode: vertical-lr; direction: ltr; place-items: base)html"
      u8R"html(line; grid: 100px / 120px; width: 150px; height: 150px; font: 16px/20px 'Liberat)html"
      u8R"html(ion Sans' } .a { writing-mode: vertical-lr; direction: rtl; padding: 3px 5px 6px)html"
      u8R"html( 8px })html",
      {u8R"html(<div class=g rect="0 0 150 150"><div class=a rect="0 93.203125 33 26.796875">ab<)html"
       u8R"html(/div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; writing-mode: vertical-lr; direction: ltr; place-items: base)html"
      u8R"html(line; grid: 100px / 120px; width: 150px; height: 150px; font: 16px/20px 'Liberat)html"
      u8R"html(ion Sans' } .a { writing-mode: vertical-rl; direction: rtl; padding: 3px 5px 6px)html"
      u8R"html( 8px })html",
      {u8R"html(<div class=g rect="0 0 150 150"><div class=a rect="67 93.203125 33 26.796875">ab)html"
       u8R"html(</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; writing-mode: vertical-lr; direction: rtl; place-items: base)html"
      u8R"html(line; grid: 100px / 120px; width: 150px; height: 150px; font: 16px/20px 'Liberat)html"
      u8R"html(ion Sans' } .a { writing-mode: horizontal-tb; direction: rtl; padding: 3px 5px 6)html"
      u8R"html(px 8px })html",
      {u8R"html(<div class=g rect="0 0 150 150"><div class=a rect="69.203125 30 30.796875 29">ab)html"
       u8R"html(</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; writing-mode: vertical-lr; direction: rtl; place-items: base)html"
      u8R"html(line; grid: 100px / 120px; width: 150px; height: 150px; font: 16px/20px 'Liberat)html"
      u8R"html(ion Sans' } .a { writing-mode: vertical-lr; direction: rtl; padding: 3px 5px 6px)html"
      u8R"html( 8px })html",
      {u8R"html(<div class=g rect="0 0 150 150"><div class=a rect="0 123.203125 33 26.796875">ab)html"
       u8R"html(</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; writing-mode: vertical-lr; direction: rtl; place-items: base)html"
      u8R"html(line; grid: 100px / 120px; width: 150px; height: 150px; font: 16px/20px 'Liberat)html"
      u8R"html(ion Sans' } .a { writing-mode: vertical-rl; direction: rtl; padding: 3px 5px 6px)html"
      u8R"html( 8px })html",
      {u8R"html(<div class=g rect="0 0 150 150"><div class=a rect="67 123.203125 33 26.796875">a)html"
       u8R"html(b</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; writing-mode: vertical-rl; direction: ltr; place-items: base)html"
      u8R"html(line; grid: 100px / 120px; width: 150px; height: 150px; font: 16px/20px 'Liberat)html"
      u8R"html(ion Sans' } .a { writing-mode: horizontal-tb; direction: ltr; padding: 3px 5px 6)html"
      u8R"html(px 8px })html",
      {u8R"html(<div class=g rect="0 0 150 150"><div class=a rect="50 0 30.796875 29">ab</div></)html"
       u8R"html(div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; writing-mode: vertical-rl; direction: ltr; place-items: base)html"
      u8R"html(line; grid: 100px / 120px; width: 150px; height: 150px; font: 16px/20px 'Liberat)html"
      u8R"html(ion Sans' } .a { writing-mode: vertical-lr; direction: rtl; padding: 3px 5px 6px)html"
      u8R"html( 8px })html",
      {u8R"html(<div class=g rect="0 0 150 150"><div class=a rect="50 93.203125 33 26.796875">ab)html"
       u8R"html(</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; writing-mode: vertical-rl; direction: ltr; place-items: base)html"
      u8R"html(line; grid: 100px / 120px; width: 150px; height: 150px; font: 16px/20px 'Liberat)html"
      u8R"html(ion Sans' } .a { writing-mode: vertical-rl; direction: rtl; padding: 3px 5px 6px)html"
      u8R"html( 8px })html",
      {u8R"html(<div class=g rect="0 0 150 150"><div class=a rect="117 93.203125 33 26.796875">a)html"
       u8R"html(b</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; writing-mode: vertical-rl; direction: rtl; place-items: base)html"
      u8R"html(line; grid: 100px / 120px; width: 150px; height: 150px; font: 16px/20px 'Liberat)html"
      u8R"html(ion Sans' } .a { writing-mode: horizontal-tb; direction: ltr; padding: 3px 5px 6)html"
      u8R"html(px 8px })html",
      {u8R"html(<div class=g rect="0 0 150 150"><div class=a rect="50 30 30.796875 29">ab</div><)html"
       u8R"html(/div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; writing-mode: vertical-rl; direction: rtl; place-items: base)html"
      u8R"html(line; grid: 100px / 120px; width: 150px; height: 150px; font: 16px/20px 'Liberat)html"
      u8R"html(ion Sans' } .a { writing-mode: vertical-lr; direction: rtl; padding: 3px 5px 6px)html"
      u8R"html( 8px })html",
      {u8R"html(<div class=g rect="0 0 150 150"><div class=a rect="50 123.203125 33 26.796875">a)html"
       u8R"html(b</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; writing-mode: vertical-rl; direction: rtl; place-items: base)html"
      u8R"html(line; grid: 100px / 120px; width: 150px; height: 150px; font: 16px/20px 'Liberat)html"
      u8R"html(ion Sans' } .a { writing-mode: vertical-rl; direction: rtl; padding: 3px 5px 6px)html"
      u8R"html( 8px })html",
      {u8R"html(<div class=g rect="0 0 150 150"><div class=a rect="117 123.203125 33 26.796875">)html"
       u8R"html(ab</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; writing-mode: horizontal-tb; direction: ltr; place-items: la)html"
      u8R"html(st baseline; grid: 100px / 120px; width: 150px; height: 150px; font: 16px/20px ')html"
      u8R"html(Liberation Sans' } .a { writing-mode: horizontal-tb; direction: rtl; padding: 3p)html"
      u8R"html(x 5px 6px 8px })html",
      {u8R"html(<div class=g rect="0 0 150 150"><div class=a rect="0 71 30.796875 29">ab</div></)html"
       u8R"html(div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; writing-mode: horizontal-tb; direction: ltr; place-items: la)html"
      u8R"html(st baseline; grid: 100px / 120px; width: 150px; height: 150px; font: 16px/20px ')html"
      u8R"html(Liberation Sans' } .a { writing-mode: vertical-lr; direction: rtl; padding: 3px )html"
      u8R"html(5px 6px 8px })html",
      {u8R"html(<div class=g rect="0 0 150 150"><div class=a rect="87 0 33 26.796875">ab</div></)html"
       u8R"html(div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; writing-mode: horizontal-tb; direction: ltr; place-items: la)html"
      u8R"html(st baseline; grid: 100px / 120px; width: 150px; height: 150px; font: 16px/20px ')html"
      u8R"html(Liberation Sans' } .a { writing-mode: vertical-rl; direction: rtl; padding: 3px )html"
      u8R"html(5px 6px 8px })html",
      {u8R"html(<div class=g rect="0 0 150 150"><div class=a rect="0 0 33 26.796875">ab</div></d)html"
       u8R"html(iv>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; writing-mode: horizontal-tb; direction: rtl; place-items: la)html"
      u8R"html(st baseline; grid: 100px / 120px; width: 150px; height: 150px; font: 16px/20px ')html"
      u8R"html(Liberation Sans' } .a { writing-mode: horizontal-tb; direction: ltr; padding: 3p)html"
      u8R"html(x 5px 6px 8px })html",
      {u8R"html(<div class=g rect="0 0 150 150"><div class=a rect="119.203125 71 30.796875 29">a)html"
       u8R"html(b</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; writing-mode: horizontal-tb; direction: rtl; place-items: la)html"
      u8R"html(st baseline; grid: 100px / 120px; width: 150px; height: 150px; font: 16px/20px ')html"
      u8R"html(Liberation Sans' } .a { writing-mode: vertical-lr; direction: rtl; padding: 3px )html"
      u8R"html(5px 6px 8px })html",
      {u8R"html(<div class=g rect="0 0 150 150"><div class=a rect="117 0 33 26.796875">ab</div><)html"
       u8R"html(/div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; writing-mode: horizontal-tb; direction: rtl; place-items: la)html"
      u8R"html(st baseline; grid: 100px / 120px; width: 150px; height: 150px; font: 16px/20px ')html"
      u8R"html(Liberation Sans' } .a { writing-mode: vertical-rl; direction: rtl; padding: 3px )html"
      u8R"html(5px 6px 8px })html",
      {u8R"html(<div class=g rect="0 0 150 150"><div class=a rect="30 0 33 26.796875">ab</div></)html"
       u8R"html(div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; writing-mode: vertical-lr; direction: ltr; place-items: last)html"
      u8R"html( baseline; grid: 100px / 120px; width: 150px; height: 150px; font: 16px/20px 'Li)html"
      u8R"html(beration Sans' } .a { writing-mode: horizontal-tb; direction: rtl; padding: 3px )html"
      u8R"html(5px 6px 8px })html",
      {u8R"html(<div class=g rect="0 0 150 150"><div class=a rect="0 91 30.796875 29">ab</div></)html"
       u8R"html(div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; writing-mode: vertical-lr; direction: ltr; place-items: last)html"
      u8R"html( baseline; grid: 100px / 120px; width: 150px; height: 150px; font: 16px/20px 'Li)html"
      u8R"html(beration Sans' } .a { writing-mode: vertical-lr; direction: rtl; padding: 3px 5p)html"
      u8R"html(x 6px 8px })html",
      {u8R"html(<div class=g rect="0 0 150 150"><div class=a rect="67 0 33 26.796875">ab</div></)html"
       u8R"html(div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; writing-mode: vertical-lr; direction: ltr; place-items: last)html"
      u8R"html( baseline; grid: 100px / 120px; width: 150px; height: 150px; font: 16px/20px 'Li)html"
      u8R"html(beration Sans' } .a { writing-mode: vertical-rl; direction: rtl; padding: 3px 5p)html"
      u8R"html(x 6px 8px })html",
      {u8R"html(<div class=g rect="0 0 150 150"><div class=a rect="0 0 33 26.796875">ab</div></d)html"
       u8R"html(iv>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; writing-mode: vertical-lr; direction: rtl; place-items: last)html"
      u8R"html( baseline; grid: 100px / 120px; width: 150px; height: 150px; font: 16px/20px 'Li)html"
      u8R"html(beration Sans' } .a { writing-mode: horizontal-tb; direction: rtl; padding: 3px )html"
      u8R"html(5px 6px 8px })html",
      {u8R"html(<div class=g rect="0 0 150 150"><div class=a rect="0 121 30.796875 29">ab</div><)html"
       u8R"html(/div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; writing-mode: vertical-lr; direction: rtl; place-items: last)html"
      u8R"html( baseline; grid: 100px / 120px; width: 150px; height: 150px; font: 16px/20px 'Li)html"
      u8R"html(beration Sans' } .a { writing-mode: vertical-lr; direction: rtl; padding: 3px 5p)html"
      u8R"html(x 6px 8px })html",
      {u8R"html(<div class=g rect="0 0 150 150"><div class=a rect="67 30 33 26.796875">ab</div><)html"
       u8R"html(/div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; writing-mode: vertical-lr; direction: rtl; place-items: last)html"
      u8R"html( baseline; grid: 100px / 120px; width: 150px; height: 150px; font: 16px/20px 'Li)html"
      u8R"html(beration Sans' } .a { writing-mode: vertical-rl; direction: rtl; padding: 3px 5p)html"
      u8R"html(x 6px 8px })html",
      {u8R"html(<div class=g rect="0 0 150 150"><div class=a rect="0 30 33 26.796875">ab</div></)html"
       u8R"html(div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; writing-mode: vertical-rl; direction: ltr; place-items: last)html"
      u8R"html( baseline; grid: 100px / 120px; width: 150px; height: 150px; font: 16px/20px 'Li)html"
      u8R"html(beration Sans' } .a { writing-mode: horizontal-tb; direction: ltr; padding: 3px )html"
      u8R"html(5px 6px 8px })html",
      {u8R"html(<div class=g rect="0 0 150 150"><div class=a rect="119.203125 91 30.796875 29">a)html"
       u8R"html(b</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; writing-mode: vertical-rl; direction: ltr; place-items: last)html"
      u8R"html( baseline; grid: 100px / 120px; width: 150px; height: 150px; font: 16px/20px 'Li)html"
      u8R"html(beration Sans' } .a { writing-mode: vertical-lr; direction: rtl; padding: 3px 5p)html"
      u8R"html(x 6px 8px })html",
      {u8R"html(<div class=g rect="0 0 150 150"><div class=a rect="117 0 33 26.796875">ab</div><)html"
       u8R"html(/div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; writing-mode: vertical-rl; direction: ltr; place-items: last)html"
      u8R"html( baseline; grid: 100px / 120px; width: 150px; height: 150px; font: 16px/20px 'Li)html"
      u8R"html(beration Sans' } .a { writing-mode: vertical-rl; direction: rtl; padding: 3px 5p)html"
      u8R"html(x 6px 8px })html",
      {u8R"html(<div class=g rect="0 0 150 150"><div class=a rect="50 0 33 26.796875">ab</div></)html"
       u8R"html(div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; writing-mode: vertical-rl; direction: rtl; place-items: last)html"
      u8R"html( baseline; grid: 100px / 120px; width: 150px; height: 150px; font: 16px/20px 'Li)html"
      u8R"html(beration Sans' } .a { writing-mode: horizontal-tb; direction: ltr; padding: 3px )html"
      u8R"html(5px 6px 8px })html",
      {u8R"html(<div class=g rect="0 0 150 150"><div class=a rect="119.203125 121 30.796875 29">)html"
       u8R"html(ab</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; writing-mode: vertical-rl; direction: rtl; place-items: last)html"
      u8R"html( baseline; grid: 100px / 120px; width: 150px; height: 150px; font: 16px/20px 'Li)html"
      u8R"html(beration Sans' } .a { writing-mode: vertical-lr; direction: rtl; padding: 3px 5p)html"
      u8R"html(x 6px 8px })html",
      {u8R"html(<div class=g rect="0 0 150 150"><div class=a rect="117 30 33 26.796875">ab</div>)html"
       u8R"html(</div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; writing-mode: vertical-rl; direction: rtl; place-items: last)html"
      u8R"html( baseline; grid: 100px / 120px; width: 150px; height: 150px; font: 16px/20px 'Li)html"
      u8R"html(beration Sans' } .a { writing-mode: vertical-rl; direction: rtl; padding: 3px 5p)html"
      u8R"html(x 6px 8px })html",
      {u8R"html(<div class=g rect="0 0 150 150"><div class=a rect="50 30 33 26.796875">ab</div><)html"
       u8R"html(/div>)html"});
    // `sideways-lr` stacks lines from left to right, where Chrome has it the other way round here.
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: vertical-lr; direction: ltr; p)html"
      u8R"html(lace-items: baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; borde)html"
      u8R"html(r-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; line-h)html"
      u8R"html(eight: 30px } .d { font-size: 8px } .g > div { writing-mode: sideways-lr; direct)html"
      u8R"html(ion: ltr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="13 2 38 26.796875">ab</div><div class)html"
       u8R"html(=b rect="5 112 48 34.359375">cd</div><div rect="105 4.21875 38 22.34375">ef</div)html"
       u8R"html(><div class=d rect="108 120.21875 38 17.90625">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: vertical-lr; direction: ltr; p)html"
      u8R"html(lace-items: last baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; )html"
      u8R"html(border-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; l)html"
      u8R"html(ine-height: 30px } .d { font-size: 8px } .g > div { writing-mode: sideways-lr; d)html"
      u8R"html(irection: ltr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="57 79.203125 38 26.796875">ab</div><d)html"
       u8R"html(iv class=b rect="49 191.64062 48 34.359375">cd</div><div rect="146 81.421875 38 )html"
       u8R"html(22.34375">ef</div><div class=d rect="149 199.85938 38 17.90625">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: vertical-lr; direction: ltr; p)html"
      u8R"html(lace-items: baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; borde)html"
      u8R"html(r-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; line-h)html"
      u8R"html(eight: 30px } .d { font-size: 8px } .b, .c { writing-mode: sideways-lr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="18 2 38 26.796875">ab</div><div class)html"
       u8R"html(=b rect="5 112 48 34.359375">cd</div><div class=c rect="105 4.21875 38 22.34375")html"
       u8R"html(>ef</div><div class=d rect="110 120.21875 38 17.90625">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: vertical-lr; direction: rtl; p)html"
      u8R"html(lace-items: baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; borde)html"
      u8R"html(r-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; line-h)html"
      u8R"html(eight: 30px } .d { font-size: 8px } .g > div { writing-mode: sideways-lr; direct)html"
      u8R"html(ion: ltr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="13 112 38 26.796875">ab</div><div cla)html"
       u8R"html(ss=b rect="5 -8 48 34.359375">cd</div><div rect="105 114.234375 38 22.34375">ef<)html"
       u8R"html(/div><div class=d rect="108 0.234375 38 17.90625">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: vertical-lr; direction: rtl; p)html"
      u8R"html(lace-items: last baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; )html"
      u8R"html(border-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; l)html"
      u8R"html(ine-height: 30px } .d { font-size: 8px } .g > div { writing-mode: sideways-lr; d)html"
      u8R"html(irection: ltr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="57 189.20312 38 26.796875">ab</div><d)html"
       u8R"html(iv class=b rect="49 71.640625 48 34.359375">cd</div><div rect="146 191.4375 38 2)html"
       u8R"html(2.34375">ef</div><div class=d rect="149 79.875 38 17.90625">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: vertical-lr; direction: rtl; p)html"
      u8R"html(lace-items: baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; borde)html"
      u8R"html(r-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; line-h)html"
      u8R"html(eight: 30px } .d { font-size: 8px } .b, .c { writing-mode: sideways-lr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="18 112 38 26.796875">ab</div><div cla)html"
       u8R"html(ss=b rect="5 -8 48 34.359375">cd</div><div class=c rect="105 114.234375 38 22.34)html"
       u8R"html(375">ef</div><div class=d rect="110 0.234375 38 17.90625">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: sideways-lr; direction: ltr; p)html"
      u8R"html(lace-items: baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; borde)html"
      u8R"html(r-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; line-h)html"
      u8R"html(eight: 30px } .d { font-size: 8px } .g > div { writing-mode: horizontal-tb; dire)html"
      u8R"html(ction: ltr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="12.5625 112 35.796875 29">ab</div><di)html"
       u8R"html(v class=b rect="5 -8 43.359375 39">cd</div><div rect="105 112 31.34375 29">ef</d)html"
       u8R"html(iv><div class=d rect="109.4375 3 26.90625 29">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: sideways-lr; direction: ltr; p)html"
      u8R"html(lace-items: last baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; )html"
      u8R"html(border-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; l)html"
      u8R"html(ine-height: 30px } .d { font-size: 8px } .g > div { writing-mode: horizontal-tb;)html"
      u8R"html( direction: ltr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="61.203125 187 35.796875 29">ab</div><)html"
       u8R"html(div class=b rect="53.640625 66 43.359375 39">cd</div><div rect="155.65625 187 31)html"
       u8R"html(.34375 29">ef</div><div class=d rect="160.09375 77 26.90625 29">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: sideways-lr; direction: ltr; p)html"
      u8R"html(lace-items: baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; borde)html"
      u8R"html(r-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; line-h)html"
      u8R"html(eight: 30px } .d { font-size: 8px } .b, .c { writing-mode: horizontal-tb })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="22.359375 112 38 26.796875">ab</div><)html"
       u8R"html(div class=b rect="5 -8 43.359375 39">cd</div><div class=c rect="105 119.796875 3)html"
       u8R"html(1.34375 29">ef</div><div class=d rect="113.34375 1.09375 38 17.90625">gh</div></)html"
       u8R"html(div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: sideways-lr; direction: ltr; p)html"
      u8R"html(lace-items: baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; borde)html"
      u8R"html(r-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; line-h)html"
      u8R"html(eight: 30px } .d { font-size: 8px } .g > div { writing-mode: vertical-rl; direct)html"
      u8R"html(ion: ltr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="54 112 38 26.796875">ab</div><div cla)html"
       u8R"html(ss=b rect="49 -8 48 34.359375">cd</div><div rect="149 116.453125 38 22.34375">ef)html"
       u8R"html(</div><div class=d rect="149 8.453125 38 17.90625">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: sideways-lr; direction: ltr; p)html"
      u8R"html(lace-items: last baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; )html"
      u8R"html(border-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; l)html"
      u8R"html(ine-height: 30px } .d { font-size: 8px } .g > div { writing-mode: vertical-rl; d)html"
      u8R"html(irection: ltr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="10 189.20312 38 26.796875">ab</div><d)html"
       u8R"html(iv class=b rect="5 71.640625 48 34.359375">cd</div><div rect="105 193.65625 38 2)html"
       u8R"html(2.34375">ef</div><div class=d rect="105 88.09375 38 17.90625">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: sideways-lr; direction: ltr; p)html"
      u8R"html(lace-items: baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; borde)html"
      u8R"html(r-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; line-h)html"
      u8R"html(eight: 30px } .d { font-size: 8px } .b, .c { writing-mode: vertical-rl })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="5 112 38 26.796875">ab</div><div clas)html"
       u8R"html(s=b rect="49 -8 48 34.359375">cd</div><div class=c rect="149 116.453125 38 22.34)html"
       u8R"html(375">ef</div><div class=d rect="105 8.453125 38 17.90625">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: sideways-lr; direction: ltr; p)html"
      u8R"html(lace-items: baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; borde)html"
      u8R"html(r-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; line-h)html"
      u8R"html(eight: 30px } .d { font-size: 8px } .g > div { writing-mode: vertical-lr; direct)html"
      u8R"html(ion: ltr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="10 112 38 26.796875">ab</div><div cla)html"
       u8R"html(ss=b rect="5 -8 48 34.359375">cd</div><div rect="105 116.453125 38 22.34375">ef<)html"
       u8R"html(/div><div class=d rect="105 8.453125 38 17.90625">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: sideways-lr; direction: ltr; p)html"
      u8R"html(lace-items: last baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; )html"
      u8R"html(border-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; l)html"
      u8R"html(ine-height: 30px } .d { font-size: 8px } .g > div { writing-mode: vertical-lr; d)html"
      u8R"html(irection: ltr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="54 189.20312 38 26.796875">ab</div><d)html"
       u8R"html(iv class=b rect="49 71.640625 48 34.359375">cd</div><div rect="149 193.65625 38 )html"
       u8R"html(22.34375">ef</div><div class=d rect="149 88.09375 38 17.90625">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: sideways-lr; direction: ltr; p)html"
      u8R"html(lace-items: baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; borde)html"
      u8R"html(r-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; line-h)html"
      u8R"html(eight: 30px } .d { font-size: 8px } .b, .c { writing-mode: vertical-lr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="5 112 38 26.796875">ab</div><div clas)html"
       u8R"html(s=b rect="5 -8 48 34.359375">cd</div><div class=c rect="107 116.453125 38 22.343)html"
       u8R"html(75">ef</div><div class=d rect="105 8.453125 38 17.90625">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: sideways-lr; direction: ltr; p)html"
      u8R"html(lace-items: baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; borde)html"
      u8R"html(r-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; line-h)html"
      u8R"html(eight: 30px } .d { font-size: 8px } .g > div { writing-mode: sideways-lr; direct)html"
      u8R"html(ion: ltr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="13 112 38 26.796875">ab</div><div cla)html"
       u8R"html(ss=b rect="5 -8 48 34.359375">cd</div><div rect="105 116.453125 38 22.34375">ef<)html"
       u8R"html(/div><div class=d rect="108 8.453125 38 17.90625">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: sideways-lr; direction: ltr; p)html"
      u8R"html(lace-items: last baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; )html"
      u8R"html(border-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; l)html"
      u8R"html(ine-height: 30px } .d { font-size: 8px } .g > div { writing-mode: sideways-lr; d)html"
      u8R"html(irection: ltr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="57 189.20312 38 26.796875">ab</div><d)html"
       u8R"html(iv class=b rect="49 71.640625 48 34.359375">cd</div><div rect="146 193.65625 38 )html"
       u8R"html(22.34375">ef</div><div class=d rect="149 88.09375 38 17.90625">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: sideways-lr; direction: ltr; p)html"
      u8R"html(lace-items: baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; borde)html"
      u8R"html(r-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; line-h)html"
      u8R"html(eight: 30px } .d { font-size: 8px } .b, .c { writing-mode: sideways-lr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="13 112 38 26.796875">ab</div><div cla)html"
       u8R"html(ss=b rect="5 -8 48 34.359375">cd</div><div class=c rect="105 116.453125 38 22.34)html"
       u8R"html(375">ef</div><div class=d rect="108 8.453125 38 17.90625">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: sideways-lr; direction: rtl; p)html"
      u8R"html(lace-items: baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; borde)html"
      u8R"html(r-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; line-h)html"
      u8R"html(eight: 30px } .d { font-size: 8px } .g > div { writing-mode: horizontal-tb; dire)html"
      u8R"html(ction: ltr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="12.5625 2 35.796875 29">ab</div><div )html"
       u8R"html(class=b rect="5 112 43.359375 39">cd</div><div rect="105 2 31.34375 29">ef</div>)html"
       u8R"html(<div class=d rect="109.4375 123 26.90625 29">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: sideways-lr; direction: rtl; p)html"
      u8R"html(lace-items: last baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; )html"
      u8R"html(border-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; l)html"
      u8R"html(ine-height: 30px } .d { font-size: 8px } .g > div { writing-mode: horizontal-tb;)html"
      u8R"html( direction: ltr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="61.203125 77 35.796875 29">ab</div><d)html"
       u8R"html(iv class=b rect="53.640625 186 43.359375 39">cd</div><div rect="155.65625 77 31.)html"
       u8R"html(34375 29">ef</div><div class=d rect="160.09375 197 26.90625 29">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: sideways-lr; direction: rtl; p)html"
      u8R"html(lace-items: baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; borde)html"
      u8R"html(r-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; line-h)html"
      u8R"html(eight: 30px } .d { font-size: 8px } .b, .c { writing-mode: horizontal-tb })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="22.359375 2 38 26.796875">ab</div><di)html"
       u8R"html(v class=b rect="5 112 43.359375 39">cd</div><div class=c rect="105 9.796875 31.3)html"
       u8R"html(4375 29">ef</div><div class=d rect="113.34375 121.09375 38 17.90625">gh</div></d)html"
       u8R"html(iv>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: sideways-lr; direction: rtl; p)html"
      u8R"html(lace-items: baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; borde)html"
      u8R"html(r-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; line-h)html"
      u8R"html(eight: 30px } .d { font-size: 8px } .g > div { writing-mode: vertical-rl; direct)html"
      u8R"html(ion: ltr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="54 2 38 26.796875">ab</div><div class)html"
       u8R"html(=b rect="49 112 48 34.359375">cd</div><div rect="149 6.453125 38 22.34375">ef</d)html"
       u8R"html(iv><div class=d rect="149 128.45312 38 17.90625">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: sideways-lr; direction: rtl; p)html"
      u8R"html(lace-items: last baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; )html"
      u8R"html(border-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; l)html"
      u8R"html(ine-height: 30px } .d { font-size: 8px } .g > div { writing-mode: vertical-rl; d)html"
      u8R"html(irection: ltr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="10 79.203125 38 26.796875">ab</div><d)html"
       u8R"html(iv class=b rect="5 191.64062 48 34.359375">cd</div><div rect="105 83.65625 38 22)html"
       u8R"html(.34375">ef</div><div class=d rect="105 208.09375 38 17.90625">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: sideways-lr; direction: rtl; p)html"
      u8R"html(lace-items: baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; borde)html"
      u8R"html(r-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; line-h)html"
      u8R"html(eight: 30px } .d { font-size: 8px } .b, .c { writing-mode: vertical-rl })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="5 2 38 26.796875">ab</div><div class=)html"
       u8R"html(b rect="49 112 48 34.359375">cd</div><div class=c rect="149 6.453125 38 22.34375)html"
       u8R"html(">ef</div><div class=d rect="105 128.45312 38 17.90625">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: sideways-lr; direction: rtl; p)html"
      u8R"html(lace-items: baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; borde)html"
      u8R"html(r-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; line-h)html"
      u8R"html(eight: 30px } .d { font-size: 8px } .g > div { writing-mode: vertical-lr; direct)html"
      u8R"html(ion: ltr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="10 2 38 26.796875">ab</div><div class)html"
       u8R"html(=b rect="5 112 48 34.359375">cd</div><div rect="105 6.453125 38 22.34375">ef</di)html"
       u8R"html(v><div class=d rect="105 128.45312 38 17.90625">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: sideways-lr; direction: rtl; p)html"
      u8R"html(lace-items: last baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; )html"
      u8R"html(border-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; l)html"
      u8R"html(ine-height: 30px } .d { font-size: 8px } .g > div { writing-mode: vertical-lr; d)html"
      u8R"html(irection: ltr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="54 79.203125 38 26.796875">ab</div><d)html"
       u8R"html(iv class=b rect="49 191.64062 48 34.359375">cd</div><div rect="149 83.65625 38 2)html"
       u8R"html(2.34375">ef</div><div class=d rect="149 208.09375 38 17.90625">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: sideways-lr; direction: rtl; p)html"
      u8R"html(lace-items: baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; borde)html"
      u8R"html(r-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; line-h)html"
      u8R"html(eight: 30px } .d { font-size: 8px } .b, .c { writing-mode: vertical-lr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="5 2 38 26.796875">ab</div><div class=)html"
       u8R"html(b rect="5 112 48 34.359375">cd</div><div class=c rect="107 6.453125 38 22.34375")html"
       u8R"html(>ef</div><div class=d rect="105 128.45312 38 17.90625">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: sideways-lr; direction: rtl; p)html"
      u8R"html(lace-items: baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; borde)html"
      u8R"html(r-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; line-h)html"
      u8R"html(eight: 30px } .d { font-size: 8px } .g > div { writing-mode: sideways-lr; direct)html"
      u8R"html(ion: ltr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="13 2 38 26.796875">ab</div><div class)html"
       u8R"html(=b rect="5 112 48 34.359375">cd</div><div rect="105 6.453125 38 22.34375">ef</di)html"
       u8R"html(v><div class=d rect="108 128.45312 38 17.90625">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: sideways-lr; direction: rtl; p)html"
      u8R"html(lace-items: last baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; )html"
      u8R"html(border-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; l)html"
      u8R"html(ine-height: 30px } .d { font-size: 8px } .g > div { writing-mode: sideways-lr; d)html"
      u8R"html(irection: ltr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="57 79.203125 38 26.796875">ab</div><d)html"
       u8R"html(iv class=b rect="49 191.64062 48 34.359375">cd</div><div rect="146 83.65625 38 2)html"
       u8R"html(2.34375">ef</div><div class=d rect="149 208.09375 38 17.90625">gh</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 260px; height: 220px; grid: 100px 90px / 110px 120px;)html"
      u8R"html( font: 16px/20px 'Liberation Sans'; writing-mode: sideways-lr; direction: rtl; p)html"
      u8R"html(lace-items: baseline } .g > div { padding: 3px 5px 2px 7px; border: solid; borde)html"
      u8R"html(r-width: 1px 2px 3px 4px; margin: 2px 3px 4px 5px } .b { font-size: 24px; line-h)html"
      u8R"html(eight: 30px } .d { font-size: 8px } .b, .c { writing-mode: sideways-lr })html",
      {u8R"html(<div class=g rect="0 0 260 220"><div rect="13 2 38 26.796875">ab</div><div class)html"
       u8R"html(=b rect="5 112 48 34.359375">cd</div><div class=c rect="105 6.453125 38 22.34375)html"
       u8R"html(">ef</div><div class=d rect="108 128.45312 38 17.90625">gh</div></div>)html"});
  }

  TEST_CASE("BlockLayout: flex items in columns share baselines across them",
            "[Layout][BlockLayout][css-align-3:baseline-align-self]")
  {
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; width: 110px; height: 120px; align-items: baseline; flex-flo)html"
      u8R"html(w: column nowrap; writing-mode: horizontal-tb; direction: ltr; position: relativ)html"
      u8R"html(e; font: 16px/20px 'Liberation Sans' } .a { width: 40px; height: 30px } .b { fon)html"
      u8R"html(t-size: 24px; margin: 2px 3px 4px 5px; height: 60px })html",
      {u8R"html(<div rect="0 0 800 120"><div class=g rect="0 0 110 120"><div class=a rect="5 0 4)html"
       u8R"html(0 30">x</div><div class=b rect="5 32 12 60">y</div><div rect="5 96 8 20">z</div>)html"
       u8R"html(</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; width: 100px; height: 100px; align-items: baseline; flex-flo)html"
      u8R"html(w: column nowrap; writing-mode: horizontal-tb; direction: ltr; position: relativ)html"
      u8R"html(e } .i { width: 100px; height: 50px } .a { position: absolute; bottom: 50px })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 100 100"><div class='i a' rect="0)html"
       u8R"html( 0 100 50"></div><div rect="0 0 100 50" class=i></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; width: 110px; height: 120px; align-items: last baseline; fle)html"
      u8R"html(x-flow: column nowrap; writing-mode: horizontal-tb; direction: ltr; position: re)html"
      u8R"html(lative; font: 16px/20px 'Liberation Sans' } .a { width: 40px; height: 30px } .b )html"
      u8R"html({ font-size: 24px; margin: 2px 3px 4px 5px; height: 60px })html",
      {u8R"html(<div rect="0 0 800 120"><div class=g rect="0 0 110 120"><div class=a rect="70 0 )html"
       u8R"html(40 30">x</div><div class=b rect="70 32 12 60">y</div><div rect="70 96 8 20">z</d)html"
       u8R"html(iv></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; width: 100px; height: 100px; align-items: last baseline; fle)html"
      u8R"html(x-flow: column nowrap; writing-mode: horizontal-tb; direction: ltr; position: re)html"
      u8R"html(lative } .i { width: 100px; height: 50px } .a { position: absolute; bottom: 50px)html"
      u8R"html( })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 100 100"><div class='i a' rect="0)html"
       u8R"html( 0 100 50"></div><div rect="0 0 100 50" class=i></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; width: 110px; height: 120px; align-items: baseline; flex-flo)html"
      u8R"html(w: column nowrap; writing-mode: horizontal-tb; direction: rtl; position: relativ)html"
      u8R"html(e; font: 16px/20px 'Liberation Sans' } .a { width: 40px; height: 30px } .b { fon)html"
      u8R"html(t-size: 24px; margin: 2px 3px 4px 5px; height: 60px })html",
      {u8R"html(<div rect="0 0 800 120"><div class=g rect="0 0 110 120"><div class=a rect="70 0 )html"
       u8R"html(40 30">x</div><div class=b rect="70 32 12 60">y</div><div rect="70 96 8 20">z</d)html"
       u8R"html(iv></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; width: 100px; height: 100px; align-items: baseline; flex-flo)html"
      u8R"html(w: column nowrap; writing-mode: horizontal-tb; direction: rtl; position: relativ)html"
      u8R"html(e } .i { width: 100px; height: 50px } .a { position: absolute; bottom: 50px })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 100 100"><div class='i a' rect="0)html"
       u8R"html( 0 100 50"></div><div rect="0 0 100 50" class=i></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; width: 110px; height: 120px; align-items: last baseline; fle)html"
      u8R"html(x-flow: column nowrap; writing-mode: horizontal-tb; direction: rtl; position: re)html"
      u8R"html(lative; font: 16px/20px 'Liberation Sans' } .a { width: 40px; height: 30px } .b )html"
      u8R"html({ font-size: 24px; margin: 2px 3px 4px 5px; height: 60px })html",
      {u8R"html(<div rect="0 0 800 120"><div class=g rect="0 0 110 120"><div class=a rect="5 0 4)html"
       u8R"html(0 30">x</div><div class=b rect="5 32 12 60">y</div><div rect="5 96 8 20">z</div>)html"
       u8R"html(</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; width: 100px; height: 100px; align-items: last baseline; fle)html"
      u8R"html(x-flow: column nowrap; writing-mode: horizontal-tb; direction: rtl; position: re)html"
      u8R"html(lative } .i { width: 100px; height: 50px } .a { position: absolute; bottom: 50px)html"
      u8R"html( })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 100 100"><div class='i a' rect="0)html"
       u8R"html( 0 100 50"></div><div rect="0 0 100 50" class=i></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; width: 110px; height: 120px; align-items: baseline; flex-flo)html"
      u8R"html(w: column nowrap; writing-mode: vertical-lr; direction: ltr; position: relative;)html"
      u8R"html( font: 16px/20px 'Liberation Sans' } .a { width: 40px; height: 30px } .b { font-)html"
      u8R"html(size: 24px; margin: 2px 3px 4px 5px; height: 60px })html",
      {u8R"html(<div rect="0 0 800 120"><div class=g rect="0 0 110 120"><div class=a rect="0 17 )html"
       u8R"html(40 30">x</div><div class=b rect="45 2 20 60">y</div><div rect="68 28 20 8">z</di)html"
       u8R"html(v></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; width: 100px; height: 100px; align-items: baseline; flex-flo)html"
      u8R"html(w: column nowrap; writing-mode: vertical-lr; direction: ltr; position: relative )html"
      u8R"html(} .i { width: 100px; height: 50px } .a { position: absolute; bottom: 50px })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 100 100"><div class='i a' rect="0)html"
       u8R"html( 0 100 50"></div><div rect="0 0 100 50" class=i></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; width: 110px; height: 120px; align-items: last baseline; fle)html"
      u8R"html(x-flow: column nowrap; writing-mode: vertical-lr; direction: ltr; position: rela)html"
      u8R"html(tive; font: 16px/20px 'Liberation Sans' } .a { width: 40px; height: 30px } .b { )html"
      u8R"html(font-size: 24px; margin: 2px 3px 4px 5px; height: 60px })html",
      {u8R"html(<div rect="0 0 800 120"><div class=g rect="0 0 110 120"><div class=a rect="0 71 )html"
       u8R"html(40 30">x</div><div class=b rect="45 56 20 60">y</div><div rect="68 82 20 8">z</d)html"
       u8R"html(iv></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; width: 100px; height: 100px; align-items: last baseline; fle)html"
      u8R"html(x-flow: column nowrap; writing-mode: vertical-lr; direction: ltr; position: rela)html"
      u8R"html(tive } .i { width: 100px; height: 50px } .a { position: absolute; bottom: 50px })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 100 100"><div class='i a' rect="0)html"
       u8R"html( 0 100 50"></div><div rect="0 50 100 50" class=i></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; width: 110px; height: 120px; align-items: baseline; flex-flo)html"
      u8R"html(w: column nowrap; writing-mode: vertical-lr; direction: rtl; position: relative;)html"
      u8R"html( font: 16px/20px 'Liberation Sans' } .a { width: 40px; height: 30px } .b { font-)html"
      u8R"html(size: 24px; margin: 2px 3px 4px 5px; height: 60px })html",
      {u8R"html(<div rect="0 0 800 120"><div class=g rect="0 0 110 120"><div class=a rect="0 17 )html"
       u8R"html(40 30">x</div><div class=b rect="45 2 20 60">y</div><div rect="68 28 20 8">z</di)html"
       u8R"html(v></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; width: 100px; height: 100px; align-items: baseline; flex-flo)html"
      u8R"html(w: column nowrap; writing-mode: vertical-lr; direction: rtl; position: relative )html"
      u8R"html(} .i { width: 100px; height: 50px } .a { position: absolute; bottom: 50px })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 100 100"><div class='i a' rect="0)html"
       u8R"html( 0 100 50"></div><div rect="0 0 100 50" class=i></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; width: 110px; height: 120px; align-items: last baseline; fle)html"
      u8R"html(x-flow: column nowrap; writing-mode: vertical-lr; direction: rtl; position: rela)html"
      u8R"html(tive; font: 16px/20px 'Liberation Sans' } .a { width: 40px; height: 30px } .b { )html"
      u8R"html(font-size: 24px; margin: 2px 3px 4px 5px; height: 60px })html",
      {u8R"html(<div rect="0 0 800 120"><div class=g rect="0 0 110 120"><div class=a rect="0 71 )html"
       u8R"html(40 30">x</div><div class=b rect="45 56 20 60">y</div><div rect="68 82 20 8">z</d)html"
       u8R"html(iv></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; width: 100px; height: 100px; align-items: last baseline; fle)html"
      u8R"html(x-flow: column nowrap; writing-mode: vertical-lr; direction: rtl; position: rela)html"
      u8R"html(tive } .i { width: 100px; height: 50px } .a { position: absolute; bottom: 50px })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 100 100"><div class='i a' rect="0)html"
       u8R"html( 0 100 50"></div><div rect="0 50 100 50" class=i></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; width: 110px; height: 120px; align-items: baseline; flex-flo)html"
      u8R"html(w: column nowrap; writing-mode: vertical-rl; direction: ltr; position: relative;)html"
      u8R"html( font: 16px/20px 'Liberation Sans' } .a { width: 40px; height: 30px } .b { font-)html"
      u8R"html(size: 24px; margin: 2px 3px 4px 5px; height: 60px })html",
      {u8R"html(<div rect="0 0 800 120"><div class=g rect="0 0 110 120"><div class=a rect="70 17)html"
       u8R"html( 40 30">x</div><div class=b rect="47 2 20 60">y</div><div rect="22 28 20 8">z</d)html"
       u8R"html(iv></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; width: 100px; height: 100px; align-items: baseline; flex-flo)html"
      u8R"html(w: column nowrap; writing-mode: vertical-rl; direction: ltr; position: relative )html"
      u8R"html(} .i { width: 100px; height: 50px } .a { position: absolute; bottom: 50px })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 100 100"><div class='i a' rect="0)html"
       u8R"html( 0 100 50"></div><div rect="0 0 100 50" class=i></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; width: 110px; height: 120px; align-items: last baseline; fle)html"
      u8R"html(x-flow: column nowrap; writing-mode: vertical-rl; direction: ltr; position: rela)html"
      u8R"html(tive; font: 16px/20px 'Liberation Sans' } .a { width: 40px; height: 30px } .b { )html"
      u8R"html(font-size: 24px; margin: 2px 3px 4px 5px; height: 60px })html",
      {u8R"html(<div rect="0 0 800 120"><div class=g rect="0 0 110 120"><div class=a rect="70 71)html"
       u8R"html( 40 30">x</div><div class=b rect="47 56 20 60">y</div><div rect="22 82 20 8">z</)html"
       u8R"html(div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; width: 100px; height: 100px; align-items: last baseline; fle)html"
      u8R"html(x-flow: column nowrap; writing-mode: vertical-rl; direction: ltr; position: rela)html"
      u8R"html(tive } .i { width: 100px; height: 50px } .a { position: absolute; bottom: 50px })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 100 100"><div class='i a' rect="0)html"
       u8R"html( 0 100 50"></div><div rect="0 50 100 50" class=i></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; width: 110px; height: 120px; align-items: baseline; flex-flo)html"
      u8R"html(w: column nowrap; writing-mode: vertical-rl; direction: rtl; position: relative;)html"
      u8R"html( font: 16px/20px 'Liberation Sans' } .a { width: 40px; height: 30px } .b { font-)html"
      u8R"html(size: 24px; margin: 2px 3px 4px 5px; height: 60px })html",
      {u8R"html(<div rect="0 0 800 120"><div class=g rect="0 0 110 120"><div class=a rect="70 17)html"
       u8R"html( 40 30">x</div><div class=b rect="47 2 20 60">y</div><div rect="22 28 20 8">z</d)html"
       u8R"html(iv></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; width: 100px; height: 100px; align-items: baseline; flex-flo)html"
      u8R"html(w: column nowrap; writing-mode: vertical-rl; direction: rtl; position: relative )html"
      u8R"html(} .i { width: 100px; height: 50px } .a { position: absolute; bottom: 50px })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 100 100"><div class='i a' rect="0)html"
       u8R"html( 0 100 50"></div><div rect="0 0 100 50" class=i></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; width: 110px; height: 120px; align-items: last baseline; fle)html"
      u8R"html(x-flow: column nowrap; writing-mode: vertical-rl; direction: rtl; position: rela)html"
      u8R"html(tive; font: 16px/20px 'Liberation Sans' } .a { width: 40px; height: 30px } .b { )html"
      u8R"html(font-size: 24px; margin: 2px 3px 4px 5px; height: 60px })html",
      {u8R"html(<div rect="0 0 800 120"><div class=g rect="0 0 110 120"><div class=a rect="70 71)html"
       u8R"html( 40 30">x</div><div class=b rect="47 56 20 60">y</div><div rect="22 82 20 8">z</)html"
       u8R"html(div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; width: 100px; height: 100px; align-items: last baseline; fle)html"
      u8R"html(x-flow: column nowrap; writing-mode: vertical-rl; direction: rtl; position: rela)html"
      u8R"html(tive } .i { width: 100px; height: 50px } .a { position: absolute; bottom: 50px })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 100 100"><div class='i a' rect="0)html"
       u8R"html( 0 100 50"></div><div rect="0 50 100 50" class=i></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; width: 110px; height: 120px; align-items: baseline; flex-flo)html"
      u8R"html(w: column wrap; writing-mode: horizontal-tb; direction: ltr; position: relative;)html"
      u8R"html( font: 16px/20px 'Liberation Sans' } .a { width: 40px; height: 30px } .b { font-)html"
      u8R"html(size: 24px; margin: 2px 3px 4px 5px; height: 60px })html",
      {u8R"html(<div rect="0 0 800 120"><div class=g rect="0 0 110 120"><div class=a rect="5 0 4)html"
       u8R"html(0 30">x</div><div class=b rect="5 32 12 60">y</div><div rect="5 96 8 20">z</div>)html"
       u8R"html(</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; width: 100px; height: 100px; align-items: baseline; flex-flo)html"
      u8R"html(w: column wrap; writing-mode: horizontal-tb; direction: ltr; position: relative )html"
      u8R"html(} .i { width: 100px; height: 50px } .a { position: absolute; bottom: 50px })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 100 100"><div class='i a' rect="0)html"
       u8R"html( 0 100 50"></div><div rect="0 0 100 50" class=i></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; width: 110px; height: 120px; align-items: last baseline; fle)html"
      u8R"html(x-flow: column wrap; writing-mode: horizontal-tb; direction: ltr; position: rela)html"
      u8R"html(tive; font: 16px/20px 'Liberation Sans' } .a { width: 40px; height: 30px } .b { )html"
      u8R"html(font-size: 24px; margin: 2px 3px 4px 5px; height: 60px })html",
      {u8R"html(<div rect="0 0 800 120"><div class=g rect="0 0 110 120"><div class=a rect="70 0 )html"
       u8R"html(40 30">x</div><div class=b rect="70 32 12 60">y</div><div rect="70 96 8 20">z</d)html"
       u8R"html(iv></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; width: 100px; height: 100px; align-items: last baseline; fle)html"
      u8R"html(x-flow: column wrap; writing-mode: horizontal-tb; direction: ltr; position: rela)html"
      u8R"html(tive } .i { width: 100px; height: 50px } .a { position: absolute; bottom: 50px })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 100 100"><div class='i a' rect="0)html"
       u8R"html( 0 100 50"></div><div rect="0 0 100 50" class=i></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; width: 110px; height: 120px; align-items: baseline; flex-flo)html"
      u8R"html(w: column wrap; writing-mode: horizontal-tb; direction: rtl; position: relative;)html"
      u8R"html( font: 16px/20px 'Liberation Sans' } .a { width: 40px; height: 30px } .b { font-)html"
      u8R"html(size: 24px; margin: 2px 3px 4px 5px; height: 60px })html",
      {u8R"html(<div rect="0 0 800 120"><div class=g rect="0 0 110 120"><div class=a rect="70 0 )html"
       u8R"html(40 30">x</div><div class=b rect="70 32 12 60">y</div><div rect="70 96 8 20">z</d)html"
       u8R"html(iv></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; width: 100px; height: 100px; align-items: baseline; flex-flo)html"
      u8R"html(w: column wrap; writing-mode: horizontal-tb; direction: rtl; position: relative )html"
      u8R"html(} .i { width: 100px; height: 50px } .a { position: absolute; bottom: 50px })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 100 100"><div class='i a' rect="0)html"
       u8R"html( 0 100 50"></div><div rect="0 0 100 50" class=i></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; width: 110px; height: 120px; align-items: last baseline; fle)html"
      u8R"html(x-flow: column wrap; writing-mode: horizontal-tb; direction: rtl; position: rela)html"
      u8R"html(tive; font: 16px/20px 'Liberation Sans' } .a { width: 40px; height: 30px } .b { )html"
      u8R"html(font-size: 24px; margin: 2px 3px 4px 5px; height: 60px })html",
      {u8R"html(<div rect="0 0 800 120"><div class=g rect="0 0 110 120"><div class=a rect="5 0 4)html"
       u8R"html(0 30">x</div><div class=b rect="5 32 12 60">y</div><div rect="5 96 8 20">z</div>)html"
       u8R"html(</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; width: 100px; height: 100px; align-items: last baseline; fle)html"
      u8R"html(x-flow: column wrap; writing-mode: horizontal-tb; direction: rtl; position: rela)html"
      u8R"html(tive } .i { width: 100px; height: 50px } .a { position: absolute; bottom: 50px })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 100 100"><div class='i a' rect="0)html"
       u8R"html( 0 100 50"></div><div rect="0 0 100 50" class=i></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; width: 110px; height: 120px; align-items: baseline; flex-flo)html"
      u8R"html(w: column wrap; writing-mode: vertical-lr; direction: ltr; position: relative; f)html"
      u8R"html(ont: 16px/20px 'Liberation Sans' } .a { width: 40px; height: 30px } .b { font-si)html"
      u8R"html(ze: 24px; margin: 2px 3px 4px 5px; height: 60px })html",
      {u8R"html(<div rect="0 0 800 120"><div class=g rect="0 0 110 120"><div class=a rect="0 17 )html"
       u8R"html(40 30">x</div><div class=b rect="45 2 20 60">y</div><div rect="68 28 20 8">z</di)html"
       u8R"html(v></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; width: 100px; height: 100px; align-items: baseline; flex-flo)html"
      u8R"html(w: column wrap; writing-mode: vertical-lr; direction: ltr; position: relative } )html"
      u8R"html(.i { width: 100px; height: 50px } .a { position: absolute; bottom: 50px })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 100 100"><div class='i a' rect="0)html"
       u8R"html( 0 100 50"></div><div rect="0 0 100 50" class=i></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; width: 110px; height: 120px; align-items: last baseline; fle)html"
      u8R"html(x-flow: column wrap; writing-mode: vertical-lr; direction: ltr; position: relati)html"
      u8R"html(ve; font: 16px/20px 'Liberation Sans' } .a { width: 40px; height: 30px } .b { fo)html"
      u8R"html(nt-size: 24px; margin: 2px 3px 4px 5px; height: 60px })html",
      {u8R"html(<div rect="0 0 800 120"><div class=g rect="0 0 110 120"><div class=a rect="0 71 )html"
       u8R"html(40 30">x</div><div class=b rect="45 56 20 60">y</div><div rect="68 82 20 8">z</d)html"
       u8R"html(iv></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; width: 100px; height: 100px; align-items: last baseline; fle)html"
      u8R"html(x-flow: column wrap; writing-mode: vertical-lr; direction: ltr; position: relati)html"
      u8R"html(ve } .i { width: 100px; height: 50px } .a { position: absolute; bottom: 50px })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 100 100"><div class='i a' rect="0)html"
       u8R"html( 0 100 50"></div><div rect="0 50 100 50" class=i></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; width: 110px; height: 120px; align-items: baseline; flex-flo)html"
      u8R"html(w: column wrap; writing-mode: vertical-lr; direction: rtl; position: relative; f)html"
      u8R"html(ont: 16px/20px 'Liberation Sans' } .a { width: 40px; height: 30px } .b { font-si)html"
      u8R"html(ze: 24px; margin: 2px 3px 4px 5px; height: 60px })html",
      {u8R"html(<div rect="0 0 800 120"><div class=g rect="0 0 110 120"><div class=a rect="0 17 )html"
       u8R"html(40 30">x</div><div class=b rect="45 2 20 60">y</div><div rect="68 28 20 8">z</di)html"
       u8R"html(v></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; width: 100px; height: 100px; align-items: baseline; flex-flo)html"
      u8R"html(w: column wrap; writing-mode: vertical-lr; direction: rtl; position: relative } )html"
      u8R"html(.i { width: 100px; height: 50px } .a { position: absolute; bottom: 50px })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 100 100"><div class='i a' rect="0)html"
       u8R"html( 0 100 50"></div><div rect="0 0 100 50" class=i></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; width: 110px; height: 120px; align-items: last baseline; fle)html"
      u8R"html(x-flow: column wrap; writing-mode: vertical-lr; direction: rtl; position: relati)html"
      u8R"html(ve; font: 16px/20px 'Liberation Sans' } .a { width: 40px; height: 30px } .b { fo)html"
      u8R"html(nt-size: 24px; margin: 2px 3px 4px 5px; height: 60px })html",
      {u8R"html(<div rect="0 0 800 120"><div class=g rect="0 0 110 120"><div class=a rect="0 71 )html"
       u8R"html(40 30">x</div><div class=b rect="45 56 20 60">y</div><div rect="68 82 20 8">z</d)html"
       u8R"html(iv></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; width: 100px; height: 100px; align-items: last baseline; fle)html"
      u8R"html(x-flow: column wrap; writing-mode: vertical-lr; direction: rtl; position: relati)html"
      u8R"html(ve } .i { width: 100px; height: 50px } .a { position: absolute; bottom: 50px })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 100 100"><div class='i a' rect="0)html"
       u8R"html( 0 100 50"></div><div rect="0 50 100 50" class=i></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; width: 110px; height: 120px; align-items: baseline; flex-flo)html"
      u8R"html(w: column wrap; writing-mode: vertical-rl; direction: ltr; position: relative; f)html"
      u8R"html(ont: 16px/20px 'Liberation Sans' } .a { width: 40px; height: 30px } .b { font-si)html"
      u8R"html(ze: 24px; margin: 2px 3px 4px 5px; height: 60px })html",
      {u8R"html(<div rect="0 0 800 120"><div class=g rect="0 0 110 120"><div class=a rect="70 17)html"
       u8R"html( 40 30">x</div><div class=b rect="47 2 20 60">y</div><div rect="22 28 20 8">z</d)html"
       u8R"html(iv></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; width: 100px; height: 100px; align-items: baseline; flex-flo)html"
      u8R"html(w: column wrap; writing-mode: vertical-rl; direction: ltr; position: relative } )html"
      u8R"html(.i { width: 100px; height: 50px } .a { position: absolute; bottom: 50px })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 100 100"><div class='i a' rect="0)html"
       u8R"html( 0 100 50"></div><div rect="0 0 100 50" class=i></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; width: 110px; height: 120px; align-items: last baseline; fle)html"
      u8R"html(x-flow: column wrap; writing-mode: vertical-rl; direction: ltr; position: relati)html"
      u8R"html(ve; font: 16px/20px 'Liberation Sans' } .a { width: 40px; height: 30px } .b { fo)html"
      u8R"html(nt-size: 24px; margin: 2px 3px 4px 5px; height: 60px })html",
      {u8R"html(<div rect="0 0 800 120"><div class=g rect="0 0 110 120"><div class=a rect="70 71)html"
       u8R"html( 40 30">x</div><div class=b rect="47 56 20 60">y</div><div rect="22 82 20 8">z</)html"
       u8R"html(div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; width: 100px; height: 100px; align-items: last baseline; fle)html"
      u8R"html(x-flow: column wrap; writing-mode: vertical-rl; direction: ltr; position: relati)html"
      u8R"html(ve } .i { width: 100px; height: 50px } .a { position: absolute; bottom: 50px })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 100 100"><div class='i a' rect="0)html"
       u8R"html( 0 100 50"></div><div rect="0 50 100 50" class=i></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; width: 110px; height: 120px; align-items: baseline; flex-flo)html"
      u8R"html(w: column wrap; writing-mode: vertical-rl; direction: rtl; position: relative; f)html"
      u8R"html(ont: 16px/20px 'Liberation Sans' } .a { width: 40px; height: 30px } .b { font-si)html"
      u8R"html(ze: 24px; margin: 2px 3px 4px 5px; height: 60px })html",
      {u8R"html(<div rect="0 0 800 120"><div class=g rect="0 0 110 120"><div class=a rect="70 17)html"
       u8R"html( 40 30">x</div><div class=b rect="47 2 20 60">y</div><div rect="22 28 20 8">z</d)html"
       u8R"html(iv></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; width: 100px; height: 100px; align-items: baseline; flex-flo)html"
      u8R"html(w: column wrap; writing-mode: vertical-rl; direction: rtl; position: relative } )html"
      u8R"html(.i { width: 100px; height: 50px } .a { position: absolute; bottom: 50px })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 100 100"><div class='i a' rect="0)html"
       u8R"html( 0 100 50"></div><div rect="0 0 100 50" class=i></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; width: 110px; height: 120px; align-items: last baseline; fle)html"
      u8R"html(x-flow: column wrap; writing-mode: vertical-rl; direction: rtl; position: relati)html"
      u8R"html(ve; font: 16px/20px 'Liberation Sans' } .a { width: 40px; height: 30px } .b { fo)html"
      u8R"html(nt-size: 24px; margin: 2px 3px 4px 5px; height: 60px })html",
      {u8R"html(<div rect="0 0 800 120"><div class=g rect="0 0 110 120"><div class=a rect="70 71)html"
       u8R"html( 40 30">x</div><div class=b rect="47 56 20 60">y</div><div rect="22 82 20 8">z</)html"
       u8R"html(div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; width: 100px; height: 100px; align-items: last baseline; fle)html"
      u8R"html(x-flow: column wrap; writing-mode: vertical-rl; direction: rtl; position: relati)html"
      u8R"html(ve } .i { width: 100px; height: 50px } .a { position: absolute; bottom: 50px })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 100 100"><div class='i a' rect="0)html"
       u8R"html( 0 100 50"></div><div rect="0 50 100 50" class=i></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; width: 110px; height: 120px; align-items: baseline; flex-flo)html"
      u8R"html(w: column wrap-reverse; writing-mode: horizontal-tb; direction: ltr; position: r)html"
      u8R"html(elative; font: 16px/20px 'Liberation Sans' } .a { width: 40px; height: 30px } .b)html"
      u8R"html( { font-size: 24px; margin: 2px 3px 4px 5px; height: 60px })html",
      {u8R"html(<div rect="0 0 800 120"><div class=g rect="0 0 110 120"><div class=a rect="70 0 )html"
       u8R"html(40 30">x</div><div class=b rect="70 32 12 60">y</div><div rect="70 96 8 20">z</d)html"
       u8R"html(iv></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; width: 100px; height: 100px; align-items: baseline; flex-flo)html"
      u8R"html(w: column wrap-reverse; writing-mode: horizontal-tb; direction: ltr; position: r)html"
      u8R"html(elative } .i { width: 100px; height: 50px } .a { position: absolute; bottom: 50p)html"
      u8R"html(x })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 100 100"><div class='i a' rect="0)html"
       u8R"html( 0 100 50"></div><div rect="0 0 100 50" class=i></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; width: 110px; height: 120px; align-items: last baseline; fle)html"
      u8R"html(x-flow: column wrap-reverse; writing-mode: horizontal-tb; direction: ltr; positi)html"
      u8R"html(on: relative; font: 16px/20px 'Liberation Sans' } .a { width: 40px; height: 30px)html"
      u8R"html( } .b { font-size: 24px; margin: 2px 3px 4px 5px; height: 60px })html",
      {u8R"html(<div rect="0 0 800 120"><div class=g rect="0 0 110 120"><div class=a rect="5 0 4)html"
       u8R"html(0 30">x</div><div class=b rect="5 32 12 60">y</div><div rect="5 96 8 20">z</div>)html"
       u8R"html(</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; width: 100px; height: 100px; align-items: last baseline; fle)html"
      u8R"html(x-flow: column wrap-reverse; writing-mode: horizontal-tb; direction: ltr; positi)html"
      u8R"html(on: relative } .i { width: 100px; height: 50px } .a { position: absolute; bottom)html"
      u8R"html(: 50px })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 100 100"><div class='i a' rect="0)html"
       u8R"html( 0 100 50"></div><div rect="0 0 100 50" class=i></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; width: 110px; height: 120px; align-items: baseline; flex-flo)html"
      u8R"html(w: column wrap-reverse; writing-mode: horizontal-tb; direction: rtl; position: r)html"
      u8R"html(elative; font: 16px/20px 'Liberation Sans' } .a { width: 40px; height: 30px } .b)html"
      u8R"html( { font-size: 24px; margin: 2px 3px 4px 5px; height: 60px })html",
      {u8R"html(<div rect="0 0 800 120"><div class=g rect="0 0 110 120"><div class=a rect="5 0 4)html"
       u8R"html(0 30">x</div><div class=b rect="5 32 12 60">y</div><div rect="5 96 8 20">z</div>)html"
       u8R"html(</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; width: 100px; height: 100px; align-items: baseline; flex-flo)html"
      u8R"html(w: column wrap-reverse; writing-mode: horizontal-tb; direction: rtl; position: r)html"
      u8R"html(elative } .i { width: 100px; height: 50px } .a { position: absolute; bottom: 50p)html"
      u8R"html(x })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 100 100"><div class='i a' rect="0)html"
       u8R"html( 0 100 50"></div><div rect="0 0 100 50" class=i></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; width: 110px; height: 120px; align-items: last baseline; fle)html"
      u8R"html(x-flow: column wrap-reverse; writing-mode: horizontal-tb; direction: rtl; positi)html"
      u8R"html(on: relative; font: 16px/20px 'Liberation Sans' } .a { width: 40px; height: 30px)html"
      u8R"html( } .b { font-size: 24px; margin: 2px 3px 4px 5px; height: 60px })html",
      {u8R"html(<div rect="0 0 800 120"><div class=g rect="0 0 110 120"><div class=a rect="70 0 )html"
       u8R"html(40 30">x</div><div class=b rect="70 32 12 60">y</div><div rect="70 96 8 20">z</d)html"
       u8R"html(iv></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; width: 100px; height: 100px; align-items: last baseline; fle)html"
      u8R"html(x-flow: column wrap-reverse; writing-mode: horizontal-tb; direction: rtl; positi)html"
      u8R"html(on: relative } .i { width: 100px; height: 50px } .a { position: absolute; bottom)html"
      u8R"html(: 50px })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 100 100"><div class='i a' rect="0)html"
       u8R"html( 0 100 50"></div><div rect="0 0 100 50" class=i></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; width: 110px; height: 120px; align-items: baseline; flex-flo)html"
      u8R"html(w: column wrap-reverse; writing-mode: vertical-lr; direction: ltr; position: rel)html"
      u8R"html(ative; font: 16px/20px 'Liberation Sans' } .a { width: 40px; height: 30px } .b {)html"
      u8R"html( font-size: 24px; margin: 2px 3px 4px 5px; height: 60px })html",
      {u8R"html(<div rect="0 0 800 120"><div class=g rect="0 0 110 120"><div class=a rect="0 71 )html"
       u8R"html(40 30">x</div><div class=b rect="45 56 20 60">y</div><div rect="68 82 20 8">z</d)html"
       u8R"html(iv></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; width: 100px; height: 100px; align-items: baseline; flex-flo)html"
      u8R"html(w: column wrap-reverse; writing-mode: vertical-lr; direction: ltr; position: rel)html"
      u8R"html(ative } .i { width: 100px; height: 50px } .a { position: absolute; bottom: 50px )html"
      u8R"html(})html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 100 100"><div class='i a' rect="0)html"
       u8R"html( 0 100 50"></div><div rect="0 50 100 50" class=i></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; width: 110px; height: 120px; align-items: last baseline; fle)html"
      u8R"html(x-flow: column wrap-reverse; writing-mode: vertical-lr; direction: ltr; position)html"
      u8R"html(: relative; font: 16px/20px 'Liberation Sans' } .a { width: 40px; height: 30px })html"
      u8R"html( .b { font-size: 24px; margin: 2px 3px 4px 5px; height: 60px })html",
      {u8R"html(<div rect="0 0 800 120"><div class=g rect="0 0 110 120"><div class=a rect="0 17 )html"
       u8R"html(40 30">x</div><div class=b rect="45 2 20 60">y</div><div rect="68 28 20 8">z</di)html"
       u8R"html(v></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; width: 100px; height: 100px; align-items: last baseline; fle)html"
      u8R"html(x-flow: column wrap-reverse; writing-mode: vertical-lr; direction: ltr; position)html"
      u8R"html(: relative } .i { width: 100px; height: 50px } .a { position: absolute; bottom: )html"
      u8R"html(50px })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 100 100"><div class='i a' rect="0)html"
       u8R"html( 0 100 50"></div><div rect="0 0 100 50" class=i></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; width: 110px; height: 120px; align-items: baseline; flex-flo)html"
      u8R"html(w: column wrap-reverse; writing-mode: vertical-lr; direction: rtl; position: rel)html"
      u8R"html(ative; font: 16px/20px 'Liberation Sans' } .a { width: 40px; height: 30px } .b {)html"
      u8R"html( font-size: 24px; margin: 2px 3px 4px 5px; height: 60px })html",
      {u8R"html(<div rect="0 0 800 120"><div class=g rect="0 0 110 120"><div class=a rect="0 71 )html"
       u8R"html(40 30">x</div><div class=b rect="45 56 20 60">y</div><div rect="68 82 20 8">z</d)html"
       u8R"html(iv></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; width: 100px; height: 100px; align-items: baseline; flex-flo)html"
      u8R"html(w: column wrap-reverse; writing-mode: vertical-lr; direction: rtl; position: rel)html"
      u8R"html(ative } .i { width: 100px; height: 50px } .a { position: absolute; bottom: 50px )html"
      u8R"html(})html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 100 100"><div class='i a' rect="0)html"
       u8R"html( 0 100 50"></div><div rect="0 50 100 50" class=i></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; width: 110px; height: 120px; align-items: last baseline; fle)html"
      u8R"html(x-flow: column wrap-reverse; writing-mode: vertical-lr; direction: rtl; position)html"
      u8R"html(: relative; font: 16px/20px 'Liberation Sans' } .a { width: 40px; height: 30px })html"
      u8R"html( .b { font-size: 24px; margin: 2px 3px 4px 5px; height: 60px })html",
      {u8R"html(<div rect="0 0 800 120"><div class=g rect="0 0 110 120"><div class=a rect="0 17 )html"
       u8R"html(40 30">x</div><div class=b rect="45 2 20 60">y</div><div rect="68 28 20 8">z</di)html"
       u8R"html(v></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; width: 100px; height: 100px; align-items: last baseline; fle)html"
      u8R"html(x-flow: column wrap-reverse; writing-mode: vertical-lr; direction: rtl; position)html"
      u8R"html(: relative } .i { width: 100px; height: 50px } .a { position: absolute; bottom: )html"
      u8R"html(50px })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 100 100"><div class='i a' rect="0)html"
       u8R"html( 0 100 50"></div><div rect="0 0 100 50" class=i></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; width: 110px; height: 120px; align-items: baseline; flex-flo)html"
      u8R"html(w: column wrap-reverse; writing-mode: vertical-rl; direction: ltr; position: rel)html"
      u8R"html(ative; font: 16px/20px 'Liberation Sans' } .a { width: 40px; height: 30px } .b {)html"
      u8R"html( font-size: 24px; margin: 2px 3px 4px 5px; height: 60px })html",
      {u8R"html(<div rect="0 0 800 120"><div class=g rect="0 0 110 120"><div class=a rect="70 71)html"
       u8R"html( 40 30">x</div><div class=b rect="47 56 20 60">y</div><div rect="22 82 20 8">z</)html"
       u8R"html(div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; width: 100px; height: 100px; align-items: baseline; flex-flo)html"
      u8R"html(w: column wrap-reverse; writing-mode: vertical-rl; direction: ltr; position: rel)html"
      u8R"html(ative } .i { width: 100px; height: 50px } .a { position: absolute; bottom: 50px )html"
      u8R"html(})html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 100 100"><div class='i a' rect="0)html"
       u8R"html( 0 100 50"></div><div rect="0 50 100 50" class=i></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; width: 110px; height: 120px; align-items: last baseline; fle)html"
      u8R"html(x-flow: column wrap-reverse; writing-mode: vertical-rl; direction: ltr; position)html"
      u8R"html(: relative; font: 16px/20px 'Liberation Sans' } .a { width: 40px; height: 30px })html"
      u8R"html( .b { font-size: 24px; margin: 2px 3px 4px 5px; height: 60px })html",
      {u8R"html(<div rect="0 0 800 120"><div class=g rect="0 0 110 120"><div class=a rect="70 17)html"
       u8R"html( 40 30">x</div><div class=b rect="47 2 20 60">y</div><div rect="22 28 20 8">z</d)html"
       u8R"html(iv></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; width: 100px; height: 100px; align-items: last baseline; fle)html"
      u8R"html(x-flow: column wrap-reverse; writing-mode: vertical-rl; direction: ltr; position)html"
      u8R"html(: relative } .i { width: 100px; height: 50px } .a { position: absolute; bottom: )html"
      u8R"html(50px })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 100 100"><div class='i a' rect="0)html"
       u8R"html( 0 100 50"></div><div rect="0 0 100 50" class=i></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; width: 110px; height: 120px; align-items: baseline; flex-flo)html"
      u8R"html(w: column wrap-reverse; writing-mode: vertical-rl; direction: rtl; position: rel)html"
      u8R"html(ative; font: 16px/20px 'Liberation Sans' } .a { width: 40px; height: 30px } .b {)html"
      u8R"html( font-size: 24px; margin: 2px 3px 4px 5px; height: 60px })html",
      {u8R"html(<div rect="0 0 800 120"><div class=g rect="0 0 110 120"><div class=a rect="70 71)html"
       u8R"html( 40 30">x</div><div class=b rect="47 56 20 60">y</div><div rect="22 82 20 8">z</)html"
       u8R"html(div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; width: 100px; height: 100px; align-items: baseline; flex-flo)html"
      u8R"html(w: column wrap-reverse; writing-mode: vertical-rl; direction: rtl; position: rel)html"
      u8R"html(ative } .i { width: 100px; height: 50px } .a { position: absolute; bottom: 50px )html"
      u8R"html(})html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 100 100"><div class='i a' rect="0)html"
       u8R"html( 0 100 50"></div><div rect="0 50 100 50" class=i></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; width: 110px; height: 120px; align-items: last baseline; fle)html"
      u8R"html(x-flow: column wrap-reverse; writing-mode: vertical-rl; direction: rtl; position)html"
      u8R"html(: relative; font: 16px/20px 'Liberation Sans' } .a { width: 40px; height: 30px })html"
      u8R"html( .b { font-size: 24px; margin: 2px 3px 4px 5px; height: 60px })html",
      {u8R"html(<div rect="0 0 800 120"><div class=g rect="0 0 110 120"><div class=a rect="70 17)html"
       u8R"html( 40 30">x</div><div class=b rect="47 2 20 60">y</div><div rect="22 28 20 8">z</d)html"
       u8R"html(iv></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; width: 100px; height: 100px; align-items: last baseline; fle)html"
      u8R"html(x-flow: column wrap-reverse; writing-mode: vertical-rl; direction: rtl; position)html"
      u8R"html(: relative } .i { width: 100px; height: 50px } .a { position: absolute; bottom: )html"
      u8R"html(50px })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 100 100"><div class='i a' rect="0)html"
       u8R"html( 0 100 50"></div><div rect="0 0 100 50" class=i></div></div></div>)html"});
  }

  TEST_CASE("BlockLayout: align-content in block containers",
            "[Layout][BlockLayout][css-align-3:distribution-block]")
  {
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { align-content: start; margin: 5p)html"
      u8R"html(x } .i { margin-top: 10px } .f { float: left; height: 20px })html",
      {u8R"html(<div rect="0 5 800 30"><div class=a rect="5 5 790 30"><div class=i rect="5 15 79)html"
       u8R"html(0 10"><div class=f rect="5 15 17.046875 20">FLT</div>BLOCK</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { align-content: start; margin: 5p)html"
      u8R"html(x; height: 60px } .i { margin-top: 10px } .f { float: left; height: 20px })html",
      {u8R"html(<div rect="0 5 800 60"><div class=a rect="5 5 790 60"><div class=i rect="5 15 79)html"
       u8R"html(0 10"><div class=f rect="5 15 17.046875 20">FLT</div>BLOCK</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { align-content: start; height: 15)html"
      u8R"html(px } .i { margin: 10px 0 5px })html",
      {u8R"html(<div rect="0 0 800 15"><div class=a rect="0 0 800 15"><div class=i rect="0 10 80)html"
       u8R"html(0 20">BLOCK<br>x</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { display: inline-block; align-con)html"
      u8R"html(tent: start; width: 100px; height: 60px; position: relative } .b { position: abs)html"
      u8R"html(olute; width: 20px; height: 20px })html",
      {u8R"html(<div rect="0 0 800 62">x<div class=a rect="5 0 100 60"><div class=b rect="5 0 20)html"
       u8R"html( 20"></div></div><i rect="105 51 5 11">y</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { display: list-item; align-conten)html"
      u8R"html(t: start; height: 45px; margin: 5px 20px })html",
      {u8R"html(<div rect="0 5 800 45"><div class=a rect="20 5 760 45">STRT <canvas rect="48.515)html"
       u8R"html(625 5 8 8" width=8 height=8></canvas><span rect="56.515625 4 18.546875 11"> x <c)html"
       u8R"html(anvas rect="67.078125 5 8 8" width=8 height=8></canvas></span></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { display: inline-block; align-con)html"
      u8R"html(tent: start; height: 40px })html",
      {u8R"html(<div rect="0 0 800 40">x<div class=a rect="5 0 11.125 40">ab<br>cd</div><i rect=)html"
       u8R"html("16.125 9 5 11">y</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { align-content: center; margin: 5)html"
      u8R"html(px } .i { margin-top: 10px } .f { float: left; height: 20px })html",
      {u8R"html(<div rect="0 5 800 30"><div class=a rect="5 5 790 30"><div class=i rect="5 15 79)html"
       u8R"html(0 10"><div class=f rect="5 15 17.046875 20">FLT</div>BLOCK</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { align-content: center; margin: 5)html"
      u8R"html(px; height: 60px } .i { margin-top: 10px } .f { float: left; height: 20px })html",
      {u8R"html(<div rect="0 5 800 60"><div class=a rect="5 5 790 60"><div class=i rect="5 30 79)html"
       u8R"html(0 10"><div class=f rect="5 30 17.046875 20">FLT</div>BLOCK</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { align-content: center; height: 1)html"
      u8R"html(5px } .i { margin: 10px 0 5px })html",
      {u8R"html(<div rect="0 0 800 15"><div class=a rect="0 0 800 15"><div class=i rect="0 10 80)html"
       u8R"html(0 20">BLOCK<br>x</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { display: inline-block; align-con)html"
      u8R"html(tent: center; width: 100px; height: 60px; position: relative } .b { position: ab)html"
      u8R"html(solute; width: 20px; height: 20px })html",
      {u8R"html(<div rect="0 0 800 62">x<div class=a rect="5 0 100 60"><div class=b rect="5 30 2)html"
       u8R"html(0 20"></div></div><i rect="105 51 5 11">y</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { display: list-item; align-conten)html"
      u8R"html(t: center; height: 45px; margin: 5px 20px })html",
      {u8R"html(<div rect="0 5 800 45"><div class=a rect="20 5 760 45">STRT <canvas rect="48.515)html"
       u8R"html(625 22.5 8 8" width=8 height=8></canvas><span rect="56.515625 21.5 18.546875 11")html"
       u8R"html(> x <canvas rect="67.078125 22.5 8 8" width=8 height=8></canvas></span></div></d)html"
       u8R"html(iv>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { display: inline-block; align-con)html"
      u8R"html(tent: center; height: 40px })html",
      {u8R"html(<div rect="0 0 800 40">x<div class=a rect="5 0 11.125 40">ab<br>cd</div><i rect=)html"
       u8R"html("16.125 19 5 11">y</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { align-content: end; margin: 5px )html"
      u8R"html(} .i { margin-top: 10px } .f { float: left; height: 20px })html",
      {u8R"html(<div rect="0 5 800 30"><div class=a rect="5 5 790 30"><div class=i rect="5 15 79)html"
       u8R"html(0 10"><div class=f rect="5 15 17.046875 20">FLT</div>BLOCK</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { align-content: end; margin: 5px;)html"
      u8R"html( height: 60px } .i { margin-top: 10px } .f { float: left; height: 20px })html",
      {u8R"html(<div rect="0 5 800 60"><div class=a rect="5 5 790 60"><div class=i rect="5 45 79)html"
       u8R"html(0 10"><div class=f rect="5 45 17.046875 20">FLT</div>BLOCK</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { align-content: end; height: 15px)html"
      u8R"html( } .i { margin: 10px 0 5px })html",
      {u8R"html(<div rect="0 0 800 15"><div class=a rect="0 0 800 15"><div class=i rect="0 10 80)html"
       u8R"html(0 20">BLOCK<br>x</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { display: inline-block; align-con)html"
      u8R"html(tent: end; width: 100px; height: 60px; position: relative } .b { position: absol)html"
      u8R"html(ute; width: 20px; height: 20px })html",
      {u8R"html(<div rect="0 0 800 62">x<div class=a rect="5 0 100 60"><div class=b rect="5 60 2)html"
       u8R"html(0 20"></div></div><i rect="105 51 5 11">y</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { display: list-item; align-conten)html"
      u8R"html(t: end; height: 45px; margin: 5px 20px })html",
      {u8R"html(<div rect="0 5 800 45"><div class=a rect="20 5 760 45">STRT <canvas rect="48.515)html"
       u8R"html(625 40 8 8" width=8 height=8></canvas><span rect="56.515625 39 18.546875 11"> x )html"
       u8R"html(<canvas rect="67.078125 40 8 8" width=8 height=8></canvas></span></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { display: inline-block; align-con)html"
      u8R"html(tent: end; height: 40px })html",
      {u8R"html(<div rect="0 0 800 40">x<div class=a rect="5 0 11.125 40">ab<br>cd</div><i rect=)html"
       u8R"html("16.125 29 5 11">y</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { align-content: baseline; margin:)html"
      u8R"html( 5px } .i { margin-top: 10px } .f { float: left; height: 20px })html",
      {u8R"html(<div rect="0 5 800 30"><div class=a rect="5 5 790 30"><div class=i rect="5 15 79)html"
       u8R"html(0 10"><div class=f rect="5 15 17.046875 20">FLT</div>BLOCK</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { align-content: baseline; margin:)html"
      u8R"html( 5px; height: 60px } .i { margin-top: 10px } .f { float: left; height: 20px })html",
      {u8R"html(<div rect="0 5 800 60"><div class=a rect="5 5 790 60"><div class=i rect="5 15 79)html"
       u8R"html(0 10"><div class=f rect="5 15 17.046875 20">FLT</div>BLOCK</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { align-content: baseline; height:)html"
      u8R"html( 15px } .i { margin: 10px 0 5px })html",
      {u8R"html(<div rect="0 0 800 15"><div class=a rect="0 0 800 15"><div class=i rect="0 10 80)html"
       u8R"html(0 20">BLOCK<br>x</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { display: inline-block; align-con)html"
      u8R"html(tent: baseline; width: 100px; height: 60px; position: relative } .b { position: )html"
      u8R"html(absolute; width: 20px; height: 20px })html",
      {u8R"html(<div rect="0 0 800 62">x<div class=a rect="5 0 100 60"><div class=b rect="5 0 20)html"
       u8R"html( 20"></div></div><i rect="105 51 5 11">y</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { display: list-item; align-conten)html"
      u8R"html(t: baseline; height: 45px; margin: 5px 20px })html",
      {u8R"html(<div rect="0 5 800 45"><div class=a rect="20 5 760 45">STRT <canvas rect="48.515)html"
       u8R"html(625 5 8 8" width=8 height=8></canvas><span rect="56.515625 4 18.546875 11"> x <c)html"
       u8R"html(anvas rect="67.078125 5 8 8" width=8 height=8></canvas></span></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { display: inline-block; align-con)html"
      u8R"html(tent: baseline; height: 40px })html",
      {u8R"html(<div rect="0 0 800 40">x<div class=a rect="5 0 11.125 40">ab<br>cd</div><i rect=)html"
       u8R"html("16.125 9 5 11">y</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { align-content: flex-end; margin:)html"
      u8R"html( 5px } .i { margin-top: 10px } .f { float: left; height: 20px })html",
      {u8R"html(<div rect="0 5 800 30"><div class=a rect="5 5 790 30"><div class=i rect="5 15 79)html"
       u8R"html(0 10"><div class=f rect="5 15 17.046875 20">FLT</div>BLOCK</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { align-content: flex-end; margin:)html"
      u8R"html( 5px; height: 60px } .i { margin-top: 10px } .f { float: left; height: 20px })html",
      {u8R"html(<div rect="0 5 800 60"><div class=a rect="5 5 790 60"><div class=i rect="5 45 79)html"
       u8R"html(0 10"><div class=f rect="5 45 17.046875 20">FLT</div>BLOCK</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { align-content: flex-end; height:)html"
      u8R"html( 15px } .i { margin: 10px 0 5px })html",
      {u8R"html(<div rect="0 0 800 15"><div class=a rect="0 0 800 15"><div class=i rect="0 10 80)html"
       u8R"html(0 20">BLOCK<br>x</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { display: inline-block; align-con)html"
      u8R"html(tent: flex-end; width: 100px; height: 60px; position: relative } .b { position: )html"
      u8R"html(absolute; width: 20px; height: 20px })html",
      {u8R"html(<div rect="0 0 800 62">x<div class=a rect="5 0 100 60"><div class=b rect="5 60 2)html"
       u8R"html(0 20"></div></div><i rect="105 51 5 11">y</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { display: list-item; align-conten)html"
      u8R"html(t: flex-end; height: 45px; margin: 5px 20px })html",
      {u8R"html(<div rect="0 5 800 45"><div class=a rect="20 5 760 45">STRT <canvas rect="48.515)html"
       u8R"html(625 40 8 8" width=8 height=8></canvas><span rect="56.515625 39 18.546875 11"> x )html"
       u8R"html(<canvas rect="67.078125 40 8 8" width=8 height=8></canvas></span></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { display: inline-block; align-con)html"
      u8R"html(tent: flex-end; height: 40px })html",
      {u8R"html(<div rect="0 0 800 40">x<div class=a rect="5 0 11.125 40">ab<br>cd</div><i rect=)html"
       u8R"html("16.125 29 5 11">y</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { align-content: unsafe center; ma)html"
      u8R"html(rgin: 5px } .i { margin-top: 10px } .f { float: left; height: 20px })html",
      {u8R"html(<div rect="0 5 800 30"><div class=a rect="5 5 790 30"><div class=i rect="5 15 79)html"
       u8R"html(0 10"><div class=f rect="5 15 17.046875 20">FLT</div>BLOCK</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { align-content: unsafe center; ma)html"
      u8R"html(rgin: 5px; height: 60px } .i { margin-top: 10px } .f { float: left; height: 20px)html"
      u8R"html( })html",
      {u8R"html(<div rect="0 5 800 60"><div class=a rect="5 5 790 60"><div class=i rect="5 30 79)html"
       u8R"html(0 10"><div class=f rect="5 30 17.046875 20">FLT</div>BLOCK</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { align-content: unsafe center; he)html"
      u8R"html(ight: 15px } .i { margin: 10px 0 5px })html",
      {u8R"html(<div rect="0 0 800 15"><div class=a rect="0 0 800 15"><div class=i rect="0 0 800)html"
       u8R"html( 20">BLOCK<br>x</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { display: inline-block; align-con)html"
      u8R"html(tent: unsafe center; width: 100px; height: 60px; position: relative } .b { posit)html"
      u8R"html(ion: absolute; width: 20px; height: 20px })html",
      {u8R"html(<div rect="0 0 800 62">x<div class=a rect="5 0 100 60"><div class=b rect="5 30 2)html"
       u8R"html(0 20"></div></div><i rect="105 51 5 11">y</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { display: list-item; align-conten)html"
      u8R"html(t: unsafe center; height: 45px; margin: 5px 20px })html",
      {u8R"html(<div rect="0 5 800 45"><div class=a rect="20 5 760 45">STRT <canvas rect="48.515)html"
       u8R"html(625 22.5 8 8" width=8 height=8></canvas><span rect="56.515625 21.5 18.546875 11")html"
       u8R"html(> x <canvas rect="67.078125 22.5 8 8" width=8 height=8></canvas></span></div></d)html"
       u8R"html(iv>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { display: inline-block; align-con)html"
      u8R"html(tent: unsafe center; height: 40px })html",
      {u8R"html(<div rect="0 0 800 40">x<div class=a rect="5 0 11.125 40">ab<br>cd</div><i rect=)html"
       u8R"html("16.125 19 5 11">y</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { align-content: safe end; margin:)html"
      u8R"html( 5px } .i { margin-top: 10px } .f { float: left; height: 20px })html",
      {u8R"html(<div rect="0 5 800 30"><div class=a rect="5 5 790 30"><div class=i rect="5 15 79)html"
       u8R"html(0 10"><div class=f rect="5 15 17.046875 20">FLT</div>BLOCK</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { align-content: safe end; margin:)html"
      u8R"html( 5px; height: 60px } .i { margin-top: 10px } .f { float: left; height: 20px })html",
      {u8R"html(<div rect="0 5 800 60"><div class=a rect="5 5 790 60"><div class=i rect="5 45 79)html"
       u8R"html(0 10"><div class=f rect="5 45 17.046875 20">FLT</div>BLOCK</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { align-content: safe end; height:)html"
      u8R"html( 15px } .i { margin: 10px 0 5px })html",
      {u8R"html(<div rect="0 0 800 15"><div class=a rect="0 0 800 15"><div class=i rect="0 10 80)html"
       u8R"html(0 20">BLOCK<br>x</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { display: inline-block; align-con)html"
      u8R"html(tent: safe end; width: 100px; height: 60px; position: relative } .b { position: )html"
      u8R"html(absolute; width: 20px; height: 20px })html",
      {u8R"html(<div rect="0 0 800 62">x<div class=a rect="5 0 100 60"><div class=b rect="5 60 2)html"
       u8R"html(0 20"></div></div><i rect="105 51 5 11">y</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { display: list-item; align-conten)html"
      u8R"html(t: safe end; height: 45px; margin: 5px 20px })html",
      {u8R"html(<div rect="0 5 800 45"><div class=a rect="20 5 760 45">STRT <canvas rect="48.515)html"
       u8R"html(625 40 8 8" width=8 height=8></canvas><span rect="56.515625 39 18.546875 11"> x )html"
       u8R"html(<canvas rect="67.078125 40 8 8" width=8 height=8></canvas></span></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { display: inline-block; align-con)html"
      u8R"html(tent: safe end; height: 40px })html",
      {u8R"html(<div rect="0 0 800 40">x<div class=a rect="5 0 11.125 40">ab<br>cd</div><i rect=)html"
       u8R"html("16.125 29 5 11">y</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { align-content: space-between; ma)html"
      u8R"html(rgin: 5px } .i { margin-top: 10px } .f { float: left; height: 20px })html",
      {u8R"html(<div rect="0 5 800 30"><div class=a rect="5 5 790 30"><div class=i rect="5 15 79)html"
       u8R"html(0 10"><div class=f rect="5 15 17.046875 20">FLT</div>BLOCK</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { align-content: space-between; ma)html"
      u8R"html(rgin: 5px; height: 60px } .i { margin-top: 10px } .f { float: left; height: 20px)html"
      u8R"html( })html",
      {u8R"html(<div rect="0 5 800 60"><div class=a rect="5 5 790 60"><div class=i rect="5 15 79)html"
       u8R"html(0 10"><div class=f rect="5 15 17.046875 20">FLT</div>BLOCK</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { align-content: space-between; he)html"
      u8R"html(ight: 15px } .i { margin: 10px 0 5px })html",
      {u8R"html(<div rect="0 0 800 15"><div class=a rect="0 0 800 15"><div class=i rect="0 10 80)html"
       u8R"html(0 20">BLOCK<br>x</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { display: inline-block; align-con)html"
      u8R"html(tent: space-between; width: 100px; height: 60px; position: relative } .b { posit)html"
      u8R"html(ion: absolute; width: 20px; height: 20px })html",
      {u8R"html(<div rect="0 0 800 62">x<div class=a rect="5 0 100 60"><div class=b rect="5 0 20)html"
       u8R"html( 20"></div></div><i rect="105 51 5 11">y</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { display: list-item; align-conten)html"
      u8R"html(t: space-between; height: 45px; margin: 5px 20px })html",
      {u8R"html(<div rect="0 5 800 45"><div class=a rect="20 5 760 45">STRT <canvas rect="48.515)html"
       u8R"html(625 5 8 8" width=8 height=8></canvas><span rect="56.515625 4 18.546875 11"> x <c)html"
       u8R"html(anvas rect="67.078125 5 8 8" width=8 height=8></canvas></span></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { display: inline-block; align-con)html"
      u8R"html(tent: space-between; height: 40px })html",
      {u8R"html(<div rect="0 0 800 40">x<div class=a rect="5 0 11.125 40">ab<br>cd</div><i rect=)html"
       u8R"html("16.125 9 5 11">y</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { align-content: space-around; mar)html"
      u8R"html(gin: 5px } .i { margin-top: 10px } .f { float: left; height: 20px })html",
      {u8R"html(<div rect="0 5 800 30"><div class=a rect="5 5 790 30"><div class=i rect="5 15 79)html"
       u8R"html(0 10"><div class=f rect="5 15 17.046875 20">FLT</div>BLOCK</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { align-content: space-around; mar)html"
      u8R"html(gin: 5px; height: 60px } .i { margin-top: 10px } .f { float: left; height: 20px )html"
      u8R"html(})html",
      {u8R"html(<div rect="0 5 800 60"><div class=a rect="5 5 790 60"><div class=i rect="5 30 79)html"
       u8R"html(0 10"><div class=f rect="5 30 17.046875 20">FLT</div>BLOCK</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { align-content: space-around; hei)html"
      u8R"html(ght: 15px } .i { margin: 10px 0 5px })html",
      {u8R"html(<div rect="0 0 800 15"><div class=a rect="0 0 800 15"><div class=i rect="0 10 80)html"
       u8R"html(0 20">BLOCK<br>x</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { display: inline-block; align-con)html"
      u8R"html(tent: space-around; width: 100px; height: 60px; position: relative } .b { positi)html"
      u8R"html(on: absolute; width: 20px; height: 20px })html",
      {u8R"html(<div rect="0 0 800 62">x<div class=a rect="5 0 100 60"><div class=b rect="5 30 2)html"
       u8R"html(0 20"></div></div><i rect="105 51 5 11">y</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { display: list-item; align-conten)html"
      u8R"html(t: space-around; height: 45px; margin: 5px 20px })html",
      {u8R"html(<div rect="0 5 800 45"><div class=a rect="20 5 760 45">STRT <canvas rect="48.515)html"
       u8R"html(625 22.5 8 8" width=8 height=8></canvas><span rect="56.515625 21.5 18.546875 11")html"
       u8R"html(> x <canvas rect="67.078125 22.5 8 8" width=8 height=8></canvas></span></div></d)html"
       u8R"html(iv>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { display: inline-block; align-con)html"
      u8R"html(tent: space-around; height: 40px })html",
      {u8R"html(<div rect="0 0 800 40">x<div class=a rect="5 0 11.125 40">ab<br>cd</div><i rect=)html"
       u8R"html("16.125 19 5 11">y</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { align-content: normal; margin: 5)html"
      u8R"html(px } .i { margin-top: 10px } .f { float: left; height: 20px })html",
      {u8R"html(<div rect="0 10 800 10"><div class=a rect="5 10 790 10"><div class=i rect="5 10 )html"
       u8R"html(790 10"><div class=f rect="5 10 17.046875 20">FLT</div>BLOCK</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { align-content: normal; margin: 5)html"
      u8R"html(px; height: 60px } .i { margin-top: 10px } .f { float: left; height: 20px })html",
      {u8R"html(<div rect="0 10 800 60"><div class=a rect="5 10 790 60"><div class=i rect="5 10 )html"
       u8R"html(790 10"><div class=f rect="5 10 17.046875 20">FLT</div>BLOCK</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { align-content: normal; height: 1)html"
      u8R"html(5px } .i { margin: 10px 0 5px })html",
      {u8R"html(<div rect="0 10 800 15"><div class=a rect="0 10 800 15"><div class=i rect="0 10 )html"
       u8R"html(800 20">BLOCK<br>x</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { display: inline-block; align-con)html"
      u8R"html(tent: normal; width: 100px; height: 60px; position: relative } .b { position: ab)html"
      u8R"html(solute; width: 20px; height: 20px })html",
      {u8R"html(<div rect="0 0 800 62">x<div class=a rect="5 0 100 60"><div class=b rect="5 0 20)html"
       u8R"html( 20"></div></div><i rect="105 51 5 11">y</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { display: list-item; align-conten)html"
      u8R"html(t: normal; height: 45px; margin: 5px 20px })html",
      {u8R"html(<div rect="0 5 800 45"><div class=a rect="20 5 760 45">STRT <canvas rect="48.515)html"
       u8R"html(625 5 8 8" width=8 height=8></canvas><span rect="56.515625 4 18.546875 11"> x <c)html"
       u8R"html(anvas rect="67.078125 5 8 8" width=8 height=8></canvas></span></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { display: inline-block; align-con)html"
      u8R"html(tent: normal; height: 40px })html",
      {u8R"html(<div rect="0 0 800 40">x<div class=a rect="5 0 11.125 40">ab<br>cd</div><i rect=)html"
       u8R"html("16.125 9 5 11">y</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { align-content: stretch; margin: )html"
      u8R"html(5px } .i { margin-top: 10px } .f { float: left; height: 20px })html",
      {u8R"html(<div rect="0 5 800 30"><div class=a rect="5 5 790 30"><div class=i rect="5 15 79)html"
       u8R"html(0 10"><div class=f rect="5 15 17.046875 20">FLT</div>BLOCK</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { align-content: stretch; margin: )html"
      u8R"html(5px; height: 60px } .i { margin-top: 10px } .f { float: left; height: 20px })html",
      {u8R"html(<div rect="0 5 800 60"><div class=a rect="5 5 790 60"><div class=i rect="5 15 79)html"
       u8R"html(0 10"><div class=f rect="5 15 17.046875 20">FLT</div>BLOCK</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { align-content: stretch; height: )html"
      u8R"html(15px } .i { margin: 10px 0 5px })html",
      {u8R"html(<div rect="0 0 800 15"><div class=a rect="0 0 800 15"><div class=i rect="0 10 80)html"
       u8R"html(0 20">BLOCK<br>x</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { display: inline-block; align-con)html"
      u8R"html(tent: stretch; width: 100px; height: 60px; position: relative } .b { position: a)html"
      u8R"html(bsolute; width: 20px; height: 20px })html",
      {u8R"html(<div rect="0 0 800 62">x<div class=a rect="5 0 100 60"><div class=b rect="5 0 20)html"
       u8R"html( 20"></div></div><i rect="105 51 5 11">y</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { display: list-item; align-conten)html"
      u8R"html(t: stretch; height: 45px; margin: 5px 20px })html",
      {u8R"html(<div rect="0 5 800 45"><div class=a rect="20 5 760 45">STRT <canvas rect="48.515)html"
       u8R"html(625 5 8 8" width=8 height=8></canvas><span rect="56.515625 4 18.546875 11"> x <c)html"
       u8R"html(anvas rect="67.078125 5 8 8" width=8 height=8></canvas></span></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { display: inline-block; align-con)html"
      u8R"html(tent: stretch; height: 40px })html",
      {u8R"html(<div rect="0 0 800 40">x<div class=a rect="5 0 11.125 40">ab<br>cd</div><i rect=)html"
       u8R"html("16.125 9 5 11">y</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { align-content: space-evenly; mar)html"
      u8R"html(gin: 5px } .i { margin-top: 10px } .f { float: left; height: 20px })html",
      {u8R"html(<div rect="0 5 800 30"><div class=a rect="5 5 790 30"><div class=i rect="5 15 79)html"
       u8R"html(0 10"><div class=f rect="5 15 17.046875 20">FLT</div>BLOCK</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { align-content: space-evenly; mar)html"
      u8R"html(gin: 5px; height: 60px } .i { margin-top: 10px } .f { float: left; height: 20px )html"
      u8R"html(})html",
      {u8R"html(<div rect="0 5 800 60"><div class=a rect="5 5 790 60"><div class=i rect="5 30 79)html"
       u8R"html(0 10"><div class=f rect="5 30 17.046875 20">FLT</div>BLOCK</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { align-content: space-evenly; hei)html"
      u8R"html(ght: 15px } .i { margin: 10px 0 5px })html",
      {u8R"html(<div rect="0 0 800 15"><div class=a rect="0 0 800 15"><div class=i rect="0 10 80)html"
       u8R"html(0 20">BLOCK<br>x</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { display: inline-block; align-con)html"
      u8R"html(tent: space-evenly; width: 100px; height: 60px; position: relative } .b { positi)html"
      u8R"html(on: absolute; width: 20px; height: 20px })html",
      {u8R"html(<div rect="0 0 800 62">x<div class=a rect="5 0 100 60"><div class=b rect="5 30 2)html"
       u8R"html(0 20"></div></div><i rect="105 51 5 11">y</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { display: list-item; align-conten)html"
      u8R"html(t: space-evenly; height: 45px; margin: 5px 20px })html",
      {u8R"html(<div rect="0 5 800 45"><div class=a rect="20 5 760 45">STRT <canvas rect="48.515)html"
       u8R"html(625 22.5 8 8" width=8 height=8></canvas><span rect="56.515625 21.5 18.546875 11")html"
       u8R"html(> x <canvas rect="67.078125 22.5 8 8" width=8 height=8></canvas></span></div></d)html"
       u8R"html(iv>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { display: inline-block; align-con)html"
      u8R"html(tent: space-evenly; height: 40px })html",
      {u8R"html(<div rect="0 0 800 40">x<div class=a rect="5 0 11.125 40">ab<br>cd</div><i rect=)html"
       u8R"html("16.125 19 5 11">y</i></div>)html"});
    // `last baseline` falls back to the end, which Chrome doesn't do.
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { align-content: last baseline; ma)html"
      u8R"html(rgin: 5px } .i { margin-top: 10px } .f { float: left; height: 20px })html",
      {u8R"html(<div rect="0 5 800 30"><div class=a rect="5 5 790 30"><div class=i rect="5 15 79)html"
       u8R"html(0 10"><div class=f rect="5 15 17.046875 20">FLT</div>BLOCK</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { align-content: last baseline; ma)html"
      u8R"html(rgin: 5px; height: 60px } .i { margin-top: 10px } .f { float: left; height: 20px)html"
      u8R"html( })html",
      {u8R"html(<div rect="0 5 800 60"><div class=a rect="5 5 790 60"><div class=i rect="5 45 79)html"
       u8R"html(0 10"><div class=f rect="5 45 17.046875 20">FLT</div>BLOCK</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { align-content: last baseline; he)html"
      u8R"html(ight: 15px } .i { margin: 10px 0 5px })html",
      {u8R"html(<div rect="0 0 800 15"><div class=a rect="0 0 800 15"><div class=i rect="0 10 80)html"
       u8R"html(0 20">BLOCK<br>x</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { display: inline-block; align-con)html"
      u8R"html(tent: last baseline; width: 100px; height: 60px; position: relative } .b { posit)html"
      u8R"html(ion: absolute; width: 20px; height: 20px })html",
      {u8R"html(<div rect="0 0 800 62">x<div class=a rect="5 0 100 60"><div class=b rect="5 60 2)html"
       u8R"html(0 20"></div></div><i rect="105 51 5 11">y</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { display: list-item; align-conten)html"
      u8R"html(t: last baseline; height: 45px; margin: 5px 20px })html",
      {u8R"html(<div rect="0 5 800 45"><div class=a rect="20 5 760 45">STRT <canvas rect="48.515)html"
       u8R"html(625 40 8 8" width=8 height=8></canvas><span rect="56.515625 39 18.546875 11"> x )html"
       u8R"html(<canvas rect="67.078125 40 8 8" width=8 height=8></canvas></span></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { display: inline-block; align-con)html"
      u8R"html(tent: last baseline; height: 40px })html",
      {u8R"html(<div rect="0 0 800 40">x<div class=a rect="5 0 11.125 40">ab<br>cd</div><i rect=)html"
       u8R"html("16.125 29 5 11">y</i></div>)html"});
  }

  TEST_CASE("BlockLayout: inline-blocks' baselines from the scroll containers in them",
            "[Layout][BlockLayout][css-align-3:baseline-export]")
  {
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { display: inline-block } .c { ove)html"
      u8R"html(rflow: hidden; height: 50px; width: 100px; border: solid; border-width: 2px 3px )html"
      u8R"html(4px 5px; padding: 4px 5px 7px 8px; margin: 1px 2px 3px 4px; display: block; font)html"
      u8R"html(-size: 20px; line-height: 24px })html",
      {u8R"html(<div rect="0 0 800 73"><i rect="0 62 5.546875 11">a</i> <div class=a rect="8.328)html"
       u8R"html(125 0 127 71"><div class=c rect="12.328125 1 121 67">block</div></div> <i rect=")html"
       u8R"html(138.10938 62 5.546875 11">b</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { display: inline-block } .c { ove)html"
      u8R"html(rflow: hidden; height: 8px; width: 100px; border: solid; border-width: 2px 3px 4)html"
      u8R"html(px 5px; padding: 4px 5px 7px 8px; margin: 1px 2px 3px 4px; display: block; font-)html"
      u8R"html(size: 20px; line-height: 24px })html",
      {u8R"html(<div rect="0 0 800 31"><i rect="0 20 5.546875 11">a</i> <div class=a rect="8.328)html"
       u8R"html(125 0 127 29"><div class=c rect="12.328125 1 121 25">block</div></div> <i rect=")html"
       u8R"html(138.10938 20 5.546875 11">b</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { display: inline-block } .c { ove)html"
      u8R"html(rflow: clip; height: 50px; width: 100px; border: solid; border-width: 2px 3px 4p)html"
      u8R"html(x 5px; padding: 4px 5px 7px 8px; margin: 1px 2px 3px 4px; display: block; font-s)html"
      u8R"html(ize: 20px; line-height: 24px })html",
      {u8R"html(<div rect="0 0 800 71"><i rect="0 17 5.546875 11">a</i> <div class=a rect="8.328)html"
       u8R"html(125 0 127 71"><div class=c rect="12.328125 1 121 67">block</div></div> <i rect=")html"
       u8R"html(138.10938 17 5.546875 11">b</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { display: inline-block } .c { ove)html"
      u8R"html(rflow: clip; height: 8px; width: 100px; border: solid; border-width: 2px 3px 4px)html"
      u8R"html( 5px; padding: 4px 5px 7px 8px; margin: 1px 2px 3px 4px; display: block; font-si)html"
      u8R"html(ze: 20px; line-height: 24px })html",
      {u8R"html(<div rect="0 0 800 29"><i rect="0 17 5.546875 11">a</i> <div class=a rect="8.328)html"
       u8R"html(125 0 127 29"><div class=c rect="12.328125 1 121 25">block</div></div> <i rect=")html"
       u8R"html(138.10938 17 5.546875 11">b</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { display: inline-block } .c { ove)html"
      u8R"html(rflow: visible; height: 50px; width: 100px; border: solid; border-width: 2px 3px)html"
      u8R"html( 4px 5px; padding: 4px 5px 7px 8px; margin: 1px 2px 3px 4px; display: block; fon)html"
      u8R"html(t-size: 20px; line-height: 24px })html",
      {u8R"html(<div rect="0 0 800 71"><i rect="0 17 5.546875 11">a</i> <div class=a rect="8.328)html"
       u8R"html(125 0 127 71"><div class=c rect="12.328125 1 121 67">block</div></div> <i rect=")html"
       u8R"html(138.10938 17 5.546875 11">b</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { display: inline-block } .c { ove)html"
      u8R"html(rflow: visible; height: 8px; width: 100px; border: solid; border-width: 2px 3px )html"
      u8R"html(4px 5px; padding: 4px 5px 7px 8px; margin: 1px 2px 3px 4px; display: block; font)html"
      u8R"html(-size: 20px; line-height: 24px })html",
      {u8R"html(<div rect="0 0 800 29"><i rect="0 17 5.546875 11">a</i> <div class=a rect="8.328)html"
       u8R"html(125 0 127 29"><div class=c rect="12.328125 1 121 25">block</div></div> <i rect=")html"
       u8R"html(138.10938 17 5.546875 11">b</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { display: inline-block } .c { ove)html"
      u8R"html(rflow: auto; height: 50px; width: 100px; border: solid; border-width: 2px 3px 4p)html"
      u8R"html(x 5px; padding: 4px 5px 7px 8px; margin: 1px 2px 3px 4px; display: block; font-s)html"
      u8R"html(ize: 20px; line-height: 24px })html",
      {u8R"html(<div rect="0 0 800 73"><i rect="0 62 5.546875 11">a</i> <div class=a rect="8.328)html"
       u8R"html(125 0 127 71"><div class=c rect="12.328125 1 121 67">block</div></div> <i rect=")html"
       u8R"html(138.10938 62 5.546875 11">b</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { display: inline-block } .c { ove)html"
      u8R"html(rflow: auto; height: 8px; width: 100px; border: solid; border-width: 2px 3px 4px)html"
      u8R"html( 5px; padding: 4px 5px 7px 8px; margin: 1px 2px 3px 4px; display: block; font-si)html"
      u8R"html(ze: 20px; line-height: 24px })html",
      {u8R"html(<div rect="0 0 800 31"><i rect="0 20 5.546875 11">a</i> <div class=a rect="8.328)html"
       u8R"html(125 0 127 29"><div class=c rect="12.328125 1 121 25">block</div></div> <i rect=")html"
       u8R"html(138.10938 20 5.546875 11">b</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { display: inline-block } .c { ove)html"
      u8R"html(rflow: hidden; height: 50px; width: 100px; border: solid; border-width: 2px 3px )html"
      u8R"html(4px 5px; padding: 4px 5px 7px 8px; margin: 1px 2px 3px 4px; display: flex; font-)html"
      u8R"html(size: 20px; line-height: 24px })html",
      {u8R"html(<div rect="0 0 800 71"><i rect="0 17 5.546875 11">a</i> <div class=a rect="8.328)html"
       u8R"html(125 0 127 71"><div class=c rect="12.328125 1 121 67">block</div></div> <i rect=")html"
       u8R"html(138.10938 17 5.546875 11">b</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { display: inline-block } .c { ove)html"
      u8R"html(rflow: hidden; height: 8px; width: 100px; border: solid; border-width: 2px 3px 4)html"
      u8R"html(px 5px; padding: 4px 5px 7px 8px; margin: 1px 2px 3px 4px; display: flex; font-s)html"
      u8R"html(ize: 20px; line-height: 24px })html",
      {u8R"html(<div rect="0 0 800 29"><i rect="0 17 5.546875 11">a</i> <div class=a rect="8.328)html"
       u8R"html(125 0 127 29"><div class=c rect="12.328125 1 121 25">block</div></div> <i rect=")html"
       u8R"html(138.10938 17 5.546875 11">b</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { display: inline-block } .c { ove)html"
      u8R"html(rflow: clip; height: 50px; width: 100px; border: solid; border-width: 2px 3px 4p)html"
      u8R"html(x 5px; padding: 4px 5px 7px 8px; margin: 1px 2px 3px 4px; display: flex; font-si)html"
      u8R"html(ze: 20px; line-height: 24px })html",
      {u8R"html(<div rect="0 0 800 71"><i rect="0 17 5.546875 11">a</i> <div class=a rect="8.328)html"
       u8R"html(125 0 127 71"><div class=c rect="12.328125 1 121 67">block</div></div> <i rect=")html"
       u8R"html(138.10938 17 5.546875 11">b</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { display: inline-block } .c { ove)html"
      u8R"html(rflow: clip; height: 8px; width: 100px; border: solid; border-width: 2px 3px 4px)html"
      u8R"html( 5px; padding: 4px 5px 7px 8px; margin: 1px 2px 3px 4px; display: flex; font-siz)html"
      u8R"html(e: 20px; line-height: 24px })html",
      {u8R"html(<div rect="0 0 800 29"><i rect="0 17 5.546875 11">a</i> <div class=a rect="8.328)html"
       u8R"html(125 0 127 29"><div class=c rect="12.328125 1 121 25">block</div></div> <i rect=")html"
       u8R"html(138.10938 17 5.546875 11">b</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { display: inline-block } .c { ove)html"
      u8R"html(rflow: visible; height: 50px; width: 100px; border: solid; border-width: 2px 3px)html"
      u8R"html( 4px 5px; padding: 4px 5px 7px 8px; margin: 1px 2px 3px 4px; display: flex; font)html"
      u8R"html(-size: 20px; line-height: 24px })html",
      {u8R"html(<div rect="0 0 800 71"><i rect="0 17 5.546875 11">a</i> <div class=a rect="8.328)html"
       u8R"html(125 0 127 71"><div class=c rect="12.328125 1 121 67">block</div></div> <i rect=")html"
       u8R"html(138.10938 17 5.546875 11">b</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { display: inline-block } .c { ove)html"
      u8R"html(rflow: visible; height: 8px; width: 100px; border: solid; border-width: 2px 3px )html"
      u8R"html(4px 5px; padding: 4px 5px 7px 8px; margin: 1px 2px 3px 4px; display: flex; font-)html"
      u8R"html(size: 20px; line-height: 24px })html",
      {u8R"html(<div rect="0 0 800 29"><i rect="0 17 5.546875 11">a</i> <div class=a rect="8.328)html"
       u8R"html(125 0 127 29"><div class=c rect="12.328125 1 121 25">block</div></div> <i rect=")html"
       u8R"html(138.10938 17 5.546875 11">b</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { display: inline-block } .c { ove)html"
      u8R"html(rflow: auto; height: 50px; width: 100px; border: solid; border-width: 2px 3px 4p)html"
      u8R"html(x 5px; padding: 4px 5px 7px 8px; margin: 1px 2px 3px 4px; display: flex; font-si)html"
      u8R"html(ze: 20px; line-height: 24px })html",
      {u8R"html(<div rect="0 0 800 71"><i rect="0 17 5.546875 11">a</i> <div class=a rect="8.328)html"
       u8R"html(125 0 127 71"><div class=c rect="12.328125 1 121 67">block</div></div> <i rect=")html"
       u8R"html(138.10938 17 5.546875 11">b</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { display: inline-block } .c { ove)html"
      u8R"html(rflow: auto; height: 8px; width: 100px; border: solid; border-width: 2px 3px 4px)html"
      u8R"html( 5px; padding: 4px 5px 7px 8px; margin: 1px 2px 3px 4px; display: flex; font-siz)html"
      u8R"html(e: 20px; line-height: 24px })html",
      {u8R"html(<div rect="0 0 800 29"><i rect="0 17 5.546875 11">a</i> <div class=a rect="8.328)html"
       u8R"html(125 0 127 29"><div class=c rect="12.328125 1 121 25">block</div></div> <i rect=")html"
       u8R"html(138.10938 17 5.546875 11">b</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { display: inline-block } .c { ove)html"
      u8R"html(rflow: hidden; height: 50px; width: 100px; border: solid; border-width: 2px 3px )html"
      u8R"html(4px 5px; padding: 4px 5px 7px 8px; margin: 1px 2px 3px 4px; display: grid; font-)html"
      u8R"html(size: 20px; line-height: 24px })html",
      {u8R"html(<div rect="0 0 800 71"><i rect="0 17 5.546875 11">a</i> <div class=a rect="8.328)html"
       u8R"html(125 0 127 71"><div class=c rect="12.328125 1 121 67">block</div></div> <i rect=")html"
       u8R"html(138.10938 17 5.546875 11">b</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { display: inline-block } .c { ove)html"
      u8R"html(rflow: hidden; height: 8px; width: 100px; border: solid; border-width: 2px 3px 4)html"
      u8R"html(px 5px; padding: 4px 5px 7px 8px; margin: 1px 2px 3px 4px; display: grid; font-s)html"
      u8R"html(ize: 20px; line-height: 24px })html",
      {u8R"html(<div rect="0 0 800 29"><i rect="0 17 5.546875 11">a</i> <div class=a rect="8.328)html"
       u8R"html(125 0 127 29"><div class=c rect="12.328125 1 121 25">block</div></div> <i rect=")html"
       u8R"html(138.10938 17 5.546875 11">b</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { display: inline-block } .c { ove)html"
      u8R"html(rflow: clip; height: 50px; width: 100px; border: solid; border-width: 2px 3px 4p)html"
      u8R"html(x 5px; padding: 4px 5px 7px 8px; margin: 1px 2px 3px 4px; display: grid; font-si)html"
      u8R"html(ze: 20px; line-height: 24px })html",
      {u8R"html(<div rect="0 0 800 71"><i rect="0 17 5.546875 11">a</i> <div class=a rect="8.328)html"
       u8R"html(125 0 127 71"><div class=c rect="12.328125 1 121 67">block</div></div> <i rect=")html"
       u8R"html(138.10938 17 5.546875 11">b</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { display: inline-block } .c { ove)html"
      u8R"html(rflow: clip; height: 8px; width: 100px; border: solid; border-width: 2px 3px 4px)html"
      u8R"html( 5px; padding: 4px 5px 7px 8px; margin: 1px 2px 3px 4px; display: grid; font-siz)html"
      u8R"html(e: 20px; line-height: 24px })html",
      {u8R"html(<div rect="0 0 800 29"><i rect="0 17 5.546875 11">a</i> <div class=a rect="8.328)html"
       u8R"html(125 0 127 29"><div class=c rect="12.328125 1 121 25">block</div></div> <i rect=")html"
       u8R"html(138.10938 17 5.546875 11">b</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { display: inline-block } .c { ove)html"
      u8R"html(rflow: visible; height: 50px; width: 100px; border: solid; border-width: 2px 3px)html"
      u8R"html( 4px 5px; padding: 4px 5px 7px 8px; margin: 1px 2px 3px 4px; display: grid; font)html"
      u8R"html(-size: 20px; line-height: 24px })html",
      {u8R"html(<div rect="0 0 800 71"><i rect="0 17 5.546875 11">a</i> <div class=a rect="8.328)html"
       u8R"html(125 0 127 71"><div class=c rect="12.328125 1 121 67">block</div></div> <i rect=")html"
       u8R"html(138.10938 17 5.546875 11">b</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { display: inline-block } .c { ove)html"
      u8R"html(rflow: visible; height: 8px; width: 100px; border: solid; border-width: 2px 3px )html"
      u8R"html(4px 5px; padding: 4px 5px 7px 8px; margin: 1px 2px 3px 4px; display: grid; font-)html"
      u8R"html(size: 20px; line-height: 24px })html",
      {u8R"html(<div rect="0 0 800 29"><i rect="0 17 5.546875 11">a</i> <div class=a rect="8.328)html"
       u8R"html(125 0 127 29"><div class=c rect="12.328125 1 121 25">block</div></div> <i rect=")html"
       u8R"html(138.10938 17 5.546875 11">b</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { display: inline-block } .c { ove)html"
      u8R"html(rflow: auto; height: 50px; width: 100px; border: solid; border-width: 2px 3px 4p)html"
      u8R"html(x 5px; padding: 4px 5px 7px 8px; margin: 1px 2px 3px 4px; display: grid; font-si)html"
      u8R"html(ze: 20px; line-height: 24px })html",
      {u8R"html(<div rect="0 0 800 71"><i rect="0 17 5.546875 11">a</i> <div class=a rect="8.328)html"
       u8R"html(125 0 127 71"><div class=c rect="12.328125 1 121 67">block</div></div> <i rect=")html"
       u8R"html(138.10938 17 5.546875 11">b</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { display: inline-block } .c { ove)html"
      u8R"html(rflow: auto; height: 8px; width: 100px; border: solid; border-width: 2px 3px 4px)html"
      u8R"html( 5px; padding: 4px 5px 7px 8px; margin: 1px 2px 3px 4px; display: grid; font-siz)html"
      u8R"html(e: 20px; line-height: 24px })html",
      {u8R"html(<div rect="0 0 800 29"><i rect="0 17 5.546875 11">a</i> <div class=a rect="8.328)html"
       u8R"html(125 0 127 29"><div class=c rect="12.328125 1 121 25">block</div></div> <i rect=")html"
       u8R"html(138.10938 17 5.546875 11">b</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { display: inline-block } .c { ove)html"
      u8R"html(rflow: hidden; height: 50px; width: 100px; border: solid; border-width: 2px 3px )html"
      u8R"html(4px 5px; padding: 4px 5px 7px 8px; margin: 1px 2px 3px 4px; display: inline-bloc)html"
      u8R"html(k; font-size: 20px; line-height: 24px })html",
      {u8R"html(<div rect="0 0 800 73"><i rect="0 62 5.546875 11">a</i> <div class=a rect="8.328)html"
       u8R"html(125 0 127 73"><div class=c rect="12.328125 1 121 67">block</div></div> <i rect=")html"
       u8R"html(138.10938 62 5.546875 11">b</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { display: inline-block } .c { ove)html"
      u8R"html(rflow: hidden; height: 8px; width: 100px; border: solid; border-width: 2px 3px 4)html"
      u8R"html(px 5px; padding: 4px 5px 7px 8px; margin: 1px 2px 3px 4px; display: inline-block)html"
      u8R"html(; font-size: 20px; line-height: 24px })html",
      {u8R"html(<div rect="0 0 800 31"><i rect="0 20 5.546875 11">a</i> <div class=a rect="8.328)html"
       u8R"html(125 0 127 31"><div class=c rect="12.328125 1 121 25">block</div></div> <i rect=")html"
       u8R"html(138.10938 20 5.546875 11">b</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { display: inline-block } .c { ove)html"
      u8R"html(rflow: clip; height: 50px; width: 100px; border: solid; border-width: 2px 3px 4p)html"
      u8R"html(x 5px; padding: 4px 5px 7px 8px; margin: 1px 2px 3px 4px; display: inline-block;)html"
      u8R"html( font-size: 20px; line-height: 24px })html",
      {u8R"html(<div rect="0 0 800 71"><i rect="0 17 5.546875 11">a</i> <div class=a rect="8.328)html"
       u8R"html(125 0 127 71"><div class=c rect="12.328125 1 121 67">block</div></div> <i rect=")html"
       u8R"html(138.10938 17 5.546875 11">b</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { display: inline-block } .c { ove)html"
      u8R"html(rflow: clip; height: 8px; width: 100px; border: solid; border-width: 2px 3px 4px)html"
      u8R"html( 5px; padding: 4px 5px 7px 8px; margin: 1px 2px 3px 4px; display: inline-block; )html"
      u8R"html(font-size: 20px; line-height: 24px })html",
      {u8R"html(<div rect="0 0 800 29"><i rect="0 17 5.546875 11">a</i> <div class=a rect="8.328)html"
       u8R"html(125 0 127 29"><div class=c rect="12.328125 1 121 25">block</div></div> <i rect=")html"
       u8R"html(138.10938 17 5.546875 11">b</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { display: inline-block } .c { ove)html"
      u8R"html(rflow: visible; height: 50px; width: 100px; border: solid; border-width: 2px 3px)html"
      u8R"html( 4px 5px; padding: 4px 5px 7px 8px; margin: 1px 2px 3px 4px; display: inline-blo)html"
      u8R"html(ck; font-size: 20px; line-height: 24px })html",
      {u8R"html(<div rect="0 0 800 71"><i rect="0 17 5.546875 11">a</i> <div class=a rect="8.328)html"
       u8R"html(125 0 127 71"><div class=c rect="12.328125 1 121 67">block</div></div> <i rect=")html"
       u8R"html(138.10938 17 5.546875 11">b</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { display: inline-block } .c { ove)html"
      u8R"html(rflow: visible; height: 8px; width: 100px; border: solid; border-width: 2px 3px )html"
      u8R"html(4px 5px; padding: 4px 5px 7px 8px; margin: 1px 2px 3px 4px; display: inline-bloc)html"
      u8R"html(k; font-size: 20px; line-height: 24px })html",
      {u8R"html(<div rect="0 0 800 29"><i rect="0 17 5.546875 11">a</i> <div class=a rect="8.328)html"
       u8R"html(125 0 127 29"><div class=c rect="12.328125 1 121 25">block</div></div> <i rect=")html"
       u8R"html(138.10938 17 5.546875 11">b</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { display: inline-block } .c { ove)html"
      u8R"html(rflow: auto; height: 50px; width: 100px; border: solid; border-width: 2px 3px 4p)html"
      u8R"html(x 5px; padding: 4px 5px 7px 8px; margin: 1px 2px 3px 4px; display: inline-block;)html"
      u8R"html( font-size: 20px; line-height: 24px })html",
      {u8R"html(<div rect="0 0 800 73"><i rect="0 62 5.546875 11">a</i> <div class=a rect="8.328)html"
       u8R"html(125 0 127 73"><div class=c rect="12.328125 1 121 67">block</div></div> <i rect=")html"
       u8R"html(138.10938 62 5.546875 11">b</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { display: inline-block } .c { ove)html"
      u8R"html(rflow: auto; height: 8px; width: 100px; border: solid; border-width: 2px 3px 4px)html"
      u8R"html( 5px; padding: 4px 5px 7px 8px; margin: 1px 2px 3px 4px; display: inline-block; )html"
      u8R"html(font-size: 20px; line-height: 24px })html",
      {u8R"html(<div rect="0 0 800 31"><i rect="0 20 5.546875 11">a</i> <div class=a rect="8.328)html"
       u8R"html(125 0 127 31"><div class=c rect="12.328125 1 121 25">block</div></div> <i rect=")html"
       u8R"html(138.10938 20 5.546875 11">b</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { display: inline-block } .c { ove)html"
      u8R"html(rflow: hidden; height: 50px; width: 100px; border: solid; border-width: 2px 3px )html"
      u8R"html(4px 5px; padding: 4px 5px 7px 8px; margin: 1px 2px 3px 4px; display: inline-flex)html"
      u8R"html(; font-size: 20px; line-height: 24px })html",
      {u8R"html(<div rect="0 0 800 71"><i rect="0 17 5.546875 11">a</i> <div class=a rect="8.328)html"
       u8R"html(125 0 127 71"><div class=c rect="12.328125 1 121 67">block</div></div> <i rect=")html"
       u8R"html(138.10938 17 5.546875 11">b</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { display: inline-block } .c { ove)html"
      u8R"html(rflow: hidden; height: 8px; width: 100px; border: solid; border-width: 2px 3px 4)html"
      u8R"html(px 5px; padding: 4px 5px 7px 8px; margin: 1px 2px 3px 4px; display: inline-flex;)html"
      u8R"html( font-size: 20px; line-height: 24px })html",
      {u8R"html(<div rect="0 0 800 29"><i rect="0 17 5.546875 11">a</i> <div class=a rect="8.328)html"
       u8R"html(125 0 127 29"><div class=c rect="12.328125 1 121 25">block</div></div> <i rect=")html"
       u8R"html(138.10938 17 5.546875 11">b</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { display: inline-block } .c { ove)html"
      u8R"html(rflow: clip; height: 50px; width: 100px; border: solid; border-width: 2px 3px 4p)html"
      u8R"html(x 5px; padding: 4px 5px 7px 8px; margin: 1px 2px 3px 4px; display: inline-flex; )html"
      u8R"html(font-size: 20px; line-height: 24px })html",
      {u8R"html(<div rect="0 0 800 71"><i rect="0 17 5.546875 11">a</i> <div class=a rect="8.328)html"
       u8R"html(125 0 127 71"><div class=c rect="12.328125 1 121 67">block</div></div> <i rect=")html"
       u8R"html(138.10938 17 5.546875 11">b</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { display: inline-block } .c { ove)html"
      u8R"html(rflow: clip; height: 8px; width: 100px; border: solid; border-width: 2px 3px 4px)html"
      u8R"html( 5px; padding: 4px 5px 7px 8px; margin: 1px 2px 3px 4px; display: inline-flex; f)html"
      u8R"html(ont-size: 20px; line-height: 24px })html",
      {u8R"html(<div rect="0 0 800 29"><i rect="0 17 5.546875 11">a</i> <div class=a rect="8.328)html"
       u8R"html(125 0 127 29"><div class=c rect="12.328125 1 121 25">block</div></div> <i rect=")html"
       u8R"html(138.10938 17 5.546875 11">b</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { display: inline-block } .c { ove)html"
      u8R"html(rflow: visible; height: 50px; width: 100px; border: solid; border-width: 2px 3px)html"
      u8R"html( 4px 5px; padding: 4px 5px 7px 8px; margin: 1px 2px 3px 4px; display: inline-fle)html"
      u8R"html(x; font-size: 20px; line-height: 24px })html",
      {u8R"html(<div rect="0 0 800 71"><i rect="0 17 5.546875 11">a</i> <div class=a rect="8.328)html"
       u8R"html(125 0 127 71"><div class=c rect="12.328125 1 121 67">block</div></div> <i rect=")html"
       u8R"html(138.10938 17 5.546875 11">b</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { display: inline-block } .c { ove)html"
      u8R"html(rflow: visible; height: 8px; width: 100px; border: solid; border-width: 2px 3px )html"
      u8R"html(4px 5px; padding: 4px 5px 7px 8px; margin: 1px 2px 3px 4px; display: inline-flex)html"
      u8R"html(; font-size: 20px; line-height: 24px })html",
      {u8R"html(<div rect="0 0 800 29"><i rect="0 17 5.546875 11">a</i> <div class=a rect="8.328)html"
       u8R"html(125 0 127 29"><div class=c rect="12.328125 1 121 25">block</div></div> <i rect=")html"
       u8R"html(138.10938 17 5.546875 11">b</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { display: inline-block } .c { ove)html"
      u8R"html(rflow: auto; height: 50px; width: 100px; border: solid; border-width: 2px 3px 4p)html"
      u8R"html(x 5px; padding: 4px 5px 7px 8px; margin: 1px 2px 3px 4px; display: inline-flex; )html"
      u8R"html(font-size: 20px; line-height: 24px })html",
      {u8R"html(<div rect="0 0 800 71"><i rect="0 17 5.546875 11">a</i> <div class=a rect="8.328)html"
       u8R"html(125 0 127 71"><div class=c rect="12.328125 1 121 67">block</div></div> <i rect=")html"
       u8R"html(138.10938 17 5.546875 11">b</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { font: 10px/10px 'Liberation Sans' } .a { display: inline-block } .c { ove)html"
      u8R"html(rflow: auto; height: 8px; width: 100px; border: solid; border-width: 2px 3px 4px)html"
      u8R"html( 5px; padding: 4px 5px 7px 8px; margin: 1px 2px 3px 4px; display: inline-flex; f)html"
      u8R"html(ont-size: 20px; line-height: 24px })html",
      {u8R"html(<div rect="0 0 800 29"><i rect="0 17 5.546875 11">a</i> <div class=a rect="8.328)html"
       u8R"html(125 0 127 29"><div class=c rect="12.328125 1 121 25">block</div></div> <i rect=")html"
       u8R"html(138.10938 17 5.546875 11">b</i></div>)html"});
  }

  TEST_CASE("BlockLayout: `right` is line-right in sideways lines",
            "[Layout][BlockLayout][css-align-3:positional-values]")
  {
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: sideways-lr } .a { position: absolute; left)html"
      u8R"html(: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: )html"
      u8R"html(absolute; position-anchor: --a; inset: 10px 20px 30px 40px; justify-self: right )html"
      u8R"html(})html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="44 11 170 24.46875">ab cd</div></div>)html"});
  }

  TEST_CASE("BlockLayout: `align-content` in columns",
            "[Layout][BlockLayout][css-align-3:distribution-block]")
  {
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { columns: 2; column-ga)html"
      u8R"html(p: 0; width: 200px } .w { break-inside: avoid } .t { height: 30px; display: list)html"
      u8R"html(-item; align-content: end })html",
      {u8R"html(<div class=c rect="0 0 200 30"><div class=w rect="0 0 100 30"><div class=t rect=)html"
       u8R"html("0 0 100 30"><span rect="0 19 5 11">x</span></div></div><div rect="100 0 100 20")html"
       u8R"html( style='height: 20px'></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { columns: 2; column-ga)html"
      u8R"html(p: 0; width: 200px; height: 40px; column-fill: auto } .t { height: 60px; display)html"
      u8R"html(: list-item; align-content: end })html",
      {u8R"html(<div class=c rect="0 0 200 40"><div class=t><div rect="0 30 100 10">x</div></div)html"
       u8R"html(></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { columns: 2; column-ga)html"
      u8R"html(p: 0; width: 200px } .w { break-inside: avoid } .t { height: 30px; display: list)html"
      u8R"html(-item; align-content: center })html",
      {u8R"html(<div class=c rect="0 0 200 30"><div class=w rect="0 0 100 30"><div class=t rect=)html"
       u8R"html("0 0 100 30"><span rect="0 9 5 11">x</span></div></div><div rect="100 0 100 20" )html"
       u8R"html(style='height: 20px'></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { columns: 2; column-ga)html"
      u8R"html(p: 0; width: 200px; height: 40px; column-fill: auto } .t { height: 60px; display)html"
      u8R"html(: list-item; align-content: center })html",
      {u8R"html(<div class=c rect="0 0 200 40"><div class=t><div rect="0 15 100 10">x</div></div)html"
       u8R"html(></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { columns: 2; column-ga)html"
      u8R"html(p: 0; width: 200px } .w { break-inside: avoid } .t { height: 30px; display: bloc)html"
      u8R"html(k; align-content: end })html",
      {u8R"html(<div class=c rect="0 0 200 30"><div class=w rect="0 0 100 30"><div class=t rect=)html"
       u8R"html("0 0 100 30"><span rect="0 19 5 11">x</span></div></div><div rect="100 0 100 20")html"
       u8R"html( style='height: 20px'></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { columns: 2; column-ga)html"
      u8R"html(p: 0; width: 200px; height: 40px; column-fill: auto } .t { height: 60px; display)html"
      u8R"html(: block; align-content: end })html",
      {u8R"html(<div class=c rect="0 0 200 40"><div class=t><div rect="0 30 100 10">x</div></div)html"
       u8R"html(></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { columns: 2; column-ga)html"
      u8R"html(p: 0; width: 200px } .w { break-inside: avoid } .t { height: 30px; display: bloc)html"
      u8R"html(k; align-content: center })html",
      {u8R"html(<div class=c rect="0 0 200 30"><div class=w rect="0 0 100 30"><div class=t rect=)html"
       u8R"html("0 0 100 30"><span rect="0 9 5 11">x</span></div></div><div rect="100 0 100 20" )html"
       u8R"html(style='height: 20px'></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { columns: 2; column-ga)html"
      u8R"html(p: 0; width: 200px; height: 40px; column-fill: auto } .t { height: 60px; display)html"
      u8R"html(: block; align-content: center })html",
      {u8R"html(<div class=c rect="0 0 200 40"><div class=t><div rect="0 15 100 10">x</div></div)html"
       u8R"html(></div>)html"});
  }

  TEST_CASE("BlockLayout: content that columns break is not aligned",
            "[Layout][BlockLayout][css-align-3:distribution-block]")
  {
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { columns: 3; column-ga)html"
      u8R"html(p: 0; column-fill: auto; width: 300px; height: 50px } .t { height: 120px; align-)html"
      u8R"html(content: center } .v { height: 0 } .l { height: 25px; break-inside: avoid })html",
      {u8R"html(<div class=c rect="0 0 300 50"><div class=t>ab<br>cd<div class=v>ef<br>gh<div cl)html"
       u8R"html(ass=l rect="100 0 100 25"></div><div rect="100 25 100 25" style="height: 25px"><)html"
       u8R"html(/div></div></div></div>)html",
       u8R"html(<div class=c rect="0 0 300 50"><div class=t>ab<br>cd<div class=v rect="0 35 100 )html"
       u8R"html(0">ef</div></div></div>)html",
       u8R"html(<div class=c rect="0 0 300 50"><div class=t>ab<br>cd<i class=l style="float: lef)html"
       u8R"html(t; height: 60px">ef</i></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { columns: 3; column-ga)html"
      u8R"html(p: 0; column-fill: auto; width: 300px; height: 50px } .t { height: 120px; align-)html"
      u8R"html(content: center } .v { height: auto } .l { height: 25px; break-inside: avoid })html",
      {u8R"html(<div class=c rect="0 0 300 50"><div class=t>ab<br>cd<div class=v>ef<br>gh<div cl)html"
       u8R"html(ass=l rect="100 0 100 25"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { columns: 3; column-ga)html"
      u8R"html(p: 0; column-fill: auto; width: 300px; height: 50px } .t { height: 120px; align-)html"
      u8R"html(content: end } .v { height: 0 } .l { height: 25px; break-inside: avoid })html",
      {u8R"html(<div class=c rect="0 0 300 50"><div class=t>ab<br>cd<div class=v>ef<br>gh<div cl)html"
       u8R"html(ass=l rect="100 0 100 25"></div><div rect="100 25 100 25" style="height: 25px"><)html"
       u8R"html(/div></div></div></div>)html",
       u8R"html(<div class=c rect="0 0 300 50"><div class=t>ab<br>cd<i class=l style="float: lef)html"
       u8R"html(t; height: 60px">ef</i></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { columns: 3; column-ga)html"
      u8R"html(p: 0; column-fill: auto; width: 300px; height: 50px } .t { height: 120px; align-)html"
      u8R"html(content: end } .v { height: auto } .l { height: 25px; break-inside: avoid })html",
      {u8R"html(<div class=c rect="0 0 300 50"><div class=t>ab<br>cd<div class=v>ef<br>gh<div cl)html"
       u8R"html(ass=l rect="100 0 100 25"></div></div></div></div>)html"});
  }

  TEST_CASE("BlockLayout: the baselines of grids in vertical text",
            "[Layout][BlockLayout][css-align-3:baseline-export]")
  {
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .w { margin: 10px; line-height: 0; writing)html"
      u8R"html(-mode: vertical-rl; text-orientation: sideways } .g { display: inline-grid; grid)html"
      u8R"html(-auto-flow: column } .i { width: 150px; height: 100px } .j { align-self: baselin)html"
      u8R"html(e; width: 75px; height: 50px;  } .k { width: 100px; height: 75px } .b { display:)html"
      u8R"html( inline-block; width: 20px; height: 10px })html",
      {u8R"html(<div class=w rect="10 10 150 235"><div class=b rect="85 10 20 10"></div><div cla)html"
       u8R"html(ss=g rect="10 20 150 225"><div class=i rect="10 20 150 100"></div><div class=j r)html"
       u8R"html(ect="85 120 75 50"></div><div class=k rect="60 170 100 75"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .w { margin: 10px; line-height: 0; writing)html"
      u8R"html(-mode: vertical-lr; text-orientation: sideways } .g { display: inline-grid; grid)html"
      u8R"html(-auto-flow: column } .i { width: 150px; height: 100px } .j { align-self: baselin)html"
      u8R"html(e; width: 75px; height: 50px;  } .k { width: 100px; height: 75px } .b { display:)html"
      u8R"html( inline-block; width: 20px; height: 10px })html",
      {u8R"html(<div class=w rect="10 10 150 235"><div class=b rect="10 10 20 10"></div><div cla)html"
       u8R"html(ss=g rect="10 20 150 225"><div class=i rect="10 20 150 100"></div><div class=j r)html"
       u8R"html(ect="10 120 75 50"></div><div class=k rect="10 170 100 75"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .w { margin: 10px; line-height: 0; writing)html"
      u8R"html(-mode: vertical-lr; text-orientation: sideways } .g { display: inline-grid; grid)html"
      u8R"html(-auto-flow: column } .i { width: 150px; height: 100px } .j { align-self: baselin)html"
      u8R"html(e; width: 75px; height: 50px; writing-mode: horizontal-tb } .k { width: 100px; h)html"
      u8R"html(eight: 75px } .b { display: inline-block; width: 20px; height: 10px })html",
      {u8R"html(<div class=w rect="10 10 150 235"><div class=b rect="10 10 20 10"></div><div cla)html"
       u8R"html(ss=g rect="10 20 150 225"><div class=i rect="10 20 150 100"></div><div class=j r)html"
       u8R"html(ect="10 120 75 50"></div><div class=k rect="10 170 100 75"></div></div></div>)html"});
  }

  TEST_CASE("BlockLayout: the baselines of flex items whose blocks run the other way",
            "[Layout][BlockLayout][css-align-3:baseline-align-self]")
  {
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { display: flex; align-items: baseline;)html"
      u8R"html( width: 200px; writing-mode: vertical-lr } .a { font-size: 20px; writing-mode: v)html"
      u8R"html(ertical-rl; margin: 0 7px 0 3px } .b { font-size: 30px } .d { align-self: baseli)html"
      u8R"html(ne; writing-mode: vertical-rl })html",
      {u8R"html(<div class=c rect="0 0 200 60"><div class=a rect="153 0 40 20">a<br>b</div><div )html"
       u8R"html(class=b rect="0 20 60 30">c<br>d</div><div class=d rect="168 50 20 10">e<br>f</d)html"
       u8R"html(iv></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { display: flex; align-items: baseline;)html"
      u8R"html( width: 200px; writing-mode: vertical-lr } .a { font-size: 20px; writing-mode: v)html"
      u8R"html(ertical-lr; margin: 0 7px 0 3px } .b { font-size: 30px } .d { align-self: baseli)html"
      u8R"html(ne; writing-mode: vertical-rl })html",
      {u8R"html(<div class=c rect="0 0 200 60"><div class=a rect="5 0 40 20">a<br>b</div><div cl)html"
       u8R"html(ass=b rect="0 20 60 30">c<br>d</div><div class=d rect="180 50 20 10">e<br>f</div)html"
       u8R"html(></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { display: flex; align-items: baseline;)html"
      u8R"html( width: 200px; writing-mode: vertical-lr } .a { font-size: 20px; writing-mode: h)html"
      u8R"html(orizontal-tb; margin: 0 7px 0 3px } .b { font-size: 30px } .d { align-self: base)html"
      u8R"html(line; writing-mode: vertical-rl })html",
      {u8R"html(<div class=c rect="0 0 200 80"><div class=a rect="5 0 20 40">a<br>b</div><div cl)html"
       u8R"html(ass=b rect="0 40 60 30">c<br>d</div><div class=d rect="180 70 20 10">e<br>f</div)html"
       u8R"html(></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { display: flex; align-items: last base)html"
      u8R"html(line; width: 200px; writing-mode: vertical-lr } .a { font-size: 20px; writing-mo)html"
      u8R"html(de: vertical-rl; margin: 0 7px 0 3px } .b { font-size: 30px } .d { align-self: b)html"
      u8R"html(aseline; writing-mode: vertical-rl })html",
      {u8R"html(<div class=c rect="0 0 200 60"><div class=a rect="3 0 40 20">a<br>b</div><div cl)html"
       u8R"html(ass=b rect="140 20 60 30">c<br>d</div><div class=d rect="170 50 20 10">e<br>f</d)html"
       u8R"html(iv></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { display: flex; align-items: last base)html"
      u8R"html(line; width: 200px; writing-mode: vertical-lr } .a { font-size: 20px; writing-mo)html"
      u8R"html(de: vertical-lr; margin: 0 7px 0 3px } .b { font-size: 30px } .d { align-self: b)html"
      u8R"html(aseline; writing-mode: vertical-rl })html",
      {u8R"html(<div class=c rect="0 0 200 60"><div class=a rect="153 0 40 20">a<br>b</div><div )html"
       u8R"html(class=b rect="138 20 60 30">c<br>d</div><div class=d rect="168 50 20 10">e<br>f<)html"
       u8R"html(/div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { display: flex; align-items: last base)html"
      u8R"html(line; width: 200px; writing-mode: vertical-lr } .a { font-size: 20px; writing-mo)html"
      u8R"html(de: horizontal-tb; margin: 0 7px 0 3px } .b { font-size: 30px } .d { align-self:)html"
      u8R"html( baseline; writing-mode: vertical-rl })html",
      {u8R"html(<div class=c rect="0 0 200 80"><div class=a rect="173 0 20 40">a<br>b</div><div )html"
       u8R"html(class=b rect="138 40 60 30">c<br>d</div><div class=d rect="168 70 20 10">e<br>f<)html"
       u8R"html(/div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { display: flex; align-items: baseline;)html"
      u8R"html( width: 200px; writing-mode: vertical-rl } .a { font-size: 20px; writing-mode: v)html"
      u8R"html(ertical-rl; margin: 0 7px 0 3px } .b { font-size: 30px } .d { align-self: baseli)html"
      u8R"html(ne; writing-mode: vertical-rl })html",
      {u8R"html(<div class=c rect="0 0 200 60"><div class=a rect="153 0 40 20">a<br>b</div><div )html"
       u8R"html(class=b rect="138 20 60 30">c<br>d</div><div class=d rect="168 50 20 10">e<br>f<)html"
       u8R"html(/div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { display: flex; align-items: baseline;)html"
      u8R"html( width: 200px; writing-mode: vertical-rl } .a { font-size: 20px; writing-mode: v)html"
      u8R"html(ertical-lr; margin: 0 7px 0 3px } .b { font-size: 30px } .d { align-self: baseli)html"
      u8R"html(ne; writing-mode: vertical-rl })html",
      {u8R"html(<div class=c rect="0 0 200 60"><div class=a rect="3 0 40 20">a<br>b</div><div cl)html"
       u8R"html(ass=b rect="140 20 60 30">c<br>d</div><div class=d rect="170 50 20 10">e<br>f</d)html"
       u8R"html(iv></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { display: flex; align-items: baseline;)html"
      u8R"html( width: 200px; writing-mode: vertical-rl } .a { font-size: 20px; writing-mode: h)html"
      u8R"html(orizontal-tb; margin: 0 7px 0 3px } .b { font-size: 30px } .d { align-self: base)html"
      u8R"html(line; writing-mode: vertical-rl })html",
      {u8R"html(<div class=c rect="0 0 200 80"><div class=a rect="173 0 20 40">a<br>b</div><div )html"
       u8R"html(class=b rect="138 40 60 30">c<br>d</div><div class=d rect="168 70 20 10">e<br>f<)html"
       u8R"html(/div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { display: flex; align-items: last base)html"
      u8R"html(line; width: 200px; writing-mode: vertical-rl } .a { font-size: 20px; writing-mo)html"
      u8R"html(de: vertical-rl; margin: 0 7px 0 3px } .b { font-size: 30px } .d { align-self: b)html"
      u8R"html(aseline; writing-mode: vertical-rl })html",
      {u8R"html(<div class=c rect="0 0 200 60"><div class=a rect="5 0 40 20">a<br>b</div><div cl)html"
       u8R"html(ass=b rect="0 20 60 30">c<br>d</div><div class=d rect="180 50 20 10">e<br>f</div)html"
       u8R"html(></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { display: flex; align-items: last base)html"
      u8R"html(line; width: 200px; writing-mode: vertical-rl } .a { font-size: 20px; writing-mo)html"
      u8R"html(de: vertical-lr; margin: 0 7px 0 3px } .b { font-size: 30px } .d { align-self: b)html"
      u8R"html(aseline; writing-mode: vertical-rl })html",
      {u8R"html(<div class=c rect="0 0 200 60"><div class=a rect="153 0 40 20">a<br>b</div><div )html"
       u8R"html(class=b rect="0 20 60 30">c<br>d</div><div class=d rect="168 50 20 10">e<br>f</d)html"
       u8R"html(iv></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { display: flex; align-items: last base)html"
      u8R"html(line; width: 200px; writing-mode: vertical-rl } .a { font-size: 20px; writing-mo)html"
      u8R"html(de: horizontal-tb; margin: 0 7px 0 3px } .b { font-size: 30px } .d { align-self:)html"
      u8R"html( baseline; writing-mode: vertical-rl })html",
      {u8R"html(<div class=c rect="0 0 200 80"><div class=a rect="5 0 20 40">a<br>b</div><div cl)html"
       u8R"html(ass=b rect="0 40 60 30">c<br>d</div><div class=d rect="180 70 20 10">e<br>f</div)html"
       u8R"html(></div>)html"});
  }

  TEST_CASE("BlockLayout: grid items share the baselines of their final sizes",
            "[Layout][BlockLayout][css-align-3:baseline-align-self]")
  {
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .g { display: grid; width: 300px; height: )html"
      u8R"html(300px; grid: 200px 100px / 100px 200px; align-items: baseline } .a { height: 100)html"
      u8R"html(% } .b { font-size: 50px })html",
      {u8R"html(<div class=g rect="0 0 300 300"><div class=a rect="0 0 100 200"></div><div class)html"
       u8R"html(=b rect="100 160 200 50">c d</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .g { display: grid; width: 300px; height: )html"
      u8R"html(300px; grid: 200px 100px / 100px 200px; align-items: baseline } .a {  } .b { fon)html"
      u8R"html(t-size: 50px })html",
      {u8R"html(<div class=g rect="0 0 300 300"><div class=a rect="0 40 100 0"></div><div class=)html"
       u8R"html(b rect="100 0 200 50">c d</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .g { display: grid; width: 300px; height: )html"
      u8R"html(300px; grid: 200px 100px / 100px 200px; align-items: baseline } .a { height: 50%)html"
      u8R"html( } .b { font-size: 50px })html",
      {u8R"html(<div class=g rect="0 0 300 300"><div class=a rect="0 0 100 100"></div><div class)html"
       u8R"html(=b rect="100 60 200 50">c d</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .g { display: grid; width: 300px; grid: 20)html"
      u8R"html(0px 100px / 100px 200px; align-items: baseline } .a { writing-mode: vertical-rl;)html"
      u8R"html( text-orientation: sideways } .b { font-size: 50px })html",
      {u8R"html(<div class=g rect="0 0 300 300"><div class=a rect="0 0 100 150">aa a aaa a aa a<)html"
       u8R"html(/div><div class=b rect="100 110 200 50">c d</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .g { display: grid; width: 300px; height: )html"
      u8R"html(300px; grid: auto 100px / 100px 200px; align-items: baseline } .a { height: 100%)html"
      u8R"html( } .b { font-size: 50px })html",
      {u8R"html(<div class=g rect="0 0 300 300"><div class=a rect="0 0 100 200"></div><div class)html"
       u8R"html(=b rect="100 0 200 50">c d</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .g { display: grid; width: 300px; height: )html"
      u8R"html(300px; grid: auto 100px / 100px 200px; align-items: baseline } .a {  } .b { font)html"
      u8R"html(-size: 50px })html",
      {u8R"html(<div class=g rect="0 0 300 300"><div class=a rect="0 40 100 0"></div><div class=)html"
       u8R"html(b rect="100 0 200 50">c d</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .g { display: grid; width: 300px; height: )html"
      u8R"html(300px; grid: auto 100px / 100px 200px; align-items: baseline } .a { height: 50% )html"
      u8R"html(} .b { font-size: 50px })html",
      {u8R"html(<div class=g rect="0 0 300 300"><div class=a rect="0 0 100 100"></div><div class)html"
       u8R"html(=b rect="100 0 200 50">c d</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .g { display: grid; width: 300px; height: )html"
      u8R"html(300px; grid: 1fr 1fr / 100px 200px; align-items: baseline } .a { height: 100% } )html"
      u8R"html(.b { font-size: 50px })html",
      {u8R"html(<div class=g rect="0 0 300 300"><div class=a rect="0 0 100 150"></div><div class)html"
       u8R"html(=b rect="100 0 200 50">c d</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .g { display: grid; width: 300px; height: )html"
      u8R"html(300px; grid: 1fr 1fr / 100px 200px; align-items: baseline } .a {  } .b { font-si)html"
      u8R"html(ze: 50px })html",
      {u8R"html(<div class=g rect="0 0 300 300"><div class=a rect="0 40 100 0"></div><div class=)html"
       u8R"html(b rect="100 0 200 50">c d</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .g { display: grid; width: 300px; height: )html"
      u8R"html(300px; grid: 1fr 1fr / 100px 200px; align-items: baseline } .a { height: 50% } .)html"
      u8R"html(b { font-size: 50px })html",
      {u8R"html(<div class=g rect="0 0 300 300"><div class=a rect="0 0 100 75"></div><div class=)html"
       u8R"html(b rect="100 0 200 50">c d</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .w { height: 125px } .g { display: inline-)html"
      u8R"html(grid; align-items: baseline; grid-template: minmax(0px, 1fr) / 100px 100px } .a )html"
      u8R"html({ height: 50px } .b { height: 200% } .d { height: 25px; grid-column: span 2 })html",
      {u8R"html(<div class=w rect="0 0 800 125"><div class=g rect="0 0 200 75"><div class=a rect)html"
       u8R"html(="0 0 100 50"></div><div class=b rect="100 0 100 100"></div><div class=d rect="0)html"
       u8R"html( 50 200 25"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .w { height: 125px } .g { display: inline-)html"
      u8R"html(grid; align-items: baseline; grid-template: 1fr / 100px 100px } .a { height: 50p)html"
      u8R"html(x } .b { height: 200% } .d { height: 25px; grid-column: span 2 })html",
      {u8R"html(<div class=w rect="0 0 800 125"><div class=g rect="0 0 200 75"><div class=a rect)html"
       u8R"html(="0 0 100 50"></div><div class=b rect="100 0 100 100"></div><div class=d rect="0)html"
       u8R"html( 50 200 25"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .w { height: 125px } .g { display: inline-)html"
      u8R"html(grid; align-items: baseline; grid-template: auto / 100px 100px } .a { height: 50)html"
      u8R"html(px } .b { height: 200% } .d { height: 25px; grid-column: span 2 })html",
      {u8R"html(<div class=w rect="0 0 800 125"><div class=g rect="0 0 200 75"><div class=a rect)html"
       u8R"html(="0 0 100 50"></div><div class=b rect="100 0 100 100"></div><div class=d rect="0)html"
       u8R"html( 50 200 25"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .w { height: 125px } .g { display: inline-)html"
      u8R"html(grid; align-items: baseline; grid-template: min-content / 100px 100px } .a { hei)html"
      u8R"html(ght: 50px } .b { height: 200% } .d { height: 25px; grid-column: span 2 })html",
      {u8R"html(<div class=w rect="0 0 800 125"><div class=g rect="0 0 200 75"><div class=a rect)html"
       u8R"html(="0 0 100 50"></div><div class=b rect="100 0 100 100"></div><div class=d rect="0)html"
       u8R"html( 50 200 25"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .w { height: 125px } .g { display: inline-)html"
      u8R"html(grid; align-items: baseline; grid-template: 50px / 100px 100px } .a { height: 50)html"
      u8R"html(px } .b { height: 200% } .d { height: 25px; grid-column: span 2 })html",
      {u8R"html(<div class=w rect="0 0 800 125"><div class=g rect="0 0 200 75"><div class=a rect)html"
       u8R"html(="0 50 100 50"></div><div class=b rect="100 0 100 100"></div><div class=d rect=")html"
       u8R"html(0 50 200 25"></div></div></div>)html"});
  }

  TEST_CASE("BlockLayout: aligned content that overflows in columns",
            "[Layout][BlockLayout][css-align-3:distribution-block]")
  {
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { columns: 2; width: 200px; height: 100)html"
      u8R"html(px; column-fill: auto; column-gap: 0 } .p { height: 40px } .t { height: 5px; ali)html"
      u8R"html(gn-content: unsafe center } .i { height: 30px })html",
      {u8R"html(<div class=c rect="0 0 200 100"><div class=p rect="0 0 100 40"></div><div class=)html"
       u8R"html(t rect="0 40 100 5"><div class=i rect="0 27.5 100 30"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { columns: 2; width: 200px; height: 100)html"
      u8R"html(px; column-fill: auto; column-gap: 0 } .p { height: 40px } .t { height: 5px; ali)html"
      u8R"html(gn-content: unsafe end } .i { height: 30px })html",
      {u8R"html(<div class=c rect="0 0 200 100"><div class=p rect="0 0 100 40"></div><div class=)html"
       u8R"html(t rect="0 40 100 5"><div class=i rect="0 15 100 30"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { columns: 2; width: 200px; height: 100)html"
      u8R"html(px; column-fill: auto; column-gap: 0 } .p { height: 40px } .t { height: 5px; ali)html"
      u8R"html(gn-content: center } .i { height: 30px })html",
      {u8R"html(<div class=c rect="0 0 200 100"><div class=p rect="0 0 100 40"></div><div class=)html"
       u8R"html(t rect="0 40 100 5"><div class=i rect="0 40 100 30"></div></div></div>)html"});
  }

  TEST_CASE("BlockLayout: the columns of a multi-column container are aligned in it",
            "[Layout][BlockLayout][css-align-3:distribution-block]")
  {
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .t { width: 100px; columns: 2; column-gap:)html"
      u8R"html( 0; height: 80px; align-content: center })html",
      {u8R"html(<div class=t rect="0 0 100 80"><div style='height: 30px'></div></div><i rect="0 )html"
       u8R"html(80 10 10">a</i>)html",
       u8R"html(<div class=t rect="0 0 100 80"><div style='height: 30px'></div><div rect="0 42 1)html"
       u8R"html(00 5" style='column-span: all; height: 5px'></div><div style='height: 12px'></di)html"
       u8R"html(v></div><i rect="0 80 10 10">a</i>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .t { width: 100px; columns: 2; column-gap:)html"
      u8R"html( 0; height: 80px; column-fill: auto; align-content: center })html",
      {u8R"html(<div class=t rect="0 0 100 80"><div style='height: 30px'></div><div rect="0 15 1)html"
       u8R"html(00 5" style='column-span: all; height: 5px'></div><div rect="0 20 50 12" style=')html"
       u8R"html(height: 12px'></div></div><i rect="0 80 10 10">a</i>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .t { width: 100px; columns: 2; column-gap:)html"
      u8R"html( 0; height: 8px; align-content: center })html",
      {u8R"html(<div class=t rect="0 0 100 8"><div style='height: 30px'></div></div><i rect="0 8)html"
       u8R"html( 10 10">a</i>)html",
       u8R"html(<div class=t rect="0 0 100 8"><div style='height: 30px'></div><div rect="0 8 100)html"
       u8R"html( 5" style='column-span: all; height: 5px'></div><div style='height: 12px'></div>)html"
       u8R"html(</div><i rect="0 8 10 10">a</i>)html",
       u8R"html(<div class=t rect="0 0 100 8">aa bb cc<div rect="100 0 50 4" style='position: re)html"
       u8R"html(lative; height: 4px'><div rect="100 1 3 3" style='position: absolute; top: 1px; )html"
       u8R"html(width: 3px; height: 3px'></div></div></div><i rect="0 8 10 10">a</i>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .t { width: 100px; columns: 2; column-gap:)html"
      u8R"html( 0; min-height: 80px; padding: 5px; border: 1px solid; align-content: center })html",
      {u8R"html(<div class=t rect="0 0 112 92"><div style='height: 30px'></div></div><i rect="0 )html"
       u8R"html(92 10 10">a</i>)html",
       u8R"html(<div class=t rect="0 0 112 92"><div style='height: 30px'></div><div rect="6 48 1)html"
       u8R"html(00 5" style='column-span: all; height: 5px'></div><div style='height: 12px'></di)html"
       u8R"html(v></div><i rect="0 92 10 10">a</i>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .t { width: 100px; columns: 2; column-gap:)html"
      u8R"html( 0; height: 80px; column-gap: 10px; align-content: center })html",
      {u8R"html(<div class=t rect="0 0 100 80"><div style='height: 30px'></div></div><i rect="0 )html"
       u8R"html(80 10 10">a</i>)html",
       u8R"html(<div class=t rect="0 0 100 80"><div style='height: 30px'></div><div rect="0 42 1)html"
       u8R"html(00 5" style='column-span: all; height: 5px'></div><div style='height: 12px'></di)html"
       u8R"html(v></div><i rect="0 80 10 10">a</i>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .t { width: 100px; columns: 2; column-gap:)html"
      u8R"html( 0; height: 80px; align-content: end })html",
      {u8R"html(<div class=t rect="0 0 100 80"><div style='height: 30px'></div></div><i rect="0 )html"
       u8R"html(80 10 10">a</i>)html",
       u8R"html(<div class=t rect="0 0 100 80"><div style='height: 30px'></div><div rect="0 69 1)html"
       u8R"html(00 5" style='column-span: all; height: 5px'></div><div style='height: 12px'></di)html"
       u8R"html(v></div><i rect="0 80 10 10">a</i>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .t { width: 100px; columns: 2; column-gap:)html"
      u8R"html( 0; height: 80px; column-fill: auto; align-content: end })html",
      {u8R"html(<div class=t rect="0 0 100 80"><div style='height: 30px'></div><div rect="0 15 1)html"
       u8R"html(00 5" style='column-span: all; height: 5px'></div><div rect="0 20 50 12" style=')html"
       u8R"html(height: 12px'></div></div><i rect="0 80 10 10">a</i>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .t { width: 100px; columns: 2; column-gap:)html"
      u8R"html( 0; height: 8px; align-content: end })html",
      {u8R"html(<div class=t rect="0 0 100 8"><div style='height: 30px'></div></div><i rect="0 8)html"
       u8R"html( 10 10">a</i>)html",
       u8R"html(<div class=t rect="0 0 100 8"><div style='height: 30px'></div><div rect="0 8 100)html"
       u8R"html( 5" style='column-span: all; height: 5px'></div><div style='height: 12px'></div>)html"
       u8R"html(</div><i rect="0 8 10 10">a</i>)html",
       u8R"html(<div class=t rect="0 0 100 8">aa bb cc<div rect="100 0 50 4" style='position: re)html"
       u8R"html(lative; height: 4px'><div rect="100 1 3 3" style='position: absolute; top: 1px; )html"
       u8R"html(width: 3px; height: 3px'></div></div></div><i rect="0 8 10 10">a</i>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .t { width: 100px; columns: 2; column-gap:)html"
      u8R"html( 0; min-height: 80px; padding: 5px; border: 1px solid; align-content: end })html",
      {u8R"html(<div class=t rect="0 0 112 92"><div style='height: 30px'></div></div><i rect="0 )html"
       u8R"html(92 10 10">a</i>)html",
       u8R"html(<div class=t rect="0 0 112 92"><div style='height: 30px'></div><div rect="6 75 1)html"
       u8R"html(00 5" style='column-span: all; height: 5px'></div><div style='height: 12px'></di)html"
       u8R"html(v></div><i rect="0 92 10 10">a</i>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .t { width: 100px; columns: 2; column-gap:)html"
      u8R"html( 0; height: 80px; column-gap: 10px; align-content: end })html",
      {u8R"html(<div class=t rect="0 0 100 80"><div style='height: 30px'></div></div><i rect="0 )html"
       u8R"html(80 10 10">a</i>)html",
       u8R"html(<div class=t rect="0 0 100 80"><div style='height: 30px'></div><div rect="0 69 1)html"
       u8R"html(00 5" style='column-span: all; height: 5px'></div><div style='height: 12px'></di)html"
       u8R"html(v></div><i rect="0 80 10 10">a</i>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .t { width: 100px; columns: 2; column-gap:)html"
      u8R"html( 0; height: 80px; align-content: unsafe end })html",
      {u8R"html(<div class=t rect="0 0 100 80"><div style='height: 30px'></div></div><i rect="0 )html"
       u8R"html(80 10 10">a</i>)html",
       u8R"html(<div class=t rect="0 0 100 80"><div style='height: 30px'></div><div rect="0 69 1)html"
       u8R"html(00 5" style='column-span: all; height: 5px'></div><div style='height: 12px'></di)html"
       u8R"html(v></div><i rect="0 80 10 10">a</i>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .t { width: 100px; columns: 2; column-gap:)html"
      u8R"html( 0; height: 80px; column-fill: auto; align-content: unsafe end })html",
      {u8R"html(<div class=t rect="0 0 100 80"><div style='height: 30px'></div><div rect="0 15 1)html"
       u8R"html(00 5" style='column-span: all; height: 5px'></div><div rect="0 20 50 12" style=')html"
       u8R"html(height: 12px'></div></div><i rect="0 80 10 10">a</i>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .t { width: 100px; columns: 2; column-gap:)html"
      u8R"html( 0; height: 8px; align-content: unsafe end })html",
      {u8R"html(<div class=t rect="0 0 100 8"><div style='height: 30px'></div></div><i rect="0 8)html"
       u8R"html( 10 10">a</i>)html",
       u8R"html(<div class=t rect="0 0 100 8">aa bb cc<div rect="100 0 50 4" style='position: re)html"
       u8R"html(lative; height: 4px'><div rect="100 1 3 3" style='position: absolute; top: 1px; )html"
       u8R"html(width: 3px; height: 3px'></div></div></div><i rect="0 8 10 10">a</i>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .t { width: 100px; columns: 2; column-gap:)html"
      u8R"html( 0; min-height: 80px; padding: 5px; border: 1px solid; align-content: unsafe end)html"
      u8R"html( })html",
      {u8R"html(<div class=t rect="0 0 112 92"><div style='height: 30px'></div></div><i rect="0 )html"
       u8R"html(92 10 10">a</i>)html",
       u8R"html(<div class=t rect="0 0 112 92"><div style='height: 30px'></div><div rect="6 75 1)html"
       u8R"html(00 5" style='column-span: all; height: 5px'></div><div style='height: 12px'></di)html"
       u8R"html(v></div><i rect="0 92 10 10">a</i>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .t { width: 100px; columns: 2; column-gap:)html"
      u8R"html( 0; height: 80px; column-gap: 10px; align-content: unsafe end })html",
      {u8R"html(<div class=t rect="0 0 100 80"><div style='height: 30px'></div></div><i rect="0 )html"
       u8R"html(80 10 10">a</i>)html",
       u8R"html(<div class=t rect="0 0 100 80"><div style='height: 30px'></div><div rect="0 69 1)html"
       u8R"html(00 5" style='column-span: all; height: 5px'></div><div style='height: 12px'></di)html"
       u8R"html(v></div><i rect="0 80 10 10">a</i>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .t { width: 100px; columns: 2; column-gap:)html"
      u8R"html( 0; height: 80px; align-content: start })html",
      {u8R"html(<div class=t rect="0 0 100 80"><div style='height: 30px'></div></div><i rect="0 )html"
       u8R"html(80 10 10">a</i>)html",
       u8R"html(<div class=t rect="0 0 100 80"><div style='height: 30px'></div><div rect="0 15 1)html"
       u8R"html(00 5" style='column-span: all; height: 5px'></div><div style='height: 12px'></di)html"
       u8R"html(v></div><i rect="0 80 10 10">a</i>)html",
       u8R"html(<div class=t rect="0 0 100 80">aa bb cc<div rect="50 0 50 4" style='position: re)html"
       u8R"html(lative; height: 4px'><div rect="50 1 3 3" style='position: absolute; top: 1px; w)html"
       u8R"html(idth: 3px; height: 3px'></div></div></div><i rect="0 80 10 10">a</i>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .t { width: 100px; columns: 2; column-gap:)html"
      u8R"html( 0; height: 80px; column-fill: auto; align-content: start })html",
      {u8R"html(<div class=t rect="0 0 100 80"><div rect="0 0 50 30" style='height: 30px'></div>)html"
       u8R"html(</div><i rect="0 80 10 10">a</i>)html",
       u8R"html(<div class=t rect="0 0 100 80"><div style='height: 30px'></div><div rect="0 15 1)html"
       u8R"html(00 5" style='column-span: all; height: 5px'></div><div rect="0 20 50 12" style=')html"
       u8R"html(height: 12px'></div></div><i rect="0 80 10 10">a</i>)html",
       u8R"html(<div class=t rect="0 0 100 80">aa bb cc<div rect="0 20 50 4" style='position: re)html"
       u8R"html(lative; height: 4px'><div rect="0 21 3 3" style='position: absolute; top: 1px; w)html"
       u8R"html(idth: 3px; height: 3px'></div></div></div><i rect="0 80 10 10">a</i>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .t { width: 100px; columns: 2; column-gap:)html"
      u8R"html( 0; height: 8px; align-content: start })html",
      {u8R"html(<div class=t rect="0 0 100 8"><div style='height: 30px'></div></div><i rect="0 8)html"
       u8R"html( 10 10">a</i>)html",
       u8R"html(<div class=t rect="0 0 100 8"><div style='height: 30px'></div><div rect="0 8 100)html"
       u8R"html( 5" style='column-span: all; height: 5px'></div><div style='height: 12px'></div>)html"
       u8R"html(</div><i rect="0 8 10 10">a</i>)html",
       u8R"html(<div class=t rect="0 0 100 8">aa bb cc<div rect="100 0 50 4" style='position: re)html"
       u8R"html(lative; height: 4px'><div rect="100 1 3 3" style='position: absolute; top: 1px; )html"
       u8R"html(width: 3px; height: 3px'></div></div></div><i rect="0 8 10 10">a</i>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .t { width: 100px; columns: 2; column-gap:)html"
      u8R"html( 0; min-height: 80px; padding: 5px; border: 1px solid; align-content: start })html",
      {u8R"html(<div class=t rect="0 0 112 92"><div style='height: 30px'></div></div><i rect="0 )html"
       u8R"html(92 10 10">a</i>)html",
       u8R"html(<div class=t rect="0 0 112 92"><div style='height: 30px'></div><div rect="6 21 1)html"
       u8R"html(00 5" style='column-span: all; height: 5px'></div><div style='height: 12px'></di)html"
       u8R"html(v></div><i rect="0 92 10 10">a</i>)html",
       u8R"html(<div class=t rect="0 0 112 92">aa bb cc<div rect="56 6 50 4" style='position: re)html"
       u8R"html(lative; height: 4px'><div rect="56 7 3 3" style='position: absolute; top: 1px; w)html"
       u8R"html(idth: 3px; height: 3px'></div></div></div><i rect="0 92 10 10">a</i>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .t { width: 100px; columns: 2; column-gap:)html"
      u8R"html( 0; height: 80px; column-gap: 10px; align-content: start })html",
      {u8R"html(<div class=t rect="0 0 100 80"><div style='height: 30px'></div></div><i rect="0 )html"
       u8R"html(80 10 10">a</i>)html",
       u8R"html(<div class=t rect="0 0 100 80"><div style='height: 30px'></div><div rect="0 15 1)html"
       u8R"html(00 5" style='column-span: all; height: 5px'></div><div style='height: 12px'></di)html"
       u8R"html(v></div><i rect="0 80 10 10">a</i>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .o { width: 200px; height: 90px; columns: )html"
      u8R"html(2; column-gap: 0; column-fill: auto } .t { height: 40px; columns: 2; column-gap:)html"
      u8R"html( 0; align-content: center;  })html",
      {u8R"html(<div class=o rect="0 0 200 90"><div rect="0 0 100 0" style='height: 0px'></div><)html"
       u8R"html(div class=t rect="0 0 100 40"><div style='height: 30px'></div></div><div rect="0)html"
       u8R"html( 40 100 5" style='height: 5px'></div></div>)html",
       u8R"html(<div class=o rect="0 0 200 90"><div rect="0 0 100 25" style='height: 25px'></div)html"
       u8R"html(><div class=t rect="0 25 100 40"><div style='height: 30px'></div></div><div rect)html"
       u8R"html(="0 65 100 5" style='height: 5px'></div></div>)html",
       u8R"html(<div class=o rect="0 0 200 90"><div rect="0 0 100 50" style='height: 50px'></div)html"
       u8R"html(><div class=t rect="0 50 100 40"><div style='height: 30px'></div></div><div rect)html"
       u8R"html(="100 0 100 5" style='height: 5px'></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .o { width: 200px; height: 90px; columns: )html"
      u8R"html(2; column-gap: 0; column-fill: auto } .t { height: 80px; columns: 2; column-gap:)html"
      u8R"html( 0; align-content: center;  })html",
      {u8R"html(<div class=o rect="0 0 200 90"><div rect="0 0 100 0" style='height: 0px'></div><)html"
       u8R"html(div class=t rect="0 0 100 80"><div style='height: 30px'></div></div><div rect="0)html"
       u8R"html( 80 100 5" style='height: 5px'></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .o { width: 200px; height: 90px; columns: )html"
      u8R"html(2; column-gap: 0; column-fill: auto } .t { height: 40px; columns: 2; column-gap:)html"
      u8R"html( 0; align-content: end;  })html",
      {u8R"html(<div class=o rect="0 0 200 90"><div rect="0 0 100 0" style='height: 0px'></div><)html"
       u8R"html(div class=t rect="0 0 100 40"><div style='height: 30px'></div></div><div rect="0)html"
       u8R"html( 40 100 5" style='height: 5px'></div></div>)html",
       u8R"html(<div class=o rect="0 0 200 90"><div rect="0 0 100 25" style='height: 25px'></div)html"
       u8R"html(><div class=t rect="0 25 100 40"><div style='height: 30px'></div></div><div rect)html"
       u8R"html(="0 65 100 5" style='height: 5px'></div></div>)html",
       u8R"html(<div class=o rect="0 0 200 90"><div rect="0 0 100 50" style='height: 50px'></div)html"
       u8R"html(><div class=t rect="0 50 100 40"><div style='height: 30px'></div></div><div rect)html"
       u8R"html(="100 0 100 5" style='height: 5px'></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .o { width: 200px; height: 90px; columns: )html"
      u8R"html(2; column-gap: 0; column-fill: auto } .t { height: 80px; columns: 2; column-gap:)html"
      u8R"html( 0; align-content: end;  })html",
      {u8R"html(<div class=o rect="0 0 200 90"><div rect="0 0 100 0" style='height: 0px'></div><)html"
       u8R"html(div class=t rect="0 0 100 80"><div style='height: 30px'></div></div><div rect="0)html"
       u8R"html( 80 100 5" style='height: 5px'></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .o { width: 200px; height: 90px; columns: )html"
      u8R"html(2; column-gap: 0; column-fill: auto } .t { height: 40px; columns: 2; column-gap:)html"
      u8R"html( 0; align-content: start;  })html",
      {u8R"html(<div class=o rect="0 0 200 90"><div rect="0 0 100 0" style='height: 0px'></div><)html"
       u8R"html(div class=t rect="0 0 100 40"><div style='height: 30px'></div></div><div rect="0)html"
       u8R"html( 40 100 5" style='height: 5px'></div></div>)html",
       u8R"html(<div class=o rect="0 0 200 90"><div rect="0 0 100 25" style='height: 25px'></div)html"
       u8R"html(><div class=t rect="0 25 100 40"><div style='height: 30px'></div></div><div rect)html"
       u8R"html(="0 65 100 5" style='height: 5px'></div></div>)html",
       u8R"html(<div class=o rect="0 0 200 90"><div rect="0 0 100 50" style='height: 50px'></div)html"
       u8R"html(><div class=t rect="0 50 100 40"><div style='height: 30px'></div></div><div rect)html"
       u8R"html(="100 0 100 5" style='height: 5px'></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .o { width: 200px; height: 90px; columns: )html"
      u8R"html(2; column-gap: 0; column-fill: auto } .t { height: 80px; columns: 2; column-gap:)html"
      u8R"html( 0; align-content: start;  })html",
      {u8R"html(<div class=o rect="0 0 200 90"><div rect="0 0 100 0" style='height: 0px'></div><)html"
       u8R"html(div class=t rect="0 0 100 80"><div style='height: 30px'></div></div><div rect="0)html"
       u8R"html( 80 100 5" style='height: 5px'></div></div>)html",
       u8R"html(<div class=o rect="0 0 200 90"><div rect="0 0 100 25" style='height: 25px'></div)html"
       u8R"html(><div class=t><div style='height: 30px'></div></div><div rect="100 15 100 5" sty)html"
       u8R"html(le='height: 5px'></div></div>)html",
       u8R"html(<div class=o rect="0 0 200 90"><div rect="0 0 100 50" style='height: 50px'></div)html"
       u8R"html(><div class=t><div style='height: 30px'></div></div><div rect="100 40 100 5" sty)html"
       u8R"html(le='height: 5px'></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .o { width: 200px; height: 90px; columns: )html"
      u8R"html(2; column-gap: 0; column-fill: auto } .t { height: 120px; columns: 2; column-gap)html"
      u8R"html(: 0; align-content: start;  })html",
      {u8R"html(<div class=o rect="0 0 200 90"><div rect="0 0 100 0" style='height: 0px'></div><)html"
       u8R"html(div class=t><div style='height: 30px'></div></div><div rect="100 30 100 5" style)html"
       u8R"html(='height: 5px'></div></div>)html",
       u8R"html(<div class=o rect="0 0 200 90"><div rect="0 0 100 25" style='height: 25px'></div)html"
       u8R"html(><div class=t><div style='height: 30px'></div></div><div rect="100 55 100 5" sty)html"
       u8R"html(le='height: 5px'></div></div>)html",
       u8R"html(<div class=o rect="0 0 200 90"><div rect="0 0 100 50" style='height: 50px'></div)html"
       u8R"html(><div class=t><div style='height: 30px'></div></div><div rect="100 80 100 5" sty)html"
       u8R"html(le='height: 5px'></div></div>)html"});
  }

  TEST_CASE("BlockLayout: more aligned content and positioned grid children",
            "[Layout][BlockLayout][css-align-3:distribution-block]")
  {
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .t { width: 100px; height: 80px; align-con)html"
      u8R"html(tent: center })html",
      {u8R"html(<div class=t rect="0 0 100 80"><div rect="0 25 100 30" style='height: 30px'></di)html"
       u8R"html(v></div><i rect="0 80 10 10">a</i>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .g { position: relative; display: grid; gr)html"
      u8R"html(id: 40px 50px / 60px 70px; width: 150px; height: 110px; padding: 5px; writing-mo)html"
      u8R"html(de: horizontal-tb } .p { position: absolute; grid-column-start: 2; place-self: s)html"
      u8R"html(afe center; width: 30px; height: 20px })html",
      {u8R"html(<div class=g rect="0 0 160 120"><div class=p rect="97.5 50 30 20"><div rect="97.)html"
       u8R"html(5 50 3 3" style='position: absolute; width: 3px; height: 3px'></div></div></div>)html"});
  }

  TEST_CASE("BlockLayout: positioned boxes too large for their insets stay in their containing blocks",
            "[Layout][BlockLayout][css-align-3:auto-safety-position]")
  {
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .o { width: 200px; height: 150px; padding:)html"
      u8R"html( 40px } .c { position: relative; width: 100px; height: 90px; overflow: visible })html"
      u8R"html( .p { position: absolute; inset: 20px; place-self: start; width: 95px; height: 8)html"
      u8R"html(8px })html",
      {u8R"html(<div class=o rect="0 0 280 230"><div class=c rect="40 40 100 90"><div class=p re)html"
       u8R"html(ct="45 42 95 88"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .o { width: 200px; height: 150px; padding:)html"
      u8R"html( 40px } .c { position: relative; width: 100px; height: 90px; overflow: visible })html"
      u8R"html( .p { position: absolute; inset: -10px 30px 5px 20px; place-self: start; width: )html"
      u8R"html(95px; height: 88px })html",
      {u8R"html(<div class=o rect="0 0 280 230"><div class=c rect="40 40 100 90"><div class=p re)html"
       u8R"html(ct="45 30 95 88"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .o { width: 200px; height: 150px; padding:)html"
      u8R"html( 40px } .c { position: relative; width: 100px; height: 90px; overflow: hidden } )html"
      u8R"html(.p { position: absolute; inset: 20px; place-self: start; width: 95px; height: 88)html"
      u8R"html(px })html",
      {u8R"html(<div class=o rect="0 0 280 230"><div class=c rect="40 40 100 90"><div class=p re)html"
       u8R"html(ct="60 60 95 88"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .o { width: 200px; height: 150px; padding:)html"
      u8R"html( 40px } .c { position: relative; width: 100px; height: 90px; overflow: hidden } )html"
      u8R"html(.p { position: absolute; inset: -10px 30px 5px 20px; place-self: start; width: 9)html"
      u8R"html(5px; height: 88px })html",
      {u8R"html(<div class=o rect="0 0 280 230"><div class=c rect="40 40 100 90"><div class=p re)html"
       u8R"html(ct="60 30 95 88"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .o { width: 200px; height: 150px; padding:)html"
      u8R"html( 40px } .c { position: relative; width: 100px; height: 90px; overflow: visible })html"
      u8R"html( .p { position: absolute; inset: 20px; place-self: end; width: 95px; height: 88p)html"
      u8R"html(x })html",
      {u8R"html(<div class=o rect="0 0 280 230"><div class=c rect="40 40 100 90"><div class=p re)html"
       u8R"html(ct="40 40 95 88"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .o { width: 200px; height: 150px; padding:)html"
      u8R"html( 40px } .c { position: relative; width: 100px; height: 90px; overflow: visible })html"
      u8R"html( .p { position: absolute; inset: -10px 30px 5px 20px; place-self: end; width: 95)html"
      u8R"html(px; height: 88px })html",
      {u8R"html(<div class=o rect="0 0 280 230"><div class=c rect="40 40 100 90"><div class=p re)html"
       u8R"html(ct="40 37 95 88"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .o { width: 200px; height: 150px; padding:)html"
      u8R"html( 40px } .c { position: relative; width: 100px; height: 90px; overflow: hidden } )html"
      u8R"html(.p { position: absolute; inset: 20px; place-self: end; width: 95px; height: 88px)html"
      u8R"html( })html",
      {u8R"html(<div class=o rect="0 0 280 230"><div class=c rect="40 40 100 90"><div class=p re)html"
       u8R"html(ct="40 40 95 88"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .o { width: 200px; height: 150px; padding:)html"
      u8R"html( 40px } .c { position: relative; width: 100px; height: 90px; overflow: hidden } )html"
      u8R"html(.p { position: absolute; inset: -10px 30px 5px 20px; place-self: end; width: 95p)html"
      u8R"html(x; height: 88px })html",
      {u8R"html(<div class=o rect="0 0 280 230"><div class=c rect="40 40 100 90"><div class=p re)html"
       u8R"html(ct="40 37 95 88"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .o { width: 200px; height: 150px; padding:)html"
      u8R"html( 40px } .c { position: relative; width: 100px; height: 90px; overflow: visible })html"
      u8R"html( .p { position: absolute; inset: 20px; place-self: center; width: 95px; height: )html"
      u8R"html(88px })html",
      {u8R"html(<div class=o rect="0 0 280 230"><div class=c rect="40 40 100 90"><div class=p re)html"
       u8R"html(ct="42.5 41 95 88"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .o { width: 200px; height: 150px; padding:)html"
      u8R"html( 40px } .c { position: relative; width: 100px; height: 90px; overflow: visible })html"
      u8R"html( .p { position: absolute; inset: -10px 30px 5px 20px; place-self: center; width:)html"
      u8R"html( 95px; height: 88px })html",
      {u8R"html(<div class=o rect="0 0 280 230"><div class=c rect="40 40 100 90"><div class=p re)html"
       u8R"html(ct="40 33.5 95 88"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .o { width: 200px; height: 150px; padding:)html"
      u8R"html( 40px } .c { position: relative; width: 100px; height: 90px; overflow: hidden } )html"
      u8R"html(.p { position: absolute; inset: 20px; place-self: center; width: 95px; height: 8)html"
      u8R"html(8px })html",
      {u8R"html(<div class=o rect="0 0 280 230"><div class=c rect="40 40 100 90"><div class=p re)html"
       u8R"html(ct="42.5 41 95 88"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .o { width: 200px; height: 150px; padding:)html"
      u8R"html( 40px } .c { position: relative; width: 100px; height: 90px; overflow: hidden } )html"
      u8R"html(.p { position: absolute; inset: -10px 30px 5px 20px; place-self: center; width: )html"
      u8R"html(95px; height: 88px })html",
      {u8R"html(<div class=o rect="0 0 280 230"><div class=c rect="40 40 100 90"><div class=p re)html"
       u8R"html(ct="40 33.5 95 88"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .o { width: 200px; height: 150px; padding:)html"
      u8R"html( 40px } .c { position: relative; width: 100px; height: 90px; overflow: visible })html"
      u8R"html( .p { position: absolute; inset: 20px; place-self: normal; width: 95px; height: )html"
      u8R"html(88px })html",
      {u8R"html(<div class=o rect="0 0 280 230"><div class=c rect="40 40 100 90"><div class=p re)html"
       u8R"html(ct="60 60 95 88"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .o { width: 200px; height: 150px; padding:)html"
      u8R"html( 40px } .c { position: relative; width: 100px; height: 90px; overflow: visible })html"
      u8R"html( .p { position: absolute; inset: -10px 30px 5px 20px; place-self: normal; width:)html"
      u8R"html( 95px; height: 88px })html",
      {u8R"html(<div class=o rect="0 0 280 230"><div class=c rect="40 40 100 90"><div class=p re)html"
       u8R"html(ct="60 30 95 88"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .o { width: 200px; height: 150px; padding:)html"
      u8R"html( 40px } .c { position: relative; width: 100px; height: 90px; overflow: hidden } )html"
      u8R"html(.p { position: absolute; inset: 20px; place-self: normal; width: 95px; height: 8)html"
      u8R"html(8px })html",
      {u8R"html(<div class=o rect="0 0 280 230"><div class=c rect="40 40 100 90"><div class=p re)html"
       u8R"html(ct="60 60 95 88"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .o { width: 200px; height: 150px; padding:)html"
      u8R"html( 40px } .c { position: relative; width: 100px; height: 90px; overflow: hidden } )html"
      u8R"html(.p { position: absolute; inset: -10px 30px 5px 20px; place-self: normal; width: )html"
      u8R"html(95px; height: 88px })html",
      {u8R"html(<div class=o rect="0 0 280 230"><div class=c rect="40 40 100 90"><div class=p re)html"
       u8R"html(ct="60 30 95 88"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .o { width: 200px; height: 150px; padding:)html"
      u8R"html( 40px } .c { position: relative; width: 100px; height: 90px; overflow: visible })html"
      u8R"html( .p { position: absolute; inset: 20px; place-self: stretch; width: 95px; height:)html"
      u8R"html( 88px })html",
      {u8R"html(<div class=o rect="0 0 280 230"><div class=c rect="40 40 100 90"><div class=p re)html"
       u8R"html(ct="45 42 95 88"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .o { width: 200px; height: 150px; padding:)html"
      u8R"html( 40px } .c { position: relative; width: 100px; height: 90px; overflow: visible })html"
      u8R"html( .p { position: absolute; inset: -10px 30px 5px 20px; place-self: stretch; width)html"
      u8R"html(: 95px; height: 88px })html",
      {u8R"html(<div class=o rect="0 0 280 230"><div class=c rect="40 40 100 90"><div class=p re)html"
       u8R"html(ct="45 30 95 88"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .o { width: 200px; height: 150px; padding:)html"
      u8R"html( 40px } .c { position: relative; width: 100px; height: 90px; overflow: hidden } )html"
      u8R"html(.p { position: absolute; inset: 20px; place-self: stretch; width: 95px; height: )html"
      u8R"html(88px })html",
      {u8R"html(<div class=o rect="0 0 280 230"><div class=c rect="40 40 100 90"><div class=p re)html"
       u8R"html(ct="60 60 95 88"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .o { width: 200px; height: 150px; padding:)html"
      u8R"html( 40px } .c { position: relative; width: 100px; height: 90px; overflow: hidden } )html"
      u8R"html(.p { position: absolute; inset: -10px 30px 5px 20px; place-self: stretch; width:)html"
      u8R"html( 95px; height: 88px })html",
      {u8R"html(<div class=o rect="0 0 280 230"><div class=c rect="40 40 100 90"><div class=p re)html"
       u8R"html(ct="60 30 95 88"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .o { width: 200px; height: 150px; padding:)html"
      u8R"html( 40px } .c { position: relative; width: 100px; height: 90px; overflow: visible })html"
      u8R"html( .p { position: absolute; inset: 20px; place-self: safe end; width: 95px; height)html"
      u8R"html(: 88px })html",
      {u8R"html(<div class=o rect="0 0 280 230"><div class=c rect="40 40 100 90"><div class=p re)html"
       u8R"html(ct="60 60 95 88"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .o { width: 200px; height: 150px; padding:)html"
      u8R"html( 40px } .c { position: relative; width: 100px; height: 90px; overflow: visible })html"
      u8R"html( .p { position: absolute; inset: -10px 30px 5px 20px; place-self: safe end; widt)html"
      u8R"html(h: 95px; height: 88px })html",
      {u8R"html(<div class=o rect="0 0 280 230"><div class=c rect="40 40 100 90"><div class=p re)html"
       u8R"html(ct="60 37 95 88"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .o { width: 200px; height: 150px; padding:)html"
      u8R"html( 40px } .c { position: relative; width: 100px; height: 90px; overflow: hidden } )html"
      u8R"html(.p { position: absolute; inset: 20px; place-self: safe end; width: 95px; height:)html"
      u8R"html( 88px })html",
      {u8R"html(<div class=o rect="0 0 280 230"><div class=c rect="40 40 100 90"><div class=p re)html"
       u8R"html(ct="60 60 95 88"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .o { width: 200px; height: 150px; padding:)html"
      u8R"html( 40px } .c { position: relative; width: 100px; height: 90px; overflow: hidden } )html"
      u8R"html(.p { position: absolute; inset: -10px 30px 5px 20px; place-self: safe end; width)html"
      u8R"html(: 95px; height: 88px })html",
      {u8R"html(<div class=o rect="0 0 280 230"><div class=c rect="40 40 100 90"><div class=p re)html"
       u8R"html(ct="60 37 95 88"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .o { width: 200px; height: 150px; padding:)html"
      u8R"html( 40px } .c { position: relative; width: 100px; height: 90px; overflow: visible })html"
      u8R"html( .p { position: absolute; inset: 20px; place-self: unsafe end; width: 95px; heig)html"
      u8R"html(ht: 88px })html",
      {u8R"html(<div class=o rect="0 0 280 230"><div class=c rect="40 40 100 90"><div class=p re)html"
       u8R"html(ct="25 22 95 88"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .o { width: 200px; height: 150px; padding:)html"
      u8R"html( 40px } .c { position: relative; width: 100px; height: 90px; overflow: visible })html"
      u8R"html( .p { position: absolute; inset: -10px 30px 5px 20px; place-self: unsafe end; wi)html"
      u8R"html(dth: 95px; height: 88px })html",
      {u8R"html(<div class=o rect="0 0 280 230"><div class=c rect="40 40 100 90"><div class=p re)html"
       u8R"html(ct="15 37 95 88"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .o { width: 200px; height: 150px; padding:)html"
      u8R"html( 40px } .c { position: relative; width: 100px; height: 90px; overflow: hidden } )html"
      u8R"html(.p { position: absolute; inset: 20px; place-self: unsafe end; width: 95px; heigh)html"
      u8R"html(t: 88px })html",
      {u8R"html(<div class=o rect="0 0 280 230"><div class=c rect="40 40 100 90"><div class=p re)html"
       u8R"html(ct="25 22 95 88"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .o { width: 200px; height: 150px; padding:)html"
      u8R"html( 40px } .c { position: relative; width: 100px; height: 90px; overflow: hidden } )html"
      u8R"html(.p { position: absolute; inset: -10px 30px 5px 20px; place-self: unsafe end; wid)html"
      u8R"html(th: 95px; height: 88px })html",
      {u8R"html(<div class=o rect="0 0 280 230"><div class=c rect="40 40 100 90"><div class=p re)html"
       u8R"html(ct="15 37 95 88"></div></div></div>)html"});
  }
}
