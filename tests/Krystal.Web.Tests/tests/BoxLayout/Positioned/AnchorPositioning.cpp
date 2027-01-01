#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/BoxLayout/BlockLayoutTestUtils.hpp"

namespace krys::web::layout::tests
{
  TEST_CASE("BlockLayout: boxes positioned by their default anchor",
            "[Layout][BlockLayout][css-anchor-position-1:positioning]")
  {
    CheckBlockLayoutRects(
      u8R"html(.container { border: solid transparent; border-width: 3px 5px 7px 9px; columns: )html"
      u8R"html(3; column-fill: auto; gap: 10px; inline-size: 230px; block-size: 100px; writing-)html"
      u8R"html(mode: vertical-rl; } .test { position: absolute; position-anchor: --a1; place-se)html"
      u8R"html(lf: stretch; } .test.area { position-area: center; } .test.func { inset: anchor()html"
      u8R"html(inside); } .test.inside { border: solid 5px green; } .test.inside.area { margin:)html"
      u8R"html( 5px; } .test.outside.func { margin: 5px; background: green; z-index: -1; } .tes)html"
      u8R"html(t.outside.area { border: 5px solid green; z-index: -1; } .anchor { anchor-name:-)html"
      u8R"html(-a1; background: red; })html",
      {u8R"html(<div rect="-9 -3 800 240" style="position: relative; top: -3px; left: -9px"><div)html"
       u8R"html( rect="0 0 100 100" class="test outside area"></div><div rect="5 5 90 90" class=)html"
       u8R"html("test outside func"></div><div rect="-9 -3 114 240" class="container"><div rect=)html"
       u8R"html("70 0 30 70" style="block-size:30px;"></div><div style="position:relative; inlin)html"
       u8R"html(e-size:100px; block-size:200px;"><div rect="50 0 20 100" style="block-size:20px;)html"
       u8R"html("></div><div class="anchor" style="inline-size:20px; block-size:70px;"></div><di)html"
       u8R"html(v class="test inside area"></div><div class="test inside func"></div></div></div)html"
       u8R"html(></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.query_elm { position: absolute; left: anchor(--a1 left); top: anchor(--a1 top);)html"
      u8R"html( })html",
      {u8R"html(<div rect="0 0 100 100" style="width:100px; height:100px; background:red;"><div )html"
       u8R"html(rect="0 0 90 100" style="columns:1; inline-size:100px; column-fill:auto; border-)html"
       u8R"html(block-end:20px solid green; block-size:70px; writing-mode:vertical-rl;"><div rec)html"
       u8R"html(t="60 0 30 100" style="block-size:30px;"></div><div style="position:relative; in)html"
       u8R"html(line-size:100px; block-size:100px;"><div rect="40 0 20 100" style="block-size:20)html"
       u8R"html(px;"></div><div style="anchor-name:--a1; inline-size:50px; block-size:70px;"></d)html"
       u8R"html(iv><div class="query_elm" style="width:100%; height:100%;"><div rect="20 0 50 10)html"
       u8R"html(0" style="block-size:50px; background:green;"></div></div></div><div rect="20 0 )html"
       u8R"html(80 100" class="query_elm" style="width:80px; height:100px;"><div rect="70 0 30 1)html"
       u8R"html(00" style="block-size:30px; inline-size:100px; background:green;"></div></div></)html"
       u8R"html(div></div>)html"});
    CheckBlockLayoutRects(
      u8"", {u8R"html(<div rect="0 0 100 100" style="writing-mode:vertical-rl; position:relative;"><di)html"
             u8R"html(v rect="0 0 100 100" style="columns:5; gap:0; inline-size:100px; background:red;)html"
             u8R"html("><div style="position:relative; block-size:70px;"><div style="block-size:30px; )html"
             u8R"html(background:green;"></div><div style="anchor-name:--a; position:absolute; inline-)html"
             u8R"html(size:100%; block-size:40px; background:green;"></div></div><div style="block-siz)html"
             u8R"html(e:30px; background:green;"></div><div rect="60 0 20 100" style="column-span:all;)html"
             u8R"html( block-size:20px; border-inline-start:20px solid green; border-inline-end:20px s)html"
             u8R"html(olid green;"></div><div rect="0 0 60 20" style="block-size:60px; background:gree)html"
             u8R"html(n;"></div><div style="block-size:180px;"></div><div rect="0 80 60 20" style="blo)html"
             u8R"html(ck-size:60px; background:green;"></div></div><div rect="0 20 80 60" style="posit)html"
             u8R"html(ion:absolute; position-anchor:--a; position-area:block-end center; inline-size:1)html"
             u8R"html(00%; block-size:80px; background:green;"></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.container { width: 100px; height: 100px; border: solid gray; margin: 6px; posit)html"
      u8R"html(ion: relative; float: left; } .anchor { position: absolute; background: silver; )html"
      u8R"html(inset: 20px 20px 40px 20px;  anchor-name: --foo; } .anchored { border: solid blu)html"
      u8R"html(e 2px; position: absolute; position-anchor: --foo; position-area: bottom span-ri)html"
      u8R"html(ght; place-self: stretch; inset: 20% 0 0 20%; margin: 0 5% 5% 0; padding: 10%; b)html"
      u8R"html(ackground: content-box aqua; })html",
      {u8R"html(<div rect="6 6 106 106" class=container><div rect="29 29 60 40" class="anchor"><)html"
       u8R"html(/div><div rect="45 77 60 28" class="anchored"></div></div><div rect="124 6 106 1)html"
       u8R"html(06" class=container><div rect="147 29 60 40" class="anchor"></div><div rect="163)html"
       u8R"html( 77 60 28" class="anchored" style="writing-mode: vertical-rl"></div></div><div r)html"
       u8R"html(ect="242 6 106 106" class=container style="writing-mode: vertical-rl"><div rect=)html"
       u8R"html("265 29 60 40" class="anchor"></div><div rect="281 77 62 30" class="anchored"></)html"
       u8R"html(div></div><div rect="360 6 106 106" class=container style="writing-mode: vertica)html"
       u8R"html(l-rl"><div rect="383 29 60 40" class="anchor"></div><div rect="399 77 62 30" cla)html"
       u8R"html(ss="anchored" style="writing-mode: horizontal-tb"></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.clip { overflow: hidden; border: 2px solid red; } .c { position: absolute; top:)html"
      u8R"html( 50px; width: 100px; height: 100px; border: 2px solid green; } .anchor { anchor-)html"
      u8R"html(name: --foo; background: blue; } .anchored { left: anchor(left); top: anchor(bot)html"
      u8R"html(tom); position: absolute; position-anchor: --foo; background: green; })html",
      {u8R"html(<div rect="0 0 800 4" class=clip><div rect="2 50 104 104" class=c><div rect="4 5)html"
       u8R"html(2 100 10" class=anchor>anchor</div></div></div><div rect="4 62 80 10" class=anch)html"
       u8R"html(ored>anchored</div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.container { width: 100px; height: 100px; border: solid gray; margin: 6px; posit)html"
      u8R"html(ion: relative; anchor-scope: all; float: left; } .block { background: silver; he)html"
      u8R"html(ight: 40px; width: 40px; margin: 10px; } .anchor { position: absolute; border: s)html"
      u8R"html(olid orange; margin: 25px; } .controls .anchor, .pull-up .anchor { width: 5px; h)html"
      u8R"html(eight: 5px; } .push-down .anchor { width: 40px; height: 40px; } .anchored { bord)html"
      u8R"html(er: solid blue; position: absolute; position-area: span-bottom right; inset: 0; )html"
      u8R"html(place-self: stretch; } body > div { clear: both; })html",
      {u8R"html(<div rect="0 0 800 0" class=pull-up><div rect="6 6 106 106" class=container><div)html"
       u8R"html( rect="34 34 11 11" class=anchor style="anchor-name: --foo"></div><div rect="19 )html"
       u8R"html(19 40 40" class=block></div><div rect="45 45 64 64" class=anchored style="top: a)html"
       u8R"html(nchor(bottom); position-anchor: --foo"></div></div><div rect="124 6 106 106" cla)html"
       u8R"html(ss=container><div rect="152 34 11 11" class=anchor style="anchor-name: --foo"></)html"
       u8R"html(div><div rect="137 19 40 40" class=block style="anchor-name: --bar"></div><div r)html"
       u8R"html(ect="177 45 50 64" class=anchored style="top: anchor(--foo bottom); position-anc)html"
       u8R"html(hor: --bar"></div></div></div><div rect="0 118 800 0" class=push-down><div rect=)html"
       u8R"html("6 124 106 106" class=container><div rect="34 152 46 46" class=anchor style="anc)html"
       u8R"html(hor-name: --foo"></div><div rect="19 137 40 40" class=block></div><div rect="80 )html"
       u8R"html(198 29 29" class=anchored style="top: anchor(bottom); position-anchor: --foo"></)html"
       u8R"html(div></div><div rect="124 124 106 106" class=container><div rect="152 152 46 46" )html"
       u8R"html(class=anchor style="anchor-name: --foo"></div><div rect="137 137 40 40" class=bl)html"
       u8R"html(ock style="anchor-name: --bar"></div><div rect="177 198 50 29" class=anchored st)html"
       u8R"html(yle="top: anchor(--foo bottom); position-anchor: --bar"></div></div></div><div r)html"
       u8R"html(ect="0 236 800 0" class=controls><div rect="6 242 106 106" class=container><div )html"
       u8R"html(rect="34 270 11 11" class=anchor style="anchor-name: --foo"></div><div rect="19 )html"
       u8R"html(255 40 40" class=block></div><div rect="9 281 100 64" class=anchored style="top:)html"
       u8R"html( anchor(--foo bottom)"></div></div><div rect="124 242 106 106" class=container><)html"
       u8R"html(div rect="152 270 11 11" class=anchor style="anchor-name: --foo"></div><div rect)html"
       u8R"html(="137 255 40 40" class=block></div><div rect="163 270 64 75" class=anchored styl)html"
       u8R"html(e="position-anchor: --foo"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.container { width: 80px; height: 80px; border: solid gray; margin: 6px; positio)html"
      u8R"html(n: relative; anchor-scope: --tl, --tr, --br, --bt; float: left; } .anchor { bord)html"
      u8R"html(er: solid; margin: 16px; position: absolute; } .anchor.tl { anchor-name: --tl; t)html"
      u8R"html(op: 0; left: 0; } .anchor.tr { anchor-name: --tr; top: 0; right: 0; } .anchor.bl)html"
      u8R"html( { anchor-name: --bl; bottom: 0; left: 0; } .anchor.br { anchor-name: --br; bott)html"
      u8R"html(om: 0; right: 0; } .anchored { width: 40px; height: 40px; border: solid; positio)html"
      u8R"html(n: absolute; place-self: anchor-center; margin: 2px; inset: 6px; } .anchored.tl )html"
      u8R"html({ position-anchor: --tl; } .anchored.tr { position-anchor: --tr; } .anchored.bl )html"
      u8R"html({ position-anchor: --bl; } .anchored.br { position-anchor: --br; } .tl { border-)html"
      u8R"html(color: blue; } .tr { border-color: aqua; } .bl { border-color: fuchsia; } .br { )html"
      u8R"html(border-color: orange; } body > div { clear: both; } .mix .anchored.tl { writing-)html"
      u8R"html(mode: horizontal-tb; direction: rtl; } .mix .anchored.tr { writing-mode: vertica)html"
      u8R"html(l-rl; direction: ltr; } .mix .anchored.bl { writing-mode: vertical-lr; direciton)html"
      u8R"html(: rtl; } .mix .anchored.br { writing-mode: sideways-lr; direction: ltr; })html",
      {u8R"html(<div rect="0 0 800 0" class=straight><div rect="6 6 86 86" class=container style)html"
       u8R"html(="writing-mode: horizontal-tb; direction: ltr"><div rect="25 25 6 6" class="anch)html"
       u8R"html(or tl"></div><div rect="17 17 46 46" class="anchored tl"></div><div rect="67 25 )html"
       u8R"html(6 6" class="anchor tr"></div><div rect="35 17 46 46" class="anchored tr"></div><)html"
       u8R"html(div rect="25 67 6 6" class="anchor bl"></div><div rect="17 35 46 46" class="anch)html"
       u8R"html(ored bl"></div><div rect="67 67 6 6" class="anchor br"></div><div rect="35 35 46)html"
       u8R"html( 46" class="anchored br"></div></div><div rect="104 6 86 86" class=container sty)html"
       u8R"html(le="writing-mode: horizontal-tb; direction: rtl"><div rect="123 25 6 6" class="a)html"
       u8R"html(nchor tl"></div><div rect="115 17 46 46" class="anchored tl"></div><div rect="16)html"
       u8R"html(5 25 6 6" class="anchor tr"></div><div rect="133 17 46 46" class="anchored tr"><)html"
       u8R"html(/div><div rect="123 67 6 6" class="anchor bl"></div><div rect="115 35 46 46" cla)html"
       u8R"html(ss="anchored bl"></div><div rect="165 67 6 6" class="anchor br"></div><div rect=)html"
       u8R"html("133 35 46 46" class="anchored br"></div></div><div rect="202 6 86 86" class=con)html"
       u8R"html(tainer style="writing-mode: vertical-lr; direction: ltr"><div rect="221 25 6 6" )html"
       u8R"html(class="anchor tl"></div><div rect="213 17 46 46" class="anchored tl"></div><div )html"
       u8R"html(rect="263 25 6 6" class="anchor tr"></div><div rect="231 17 46 46" class="anchor)html"
       u8R"html(ed tr"></div><div rect="221 67 6 6" class="anchor bl"></div><div rect="213 35 46)html"
       u8R"html( 46" class="anchored bl"></div><div rect="263 67 6 6" class="anchor br"></div><d)html"
       u8R"html(iv rect="231 35 46 46" class="anchored br"></div></div><div rect="300 6 86 86" c)html"
       u8R"html(lass=container style="writing-mode: vertical-lr; direction: rtl"><div rect="319 )html"
       u8R"html(25 6 6" class="anchor tl"></div><div rect="311 17 46 46" class="anchored tl"></d)html"
       u8R"html(iv><div rect="361 25 6 6" class="anchor tr"></div><div rect="329 17 46 46" class)html"
       u8R"html(="anchored tr"></div><div rect="319 67 6 6" class="anchor bl"></div><div rect="3)html"
       u8R"html(11 35 46 46" class="anchored bl"></div><div rect="361 67 6 6" class="anchor br">)html"
       u8R"html(</div><div rect="329 35 46 46" class="anchored br"></div></div><div rect="398 6 )html"
       u8R"html(86 86" class=container style="writing-mode: vertical-rl; direction: ltr"><div re)html"
       u8R"html(ct="417 25 6 6" class="anchor tl"></div><div rect="409 17 46 46" class="anchored)html"
       u8R"html( tl"></div><div rect="459 25 6 6" class="anchor tr"></div><div rect="427 17 46 4)html"
       u8R"html(6" class="anchored tr"></div><div rect="417 67 6 6" class="anchor bl"></div><div)html"
       u8R"html( rect="409 35 46 46" class="anchored bl"></div><div rect="459 67 6 6" class="anc)html"
       u8R"html(hor br"></div><div rect="427 35 46 46" class="anchored br"></div></div><div rect)html"
       u8R"html(="496 6 86 86" class=container style="writing-mode: vertical-rl; direction: rtl")html"
       u8R"html(><div rect="515 25 6 6" class="anchor tl"></div><div rect="507 17 46 46" class=")html"
       u8R"html(anchored tl"></div><div rect="557 25 6 6" class="anchor tr"></div><div rect="525)html"
       u8R"html( 17 46 46" class="anchored tr"></div><div rect="515 67 6 6" class="anchor bl"></)html"
       u8R"html(div><div rect="507 35 46 46" class="anchored bl"></div><div rect="557 67 6 6" cl)html"
       u8R"html(ass="anchor br"></div><div rect="525 35 46 46" class="anchored br"></div></div><)html"
       u8R"html(/div><div rect="0 98 800 0" class=mix><div rect="6 104 86 86" class=container st)html"
       u8R"html(yle="writing-mode: horizontal-tb; direction: ltr"><div rect="25 123 6 6" class=")html"
       u8R"html(anchor tl"></div><div rect="17 115 46 46" class="anchored tl"></div><div rect="6)html"
       u8R"html(7 123 6 6" class="anchor tr"></div><div rect="35 115 46 46" class="anchored tr">)html"
       u8R"html(</div><div rect="25 165 6 6" class="anchor bl"></div><div rect="17 133 46 46" cl)html"
       u8R"html(ass="anchored bl"></div><div rect="67 165 6 6" class="anchor br"></div><div rect)html"
       u8R"html(="35 133 46 46" class="anchored br"></div></div><div rect="104 104 86 86" class=)html"
       u8R"html(container style="writing-mode: horizontal-tb; direction: rtl"><div rect="123 123)html"
       u8R"html( 6 6" class="anchor tl"></div><div rect="115 115 46 46" class="anchored tl"></di)html"
       u8R"html(v><div rect="165 123 6 6" class="anchor tr"></div><div rect="133 115 46 46" clas)html"
       u8R"html(s="anchored tr"></div><div rect="123 165 6 6" class="anchor bl"></div><div rect=)html"
       u8R"html("115 133 46 46" class="anchored bl"></div><div rect="165 165 6 6" class="anchor )html"
       u8R"html(br"></div><div rect="133 133 46 46" class="anchored br"></div></div><div rect="2)html"
       u8R"html(02 104 86 86" class=container style="writing-mode: vertical-lr; direction: ltr">)html"
       u8R"html(<div rect="221 123 6 6" class="anchor tl"></div><div rect="213 115 46 46" class=)html"
       u8R"html("anchored tl"></div><div rect="263 123 6 6" class="anchor tr"></div><div rect="2)html"
       u8R"html(31 115 46 46" class="anchored tr"></div><div rect="221 165 6 6" class="anchor bl)html"
       u8R"html("></div><div rect="213 133 46 46" class="anchored bl"></div><div rect="263 165 6)html"
       u8R"html( 6" class="anchor br"></div><div rect="231 133 46 46" class="anchored br"></div>)html"
       u8R"html(</div><div rect="300 104 86 86" class=container style="writing-mode: vertical-lr)html"
       u8R"html(; direction: rtl"><div rect="319 123 6 6" class="anchor tl"></div><div rect="311)html"
       u8R"html( 115 46 46" class="anchored tl"></div><div rect="361 123 6 6" class="anchor tr">)html"
       u8R"html(</div><div rect="329 115 46 46" class="anchored tr"></div><div rect="319 165 6 6)html"
       u8R"html(" class="anchor bl"></div><div rect="311 133 46 46" class="anchored bl"></div><d)html"
       u8R"html(iv rect="361 165 6 6" class="anchor br"></div><div rect="329 133 46 46" class="a)html"
       u8R"html(nchored br"></div></div><div rect="398 104 86 86" class=container style="writing)html"
       u8R"html(-mode: vertical-rl; direction: ltr"><div rect="417 123 6 6" class="anchor tl"></)html"
       u8R"html(div><div rect="409 115 46 46" class="anchored tl"></div><div rect="459 123 6 6" )html"
       u8R"html(class="anchor tr"></div><div rect="427 115 46 46" class="anchored tr"></div><div)html"
       u8R"html( rect="417 165 6 6" class="anchor bl"></div><div rect="409 133 46 46" class="anc)html"
       u8R"html(hored bl"></div><div rect="459 165 6 6" class="anchor br"></div><div rect="427 1)html"
       u8R"html(33 46 46" class="anchored br"></div></div><div rect="496 104 86 86" class=contai)html"
       u8R"html(ner style="writing-mode: vertical-rl; direction: rtl"><div rect="515 123 6 6" cl)html"
       u8R"html(ass="anchor tl"></div><div rect="507 115 46 46" class="anchored tl"></div><div r)html"
       u8R"html(ect="557 123 6 6" class="anchor tr"></div><div rect="525 115 46 46" class="ancho)html"
       u8R"html(red tr"></div><div rect="515 165 6 6" class="anchor bl"></div><div rect="507 133)html"
       u8R"html( 46 46" class="anchored bl"></div><div rect="557 165 6 6" class="anchor br"></di)html"
       u8R"html(v><div rect="525 133 46 46" class="anchored br"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px;  } .a { position: absolute; left: 60px; top: 50px; width:)html"
      u8R"html( 50px; height: 40px; anchor-name: --a } .p { position: absolute; position-anchor)html"
      u8R"html(: --a; position-area: top; margin: 3px 5% })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="76.765625 38 24.46875 10">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px;  } .a { position: absolute; left: 60px; top: 50px; width:)html"
      u8R"html( 50px; height: 40px; anchor-name: --a } .p { position: absolute; position-anchor)html"
      u8R"html(: --a; position-area: bottom right; margin: 3px 5% })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="120 94 24.46875 10">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px;  } .a { position: absolute; left: 60px; top: 50px; width:)html"
      u8R"html( 50px; height: 40px; anchor-name: --a } .p { position: absolute; position-anchor)html"
      u8R"html(: --a; position-area: left center; margin: 3px 5% })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="36.53125 66 24.46875 10">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px;  } .a { position: absolute; left: 60px; top: 50px; width:)html"
      u8R"html( 50px; height: 40px; anchor-name: --a } .p { position: absolute; position-anchor)html"
      u8R"html(: --a; position-area: span-top span-left; margin: 3px 5% })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="84.03125 78 24.46875 10">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px;  } .a { position: absolute; left: 60px; top: 50px; width:)html"
      u8R"html( 50px; height: 40px; anchor-name: --a } .p { position: absolute; position-anchor)html"
      u8R"html(: --a; position-area: center; margin: 3px 5% })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="76.765625 66 24.46875 10">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px;  } .a { position: absolute; left: 60px; top: 50px; width:)html"
      u8R"html( 50px; height: 40px; anchor-name: --a } .p { position: absolute; position-anchor)html"
      u8R"html(: --a; position-area: span-all; margin: 3px 5% })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="76.765625 66 24.46875 10">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px;  } .a { position: absolute; left: 60px; top: 50px; width:)html"
      u8R"html( 50px; height: 40px; anchor-name: --a } .p { position: absolute; position-anchor)html"
      u8R"html(: --a; position-area: block-start inline-end; margin: 3px 5% })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="120 38 24.46875 10">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px;  } .a { position: absolute; left: 60px; top: 50px; width:)html"
      u8R"html( 50px; height: 40px; anchor-name: --a } .p { position: absolute; position-anchor)html"
      u8R"html(: --a; position-area: self-end self-start; margin: 3px 5% })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="36.53125 94 24.46875 10">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px;  } .a { position: absolute; left: 60px; top: 50px; width:)html"
      u8R"html( 50px; height: 40px; anchor-name: --a } .p { position: absolute; position-anchor)html"
      u8R"html(: --a; position-area: start end; margin: 3px 5% })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="120 38 24.46875 10">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px;  } .a { position: absolute; left: 60px; top: 50px; width:)html"
      u8R"html( 50px; height: 40px; anchor-name: --a } .p { position: absolute; position-anchor)html"
      u8R"html(: --a; position-area: x-start y-end; margin: 3px 5% })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="36.53125 94 24.46875 10">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px;  } .a { position: absolute; left: 60px; top: 50px; width:)html"
      u8R"html( 50px; height: 40px; anchor-name: --a } .p { position: absolute; position-anchor)html"
      u8R"html(: --a; position-area: span-x-start bottom; margin: 3px 5% })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="84.03125 94 24.46875 10">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px;  } .a { position: absolute; left: 60px; top: 50px; width:)html"
      u8R"html( 50px; height: 40px; anchor-name: --a } .p { position: absolute; position-anchor)html"
      u8R"html(: --a; position-area: span-block-end start; margin: 3px 5% })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="35.5 9 24.46875 10">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px;  } .a { position: absolute; left: 60px; top: 50px; width:)html"
      u8R"html( 50px; height: 40px; anchor-name: --a } .p { position: absolute; position-anchor)html"
      u8R"html(: --a; justify-self: anchor-center; top: 5px })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="76.765625 6 24.46875 10">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px;  } .a { position: absolute; left: 60px; top: 50px; width:)html"
      u8R"html( 50px; height: 40px; anchor-name: --a } .p { position: absolute; position-anchor)html"
      u8R"html(: --a; align-self: anchor-center; left: 5px })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="9 66 24.46875 10">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px;  } .a { position: absolute; left: 60px; top: 50px; width:)html"
      u8R"html( 50px; height: 40px; anchor-name: --a } .p { position: absolute; position-anchor)html"
      u8R"html(: --a; place-self: anchor-center; width: 150px; height: 130px })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="14 6 150 130">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; direction: rtl } .a { position: absolute; left: 60px; top)html"
      u8R"html(: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: absolute; p)html"
      u8R"html(osition-anchor: --a; position-area: top; margin: 3px 5% })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="76.765625 38 24.46875 10">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; direction: rtl } .a { position: absolute; left: 60px; top)html"
      u8R"html(: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: absolute; p)html"
      u8R"html(osition-anchor: --a; position-area: bottom right; margin: 3px 5% })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="120 94 24.46875 10">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; direction: rtl } .a { position: absolute; left: 60px; top)html"
      u8R"html(: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: absolute; p)html"
      u8R"html(osition-anchor: --a; position-area: left center; margin: 3px 5% })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="36.53125 66 24.46875 10">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; direction: rtl } .a { position: absolute; left: 60px; top)html"
      u8R"html(: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: absolute; p)html"
      u8R"html(osition-anchor: --a; position-area: span-top span-left; margin: 3px 5% })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="84.03125 78 24.46875 10">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; direction: rtl } .a { position: absolute; left: 60px; top)html"
      u8R"html(: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: absolute; p)html"
      u8R"html(osition-anchor: --a; position-area: center; margin: 3px 5% })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="76.765625 66 24.46875 10">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; direction: rtl } .a { position: absolute; left: 60px; top)html"
      u8R"html(: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: absolute; p)html"
      u8R"html(osition-anchor: --a; position-area: span-all; margin: 3px 5% })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="76.765625 66 24.46875 10">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; direction: rtl } .a { position: absolute; left: 60px; top)html"
      u8R"html(: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: absolute; p)html"
      u8R"html(osition-anchor: --a; position-area: block-start inline-end; margin: 3px 5% })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="36.53125 38 24.46875 10">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; direction: rtl } .a { position: absolute; left: 60px; top)html"
      u8R"html(: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: absolute; p)html"
      u8R"html(osition-anchor: --a; position-area: self-end self-start; margin: 3px 5% })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="120 94 24.46875 10">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; direction: rtl } .a { position: absolute; left: 60px; top)html"
      u8R"html(: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: absolute; p)html"
      u8R"html(osition-anchor: --a; position-area: start end; margin: 3px 5% })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="36.53125 38 24.46875 10">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; direction: rtl } .a { position: absolute; left: 60px; top)html"
      u8R"html(: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: absolute; p)html"
      u8R"html(osition-anchor: --a; position-area: x-start y-end; margin: 3px 5% })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="120 94 24.46875 10">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; direction: rtl } .a { position: absolute; left: 60px; top)html"
      u8R"html(: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: absolute; p)html"
      u8R"html(osition-anchor: --a; position-area: span-x-start bottom; margin: 3px 5% })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="72.5 94 24.46875 10">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; direction: rtl } .a { position: absolute; left: 60px; top)html"
      u8R"html(: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: absolute; p)html"
      u8R"html(osition-anchor: --a; position-area: span-block-end start; margin: 3px 5% })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="188.03125 9 24.46875 10">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; direction: rtl } .a { position: absolute; left: 60px; top)html"
      u8R"html(: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: absolute; p)html"
      u8R"html(osition-anchor: --a; justify-self: anchor-center; top: 5px })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="76.765625 6 24.46875 10">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; direction: rtl } .a { position: absolute; left: 60px; top)html"
      u8R"html(: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: absolute; p)html"
      u8R"html(osition-anchor: --a; align-self: anchor-center; left: 5px })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="9 66 24.46875 10">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; direction: rtl } .a { position: absolute; left: 60px; top)html"
      u8R"html(: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: absolute; p)html"
      u8R"html(osition-anchor: --a; place-self: anchor-center; width: 150px; height: 130px })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="14 6 150 130">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: vertical-rl } .a { position: absolute; left)html"
      u8R"html(: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: )html"
      u8R"html(absolute; position-anchor: --a; position-area: top; margin: 3px 5% })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="84 23.53125 10 24.46875">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: vertical-rl } .a { position: absolute; left)html"
      u8R"html(: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: )html"
      u8R"html(absolute; position-anchor: --a; position-area: bottom right; margin: 3px 5% })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="118.5 94 10 24.46875">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: vertical-rl } .a { position: absolute; left)html"
      u8R"html(: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: )html"
      u8R"html(absolute; position-anchor: --a; position-area: left center; margin: 3px 5% })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="52 58.765625 10 24.46875">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: vertical-rl } .a { position: absolute; left)html"
      u8R"html(: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: )html"
      u8R"html(absolute; position-anchor: --a; position-area: span-top span-left; margin: 3px 5)html"
      u8R"html(% })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="99.5 63.53125 10 24.46875">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: vertical-rl } .a { position: absolute; left)html"
      u8R"html(: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: )html"
      u8R"html(absolute; position-anchor: --a; position-area: center; margin: 3px 5% })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="84 58.765625 10 24.46875">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: vertical-rl } .a { position: absolute; left)html"
      u8R"html(: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: )html"
      u8R"html(absolute; position-anchor: --a; position-area: span-all; margin: 3px 5% })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="84 58.765625 10 24.46875">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: vertical-rl } .a { position: absolute; left)html"
      u8R"html(: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: )html"
      u8R"html(absolute; position-anchor: --a; position-area: block-start inline-end; margin: 3)html"
      u8R"html(px 5% })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="118.5 94 10 24.46875">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: vertical-rl } .a { position: absolute; left)html"
      u8R"html(: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: )html"
      u8R"html(absolute; position-anchor: --a; position-area: self-end self-start; margin: 3px )html"
      u8R"html(5% })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="51.5 23.53125 10 24.46875">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: vertical-rl } .a { position: absolute; left)html"
      u8R"html(: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: )html"
      u8R"html(absolute; position-anchor: --a; position-area: start end; margin: 3px 5% })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="118.5 94 10 24.46875">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: vertical-rl } .a { position: absolute; left)html"
      u8R"html(: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: )html"
      u8R"html(absolute; position-anchor: --a; position-area: x-start y-end; margin: 3px 5% })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="118.5 94 10 24.46875">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: vertical-rl } .a { position: absolute; left)html"
      u8R"html(: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: )html"
      u8R"html(absolute; position-anchor: --a; position-area: span-x-start bottom; margin: 3px )html"
      u8R"html(5% })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="68.5 94 10 24.46875">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: vertical-rl } .a { position: absolute; left)html"
      u8R"html(: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: )html"
      u8R"html(absolute; position-anchor: --a; position-area: span-block-end start; margin: 3px)html"
      u8R"html( 5% })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="205 9 10 24.46875">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: vertical-rl } .a { position: absolute; left)html"
      u8R"html(: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: )html"
      u8R"html(absolute; position-anchor: --a; justify-self: anchor-center; top: 5px })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="214 58.765625 10 24.46875">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: vertical-rl } .a { position: absolute; left)html"
      u8R"html(: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: )html"
      u8R"html(absolute; position-anchor: --a; align-self: anchor-center; left: 5px })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="84 6 10 24.46875">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: vertical-rl } .a { position: absolute; left)html"
      u8R"html(: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: )html"
      u8R"html(absolute; position-anchor: --a; place-self: anchor-center; width: 150px; height:)html"
      u8R"html( 130px })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="14 6 150 130">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: vertical-lr } .a { position: absolute; left)html"
      u8R"html(: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: )html"
      u8R"html(absolute; position-anchor: --a; position-area: top; margin: 3px 5% })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="84 23.53125 10 24.46875">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: vertical-lr } .a { position: absolute; left)html"
      u8R"html(: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: )html"
      u8R"html(absolute; position-anchor: --a; position-area: bottom right; margin: 3px 5% })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="118.5 94 10 24.46875">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: vertical-lr } .a { position: absolute; left)html"
      u8R"html(: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: )html"
      u8R"html(absolute; position-anchor: --a; position-area: left center; margin: 3px 5% })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="52 58.765625 10 24.46875">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: vertical-lr } .a { position: absolute; left)html"
      u8R"html(: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: )html"
      u8R"html(absolute; position-anchor: --a; position-area: span-top span-left; margin: 3px 5)html"
      u8R"html(% })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="99.5 63.53125 10 24.46875">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: vertical-lr } .a { position: absolute; left)html"
      u8R"html(: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: )html"
      u8R"html(absolute; position-anchor: --a; position-area: center; margin: 3px 5% })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="84 58.765625 10 24.46875">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: vertical-lr } .a { position: absolute; left)html"
      u8R"html(: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: )html"
      u8R"html(absolute; position-anchor: --a; position-area: span-all; margin: 3px 5% })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="84 58.765625 10 24.46875">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: vertical-lr } .a { position: absolute; left)html"
      u8R"html(: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: )html"
      u8R"html(absolute; position-anchor: --a; position-area: block-start inline-end; margin: 3)html"
      u8R"html(px 5% })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="49.5 94 10 24.46875">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: vertical-lr } .a { position: absolute; left)html"
      u8R"html(: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: )html"
      u8R"html(absolute; position-anchor: --a; position-area: self-end self-start; margin: 3px )html"
      u8R"html(5% })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="116.5 23.53125 10 24.46875">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: vertical-lr } .a { position: absolute; left)html"
      u8R"html(: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: )html"
      u8R"html(absolute; position-anchor: --a; position-area: start end; margin: 3px 5% })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="49.5 94 10 24.46875">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: vertical-lr } .a { position: absolute; left)html"
      u8R"html(: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: )html"
      u8R"html(absolute; position-anchor: --a; position-area: x-start y-end; margin: 3px 5% })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="49.5 94 10 24.46875">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: vertical-lr } .a { position: absolute; left)html"
      u8R"html(: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: )html"
      u8R"html(absolute; position-anchor: --a; position-area: span-x-start bottom; margin: 3px )html"
      u8R"html(5% })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="99.5 94 10 24.46875">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: vertical-lr } .a { position: absolute; left)html"
      u8R"html(: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: )html"
      u8R"html(absolute; position-anchor: --a; position-area: span-block-end start; margin: 3px)html"
      u8R"html( 5% })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="33 9 10 24.46875">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: vertical-lr } .a { position: absolute; left)html"
      u8R"html(: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: )html"
      u8R"html(absolute; position-anchor: --a; justify-self: anchor-center; top: 5px })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="24 58.765625 10 24.46875">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: vertical-lr } .a { position: absolute; left)html"
      u8R"html(: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: )html"
      u8R"html(absolute; position-anchor: --a; align-self: anchor-center; left: 5px })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="84 6 10 24.46875">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: vertical-lr } .a { position: absolute; left)html"
      u8R"html(: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: )html"
      u8R"html(absolute; position-anchor: --a; place-self: anchor-center; width: 150px; height:)html"
      u8R"html( 130px })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="14 6 150 130">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: vertical-rl; direction: rtl } .a { position)html"
      u8R"html(: absolute; left: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a })html"
      u8R"html( .p { position: absolute; position-anchor: --a; position-area: top; margin: 3px )html"
      u8R"html(5% })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="84 23.53125 10 24.46875">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: vertical-rl; direction: rtl } .a { position)html"
      u8R"html(: absolute; left: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a })html"
      u8R"html( .p { position: absolute; position-anchor: --a; position-area: bottom right; mar)html"
      u8R"html(gin: 3px 5% })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="118.5 94 10 24.46875">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: vertical-rl; direction: rtl } .a { position)html"
      u8R"html(: absolute; left: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a })html"
      u8R"html( .p { position: absolute; position-anchor: --a; position-area: left center; marg)html"
      u8R"html(in: 3px 5% })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="52 58.765625 10 24.46875">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: vertical-rl; direction: rtl } .a { position)html"
      u8R"html(: absolute; left: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a })html"
      u8R"html( .p { position: absolute; position-anchor: --a; position-area: span-top span-lef)html"
      u8R"html(t; margin: 3px 5% })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="99.5 63.53125 10 24.46875">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: vertical-rl; direction: rtl } .a { position)html"
      u8R"html(: absolute; left: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a })html"
      u8R"html( .p { position: absolute; position-anchor: --a; position-area: center; margin: 3)html"
      u8R"html(px 5% })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="84 58.765625 10 24.46875">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: vertical-rl; direction: rtl } .a { position)html"
      u8R"html(: absolute; left: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a })html"
      u8R"html( .p { position: absolute; position-anchor: --a; position-area: span-all; margin:)html"
      u8R"html( 3px 5% })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="84 58.765625 10 24.46875">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: vertical-rl; direction: rtl } .a { position)html"
      u8R"html(: absolute; left: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a })html"
      u8R"html( .p { position: absolute; position-anchor: --a; position-area: block-start inlin)html"
      u8R"html(e-end; margin: 3px 5% })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="116.5 23.53125 10 24.46875">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: vertical-rl; direction: rtl } .a { position)html"
      u8R"html(: absolute; left: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a })html"
      u8R"html( .p { position: absolute; position-anchor: --a; position-area: self-end self-sta)html"
      u8R"html(rt; margin: 3px 5% })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="49.5 94 10 24.46875">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: vertical-rl; direction: rtl } .a { position)html"
      u8R"html(: absolute; left: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a })html"
      u8R"html( .p { position: absolute; position-anchor: --a; position-area: start end; margin)html"
      u8R"html(: 3px 5% })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="116.5 23.53125 10 24.46875">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: vertical-rl; direction: rtl } .a { position)html"
      u8R"html(: absolute; left: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a })html"
      u8R"html( .p { position: absolute; position-anchor: --a; position-area: x-start y-end; ma)html"
      u8R"html(rgin: 3px 5% })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="116.5 23.53125 10 24.46875">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: vertical-rl; direction: rtl } .a { position)html"
      u8R"html(: absolute; left: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a })html"
      u8R"html( .p { position: absolute; position-anchor: --a; position-area: span-x-start bott)html"
      u8R"html(om; margin: 3px 5% })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="68.5 94 10 24.46875">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: vertical-rl; direction: rtl } .a { position)html"
      u8R"html(: absolute; left: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a })html"
      u8R"html( .p { position: absolute; position-anchor: --a; position-area: span-block-end st)html"
      u8R"html(art; margin: 3px 5% })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="205 138.53125 10 24.46875">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: vertical-rl; direction: rtl } .a { position)html"
      u8R"html(: absolute; left: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a })html"
      u8R"html( .p { position: absolute; position-anchor: --a; justify-self: anchor-center; top)html"
      u8R"html(: 5px })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="214 58.765625 10 24.46875">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: vertical-rl; direction: rtl } .a { position)html"
      u8R"html(: absolute; left: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a })html"
      u8R"html( .p { position: absolute; position-anchor: --a; align-self: anchor-center; left:)html"
      u8R"html( 5px })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="84 141.53125 10 24.46875">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: vertical-rl; direction: rtl } .a { position)html"
      u8R"html(: absolute; left: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a })html"
      u8R"html( .p { position: absolute; position-anchor: --a; place-self: anchor-center; width)html"
      u8R"html(: 150px; height: 130px })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="14 6 150 130">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: sideways-lr } .a { position: absolute; left)html"
      u8R"html(: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: )html"
      u8R"html(absolute; position-anchor: --a; position-area: top; margin: 3px 5% })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="84 23.53125 10 24.46875">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: sideways-lr } .a { position: absolute; left)html"
      u8R"html(: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: )html"
      u8R"html(absolute; position-anchor: --a; position-area: bottom right; margin: 3px 5% })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="118.5 94 10 24.46875">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: sideways-lr } .a { position: absolute; left)html"
      u8R"html(: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: )html"
      u8R"html(absolute; position-anchor: --a; position-area: left center; margin: 3px 5% })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="52 58.765625 10 24.46875">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: sideways-lr } .a { position: absolute; left)html"
      u8R"html(: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: )html"
      u8R"html(absolute; position-anchor: --a; position-area: span-top span-left; margin: 3px 5)html"
      u8R"html(% })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="99.5 63.53125 10 24.46875">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: sideways-lr } .a { position: absolute; left)html"
      u8R"html(: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: )html"
      u8R"html(absolute; position-anchor: --a; position-area: center; margin: 3px 5% })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="84 58.765625 10 24.46875">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: sideways-lr } .a { position: absolute; left)html"
      u8R"html(: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: )html"
      u8R"html(absolute; position-anchor: --a; position-area: span-all; margin: 3px 5% })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="84 58.765625 10 24.46875">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: sideways-lr } .a { position: absolute; left)html"
      u8R"html(: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: )html"
      u8R"html(absolute; position-anchor: --a; position-area: block-start inline-end; margin: 3)html"
      u8R"html(px 5% })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="51.5 23.53125 10 24.46875">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: sideways-lr } .a { position: absolute; left)html"
      u8R"html(: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: )html"
      u8R"html(absolute; position-anchor: --a; position-area: self-end self-start; margin: 3px )html"
      u8R"html(5% })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="118.5 94 10 24.46875">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: sideways-lr } .a { position: absolute; left)html"
      u8R"html(: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: )html"
      u8R"html(absolute; position-anchor: --a; position-area: start end; margin: 3px 5% })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="51.5 23.53125 10 24.46875">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: sideways-lr } .a { position: absolute; left)html"
      u8R"html(: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: )html"
      u8R"html(absolute; position-anchor: --a; position-area: x-start y-end; margin: 3px 5% })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="51.5 23.53125 10 24.46875">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: sideways-lr } .a { position: absolute; left)html"
      u8R"html(: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: )html"
      u8R"html(absolute; position-anchor: --a; position-area: span-x-start bottom; margin: 3px )html"
      u8R"html(5% })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="99.5 94 10 24.46875">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: sideways-lr } .a { position: absolute; left)html"
      u8R"html(: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: )html"
      u8R"html(absolute; position-anchor: --a; position-area: span-block-end start; margin: 3px)html"
      u8R"html( 5% })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="33 138.53125 10 24.46875">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: sideways-lr } .a { position: absolute; left)html"
      u8R"html(: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: )html"
      u8R"html(absolute; position-anchor: --a; justify-self: anchor-center; top: 5px })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="24 58.765625 10 24.46875">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: sideways-lr } .a { position: absolute; left)html"
      u8R"html(: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: )html"
      u8R"html(absolute; position-anchor: --a; align-self: anchor-center; left: 5px })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="84 141.53125 10 24.46875">ab cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .c { position: relative; w)html"
      u8R"html(idth: 200px; height: 160px; padding: 5px 10px 15px 20px; border: solid; border-w)html"
      u8R"html(idth: 1px 2px 3px 4px; writing-mode: sideways-lr } .a { position: absolute; left)html"
      u8R"html(: 60px; top: 50px; width: 50px; height: 40px; anchor-name: --a } .p { position: )html"
      u8R"html(absolute; position-anchor: --a; place-self: anchor-center; width: 150px; height:)html"
      u8R"html( 130px })html",
      {u8R"html(<div class=c rect="0 0 236 184"><div class=a rect="64 51 50 40"></div><div class)html"
       u8R"html(=p rect="14 6 150 130">ab cd</div></div>)html"});
  }

  TEST_CASE("BlockLayout: more anchored boxes", "[Layout][BlockLayout][css-anchor-position-1:position-area]")
  {
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { position: relative; width: 120px; hei)html"
      u8R"html(ght: 100px; margin: 30px 0 0 40px; writing-mode: horizontal-tb; overflow: hidden)html"
      u8R"html( } .a { anchor-name: --a; width: 25px; height: 15px; margin: 30px 0 0 40px } .p )html"
      u8R"html({ position: absolute; position-anchor: --a; position-area: top center; width: 90)html"
      u8R"html(px; height: 70px; place-self: stretch })html",
      {u8R"html(<div class=c rect="40 30 120 100"><div class=a rect="80 60 25 15"></div><div cla)html"
       u8R"html(ss=p rect="80 30 90 70"></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { position: relative; width: 120px; hei)html"
      u8R"html(ght: 100px; margin: 30px 0 0 40px; writing-mode: horizontal-tb; overflow: hidden)html"
      u8R"html( } .a { anchor-name: --a; width: 25px; height: 15px; margin: 0 } .p { position: )html"
      u8R"html(absolute; position-anchor: --a; position-area: center right; width: 90px; height)html"
      u8R"html(: 70px; place-self: safe end })html",
      {u8R"html(<div class=c rect="40 30 120 100"><div class=a rect="40 30 25 15"></div><div cla)html"
       u8R"html(ss=p rect="70 30 90 70"></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { position: relative; width: 120px; hei)html"
      u8R"html(ght: 100px; margin: 30px 0 0 40px; writing-mode: horizontal-tb; overflow: hidden)html"
      u8R"html( } .a { anchor-name: --a; width: 25px; height: 15px; margin: 0 } .p { position: )html"
      u8R"html(absolute; position-anchor: --a; position-area: span-x-start y-end; width: 90px; )html"
      u8R"html(height: 70px; place-self: unsafe end })html",
      {u8R"html(<div class=c rect="40 30 120 100"><div class=a rect="40 30 25 15"></div><div cla)html"
       u8R"html(ss=p rect="-25 60 90 70"></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { position: relative; width: 120px; hei)html"
      u8R"html(ght: 100px; margin: 30px 0 0 40px; writing-mode: horizontal-tb } .a { anchor-nam)html"
      u8R"html(e: --a; width: 25px; height: 15px; margin: 10px 0 0 80px } .p { position: absolu)html"
      u8R"html(te;  left: 10px; top: 5px; width: 20px; height: 12px; place-self: anchor-center )html"
      u8R"html(})html",
      {u8R"html(<div class=c rect="40 30 120 100"><div class=a rect="120 30 25 15"></div><div cl)html"
       u8R"html(ass=p rect="50 35 20 12"></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } html { writing-mode: horizontal-tb } .a { )html"
      u8R"html(anchor-name: --a; width: 50px; height: 40px; margin: 550px 0 0 700px } .b { widt)html"
      u8R"html(h: 900px; height: 300px } .p { position: absolute; position-anchor: --a; positio)html"
      u8R"html(n-area: bottom right; width: 90px; height: 70px })html",
      {u8R"html(<div class=a rect="700 550 50 40"></div><div class=b rect="0 590 900 300"></div>)html"
       u8R"html(<div class=p rect="750 590 90 70"></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } html { writing-mode: horizontal-tb } .a { )html"
      u8R"html(anchor-name: --a; width: 50px; height: 40px; margin: 550px 0 0 700px } .b { widt)html"
      u8R"html(h: 900px; height: 300px } .p { position: absolute; position-anchor: --a; positio)html"
      u8R"html(n-area: span-all; width: 90px; height: 70px })html",
      {u8R"html(<div class=a rect="700 550 50 40"></div><div class=b rect="0 590 900 300"></div>)html"
       u8R"html(<div class=p rect="680 535 90 70"></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } html { writing-mode: horizontal-tb } .a { )html"
      u8R"html(anchor-name: --a; width: 50px; height: 40px; margin: 550px 0 0 700px } .b { widt)html"
      u8R"html(h: 900px; height: 300px } .p { position: fixed; position-anchor: --a; position-a)html"
      u8R"html(rea: span-all; width: 90px; height: 70px })html",
      {u8R"html(<div class=a rect="700 550 50 40"></div><div class=b rect="0 590 900 300"></div>)html"
       u8R"html(<div class=p rect="680 520 90 70"></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } html { writing-mode: horizontal-tb } .a { )html"
      u8R"html(anchor-name: --a; width: 50px; height: 40px; margin: 550px 0 0 700px } .b { widt)html"
      u8R"html(h: 900px; height: 300px } .p { position: fixed; position-anchor: --a; position-a)html"
      u8R"html(rea: bottom span-left; width: 90px; height: 70px })html",
      {u8R"html(<div class=a rect="700 550 50 40"></div><div class=b rect="0 590 900 300"></div>)html"
       u8R"html(<div class=p rect="660 590 90 70"></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { position: relative; width: 60px; heig)html"
      u8R"html(ht: 100px; margin: 30px 0 0 40px } .a { anchor-name: --a } .p { position: absolu)html"
      u8R"html(te; position-anchor: --a; position-area: bottom right; width: 20px; height: 12px)html"
      u8R"html( })html",
      {u8R"html(<div class=c rect="40 30 60 100">aa <span class=a rect="70 30 20 10">bb</span> c)html"
       u8R"html(c<div class=p rect="80 40 20 12"></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { position: relative; width: 120px; hei)html"
      u8R"html(ght: 100px; writing-mode: horizontal-tb } .p { position: absolute; inset: 5px 10)html"
      u8R"html(px 15px 20px; border-spacing: 0; place-self: center;  } td { padding: 0 })html",
      {u8R"html(<div class=c rect="0 0 120 100"><table class=p rect="55 40 20 10"><tr><td>aa</td)html"
       u8R"html(></tr></table></div>)html"});
  }

  TEST_CASE("BlockLayout: boxes positioned around anchors outside their containing blocks",
            "[Layout][BlockLayout][css-anchor-position-1:position-area]")
  {
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { position: relative; width: 100px; hei)html"
      u8R"html(ght: 90px; margin: 80px } .a { position: absolute; left: -60px; top: -50px; widt)html"
      u8R"html(h: 30px; height: 25px; anchor-name: --a } .p { position: absolute; position-anch)html"
      u8R"html(or: --a; position-area: span-all; min-width: 7px; min-height: 6px; place-self: s)html"
      u8R"html(tretch })html",
      {u8R"html(<div class=c rect="80 80 100 90"><div class=a rect="20 30 30 25"></div><div clas)html"
       u8R"html(s=p rect="20 30 160 140"></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { position: relative; width: 100px; hei)html"
      u8R"html(ght: 90px; margin: 80px; direction: rtl } .a { position: absolute; left: -60px; )html"
      u8R"html(top: -50px; width: 30px; height: 25px; anchor-name: --a } .p { position: absolut)html"
      u8R"html(e; position-anchor: --a; inset: 0; place-self: anchor-center; width: 130px; heig)html"
      u8R"html(ht: 120px })html",
      {u8R"html(<div class=c rect="80 80 100 90"><div class=a rect="20 30 30 25"></div><div clas)html"
       u8R"html(s=p rect="50 80 130 120"></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { position: relative; width: 100px; hei)html"
      u8R"html(ght: 90px; margin: 80px } .a { position: absolute; left: -60px; top: 150px; widt)html"
      u8R"html(h: 30px; height: 25px; anchor-name: --a } .p { position: absolute; position-anch)html"
      u8R"html(or: --a; position-area: span-left span-bottom; min-width: 7px; min-height: 6px; )html"
      u8R"html(place-self: stretch })html",
      {u8R"html(<div class=c rect="80 80 100 90"><div class=a rect="20 230 30 25"></div><div cla)html"
       u8R"html(ss=p rect="20 230 30 25"></div></div>)html"});
  }
}
