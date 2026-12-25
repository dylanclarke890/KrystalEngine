#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/BoxLayout/BlockLayoutTestUtils.hpp"
#include "Krystal.Web/BoxLayout/LayoutBoxTree.hpp"

namespace krys::web::layout::tests
{
  TEST_CASE("BlockLayout: a block-level ruby container keeps its content in order",
            "[Layout][BlockLayout][css-ruby-1]")
  {
    // A ruby inside it is a child of its own, and each run of content around one is in an anonymous ruby
    // container, in order. (The render tree puts what comes after it in the first one; KNOWN-ISSUES.md.)
    ResolverFixture fixture {
      u8R"html(<!DOCTYPE html><style>body { margin: 0; font: 16px/20px "Liberation Sans" }</style>)html"
      u8R"html(<ruby style="float: left">aaa<rt>x</rt><ruby>bbb<rt>y</rt></ruby>ccc<rt>z</rt></ruby>)html"};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);
    CHECK(DumpFragmentTree(LayoutBoxTree(tree, BlockLayoutViewportSize), tree)
          == u8"(initial containing block) at (0,0) size 800x600\n"
             u8"  html at (0,0) size 800x28\n"
             u8"    body at (0,0) size 800x0\n"
             u8"      ruby at (0,0) size 77.390625x28\n"
             u8"        line at (0,0) size 77.390625x28\n"
             u8"          (anonymous) at (0,9) size 26.6875x17\n"
             u8"          (anonymous) at (0,9) size 26.6875x17\n"
             u8"          rt at (0,0) size 26.6875x9\n"
             u8"          \"aaa\" at (0,9) size 26.6875x17\n"
             u8"          ruby at (26.6875,9) size 26.6875x17\n"
             u8"          (anonymous) at (26.6875,9) size 26.6875x17\n"
             u8"          rt at (26.6875,0) size 26.6875x9\n"
             u8"          \"bbb\" at (26.6875,9) size 26.6875x17\n"
             u8"          (anonymous) at (53.390625,9) size 24x17\n"
             u8"          (anonymous) at (53.390625,9) size 24x17\n"
             u8"          rt at (53.390625,0) size 24x9\n"
             u8"          \"ccc\" at (53.390625,9) size 24x17\n"
             u8"        rt at (0,0) size 26.6875x9\n"
             u8"          line at (0,0) size 26.6875x9\n"
             u8"            \"x\" at (11.34375,0) size 4x9\n"
             u8"        rt at (26.6875,0) size 26.6875x9\n"
             u8"          line at (0,0) size 26.6875x9\n"
             u8"            \"y\" at (11.34375,0) size 4x9\n"
             u8"        rt at (53.390625,0) size 24x9\n"
             u8"          line at (0,0) size 24x9\n"
             u8"            \"z\" at (10,0) size 4x9\n");
  }

  TEST_CASE("BlockLayout: ruby matches the render tree", "[Layout][BlockLayout][css-ruby-1]")
  {
    constexpr auto style =
      u8R"html(<!DOCTYPE html><style>body { font: 16px/20px "Liberation Sans" }</style>)html";
    SECTION("simple")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=d><ruby id=r>漢<rt id=t>kan</rt>字<rt id=u>ji</rt></ruby> after</div>)html");
    }
    SECTION("rb")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=d>before <ruby id=r><rb id=b>base</rb><rt id=t>annotation text</rt></ruby> after</div>)html");
    }
    SECTION("no base")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style) + u8R"html(<div id=d>x<ruby id=r><rt id=t>top</rt></ruby>y</div>)html");
    }
    SECTION("wide annotation")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=d style="width: 120px">Some text <ruby id=r>a<rt id=t>a very long annotation</rt></ruby> and more text to wrap over lines</div>)html");
    }
    SECTION("block ruby")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=d><ruby id=r style="float: left; background: #eef">base<rt id=t>ann</rt></ruby>after</div>)html");
    }
    SECTION("align")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=d><ruby id=r style="ruby-align: start">ab<rt>a long one</rt></ruby> <ruby style="ruby-align: center">ab<rt>a long one</rt></ruby> <ruby style="ruby-align: space-between">wide base text<rt>a b</rt></ruby> <ruby style="ruby-align: space-around">wide base text<rt>a b</rt></ruby></div>)html");
    }
    SECTION("overhang")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=d>漢字<ruby id=r>字<rt>longer annotation</rt></ruby>漢字 <ruby style="ruby-overhang: none">字<rt>longer annotation</rt></ruby>字</div>)html");
    }
    SECTION("inter-character")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=d><ruby id=r style="ruby-position: inter-character">漢<rt>かん</rt>字<rt>じ</rt></ruby> text</div>)html");
    }
    SECTION("vertical")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=d style="writing-mode: vertical-rl; height: 200px"><ruby id=r>漢<rt>かん</rt>字<rt>じ</rt></ruby>テキスト<ruby style="ruby-position: under">下<rt>した</rt></ruby></div>)html");
    }
    SECTION("vertical-lr spans")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=d style="writing-mode: vertical-lr; height: 200px"><span id=p>前</span><ruby id=r>漢<rt>かん</rt></ruby><span id=q>後</span></div>)html");
    }
    SECTION("vertical-lr under")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=d style="writing-mode: vertical-lr; height: 200px"><span id=p>前</span><ruby id=r style="ruby-position: under">漢<rt>かん</rt></ruby><span id=q>後</span></div>)html");
    }
    SECTION("shrink to fit")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=d style="float: left">a <ruby id=r>b<rt id=t>a long annotation</rt></ruby> c</div><div id=e style="display: inline-block; border: 1px solid">x<ruby>wide base<rt>y</rt></ruby></div><div id=f style="width: min-content">a <ruby>b<rt>annotation words</rt></ruby> c</div><div id=g style="width: max-content">a <ruby>b<rt>annotation words</rt></ruby> c</div>)html");
    }
    SECTION("bidi isolation")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=d>abc עב<ruby id=r>רית<rt>x</rt></ruby> def</div><div id=e dir=rtl>abc <ruby id=s>de<rt>y</rt></ruby>f ghi</div><div id=f>a <ruby id=u>עב<rt>x</rt>רית<rt>y</rt>12<rt>z</rt></ruby> b</div>)html");
    }
    SECTION("vertical latin annotations")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=d style="writing-mode: vertical-rl; height: 160px; line-height: 22px">Text <ruby id=r>base<rt id=t>over</rt></ruby> and <ruby id=s style="ruby-position: under">more<rt id=u>under</rt></ruby></div>)html");
    }
    SECTION("vertical-lr plain")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=d style="writing-mode: vertical-lr; height: 200px"><span id=p>前</span>漢<span id=q>後</span></div>)html");
    }
    SECTION("vertical-lr")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=d style="writing-mode: vertical-lr; height: 200px"><ruby id=r>漢<rt>かん</rt>字<rt>じ</rt></ruby>テキスト</div>)html");
    }
    SECTION("nested")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=d><ruby id=r><ruby id=s>漢<rt>kan</rt></ruby><rt>outer</rt></ruby> x</div>)html");
    }
    SECTION("wrapping")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=d style="width: 60px">a <ruby id=r>one<rt>1</rt>two<rt>2</rt>three<rt>3</rt>four<rt>4</rt></ruby> b <ruby>longbasetext<rt>x</rt></ruby> c</div>)html");
    }
    SECTION("styled annotation")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=d><ruby id=r>base<rt id=t style="padding: 2px 4px; border: 1px solid; background: yellow; margin: 0 3px">ann</rt></ruby> after</div>)html");
    }
    SECTION("styled base")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=d><ruby id=r style="padding: 0 5px; border: 2px solid; background: #ccc"><rb id=b style="padding: 0 3px; background: pink">base</rb><rt>ann</rt></ruby> after</div>)html");
    }
    SECTION("multiple bases")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=d><ruby id=r><rb>漢</rb><rb>字</rb><rt>かん</rt><rt>じ</rt></ruby> x</div>)html");
    }
    SECTION("white space")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=d><ruby id=r> 漢 <rt> kan </rt> 字 <rt>ji</rt> </ruby> after</div>)html");
    }
    SECTION("rp")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=d><ruby id=r>漢<rp>(</rp><rt>kan</rt><rp>)</rp></ruby></div>)html");
    }
    SECTION("line height")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=d style="line-height: 1"><ruby id=r>base<rt style="font-size: 20px">big ann</rt></ruby> text<br>second line <ruby>b<rt>a</rt></ruby></div>)html");
    }
    SECTION("rtl")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=d dir=rtl>עברית <ruby id=r>漢<rt>kan</rt>字<rt>ji</rt></ruby> more</div>)html");
    }
    SECTION("justify")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=d style="width: 150px; text-align: justify">some words <ruby id=r>base<rt>ann</rt></ruby> and some more words to wrap a line</div>)html");
    }
    SECTION("inline-block in base")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=d><ruby id=r><span id=i style="display: inline-block; width: 30px; height: 25px; background: teal"></span><rt>ann</rt></ruby> after</div>)html");
    }
    SECTION("not a ruby container")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=d>x<ruby id=r style="display: block">a<rt id=t>b</rt></ruby>y <ruby id=s style="display: contents">c<rt id=u>d</rt></ruby>z</div>)html");
    }
    SECTION("contents")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=d><ruby id=r><span style="display: contents">漢<rt>kan</rt></span>字</ruby></div>)html");
    }
    SECTION("empty")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=d>a<ruby id=r></ruby>b<ruby><rt></rt></ruby>c<ruby>x<rt></rt></ruby>d</div>)html");
    }
    SECTION("block ruby elements")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=d><ruby id=r style="float: left"><rb id=b>漢</rb><rt>kan</rt><ruby id=s>字<rt>ji</rt></ruby></ruby><ruby style="position: absolute; left: 200px">abs<rt>x</rt></ruby>after</div>)html");
    }
    SECTION("float in base")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=d><ruby id=r>base<span id=f style="float: left; width: 20px; height: 20px; background: red"></span><rt>ann</rt></ruby> text</div>)html");
    }
    SECTION("annotation font")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=d style="font-size: 30px"><ruby id=r>大<rt>おお</rt></ruby>きい<ruby style="font-size: 12px">小<rt style="font-size: 20px">ちい</rt></ruby></div>)html");
    }
    SECTION("over under")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=d><ruby id=r style="ruby-position: under">base<rt id=t>under</rt></ruby> <ruby id=s>top<rt>over</rt></ruby></div>)html");
    }
  }

  // FIXME: An annotation is laid out before the line it goes over, in its ordinary style, so the line's
  // `::first-line` doesn't reach it.
  TEST_CASE("BlockLayout: a ruby annotation on a first line takes its style",
            "[!shouldfail][Layout][BlockLayout][css-pseudo-4:first-line-inheritance]")
  {
    CheckBlockLayoutRects(u8".l::first-line { font-size: 26px } rt { font-size: 50%; line-height: 1 }",
                          {u8R"html(<div class=l><ruby>Text<rt rect="0 0 104 13">a</rt></ruby></div>)html"});
  }

  TEST_CASE("BlockLayout: ruby annotations go over or under everything in their base",
            "[Layout][BlockLayout][css-ruby-1:line-height]")
  {
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } .m { disp)html"
      u8R"html(lay: inline-block; vertical-align: top; width: 25px; height: 75px } .a { display)html"
      u8R"html(: inline-block; vertical-align: top; width: 25px; height: 25px })html",
      {u8R"html(<div class=c rect="0 0 200 84"><ruby rect="0 10 25 17"><div class=m rect="0 9 25)html"
       u8R"html( 75"></div><rt rect="0 0 25 9">ab</rt></ruby></div>)html",
       u8R"html(<div class=c rect="0 0 200 120">x <ruby rect="12.4375 26 25 17"><div class=m rec)html"
       u8R"html(t="12.4375 25 25 75"></div><rt rect="12.4375 0 25 25"><div class=a rect="12.4375)html"
       u8R"html( 0 25 25"></div></rt></ruby> y<br><span rect="0 101 8 17">z</span></div>)html",
       u8R"html(<div class=c rect="0 0 200 89"><ruby rect="0 70 25 17"><img rect="0 9 25 75" sty)html"
       u8R"html(le='width:25px;height:75px'><rt rect="0 0 25 9">ab</rt></ruby></div>)html",
       u8R"html(<div class=c rect="0 0 200 105"><ruby rect="0 86 25 17"><div class=m rect="0 25 )html"
       u8R"html(25 75" style='vertical-align:baseline'></div><rt rect="0 0 25 25"><div class=a r)html"
       u8R"html(ect="0 0 25 25"></div></rt></ruby></div>)html",
       u8R"html(<div class=c rect="0 0 200 100"><ruby rect="0 81 25 17"><div class=m rect="0 25 )html"
       u8R"html(25 75" style='vertical-align:bottom'></div><rt rect="0 0 25 25"><div class=a rec)html"
       u8R"html(t="0 0 25 25"></div></rt></ruby></div>)html",
       u8R"html(<div class=c rect="0 0 200 45"><ruby rect="0 26 25 17"><div class=m rect="0 25 2)html"
       u8R"html(5 10" style='height:10px'></div><rt rect="0 0 25 25"><div class=a rect="0 0 25 2)html"
       u8R"html(5"></div></rt></ruby></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } .m { disp)html"
      u8R"html(lay: inline-block; vertical-align: top; width: 25px; height: 75px } .a { display)html"
      u8R"html(: inline-block; vertical-align: top; width: 25px; height: 25px } ruby { ruby-pos)html"
      u8R"html(ition: under })html",
      {u8R"html(<div class=c rect="0 0 200 84"><ruby rect="0 1 25 17"><div class=m rect="0 0 25 )html"
       u8R"html(75"></div><rt rect="0 75 25 9">ab</rt></ruby></div>)html",
       u8R"html(<div class=c rect="0 0 200 43"><ruby rect="0 1 25 17">ab<rt rect="0 18 25 25"><d)html"
       u8R"html(iv class=a rect="0 18 25 25"></div></rt></ruby></div>)html",
       u8R"html(<div class=c rect="0 0 200 84"><ruby rect="0 61 25 17"><img rect="0 0 25 75" sty)html"
       u8R"html(le='width:25px;height:75px'><rt rect="0 75 25 9">ab</rt></ruby></div>)html",
       u8R"html(<div class=c rect="0 0 200 100"><ruby rect="0 61 25 17"><div class=m rect="0 0 2)html"
       u8R"html(5 75" style='vertical-align:baseline'></div><rt rect="0 75 25 25"><div class=a r)html"
       u8R"html(ect="0 75 25 25"></div></rt></ruby></div>)html",
       u8R"html(<div class=c rect="0 0 200 100"><ruby rect="0 56 25 17"><div class=m rect="0 0 2)html"
       u8R"html(5 75" style='vertical-align:bottom'></div><rt rect="0 75 25 25"><div class=a rec)html"
       u8R"html(t="0 75 25 25"></div></rt></ruby></div>)html",
       u8R"html(<div class=c rect="0 0 200 40"><ruby rect="0 1 25 17"><div class=m rect="0 0 25 )html"
       u8R"html(10" style='height:10px'></div><rt rect="0 15 25 25"><div class=a rect="0 15 25 2)html"
       u8R"html(5"></div></rt></ruby></div>)html",
       u8R"html(<div class=c rect="0 0 200 75"><ruby rect="0 1 17.796875 17">ab<rt rect="0 18 17)html"
       u8R"html(.796875 9">cd</rt></ruby> <div class=m rect="22.234375 0 25 75"></div></div>)html",
       u8R"html(<div class=c rect="0 0 200 40"><span style='line-height:40px'><ruby rect="0 11 1)html"
       u8R"html(7.796875 17">ab<rt rect="0 28 17.796875 9">cd</rt></ruby></span></div>)html"});
    // Chrome has annotations a little further into the text they're over, and moves what's aligned with the
    // line's top below them.
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } .m { disp)html"
      u8R"html(lay: inline-block; vertical-align: top; width: 25px; height: 75px } .a { display)html"
      u8R"html(: inline-block; vertical-align: top; width: 25px; height: 25px })html",
      {u8R"html(<div class=c rect="0 0 200 44"><ruby rect="0 25 25 17">ab<rt rect="0 0 25 25"><d)html"
       u8R"html(iv class=a rect="0 0 25 25"></div></rt></ruby></div>)html",
       u8R"html(<div class=c rect="0 0 200 65"><ruby rect="0 40 55.609375 17"><span rect="0 9 55)html"
       u8R"html(.609375 56" style='font-size:50px;line-height:1'>ab</span><rt rect="0 0 55.60937)html"
       u8R"html(5 9">cd</rt></ruby></div>)html",
       u8R"html(<div class=c rect="0 0 200 75"><ruby rect="0 9 17.796875 17">ab<rt rect="0 0 17.)html"
       u8R"html(796875 9">cd</rt></ruby> <div class=m rect="22.234375 0 25 75"></div></div>)html",
       u8R"html(<div class=c rect="0 0 200 40"><span style='line-height:40px'><ruby rect="0 11 1)html"
       u8R"html(7.796875 17">ab<rt rect="0 2 17.796875 9">cd</rt></ruby></span></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } .m { disp)html"
      u8R"html(lay: inline-block; vertical-align: top; width: 25px; height: 75px } .a { display)html"
      u8R"html(: inline-block; vertical-align: top; width: 25px; height: 25px } ruby { ruby-pos)html"
      u8R"html(ition: under })html",
      {u8R"html(<div class=c rect="0 0 200 120">x <ruby rect="12.4375 1 25 17"><div class=m rect)html"
       u8R"html(="12.4375 0 25 75"></div><rt rect="12.4375 75 25 25"><div class=a rect="12.4375 )html"
       u8R"html(75 25 25"></div></rt></ruby> y<br><span rect="0 101 8 17">z</span></div>)html",
       u8R"html(<div class=c rect="0 0 200 65"><ruby rect="0 31 55.609375 17"><span rect="0 0 55)html"
       u8R"html(.609375 56" style='font-size:50px;line-height:1'>ab</span><rt rect="0 56 55.6093)html"
       u8R"html(75 9">cd</rt></ruby></div>)html"});
    // An empty base is as high as text in it would be.
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } .f::first-letter { font-s)html"
      u8R"html(ize: 48px } .m { display: inline-block; width: 25px; height: 10px })html",
      {u8R"html(<div class=c rect="0 0 200 28"><ruby rect="0 9 4 17"><rt rect="0 0 4 9">x</rt></)html"
       u8R"html(ruby></div>)html",
       u8R"html(<div class=c rect="0 0 200 28">ab <ruby rect="17.796875 9 4 17"><rt rect="17.796)html"
       u8R"html(875 0 4 9">x</rt></ruby></div>)html",
       u8R"html(<div class=c rect="0 0 200 48"><ruby rect="0 9 4 17"><rb rect="0 9 0 17"></rb><r)html"
       u8R"html(t rect="0 0 4 9">x</rt></ruby> ab<br><span rect="0 29 8 17">z</span></div>)html",
       u8R"html(<div class=c rect="0 0 200 28"><ruby rect="0 9 4 17"><span rect="0 9 0 17"></spa)html"
       u8R"html(n><rt rect="0 0 4 9">x</rt></ruby></div>)html",
       u8R"html(<div class=c rect="0 0 200 28"><ruby rect="0 9 4 17"> <rt rect="0 0 4 9">x</rt><)html"
       u8R"html(/ruby></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } .f::first-letter { font-s)html"
      u8R"html(ize: 48px } .m { display: inline-block; width: 25px; height: 10px } ruby { ruby-)html"
      u8R"html(position: under })html",
      {u8R"html(<div class=c rect="0 0 200 27"><ruby rect="0 1 4 17"><rt rect="0 18 4 9">x</rt><)html"
       u8R"html(/ruby></div>)html",
       u8R"html(<div class=c rect="0 0 200 27">ab <ruby rect="17.796875 1 4 17"><rt rect="17.796)html"
       u8R"html(875 18 4 9">x</rt></ruby></div>)html",
       u8R"html(<div class=c rect="0 0 200 47"><ruby rect="0 1 4 17"><rb rect="0 1 0 17"></rb><r)html"
       u8R"html(t rect="0 18 4 9">x</rt></ruby> ab<br><span rect="0 28 8 17">z</span></div>)html",
       u8R"html(<div class=c rect="0 0 200 27"><ruby rect="0 1 4 17"><span rect="0 1 0 17"></spa)html"
       u8R"html(n><rt rect="0 18 4 9">x</rt></ruby></div>)html",
       u8R"html(<div class=c rect="0 0 200 27"><ruby rect="0 1 4 17"> <rt rect="0 18 4 9">x</rt>)html"
       u8R"html(</ruby></div>)html"});
    // A big first letter or raised text in the base counts, and so does ruby in ruby.
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } .f::first-letter { font-s)html"
      u8R"html(ize: 48px } .m { display: inline-block; width: 25px; height: 10px })html",
      {u8R"html(<div class=c rect="0 0 200 62"><div class=f><ruby rect="0 38 50.65625 17"><span )html"
       u8R"html(rect="0 38 50.65625 17">Text</span><rt rect="0 0 50.65625 9">a</rt></ruby></div>)html"
       u8R"html(</div>)html",
       u8R"html(<div class=c rect="0 0 200 62"><div class=f><ruby rect="0 38 50.65625 17">Text<r)html"
       u8R"html(t rect="0 0 50.65625 9">a</rt></ruby></div></div>)html",
       u8R"html(<div class=c rect="0 0 200 62"><div class=f><b><ruby rect="0 38 50.65625 17"><rb)html"
       u8R"html( rect="0 38 50.65625 17">Text</rb><rt rect="0 0 50.65625 9">a</rt></ruby></b></d)html"
       u8R"html(iv></div>)html",
       u8R"html(<div class=c rect="0 0 200 34.328125"><ruby rect="0 15.328125 17.796875 17"><spa)html"
       u8R"html(n rect="0 9 17.796875 17" style='vertical-align:super'>ab</span><rt rect="0 0 17)html"
       u8R"html(.796875 9">x</rt></ruby></div>)html",
       u8R"html(<div class=c rect="0 0 200 24"><ruby rect="0 2 8.890625 17"><span rect="0 9 8.89)html"
       u8R"html(0625 9" style='font-size:8px'>ab</span><rt rect="0 0 8.890625 9">x</rt></ruby></)html"
       u8R"html(div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } .f::first-letter { font-s)html"
      u8R"html(ize: 48px } .m { display: inline-block; width: 25px; height: 10px } ruby { ruby-)html"
      u8R"html(position: under })html",
      {u8R"html(<div class=c rect="0 0 200 62"><div class=f><ruby rect="0 29 50.65625 17"><span )html"
       u8R"html(rect="0 29 50.65625 17">Text</span><rt rect="0 53 50.65625 9">a</rt></ruby></div)html"
       u8R"html(></div>)html",
       u8R"html(<div class=c rect="0 0 200 62"><div class=f><ruby rect="0 29 50.65625 17">Text<r)html"
       u8R"html(t rect="0 53 50.65625 9">a</rt></ruby></div></div>)html",
       u8R"html(<div class=c rect="0 0 200 62"><div class=f><b><ruby rect="0 29 50.65625 17"><rb)html"
       u8R"html( rect="0 29 50.65625 17">Text</rb><rt rect="0 53 50.65625 9">a</rt></ruby></b></)html"
       u8R"html(div></div>)html",
       u8R"html(<div class=c rect="0 0 200 30.328125"><ruby rect="0 7.328125 17.796875 17"><span)html"
       u8R"html( rect="0 1 17.796875 17" style='vertical-align:super'>ab</span><rt rect="0 21.32)html"
       u8R"html(8125 17.796875 9">x</rt></ruby></div>)html",
       u8R"html(<div class=c rect="0 0 200 26"><ruby rect="0 1 8.890625 17"><span rect="0 8 8.89)html"
       u8R"html(0625 9" style='font-size:8px'>ab</span><rt rect="0 17 8.890625 9">x</rt></ruby><)html"
       u8R"html(/div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } .f::first-letter { font-s)html"
      u8R"html(ize: 48px } .m { display: inline-block; width: 25px; height: 10px })html",
      {u8R"html(<div class=c rect="0 0 200 37"><ruby rect="0 18 17.796875 17"><ruby rect="0 18 1)html"
       u8R"html(7.796875 17">ab<rt rect="0 9 17.796875 9">cd</rt></ruby><rt rect="0 0 17.796875 )html"
       u8R"html(9">ef</rt></ruby></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } .f::first-letter { font-s)html"
      u8R"html(ize: 48px } .m { display: inline-block; width: 25px; height: 10px } .r { ruby-po)html"
      u8R"html(sition: under } .i { ruby-position: over })html",
      {u8R"html(<div class=c rect="0 0 200 37"><ruby class=r rect="0 9 17.796875 17"><ruby class)html"
       u8R"html(=i rect="0 9 17.796875 17">ab<rt rect="0 0 17.796875 9">cd</rt></ruby><rt rect=")html"
       u8R"html(0 26 17.796875 9">ef</rt></ruby></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } .f::first-letter { font-s)html"
      u8R"html(ize: 48px } .m { display: inline-block; width: 25px; height: 10px } .r { ruby-po)html"
      u8R"html(sition: over } .i { ruby-position: under })html",
      {u8R"html(<div class=c rect="0 0 200 36"><ruby class=r rect="0 10 17.796875 17"><ruby clas)html"
       u8R"html(s=i rect="0 10 17.796875 17">ab<rt rect="0 27 17.796875 9">cd</rt></ruby><rt rec)html"
       u8R"html(t="0 1 17.796875 9">ef</rt></ruby></div>)html"});
    // On lines past the first, annotations over or under tall content take none of the line before or after.
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } .m { display: inline-bloc)html"
      u8R"html(k; vertical-align: top; width: 25px; height: 75px } .a { display: inline-block; )html"
      u8R"html(vertical-align: top; width: 25px; height: 25px })html",
      {u8R"html(<div class=c rect="0 0 200 120"><span rect="0 1 17.796875 17">ab</span><br><ruby)html"
       u8R"html( rect="0 46 25 17"><div class=m rect="0 45 25 75"></div><rt rect="0 20 25 25"><d)html"
       u8R"html(iv class=a rect="0 20 25 25"></div></rt></ruby></div>)html",
       u8R"html(<div class=c rect="0 0 200 120"><span rect="0 1 17.796875 17">ab</span><br><ruby)html"
       u8R"html( rect="0 101 25 17"><div class=m rect="0 45 25 75" style='vertical-align:bottom')html"
       u8R"html(></div><rt rect="0 20 25 25"><div class=a rect="0 20 25 25"></div></rt></ruby></)html"
       u8R"html(div>)html",
       u8R"html(<div class=c rect="0 0 200 120"><span rect="0 1 17.796875 17">ab</span><br><ruby)html"
       u8R"html( rect="0 46 50 17"><div class=m rect="0 45 25 75"></div><div class=m rect="25 80)html"
       u8R"html( 25 40" style='vertical-align:bottom;height:40px'></div><rt rect="0 20 50 25"><d)html"
       u8R"html(iv class=a rect="12.5 20 25 25"></div></rt></ruby></div>)html",
       u8R"html(<div class=c rect="0 0 200 105"><span rect="0 1 17.796875 17">ab</span><br><ruby)html"
       u8R"html( rect="0 66 42.796875 17"><span rect="0 66 17.796875 17" style='line-height:60px)html"
       u8R"html('>ab</span><div class=m rect="17.796875 45 25 30" style='height:30px'></div><rt )html"
       u8R"html(rect="0 20 42.796875 25"><div class=a rect="8.890625 20 25 25"></div></rt></ruby)html"
       u8R"html(></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; font: 16px/20px 'Liberation Sans' } .m { display: inline-bloc)html"
      u8R"html(k; vertical-align: top; width: 25px; height: 75px } .a { display: inline-block; )html"
      u8R"html(vertical-align: top; width: 25px; height: 25px } ruby { ruby-position: under })html",
      {u8R"html(<div class=c rect="0 0 200 120"><span rect="0 1 17.796875 17">ab</span><br><ruby)html"
       u8R"html( rect="0 21 25 17"><div class=m rect="0 20 25 75"></div><rt rect="0 95 25 25"><d)html"
       u8R"html(iv class=a rect="0 95 25 25"></div></rt></ruby></div>)html",
       u8R"html(<div class=c rect="0 0 200 120"><span rect="0 1 17.796875 17">ab</span><br><ruby)html"
       u8R"html( rect="0 76 25 17"><div class=m rect="0 20 25 75" style='vertical-align:bottom'>)html"
       u8R"html(</div><rt rect="0 95 25 25"><div class=a rect="0 95 25 25"></div></rt></ruby></d)html"
       u8R"html(iv>)html",
       u8R"html(<div class=c rect="0 0 200 120"><span rect="0 1 17.796875 17">ab</span><br><ruby)html"
       u8R"html( rect="0 21 50 17"><div class=m rect="0 20 25 75"></div><div class=m rect="25 55)html"
       u8R"html( 25 40" style='vertical-align:bottom;height:40px'></div><rt rect="0 95 50 25"><d)html"
       u8R"html(iv class=a rect="12.5 95 25 25"></div></rt></ruby></div>)html",
       u8R"html(<div class=c rect="0 0 200 83"><span rect="0 1 17.796875 17">ab</span><br><ruby )html"
       u8R"html(rect="0 41 42.796875 17"><span rect="0 41 17.796875 17" style='line-height:60px')html"
       u8R"html(>ab</span><div class=m rect="17.796875 20 25 30" style='height:30px'></div><rt r)html"
       u8R"html(ect="0 58 42.796875 25"><div class=a rect="8.890625 58 25 25"></div></rt></ruby>)html"
       u8R"html(</div>)html"});
  }
}
