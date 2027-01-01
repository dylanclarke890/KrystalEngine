#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/BoxLayout/BlockLayoutTestUtils.hpp"

namespace krys::web::layout::tests
{
  TEST_CASE("BlockLayout: content flows around the shapes of floats",
            "[Layout][BlockLayout][css-shapes-1:shape-outside-property]")
  {
    // Basic shapes and boxes with rounded corners, in every writing mode and direction.
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: horizontal-tb; direction: ltr;  } .f { float: left; shape-outside: circle()html"
      u8R"html(40px at 30px 50px); border-radius: 20px 10px 30px 5px })html",
      {u8R"html(<div class=c rect="0 0 200 120"><div class=f rect="4 5 78 90"></div><i rect="56.)html"
       u8R"html(453125 1 17.796875 17">ab</i><br><i rect="68.71875 21 17.796875 17">ab</i><br><i)html"
       u8R"html( rect="70 41 17.796875 17">ab</i><br><i rect="68.71875 61 17.796875 17">ab</i><b)html"
       u8R"html(r><i rect="56.453125 81 17.796875 17">ab</i><br><i rect="0 101 17.796875 17">ab<)html"
       u8R"html(/i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: horizontal-tb; direction: ltr;  } .f { float: left; shape-outside: ellipse)html"
      u8R"html((30px 50px at 20% 70%); border-radius: 20px 10px 30px 5px })html",
      {u8R"html(<div class=c rect="0 0 200 120"><div class=f rect="4 5 78 90"></div><i rect="0 1)html"
       u8R"html( 17.796875 17">ab</i><br><i rect="41.390625 21 17.796875 17">ab</i><br><i rect=")html"
       u8R"html(47.5 41 17.796875 17">ab</i><br><i rect="48.390625 61 17.796875 17">ab</i><br><i)html"
       u8R"html( rect="48.015625 81 17.796875 17">ab</i><br><i rect="43.28125 101 17.796875 17">)html"
       u8R"html(ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: horizontal-tb; direction: ltr;  } .f { float: left; shape-outside: inset(1)html"
      u8R"html(0px 20px 15px 5px round 20px 5px 0 30px / 10px 25px 0 15px); border-radius: 20px)html"
      u8R"html( 10px 30px 5px })html",
      {u8R"html(<div class=c rect="0 0 200 120"><div class=f rect="4 5 78 90"></div><i rect="71 )html"
       u8R"html(1 17.796875 17">ab</i><br><i rect="72 21 17.796875 17">ab</i><br><i rect="72 41 )html"
       u8R"html(17.796875 17">ab</i><br><i rect="72 61 17.796875 17">ab</i><br><i rect="72 81 17)html"
       u8R"html(.796875 17">ab</i><br><i rect="0 101 17.796875 17">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: horizontal-tb; direction: ltr;  } .f { float: left; shape-outside: polygon)html"
      u8R"html((0 0, 100% 40px, 30px 100%); border-radius: 20px 10px 30px 5px })html",
      {u8R"html(<div class=c rect="0 0 200 120"><div class=f rect="4 5 78 90"></div><i rect="46 )html"
       u8R"html(1 17.796875 17">ab</i><br><i rect="92 21 17.796875 17">ab</i><br><i rect="92 41 )html"
       u8R"html(17.796875 17">ab</i><br><i rect="72.3125 61 17.796875 17">ab</i><br><i rect="52.)html"
       u8R"html(625 81 17.796875 17">ab</i><br><i rect="32.9375 101 17.796875 17">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: horizontal-tb; direction: ltr;  } .f { float: left; shape-outside: circle()html"
      u8R"html() content-box; border-radius: 20px 10px 30px 5px })html",
      {u8R"html(<div class=c rect="0 0 200 120"><div class=f rect="4 5 78 90"></div><i rect="0 1)html"
       u8R"html( 17.796875 17">ab</i><br><i rect="70.28125 21 17.796875 17">ab</i><br><i rect="7)html"
       u8R"html(2 41 17.796875 17">ab</i><br><i rect="70.28125 61 17.796875 17">ab</i><br><i rec)html"
       u8R"html(t="0 81 17.796875 17">ab</i><br><i rect="0 101 17.796875 17">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: horizontal-tb; direction: ltr;  } .f { float: left; shape-outside: inset(1)html"
      u8R"html(0%) padding-box; border-radius: 20px 10px 30px 5px })html",
      {u8R"html(<div class=c rect="0 0 200 120"><div class=f rect="4 5 78 90"></div><i rect="70.)html"
       u8R"html(6875 1 17.796875 17">ab</i><br><i rect="70.6875 21 17.796875 17">ab</i><br><i re)html"
       u8R"html(ct="70.6875 41 17.796875 17">ab</i><br><i rect="70.6875 61 17.796875 17">ab</i><)html"
       u8R"html(br><i rect="70.6875 81 17.796875 17">ab</i><br><i rect="0 101 17.796875 17">ab</)html"
       u8R"html(i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: horizontal-tb; direction: ltr;  } .f { float: right; shape-outside: circle)html"
      u8R"html((40px at 30px 50px); border-radius: 20px 10px 30px 5px })html",
      {u8R"html(<div class=c rect="0 0 200 120"><div class=f rect="112 5 78 90"></div><i rect="0)html"
       u8R"html( 1 17.796875 17">ab</i><br><i rect="0 21 17.796875 17">ab</i><br><i rect="0 41 1)html"
       u8R"html(7.796875 17">ab</i><br><i rect="0 61 17.796875 17">ab</i><br><i rect="0 81 17.79)html"
       u8R"html(6875 17">ab</i><br><i rect="0 101 17.796875 17">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: horizontal-tb; direction: ltr;  } .f { float: right; shape-outside: ellips)html"
      u8R"html(e(30px 50px at 20% 70%); border-radius: 20px 10px 30px 5px })html",
      {u8R"html(<div class=c rect="0 0 200 120"><div class=f rect="112 5 78 90"></div><i rect="0)html"
       u8R"html( 1 17.796875 17">ab</i><br><i rect="0 21 17.796875 17">ab</i><br><i rect="0 41 1)html"
       u8R"html(7.796875 17">ab</i><br><i rect="0 61 17.796875 17">ab</i><br><i rect="0 81 17.79)html"
       u8R"html(6875 17">ab</i><br><i rect="0 101 17.796875 17">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: horizontal-tb; direction: ltr;  } .f { float: right; shape-outside: inset()html"
      u8R"html(10px 20px 15px 5px round 20px 5px 0 30px / 10px 25px 0 15px); border-radius: 20p)html"
      u8R"html(x 10px 30px 5px })html",
      {u8R"html(<div class=c rect="0 0 200 120"><div class=f rect="112 5 78 90"></div><i rect="0)html"
       u8R"html( 1 17.796875 17">ab</i><br><i rect="0 21 17.796875 17">ab</i><br><i rect="0 41 1)html"
       u8R"html(7.796875 17">ab</i><br><i rect="0 61 17.796875 17">ab</i><br><i rect="0 81 17.79)html"
       u8R"html(6875 17">ab</i><br><i rect="0 101 17.796875 17">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: horizontal-tb; direction: ltr;  } .f { float: right; shape-outside: polygo)html"
      u8R"html(n(0 0, 100% 40px, 30px 100%); border-radius: 20px 10px 30px 5px })html",
      {u8R"html(<div class=c rect="0 0 200 120"><div class=f rect="112 5 78 90"></div><i rect="0)html"
       u8R"html( 1 17.796875 17">ab</i><br><i rect="0 21 17.796875 17">ab</i><br><i rect="0 41 1)html"
       u8R"html(7.796875 17">ab</i><br><i rect="0 61 17.796875 17">ab</i><br><i rect="0 81 17.79)html"
       u8R"html(6875 17">ab</i><br><i rect="0 101 17.796875 17">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: horizontal-tb; direction: ltr;  } .f { float: right; shape-outside: circle)html"
      u8R"html(() content-box; border-radius: 20px 10px 30px 5px })html",
      {u8R"html(<div class=c rect="0 0 200 120"><div class=f rect="112 5 78 90"></div><i rect="0)html"
       u8R"html( 1 17.796875 17">ab</i><br><i rect="0 21 17.796875 17">ab</i><br><i rect="0 41 1)html"
       u8R"html(7.796875 17">ab</i><br><i rect="0 61 17.796875 17">ab</i><br><i rect="0 81 17.79)html"
       u8R"html(6875 17">ab</i><br><i rect="0 101 17.796875 17">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: horizontal-tb; direction: ltr;  } .f { float: right; shape-outside: inset()html"
      u8R"html(10%) padding-box; border-radius: 20px 10px 30px 5px })html",
      {u8R"html(<div class=c rect="0 0 200 120"><div class=f rect="112 5 78 90"></div><i rect="0)html"
       u8R"html( 1 17.796875 17">ab</i><br><i rect="0 21 17.796875 17">ab</i><br><i rect="0 41 1)html"
       u8R"html(7.796875 17">ab</i><br><i rect="0 61 17.796875 17">ab</i><br><i rect="0 81 17.79)html"
       u8R"html(6875 17">ab</i><br><i rect="0 101 17.796875 17">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: horizontal-tb; direction: ltr;  } .f { float: right; shape-outside: margin)html"
      u8R"html(-box; border-radius: 20px 10px 30px 5px })html",
      {u8R"html(<div class=c rect="0 0 200 120"><div class=f rect="112 5 78 90"></div><i rect="0)html"
       u8R"html( 1 17.796875 17">ab</i><br><i rect="0 21 17.796875 17">ab</i><br><i rect="0 41 1)html"
       u8R"html(7.796875 17">ab</i><br><i rect="0 61 17.796875 17">ab</i><br><i rect="0 81 17.79)html"
       u8R"html(6875 17">ab</i><br><i rect="0 101 17.796875 17">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: horizontal-tb; direction: ltr;  } .f { float: right; shape-outside: paddin)html"
      u8R"html(g-box; border-radius: 20px 10px 30px 5px })html",
      {u8R"html(<div class=c rect="0 0 200 120"><div class=f rect="112 5 78 90"></div><i rect="0)html"
       u8R"html( 1 17.796875 17">ab</i><br><i rect="0 21 17.796875 17">ab</i><br><i rect="0 41 1)html"
       u8R"html(7.796875 17">ab</i><br><i rect="0 61 17.796875 17">ab</i><br><i rect="0 81 17.79)html"
       u8R"html(6875 17">ab</i><br><i rect="0 101 17.796875 17">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: horizontal-tb; direction: ltr;  } .f { float: right; shape-outside: conten)html"
      u8R"html(t-box; border-radius: 20px 10px 30px 5px })html",
      {u8R"html(<div class=c rect="0 0 200 120"><div class=f rect="112 5 78 90"></div><i rect="0)html"
       u8R"html( 1 17.796875 17">ab</i><br><i rect="0 21 17.796875 17">ab</i><br><i rect="0 41 1)html"
       u8R"html(7.796875 17">ab</i><br><i rect="0 61 17.796875 17">ab</i><br><i rect="0 81 17.79)html"
       u8R"html(6875 17">ab</i><br><i rect="0 101 17.796875 17">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: horizontal-tb; direction: rtl;  } .f { float: left; shape-outside: inset(1)html"
      u8R"html(0px 20px 15px 5px round 20px 5px 0 30px / 10px 25px 0 15px); border-radius: 20px)html"
      u8R"html( 10px 30px 5px })html",
      {u8R"html(<div class=c rect="0 0 200 120"><div class=f rect="4 5 78 90"></div><i rect="182)html"
       u8R"html(.20312 1 17.796875 17">ab</i><br><i rect="182.20312 21 17.796875 17">ab</i><br><)html"
       u8R"html(i rect="182.20312 41 17.796875 17">ab</i><br><i rect="182.20312 61 17.796875 17")html"
       u8R"html(>ab</i><br><i rect="182.20312 81 17.796875 17">ab</i><br><i rect="182.20312 101 )html"
       u8R"html(17.796875 17">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: horizontal-tb; direction: rtl;  } .f { float: left; shape-outside: polygon)html"
      u8R"html((0 0, 100% 40px, 30px 100%); border-radius: 20px 10px 30px 5px })html",
      {u8R"html(<div class=c rect="0 0 200 120"><div class=f rect="4 5 78 90"></div><i rect="182)html"
       u8R"html(.20312 1 17.796875 17">ab</i><br><i rect="182.20312 21 17.796875 17">ab</i><br><)html"
       u8R"html(i rect="182.20312 41 17.796875 17">ab</i><br><i rect="182.20312 61 17.796875 17")html"
       u8R"html(>ab</i><br><i rect="182.20312 81 17.796875 17">ab</i><br><i rect="182.20312 101 )html"
       u8R"html(17.796875 17">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: horizontal-tb; direction: rtl;  } .f { float: right; shape-outside: inset()html"
      u8R"html(10px 20px 15px 5px round 20px 5px 0 30px / 10px 25px 0 15px); border-radius: 20p)html"
      u8R"html(x 10px 30px 5px })html",
      {u8R"html(<div class=c rect="0 0 200 120"><div class=f rect="112 5 78 90"></div><i rect="9)html"
       u8R"html(5.203125 1 17.796875 17">ab</i><br><i rect="95.203125 21 17.796875 17">ab</i><br)html"
       u8R"html(><i rect="95.203125 41 17.796875 17">ab</i><br><i rect="95.203125 61 17.796875 1)html"
       u8R"html(7">ab</i><br><i rect="98.65625 81 17.796875 17">ab</i><br><i rect="182.20312 101)html"
       u8R"html( 17.796875 17">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: horizontal-tb; direction: rtl;  } .f { float: right; shape-outside: polygo)html"
      u8R"html(n(0 0, 100% 40px, 30px 100%); border-radius: 20px 10px 30px 5px })html",
      {u8R"html(<div class=c rect="0 0 200 120"><div class=f rect="112 5 78 90"></div><i rect="9)html"
       u8R"html(0.203125 1 17.796875 17">ab</i><br><i rect="96.015625 21 17.796875 17">ab</i><br)html"
       u8R"html(><i rect="101.84375 41 17.796875 17">ab</i><br><i rect="107.671875 61 17.796875 1)html"
       u8R"html(7">ab</i><br><i rect="113.5 81 17.796875 17">ab</i><br><i rect="119.328125 101 17)html"
       u8R"html(.796875 17">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: vertical-rl; direction: ltr; height: 200px; width: 300px } .f { float: lef)html"
      u8R"html(t; shape-outside: inset(10px 20px 15px 5px round 20px 5px 0 30px / 10px 25px 0 1)html"
      u8R"html(5px); border-radius: 20px 10px 30px 5px })html",
      {u8R"html(<div class=c rect="0 0 300 200"><div class=f rect="212 5 78 90"></div><i rect="2)html"
       u8R"html(82 0 17 17.796875">ab</i><br><i rect="262 88 17 17.796875">ab</i><br><i rect="24)html"
       u8R"html(2 88 17 17.796875">ab</i><br><i rect="222 87.921875 17 17.796875">ab</i><br><i r)html"
       u8R"html(ect="202 82.625 17 17.796875">ab</i><br><i rect="182 0 17 17.796875">ab</i></div)html"
       u8R"html(>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: vertical-rl; direction: ltr; height: 200px; width: 300px } .f { float: lef)html"
      u8R"html(t; shape-outside: polygon(0 0, 100% 40px, 30px 100%); border-radius: 20px 10px 3)html"
      u8R"html(0px 5px })html",
      {u8R"html(<div class=c rect="0 0 300 200"><div class=f rect="212 5 78 90"></div><i rect="2)html"
       u8R"html(82 60.3125 17 17.796875">ab</i><br><i rect="262 80.640625 17 17.796875">ab</i><b)html"
       u8R"html(r><i rect="242 100.953125 17 17.796875">ab</i><br><i rect="222 103 17 17.796875">)html"
       u8R"html(ab</i><br><i rect="202 41.1875 17 17.796875">ab</i><br><i rect="182 0 17 17.7968)html"
       u8R"html(75">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: vertical-rl; direction: ltr; height: 200px; width: 300px } .f { float: rig)html"
      u8R"html(ht; shape-outside: inset(10px 20px 15px 5px round 20px 5px 0 30px / 10px 25px 0 )html"
      u8R"html(15px); border-radius: 20px 10px 30px 5px })html",
      {u8R"html(<div class=c rect="0 0 300 200"><div class=f rect="212 102 78 90"></div><i rect=)html"
       u8R"html("282 0 17 17.796875">ab</i><br><i rect="262 0 17 17.796875">ab</i><br><i rect="2)html"
       u8R"html(42 0 17 17.796875">ab</i><br><i rect="222 0 17 17.796875">ab</i><br><i rect="202)html"
       u8R"html( 0 17 17.796875">ab</i><br><i rect="182 0 17 17.796875">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: vertical-rl; direction: ltr; height: 200px; width: 300px } .f { float: rig)html"
      u8R"html(ht; shape-outside: polygon(0 0, 100% 40px, 30px 100%); border-radius: 20px 10px )html"
      u8R"html(30px 5px })html",
      {u8R"html(<div class=c rect="0 0 300 200"><div class=f rect="212 102 78 90"></div><i rect=)html"
       u8R"html("282 0 17 17.796875">ab</i><br><i rect="262 0 17 17.796875">ab</i><br><i rect="2)html"
       u8R"html(42 0 17 17.796875">ab</i><br><i rect="222 0 17 17.796875">ab</i><br><i rect="202)html"
       u8R"html( 0 17 17.796875">ab</i><br><i rect="182 0 17 17.796875">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: vertical-rl; direction: rtl; height: 200px; width: 300px } .f { float: lef)html"
      u8R"html(t; shape-outside: inset(10px 20px 15px 5px round 20px 5px 0 30px / 10px 25px 0 1)html"
      u8R"html(5px); border-radius: 20px 10px 30px 5px })html",
      {u8R"html(<div class=c rect="0 0 300 200"><div class=f rect="212 5 78 90"></div><i rect="2)html"
       u8R"html(82 182.20312 17 17.796875">ab</i><br><i rect="262 182.20312 17 17.796875">ab</i>)html"
       u8R"html(<br><i rect="242 182.20312 17 17.796875">ab</i><br><i rect="222 182.20312 17 17.)html"
       u8R"html(796875">ab</i><br><i rect="202 182.20312 17 17.796875">ab</i><br><i rect="182 18)html"
       u8R"html(2.20312 17 17.796875">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: vertical-rl; direction: rtl; height: 200px; width: 300px } .f { float: lef)html"
      u8R"html(t; shape-outside: polygon(0 0, 100% 40px, 30px 100%); border-radius: 20px 10px 3)html"
      u8R"html(0px 5px })html",
      {u8R"html(<div class=c rect="0 0 300 200"><div class=f rect="212 5 78 90"></div><i rect="2)html"
       u8R"html(82 182.20312 17 17.796875">ab</i><br><i rect="262 182.20312 17 17.796875">ab</i>)html"
       u8R"html(<br><i rect="242 182.20312 17 17.796875">ab</i><br><i rect="222 182.20312 17 17.)html"
       u8R"html(796875">ab</i><br><i rect="202 182.20312 17 17.796875">ab</i><br><i rect="182 18)html"
       u8R"html(2.20312 17 17.796875">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: vertical-rl; direction: rtl; height: 200px; width: 300px } .f { float: rig)html"
      u8R"html(ht; shape-outside: inset(10px 20px 15px 5px round 20px 5px 0 30px / 10px 25px 0 )html"
      u8R"html(15px); border-radius: 20px 10px 30px 5px })html",
      {u8R"html(<div class=c rect="0 0 300 200"><div class=f rect="212 102 78 90"></div><i rect=)html"
       u8R"html("282 182.20312 17 17.796875">ab</i><br><i rect="262 89.203125 17 17.796875">ab</)html"
       u8R"html(i><br><i rect="242 89.203125 17 17.796875">ab</i><br><i rect="222 89.203125 17 1)html"
       u8R"html(7.796875">ab</i><br><i rect="202 91.59375 17 17.796875">ab</i><br><i rect="182 1)html"
       u8R"html(82.20312 17 17.796875">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: vertical-rl; direction: rtl; height: 200px; width: 300px } .f { float: rig)html"
      u8R"html(ht; shape-outside: polygon(0 0, 100% 40px, 30px 100%); border-radius: 20px 10px )html"
      u8R"html(30px 5px })html",
      {u8R"html(<div class=c rect="0 0 300 200"><div class=f rect="212 102 78 90"></div><i rect=)html"
       u8R"html("282 110.5 17 17.796875">ab</i><br><i rect="262 101.796875 17 17.796875">ab</i><b)html"
       u8R"html(r><i rect="242 93.109375 17 17.796875">ab</i><br><i rect="222 84.40625 17 17.796)html"
       u8R"html(875">ab</i><br><i rect="202 79.203125 17 17.796875">ab</i><br><i rect="182 182.2)html"
       u8R"html(0312 17 17.796875">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: vertical-lr; direction: ltr; height: 200px; width: 300px } .f { float: lef)html"
      u8R"html(t; shape-outside: inset(10px 20px 15px 5px round 20px 5px 0 30px / 10px 25px 0 1)html"
      u8R"html(5px); border-radius: 20px 10px 30px 5px })html",
      {u8R"html(<div class=c rect="0 0 300 200"><div class=f rect="4 5 78 90"></div><i rect="2 8)html"
       u8R"html(5.984375 17 17.796875">ab</i><br><i rect="22 88 17 17.796875">ab</i><br><i rect=)html"
       u8R"html("42 88 17 17.796875">ab</i><br><i rect="62 88 17 17.796875">ab</i><br><i rect="8)html"
       u8R"html(2 0 17 17.796875">ab</i><br><i rect="102 0 17 17.796875">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: vertical-lr; direction: ltr; height: 200px; width: 300px } .f { float: lef)html"
      u8R"html(t; shape-outside: polygon(0 0, 100% 40px, 30px 100%); border-radius: 20px 10px 3)html"
      u8R"html(0px 5px })html",
      {u8R"html(<div class=c rect="0 0 300 200"><div class=f rect="4 5 78 90"></div><i rect="2 6)html"
       u8R"html(8.65625 17 17.796875">ab</i><br><i rect="22 103 17 17.796875">ab</i><br><i rect=)html"
       u8R"html("42 92.828125 17 17.796875">ab</i><br><i rect="62 72.515625 17 17.796875">ab</i>)html"
       u8R"html(<br><i rect="82 52.1875 17 17.796875">ab</i><br><i rect="102 0 17 17.796875">ab<)html"
       u8R"html(/i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: vertical-lr; direction: ltr; height: 200px; width: 300px } .f { float: rig)html"
      u8R"html(ht; shape-outside: inset(10px 20px 15px 5px round 20px 5px 0 30px / 10px 25px 0 )html"
      u8R"html(15px); border-radius: 20px 10px 30px 5px })html",
      {u8R"html(<div class=c rect="0 0 300 200"><div class=f rect="4 102 78 90"></div><i rect="2)html"
       u8R"html( 0 17 17.796875">ab</i><br><i rect="22 0 17 17.796875">ab</i><br><i rect="42 0 1)html"
       u8R"html(7 17.796875">ab</i><br><i rect="62 0 17 17.796875">ab</i><br><i rect="82 0 17 17)html"
       u8R"html(.796875">ab</i><br><i rect="102 0 17 17.796875">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: vertical-lr; direction: ltr; height: 200px; width: 300px } .f { float: rig)html"
      u8R"html(ht; shape-outside: polygon(0 0, 100% 40px, 30px 100%); border-radius: 20px 10px )html"
      u8R"html(30px 5px })html",
      {u8R"html(<div class=c rect="0 0 300 200"><div class=f rect="4 102 78 90"></div><i rect="2)html"
       u8R"html( 0 17 17.796875">ab</i><br><i rect="22 0 17 17.796875">ab</i><br><i rect="42 0 1)html"
       u8R"html(7 17.796875">ab</i><br><i rect="62 0 17 17.796875">ab</i><br><i rect="82 0 17 17)html"
       u8R"html(.796875">ab</i><br><i rect="102 0 17 17.796875">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: vertical-lr; direction: rtl; height: 200px; width: 300px } .f { float: lef)html"
      u8R"html(t; shape-outside: inset(10px 20px 15px 5px round 20px 5px 0 30px / 10px 25px 0 1)html"
      u8R"html(5px); border-radius: 20px 10px 30px 5px })html",
      {u8R"html(<div class=c rect="0 0 300 200"><div class=f rect="4 5 78 90"></div><i rect="2 1)html"
       u8R"html(82.20312 17 17.796875">ab</i><br><i rect="22 182.20312 17 17.796875">ab</i><br><)html"
       u8R"html(i rect="42 182.20312 17 17.796875">ab</i><br><i rect="62 182.20312 17 17.796875")html"
       u8R"html(>ab</i><br><i rect="82 182.20312 17 17.796875">ab</i><br><i rect="102 182.20312 )html"
       u8R"html(17 17.796875">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: vertical-lr; direction: rtl; height: 200px; width: 300px } .f { float: lef)html"
      u8R"html(t; shape-outside: polygon(0 0, 100% 40px, 30px 100%); border-radius: 20px 10px 3)html"
      u8R"html(0px 5px })html",
      {u8R"html(<div class=c rect="0 0 300 200"><div class=f rect="4 5 78 90"></div><i rect="2 1)html"
       u8R"html(82.20312 17 17.796875">ab</i><br><i rect="22 182.20312 17 17.796875">ab</i><br><)html"
       u8R"html(i rect="42 182.20312 17 17.796875">ab</i><br><i rect="62 182.20312 17 17.796875")html"
       u8R"html(>ab</i><br><i rect="82 182.20312 17 17.796875">ab</i><br><i rect="102 182.20312 )html"
       u8R"html(17 17.796875">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: vertical-lr; direction: rtl; height: 200px; width: 300px } .f { float: rig)html"
      u8R"html(ht; shape-outside: inset(10px 20px 15px 5px round 20px 5px 0 30px / 10px 25px 0 )html"
      u8R"html(15px); border-radius: 20px 10px 30px 5px })html",
      {u8R"html(<div class=c rect="0 0 300 200"><div class=f rect="4 102 78 90"></div><i rect="2)html"
       u8R"html( 89.515625 17 17.796875">ab</i><br><i rect="22 89.203125 17 17.796875">ab</i><br)html"
       u8R"html(><i rect="42 89.203125 17 17.796875">ab</i><br><i rect="62 89.203125 17 17.79687)html"
       u8R"html(5">ab</i><br><i rect="82 182.20312 17 17.796875">ab</i><br><i rect="102 182.2031)html"
       u8R"html(2 17 17.796875">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: vertical-lr; direction: rtl; height: 200px; width: 300px } .f { float: rig)html"
      u8R"html(ht; shape-outside: polygon(0 0, 100% 40px, 30px 100%); border-radius: 20px 10px )html"
      u8R"html(30px 5px })html",
      {u8R"html(<div class=c rect="0 0 300 200"><div class=f rect="4 102 78 90"></div><i rect="2)html"
       u8R"html( 79.203125 17 17.796875">ab</i><br><i rect="22 87.890625 17 17.796875">ab</i><br)html"
       u8R"html(><i rect="42 96.59375 17 17.796875">ab</i><br><i rect="62 105.28125 17 17.796875)html"
       u8R"html(">ab</i><br><i rect="82 113.984375 17 17.796875">ab</i><br><i rect="102 182.20312)html"
       u8R"html( 17 17.796875">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: sideways-lr; direction: ltr; height: 200px; width: 300px } .f { float: lef)html"
      u8R"html(t; shape-outside: inset(10px 20px 15px 5px round 20px 5px 0 30px / 10px 25px 0 1)html"
      u8R"html(5px); border-radius: 20px 10px 30px 5px })html",
      {u8R"html(<div class=c rect="0 0 300 200"><div class=f rect="4 102 78 90"></div><i rect="1)html"
       u8R"html( 89.53125 17 17.796875">ab</i><br><i rect="21 89.203125 17 17.796875">ab</i><br>)html"
       u8R"html(<i rect="41 89.203125 17 17.796875">ab</i><br><i rect="61 89.203125 17 17.796875)html"
       u8R"html(">ab</i><br><i rect="81 182.20312 17 17.796875">ab</i><br><i rect="101 182.20312)html"
       u8R"html( 17 17.796875">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: sideways-lr; direction: ltr; height: 200px; width: 300px } .f { float: lef)html"
      u8R"html(t; shape-outside: polygon(0 0, 100% 40px, 30px 100%); border-radius: 20px 10px 3)html"
      u8R"html(0px 5px })html",
      {u8R"html(<div class=c rect="0 0 300 200"><div class=f rect="4 102 78 90"></div><i rect="1)html"
       u8R"html( 79.203125 17 17.796875">ab</i><br><i rect="21 87.90625 17 17.796875">ab</i><br>)html"
       u8R"html(<i rect="41 96.609375 17 17.796875">ab</i><br><i rect="61 105.296875 17 17.796875)html"
       u8R"html(">ab</i><br><i rect="81 114 17 17.796875">ab</i><br><i rect="101 182.20312 17 17)html"
       u8R"html(.796875">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: sideways-lr; direction: ltr; height: 200px; width: 300px } .f { float: rig)html"
      u8R"html(ht; shape-outside: inset(10px 20px 15px 5px round 20px 5px 0 30px / 10px 25px 0 )html"
      u8R"html(15px); border-radius: 20px 10px 30px 5px })html",
      {u8R"html(<div class=c rect="0 0 300 200"><div class=f rect="4 5 78 90"></div><i rect="1 1)html"
       u8R"html(82.20312 17 17.796875">ab</i><br><i rect="21 182.20312 17 17.796875">ab</i><br><)html"
       u8R"html(i rect="41 182.20312 17 17.796875">ab</i><br><i rect="61 182.20312 17 17.796875")html"
       u8R"html(>ab</i><br><i rect="81 182.20312 17 17.796875">ab</i><br><i rect="101 182.20312 )html"
       u8R"html(17 17.796875">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: sideways-lr; direction: ltr; height: 200px; width: 300px } .f { float: rig)html"
      u8R"html(ht; shape-outside: polygon(0 0, 100% 40px, 30px 100%); border-radius: 20px 10px )html"
      u8R"html(30px 5px })html",
      {u8R"html(<div class=c rect="0 0 300 200"><div class=f rect="4 5 78 90"></div><i rect="1 1)html"
       u8R"html(82.20312 17 17.796875">ab</i><br><i rect="21 182.20312 17 17.796875">ab</i><br><)html"
       u8R"html(i rect="41 182.20312 17 17.796875">ab</i><br><i rect="61 182.20312 17 17.796875")html"
       u8R"html(>ab</i><br><i rect="81 182.20312 17 17.796875">ab</i><br><i rect="101 182.20312 )html"
       u8R"html(17 17.796875">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: sideways-lr; direction: rtl; height: 200px; width: 300px } .f { float: lef)html"
      u8R"html(t; shape-outside: inset(10px 20px 15px 5px round 20px 5px 0 30px / 10px 25px 0 1)html"
      u8R"html(5px); border-radius: 20px 10px 30px 5px })html",
      {u8R"html(<div class=c rect="0 0 300 200"><div class=f rect="4 102 78 90"></div><i rect="1)html"
       u8R"html( 0 17 17.796875">ab</i><br><i rect="21 0 17 17.796875">ab</i><br><i rect="41 0 1)html"
       u8R"html(7 17.796875">ab</i><br><i rect="61 0 17 17.796875">ab</i><br><i rect="81 0 17 17)html"
       u8R"html(.796875">ab</i><br><i rect="101 0 17 17.796875">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: sideways-lr; direction: rtl; height: 200px; width: 300px } .f { float: lef)html"
      u8R"html(t; shape-outside: polygon(0 0, 100% 40px, 30px 100%); border-radius: 20px 10px 3)html"
      u8R"html(0px 5px })html",
      {u8R"html(<div class=c rect="0 0 300 200"><div class=f rect="4 102 78 90"></div><i rect="1)html"
       u8R"html( 0 17 17.796875">ab</i><br><i rect="21 0 17 17.796875">ab</i><br><i rect="41 0 1)html"
       u8R"html(7 17.796875">ab</i><br><i rect="61 0 17 17.796875">ab</i><br><i rect="81 0 17 17)html"
       u8R"html(.796875">ab</i><br><i rect="101 0 17 17.796875">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: sideways-lr; direction: rtl; height: 200px; width: 300px } .f { float: rig)html"
      u8R"html(ht; shape-outside: inset(10px 20px 15px 5px round 20px 5px 0 30px / 10px 25px 0 )html"
      u8R"html(15px); border-radius: 20px 10px 30px 5px })html",
      {u8R"html(<div class=c rect="0 0 300 200"><div class=f rect="4 5 78 90"></div><i rect="1 8)html"
       u8R"html(6 17 17.796875">ab</i><br><i rect="21 88 17 17.796875">ab</i><br><i rect="41 88 )html"
       u8R"html(17 17.796875">ab</i><br><i rect="61 88 17 17.796875">ab</i><br><i rect="81 0 17 )html"
       u8R"html(17.796875">ab</i><br><i rect="101 0 17 17.796875">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: sideways-lr; direction: rtl; height: 200px; width: 300px } .f { float: rig)html"
      u8R"html(ht; shape-outside: polygon(0 0, 100% 40px, 30px 100%); border-radius: 20px 10px )html"
      u8R"html(30px 5px })html",
      {u8R"html(<div class=c rect="0 0 300 200"><div class=f rect="4 5 78 90"></div><i rect="1 6)html"
       u8R"html(8.671875 17 17.796875">ab</i><br><i rect="21 103 17 17.796875">ab</i><br><i rect)html"
       u8R"html(="41 92.84375 17 17.796875">ab</i><br><i rect="61 72.53125 17 17.796875">ab</i><)html"
       u8R"html(br><i rect="81 52.203125 17 17.796875">ab</i><br><i rect="101 0 17 17.796875">ab)html"
       u8R"html(</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: sideways-rl; direction: ltr; height: 200px; width: 300px } .f { float: lef)html"
      u8R"html(t; shape-outside: inset(10px 20px 15px 5px round 20px 5px 0 30px / 10px 25px 0 1)html"
      u8R"html(5px); border-radius: 20px 10px 30px 5px })html",
      {u8R"html(<div class=c rect="0 0 300 200"><div class=f rect="212 5 78 90"></div><i rect="2)html"
       u8R"html(82 0 17 17.796875">ab</i><br><i rect="262 88 17 17.796875">ab</i><br><i rect="24)html"
       u8R"html(2 88 17 17.796875">ab</i><br><i rect="222 87.921875 17 17.796875">ab</i><br><i r)html"
       u8R"html(ect="202 82.625 17 17.796875">ab</i><br><i rect="182 0 17 17.796875">ab</i></div)html"
       u8R"html(>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: sideways-rl; direction: ltr; height: 200px; width: 300px } .f { float: lef)html"
      u8R"html(t; shape-outside: polygon(0 0, 100% 40px, 30px 100%); border-radius: 20px 10px 3)html"
      u8R"html(0px 5px })html",
      {u8R"html(<div class=c rect="0 0 300 200"><div class=f rect="212 5 78 90"></div><i rect="2)html"
       u8R"html(82 60.3125 17 17.796875">ab</i><br><i rect="262 80.640625 17 17.796875">ab</i><b)html"
       u8R"html(r><i rect="242 100.953125 17 17.796875">ab</i><br><i rect="222 103 17 17.796875">)html"
       u8R"html(ab</i><br><i rect="202 41.1875 17 17.796875">ab</i><br><i rect="182 0 17 17.7968)html"
       u8R"html(75">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: sideways-rl; direction: ltr; height: 200px; width: 300px } .f { float: rig)html"
      u8R"html(ht; shape-outside: inset(10px 20px 15px 5px round 20px 5px 0 30px / 10px 25px 0 )html"
      u8R"html(15px); border-radius: 20px 10px 30px 5px })html",
      {u8R"html(<div class=c rect="0 0 300 200"><div class=f rect="212 102 78 90"></div><i rect=)html"
       u8R"html("282 0 17 17.796875">ab</i><br><i rect="262 0 17 17.796875">ab</i><br><i rect="2)html"
       u8R"html(42 0 17 17.796875">ab</i><br><i rect="222 0 17 17.796875">ab</i><br><i rect="202)html"
       u8R"html( 0 17 17.796875">ab</i><br><i rect="182 0 17 17.796875">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: sideways-rl; direction: ltr; height: 200px; width: 300px } .f { float: rig)html"
      u8R"html(ht; shape-outside: polygon(0 0, 100% 40px, 30px 100%); border-radius: 20px 10px )html"
      u8R"html(30px 5px })html",
      {u8R"html(<div class=c rect="0 0 300 200"><div class=f rect="212 102 78 90"></div><i rect=)html"
       u8R"html("282 0 17 17.796875">ab</i><br><i rect="262 0 17 17.796875">ab</i><br><i rect="2)html"
       u8R"html(42 0 17 17.796875">ab</i><br><i rect="222 0 17 17.796875">ab</i><br><i rect="202)html"
       u8R"html( 0 17 17.796875">ab</i><br><i rect="182 0 17 17.796875">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: sideways-rl; direction: rtl; height: 200px; width: 300px } .f { float: lef)html"
      u8R"html(t; shape-outside: inset(10px 20px 15px 5px round 20px 5px 0 30px / 10px 25px 0 1)html"
      u8R"html(5px); border-radius: 20px 10px 30px 5px })html",
      {u8R"html(<div class=c rect="0 0 300 200"><div class=f rect="212 5 78 90"></div><i rect="2)html"
       u8R"html(82 182.20312 17 17.796875">ab</i><br><i rect="262 182.20312 17 17.796875">ab</i>)html"
       u8R"html(<br><i rect="242 182.20312 17 17.796875">ab</i><br><i rect="222 182.20312 17 17.)html"
       u8R"html(796875">ab</i><br><i rect="202 182.20312 17 17.796875">ab</i><br><i rect="182 18)html"
       u8R"html(2.20312 17 17.796875">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: sideways-rl; direction: rtl; height: 200px; width: 300px } .f { float: lef)html"
      u8R"html(t; shape-outside: polygon(0 0, 100% 40px, 30px 100%); border-radius: 20px 10px 3)html"
      u8R"html(0px 5px })html",
      {u8R"html(<div class=c rect="0 0 300 200"><div class=f rect="212 5 78 90"></div><i rect="2)html"
       u8R"html(82 182.20312 17 17.796875">ab</i><br><i rect="262 182.20312 17 17.796875">ab</i>)html"
       u8R"html(<br><i rect="242 182.20312 17 17.796875">ab</i><br><i rect="222 182.20312 17 17.)html"
       u8R"html(796875">ab</i><br><i rect="202 182.20312 17 17.796875">ab</i><br><i rect="182 18)html"
       u8R"html(2.20312 17 17.796875">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: sideways-rl; direction: rtl; height: 200px; width: 300px } .f { float: rig)html"
      u8R"html(ht; shape-outside: inset(10px 20px 15px 5px round 20px 5px 0 30px / 10px 25px 0 )html"
      u8R"html(15px); border-radius: 20px 10px 30px 5px })html",
      {u8R"html(<div class=c rect="0 0 300 200"><div class=f rect="212 102 78 90"></div><i rect=)html"
       u8R"html("282 182.20312 17 17.796875">ab</i><br><i rect="262 89.203125 17 17.796875">ab</)html"
       u8R"html(i><br><i rect="242 89.203125 17 17.796875">ab</i><br><i rect="222 89.203125 17 1)html"
       u8R"html(7.796875">ab</i><br><i rect="202 91.59375 17 17.796875">ab</i><br><i rect="182 1)html"
       u8R"html(82.20312 17 17.796875">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: sideways-rl; direction: rtl; height: 200px; width: 300px } .f { float: rig)html"
      u8R"html(ht; shape-outside: polygon(0 0, 100% 40px, 30px 100%); border-radius: 20px 10px )html"
      u8R"html(30px 5px })html",
      {u8R"html(<div class=c rect="0 0 300 200"><div class=f rect="212 102 78 90"></div><i rect=)html"
       u8R"html("282 110.5 17 17.796875">ab</i><br><i rect="262 101.796875 17 17.796875">ab</i><b)html"
       u8R"html(r><i rect="242 93.109375 17 17.796875">ab</i><br><i rect="222 84.40625 17 17.796)html"
       u8R"html(875">ab</i><br><i rect="202 79.203125 17 17.796875">ab</i><br><i rect="182 182.2)html"
       u8R"html(0312 17 17.796875">ab</i></div>)html"});
    // Margins round shapes, floats on lines, and boxes that establish formatting contexts, which keep clear
    // of the whole float.
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .f { float: l)html"
      u8R"html(eft; shape-outside: polygon(0 0, 30px 0, 30px 100%, 0 100%); shape-margin: 8px })html",
      {u8R"html(<div class=c rect="0 0 200 120"><div class=f rect="4 5 78 90"></div><div class=f)html"
       u8R"html( rect="96 5 78 40" style='height:30px'></div><i rect="130 1 17.796875 17">ab</i>)html"
       u8R"html(<br><i rect="130 21 17.796875 17">ab</i><br><i rect="130 41 17.796875 17">ab</i>)html"
       u8R"html(<br><i rect="38 61 17.796875 17">ab</i><br><i rect="38 81 17.796875 17">ab</i><b)html"
       u8R"html(r><i rect="38 101 17.796875 17">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .f { float: l)html"
      u8R"html(eft; shape-outside: inset(0 40px 0 0) })html",
      {u8R"html(<div class=c rect="0 0 200 40"><div class=f rect="4 5 78 90"></div><div rect="92)html"
       u8R"html( 0 108 40" style='overflow:hidden'>ab<br>ab</div></div>)html",
       u8R"html(<div class=c rect="0 0 200 143"><div class=f rect="4 5 78 90"></div><div rect="0)html"
       u8R"html( 103 150 40" style='overflow:hidden;width:150px'>ab<br>ab</div></div>)html",
       u8R"html(<div class=c rect="0 0 200 26"><div class=f rect="4 5 78 90"></div><table rect=")html"
       u8R"html(92 0 23.796875 26"><tr><td>ab</table></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .f { float: l)html"
      u8R"html(eft; zoom: 2; shape-outside: inset(5px 20px 5px 0); shape-margin: 2px })html",
      {u8R"html(<div class=c rect="0 0 200 120"><div class=f rect="8 10 156 180"></div><i rect=")html"
       u8R"html(148 1 17.796875 17">ab</i><br><i rect="148 21 17.796875 17">ab</i><br><i rect="1)html"
       u8R"html(48 41 17.796875 17">ab</i><br><i rect="148 61 17.796875 17">ab</i><br><i rect="1)html"
       u8R"html(48 81 17.796875 17">ab</i><br><i rect="148 101 17.796875 17">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } .f { floa)html"
      u8R"html(t: left; width: 60px; height: 80px } .f { shape-outside: circle(); })html",
      {u8R"html(<div class=c rect="0 0 200 20"><p><span class=f rect="0 0 60 80"></span><i rect=)html"
       u8R"html("52.359375 1 8 17">x</i> <i rect="64.796875 1 8 17">y</i></p></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } .f { floa)html"
      u8R"html(t: left; width: 60px; height: 80px } .f { shape-outside: circle(); shape-margin:)html"
      u8R"html( 10px; })html",
      {u8R"html(<div class=c rect="0 0 200 20"><p><span class=f rect="0 0 60 80"></span><i rect=)html"
       u8R"html("60 1 8 17">x</i> <i rect="72.4375 1 8 17">y</i></p></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } .f { floa)html"
      u8R"html(t: left; width: 60px; height: 80px } .f { shape-outside: inset(0 20px 0 0); })html",
      {u8R"html(<div class=c rect="0 0 200 20"><p><span class=f rect="0 0 60 80"></span><i rect=)html"
       u8R"html("40 1 8 17">x</i> <i rect="52.4375 1 8 17">y</i></p></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } .f { floa)html"
      u8R"html(t: left; width: 60px; height: 80px } .f { shape-outside: inset(30px 20px 0 0); })html",
      {u8R"html(<div class=c rect="0 0 200 20"><p><i rect="0 1 8 17">x</i><span class=f rect="0 )html"
       u8R"html(0 60 80"></span> <i rect="12.4375 1 8 17">y</i></p></div>)html",
       u8R"html(<div class=c rect="0 0 200 20"><p><span class=f rect="0 0 60 80"></span><i rect=)html"
       u8R"html("0 1 8 17">x</i> <i rect="12.4375 1 8 17">y</i></p></div>)html"});
    // The corners of margin, padding and content boxes follow from the margins and edges, unlike in Chrome.
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: horizontal-tb; direction: ltr;  } .f { float: left; shape-outside: margin-)html"
      u8R"html(box; border-radius: 20px 10px 30px 5px })html",
      {u8R"html(<div class=c rect="0 0 200 120"><div class=f rect="4 5 78 90"></div><i rect="92 )html"
       u8R"html(1 17.796875 17">ab</i><br><i rect="92 21 17.796875 17">ab</i><br><i rect="92 41 )html"
       u8R"html(17.796875 17">ab</i><br><i rect="92 61 17.796875 17">ab</i><br><i rect="88.75 81)html"
       u8R"html( 17.796875 17">ab</i><br><i rect="67.5625 101 17.796875 17">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: horizontal-tb; direction: ltr;  } .f { float: left; shape-outside: padding)html"
      u8R"html(-box; border-radius: 20px 10px 30px 5px })html",
      {u8R"html(<div class=c rect="0 0 200 120"><div class=f rect="4 5 78 90"></div><i rect="78 )html"
       u8R"html(1 17.796875 17">ab</i><br><i rect="78 21 17.796875 17">ab</i><br><i rect="78 41 )html"
       u8R"html(17.796875 17">ab</i><br><i rect="78 61 17.796875 17">ab</i><br><i rect="73.60937)html"
       u8R"html(5 81 17.796875 17">ab</i><br><i rect="0 101 17.796875 17">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .c { writing-)html"
      u8R"html(mode: horizontal-tb; direction: ltr;  } .f { float: left; shape-outside: content)html"
      u8R"html(-box; border-radius: 20px 10px 30px 5px })html",
      {u8R"html(<div class=c rect="0 0 200 120"><div class=f rect="4 5 78 90"></div><i rect="72 )html"
       u8R"html(1 17.796875 17">ab</i><br><i rect="72 21 17.796875 17">ab</i><br><i rect="72 41 )html"
       u8R"html(17.796875 17">ab</i><br><i rect="72 61 17.796875 17">ab</i><br><i rect="68 81 17)html"
       u8R"html(.796875 17">ab</i><br><i rect="0 101 17.796875 17">ab</i></div>)html"});
    // Chrome leaves text before a float on its line where it was, over the float's shape.
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i { font-)html"
      u8R"html(style: normal } .f { width: 60px; height: 80px; margin: 5px 10px 8px 4px; paddin)html"
      u8R"html(g: 3px 6px 2px 7px; border: solid; border-width: 2px 4px 3px 1px } .f { float: l)html"
      u8R"html(eft; shape-outside: circle(); shape-margin: 10% })html",
      {u8R"html(<div class=c rect="0 0 200 140"><p><i rect="92 1 8 17">x</i><span class=f rect=")html"
       u8R"html(4 5 78 90"></span> y</p><i rect="92 21 17.796875 17">ab</i><br><i rect="92 41 17)html"
       u8R"html(.796875 17">ab</i><br><i rect="92 61 17.796875 17">ab</i><br><i rect="92 81 17.7)html"
       u8R"html(96875 17">ab</i><br><i rect="90.75 101 17.796875 17">ab</i><br><i rect="0 121 17)html"
       u8R"html(.796875 17">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } .f { floa)html"
      u8R"html(t: left; width: 60px; height: 80px } .f { shape-outside: circle(); })html",
      {u8R"html(<div class=c rect="0 0 200 20"><p><i rect="52.359375 1 8 17">x</i><span class=f )html"
       u8R"html(rect="0 0 60 80"></span> <i rect="64.796875 1 8 17">y</i></p></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } .f { floa)html"
      u8R"html(t: left; width: 60px; height: 80px } .f { shape-outside: circle(); shape-margin:)html"
      u8R"html( 10px; })html",
      {u8R"html(<div class=c rect="0 0 200 20"><p><i rect="60 1 8 17">x</i><span class=f rect="0)html"
       u8R"html( 0 60 80"></span> <i rect="72.4375 1 8 17">y</i></p></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } .f { floa)html"
      u8R"html(t: left; width: 60px; height: 80px } .f { shape-outside: inset(0 20px 0 0); })html",
      {u8R"html(<div class=c rect="0 0 200 20"><p><i rect="40 1 8 17">x</i><span class=f rect="0)html"
       u8R"html( 0 60 80"></span> <i rect="52.4375 1 8 17">y</i></p></div>)html"});
  }

  TEST_CASE("BlockLayout: a float's shape goes on across columns",
            "[Layout][BlockLayout][css-shapes-1:shape-outside-property][css-break-3:break-decoration]")
  {
    CheckBlockLayoutRects(
      u8R"html(.c { width: 220px; height: 100px; columns: 2; column-gap: 20px; column-fill: aut)html"
      u8R"html(o; orphans: 1; widows: 1; font: 16px/20px 'Liberation Sans' } p { margin: 0 } .f)html"
      u8R"html( { float: left; width: 60px; height: 160px } .f {  })html",
      {u8R"html(<div class=c rect="0 0 220 100"><div class=f></div><i rect="60 1 17.796875 17">a)html"
       u8R"html(b</i><br><i rect="60 21 17.796875 17">ab</i><br><i rect="60 41 17.796875 17">ab<)html"
       u8R"html(/i><br><i rect="60 61 17.796875 17">ab</i><br><i rect="60 81 17.796875 17">ab</i)html"
       u8R"html(><br><i rect="180 1 17.796875 17">ab</i><br><i rect="180 21 17.796875 17">ab</i>)html"
       u8R"html(<br><i rect="180 41 17.796875 17">ab</i><br><i rect="120 61 17.796875 17">ab</i>)html"
       u8R"html(</div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 220px; height: 100px; columns: 2; column-gap: 20px; column-fill: aut)html"
      u8R"html(o; orphans: 1; widows: 1; font: 16px/20px 'Liberation Sans' } p { margin: 0 } .f)html"
      u8R"html( { float: left; width: 60px; height: 160px } .f { shape-outside: inset(0 20px 0 )html"
      u8R"html(0); })html",
      {u8R"html(<div class=c rect="0 0 220 100"><div class=f></div><i rect="40 1 17.796875 17">a)html"
       u8R"html(b</i><br><i rect="40 21 17.796875 17">ab</i><br><i rect="40 41 17.796875 17">ab<)html"
       u8R"html(/i><br><i rect="40 61 17.796875 17">ab</i><br><i rect="40 81 17.796875 17">ab</i)html"
       u8R"html(><br><i rect="160 1 17.796875 17">ab</i><br><i rect="160 21 17.796875 17">ab</i>)html"
       u8R"html(<br><i rect="160 41 17.796875 17">ab</i><br><i rect="120 61 17.796875 17">ab</i>)html"
       u8R"html(</div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 220px; height: 100px; columns: 2; column-gap: 20px; column-fill: aut)html"
      u8R"html(o; orphans: 1; widows: 1; font: 16px/20px 'Liberation Sans' } p { margin: 0 } .f)html"
      u8R"html( { float: left; width: 60px; height: 160px } .f { float: right; shape-outside: i)html"
      u8R"html(nset(0 0 0 20px); })html",
      {u8R"html(<div class=c rect="0 0 220 100"><div class=f></div><i rect="0 1 17.796875 17">ab)html"
       u8R"html(</i><br><i rect="0 21 17.796875 17">ab</i><br><i rect="0 41 17.796875 17">ab</i>)html"
       u8R"html(<br><i rect="0 61 17.796875 17">ab</i><br><i rect="0 81 17.796875 17">ab</i><br>)html"
       u8R"html(<i rect="120 1 17.796875 17">ab</i><br><i rect="120 21 17.796875 17">ab</i><br><)html"
       u8R"html(i rect="120 41 17.796875 17">ab</i><br><i rect="120 61 17.796875 17">ab</i></div)html"
       u8R"html(>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 220px; height: 100px; columns: 2; column-gap: 20px; column-fill: aut)html"
      u8R"html(o; orphans: 1; widows: 1; font: 16px/20px 'Liberation Sans' } p { margin: 0 } .f)html"
      u8R"html( { float: left; width: 60px; height: 160px } .f { shape-outside: inset(0 20px 0 )html"
      u8R"html(0); margin: 10px; })html",
      {u8R"html(<div class=c rect="0 0 220 100"><div class=f></div><i rect="60 1 17.796875 17">a)html"
       u8R"html(b</i><br><i rect="60 21 17.796875 17">ab</i><br><i rect="60 41 17.796875 17">ab<)html"
       u8R"html(/i><br><i rect="60 61 17.796875 17">ab</i><br><i rect="60 81 17.796875 17">ab</i)html"
       u8R"html(><br><i rect="180 1 17.796875 17">ab</i><br><i rect="180 21 17.796875 17">ab</i>)html"
       u8R"html(<br><i rect="180 41 17.796875 17">ab</i><br><i rect="180 61 17.796875 17">ab</i>)html"
       u8R"html(</div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 220px; height: 100px; columns: 2; column-gap: 20px; column-fill: aut)html"
      u8R"html(o; orphans: 1; widows: 1; font: 16px/20px 'Liberation Sans' } p { margin: 0 } .f)html"
      u8R"html( { float: left; width: 60px; height: 160px } .f { shape-outside: inset(0 20px 0 )html"
      u8R"html(0); box-decoration-break: clone; border: 5px solid; })html",
      {u8R"html(<div class=c rect="0 0 220 100"><div class=f></div><i rect="50 1 17.796875 17">a)html"
       u8R"html(b</i><br><i rect="50 21 17.796875 17">ab</i><br><i rect="50 41 17.796875 17">ab<)html"
       u8R"html(/i><br><i rect="50 61 17.796875 17">ab</i><br><i rect="50 81 17.796875 17">ab</i)html"
       u8R"html(><br><i rect="170 1 17.796875 17">ab</i><br><i rect="170 21 17.796875 17">ab</i>)html"
       u8R"html(<br><i rect="170 41 17.796875 17">ab</i><br><i rect="170 61 17.796875 17">ab</i>)html"
       u8R"html(</div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 220px; height: 100px; columns: 2; column-gap: 20px; column-fill: aut)html"
      u8R"html(o; orphans: 1; widows: 1; font: 16px/20px 'Liberation Sans' } p { margin: 0 } .f)html"
      u8R"html( { float: left; width: 60px; height: 160px } .f { shape-outside: inset(0 20px 0 )html"
      u8R"html(0) })html",
      {u8R"html(<div class=c rect="0 0 220 100"><p>ab<br>ab</p><div class=f></div><i rect="40 41)html"
       u8R"html( 17.796875 17">ab</i><br><i rect="40 61 17.796875 17">ab</i><br><i rect="40 81 1)html"
       u8R"html(7.796875 17">ab</i><br><i rect="160 1 17.796875 17">ab</i><br><i rect="160 21 17)html"
       u8R"html(.796875 17">ab</i><br><i rect="160 41 17.796875 17">ab</i><br><i rect="160 61 17)html"
       u8R"html(.796875 17">ab</i><br><i rect="160 81 17.796875 17">ab</i><br><i rect="240 1 17.)html"
       u8R"html(796875 17">ab</i></div>)html"});
    // It's the unbroken float's, sliced; Chrome makes one for each piece.
    CheckBlockLayoutRects(
      u8R"html(.c { width: 220px; height: 100px; columns: 2; column-gap: 20px; column-fill: aut)html"
      u8R"html(o; orphans: 1; widows: 1; font: 16px/20px 'Liberation Sans' } p { margin: 0 } .f)html"
      u8R"html( { float: left; width: 60px; height: 160px } .f { shape-outside: inset(0 20px 30)html"
      u8R"html(px 0); })html",
      {u8R"html(<div class=c rect="0 0 220 100"><div class=f></div><i rect="40 1 17.796875 17">a)html"
       u8R"html(b</i><br><i rect="40 21 17.796875 17">ab</i><br><i rect="40 41 17.796875 17">ab<)html"
       u8R"html(/i><br><i rect="40 61 17.796875 17">ab</i><br><i rect="40 81 17.796875 17">ab</i)html"
       u8R"html(><br><i rect="160 1 17.796875 17">ab</i><br><i rect="160 21 17.796875 17">ab</i>)html"
       u8R"html(<br><i rect="120 41 17.796875 17">ab</i><br><i rect="120 61 17.796875 17">ab</i>)html"
       u8R"html(</div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 220px; height: 100px; columns: 2; column-gap: 20px; column-fill: aut)html"
      u8R"html(o; orphans: 1; widows: 1; font: 16px/20px 'Liberation Sans' } p { margin: 0 } .f)html"
      u8R"html( { float: left; width: 60px; height: 160px } .f { shape-outside: polygon(0 0, 60)html"
      u8R"html(px 0, 0 160px); })html",
      {u8R"html(<div class=c rect="0 0 220 100"><div class=f></div><i rect="60 1 17.796875 17">a)html"
       u8R"html(b</i><br><i rect="52.5 21 17.796875 17">ab</i><br><i rect="45 41 17.796875 17">a)html"
       u8R"html(b</i><br><i rect="37.5 61 17.796875 17">ab</i><br><i rect="30 81 17.796875 17">a)html"
       u8R"html(b</i><br><i rect="142.5 1 17.796875 17">ab</i><br><i rect="135 21 17.796875 17">)html"
       u8R"html(ab</i><br><i rect="127.5 41 17.796875 17">ab</i><br><i rect="120 61 17.796875 17)html"
       u8R"html(">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 220px; height: 100px; columns: 2; column-gap: 20px; column-fill: aut)html"
      u8R"html(o; orphans: 1; widows: 1; font: 16px/20px 'Liberation Sans' } p { margin: 0 } .f)html"
      u8R"html( { float: left; width: 60px; height: 160px } .f { shape-outside: circle(); })html",
      {u8R"html(<div class=c rect="0 0 220 100"><div class=f></div><i rect="0 1 17.796875 17">ab)html"
       u8R"html(</i><br><i rect="0 21 17.796875 17">ab</i><br><i rect="52.359375 41 17.796875 17)html"
       u8R"html(">ab</i><br><i rect="60 61 17.796875 17">ab</i><br><i rect="60 81 17.796875 17">)html"
       u8R"html(ab</i><br><i rect="172.35938 1 17.796875 17">ab</i><br><i rect="120 21 17.796875)html"
       u8R"html( 17">ab</i><br><i rect="120 41 17.796875 17">ab</i><br><i rect="120 61 17.796875)html"
       u8R"html( 17">ab</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 220px; height: 100px; columns: 2; column-gap: 20px; column-fill: aut)html"
      u8R"html(o; orphans: 1; widows: 1; font: 16px/20px 'Liberation Sans' } p { margin: 0 } .f)html"
      u8R"html( { float: left; width: 60px; height: 160px } .f { shape-outside: inset(120px 20p)html"
      u8R"html(x 0 0); })html",
      {u8R"html(<div class=c rect="0 0 220 100"><div class=f></div><i rect="0 1 17.796875 17">ab)html"
       u8R"html(</i><br><i rect="0 21 17.796875 17">ab</i><br><i rect="0 41 17.796875 17">ab</i>)html"
       u8R"html(<br><i rect="0 61 17.796875 17">ab</i><br><i rect="0 81 17.796875 17">ab</i><br>)html"
       u8R"html(<i rect="120 1 17.796875 17">ab</i><br><i rect="160 21 17.796875 17">ab</i><br><)html"
       u8R"html(i rect="160 41 17.796875 17">ab</i><br><i rect="120 61 17.796875 17">ab</i></div)html"
       u8R"html(>)html"});
  }

  TEST_CASE("BlockLayout: more boxes around floats and their shapes",
            "[Layout][BlockLayout][css-shapes-1:shape-outside-property]")
  {
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { columns: 3; column-gap: 0; column-fil)html"
      u8R"html(l: auto; width: 300px; height: 60px } .f { float: left; width: 40px; height: 90p)html"
      u8R"html(x } .g { float: left; clear: both; width: 40px; height: 90px } .s { height: 10px)html"
      u8R"html( } .b { display: flow-root; width: 90px; height: 80px; margin-left: 0px })html",
      {u8R"html(<div class=c rect="0 0 300 60"><div class=f></div><div class=g></div><div class=)html"
       u8R"html(s rect="0 0 100 10"></div><div class=b></div><div rect="400 20 100 5" style='hei)html"
       u8R"html(ght: 5px'></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { columns: 3; column-gap: 0; column-fil)html"
      u8R"html(l: auto; width: 300px; height: 60px } .f { float: left; width: 40px; height: 90p)html"
      u8R"html(x } .g { float: right; clear: both; width: 40px; height: 90px } .s { height: 30p)html"
      u8R"html(x } .b { display: flow-root; width: auto; height: 40px; margin-left: 15px })html",
      {u8R"html(<div class=c rect="0 0 300 60"><div class=f></div><div class=g></div><div class=)html"
       u8R"html(s rect="0 0 100 30"></div><div class=b></div><div rect="100 10 100 5" style='hei)html"
       u8R"html(ght: 5px'></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { width: 160px; height: 160px; line-hei)html"
      u8R"html(ght: 12px; writing-mode: horizontal-tb } .f { float: left; width: 50px; height: )html"
      u8R"html(50px; border: 5px solid; border-radius: 20px 5px; margin: 4px 0; shape-outside: )html"
      u8R"html(inset(5px round 40px); shape-margin: 2px })html",
      {u8R"html(<div class=c rect="0 0 160 160"><div class=f rect="0 4 60 60"></div><i rect="50.)html"
       u8R"html(109375 1 10 10">a</i> <i rect="70.109375 1 20 10">bb</i><br><i rect="56.3125 13 )html"
       u8R"html(10 10">c</i><br><i rect="57 25 10 10">d</i><br><i rect="57 37 10 10">e</i><br><i)html"
       u8R"html( rect="55.078125 49 10 10">f</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { display: flex; flex-direction: column)html"
      u8R"html(; align-items: last baseline; width: 120px; height: 90px } td { padding: 0 } svg)html"
      u8R"html( { display: block })html",
      {u8R"html(<div class=c rect="0 0 120 90"><div rect="100 0 20 10" style='aspect-ratio: 2; w)html"
       u8R"html(riting-mode: vertical-lr'>a</div><div rect="105 10 10 10">c</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { columns: 4; column-gap: 0; column-fil)html"
      u8R"html(l: auto; width: 400px; height: 60px } .f { float: right; width: 20px; height: 11)html"
      u8R"html(0px } .g { float: left; clear: right; width: 80px; height: 70px; margin-top: 20p)html"
      u8R"html(x } .b { display: flow-root; width: 30px; height: 150px })html",
      {u8R"html(<div class=c rect="0 0 400 60"><div class=f></div><div class=g></div><div style=)html"
       u8R"html('height: 10px'></div><div class=b></div><div rect="400 10 100 5" style='height: )html"
       u8R"html(5px'></div></div>)html"});
  }
}
