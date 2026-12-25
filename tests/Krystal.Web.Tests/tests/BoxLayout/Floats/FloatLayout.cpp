#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/BoxLayout/BlockLayoutTestUtils.hpp"
#include "Krystal.Web.Tests/BoxLayout/LayoutTestUtils.hpp"
#include "Krystal.Web/BoxLayout/LayoutBoxTree.hpp"

namespace krys::web::layout::tests
{
  TEST_CASE("BlockLayout: floats match the render tree", "[Layout][BlockLayout][css2:floats]")
  {
    // Left and right floats among blocks, with text flowing around them, and floats that no longer fit
    // beside each other dropping below.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8".l { float: left } .r { float: right } section { width: 200px; margin-bottom: 30px }",
      u8R"html(<section><div class=l style="width: 50px; height: 30px"></div>
<div class=r style="width: 40px; height: 45px"></div>
<div style="height: 10px"></div>
<p style="margin: 0">xxx xx xxxx x xxxxx xx xxx xxxx xx x xxx xxxxxx</p></section>)html"
      u8R"html(<section><div class=l style="width: 120px; height: 10px"></div><div class=l style="width: 120px; height: 10px">)html"
      u8R"html(</div><div class=r style="width: 30px; height: 5px; margin: 3px 4px"></div></section>)html"));
  }

  TEST_CASE("BlockLayout: floats shrink to fit their content as the render tree's do",
            "[Layout][BlockLayout][css2:float-width]")
  {
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { width: 200px; display: flow-root } .l { float: left; padding: 2px; border: 1px solid }",
      u8R"html(<section><div class=l>xx xxx</div></section>)html"
      u8R"html(<section><div class=l>xxxx xx xxxxxxxx xx xxxx xxxxx xx xxx xxxx</div></section>)html"
      u8R"html(<section><div class=l><div style="width: 70px; height: 5px"></div><div>xx xx</div></div></section>)html"
      u8R"html(<section><div class=l style="max-width: 50px">xx xxx</div></section>)html"));
  }

  TEST_CASE("BlockLayout: floats side by side add up in a float's width as the render tree's do",
            "[Layout][BlockLayout][css2:float-width]")
  {
    // Floats in a row add up on each side until a box clears them or a block box comes below them; a block
    // formatting context root sits beside them, with the floats taking the place of its positive margins.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { width: 200px; display: flow-root; margin-bottom: 10px } .f { float: left; border: 1px "
      u8"solid }"
      u8" .a { float: left; width: 30px; height: 10px } .b { float: left; width: 40px; height: 5px }"
      u8" .r { float: right; width: 20px; height: 10px } .bfc { display: flow-root }",
      u8R"html(<section><div class=f><div class=a></div><div class=b></div></div></section>)html"
      u8R"html(<section><div class=f><div class=a></div><div class=r></div></div></section>)html"
      u8R"html(<section><div class=f><div class=a></div><div class=b style="clear: left"></div></div></section>)html"
      u8R"html(<section><div class=f><div class=a></div><div class=b></div><div style="width: 50px; height: 5px"></div></div></section>)html"
      u8R"html(<section><div class=f><div class=a></div><div class=bfc>xxxx</div></div></section>)html"
      u8R"html(<section><div class=f><div class=a></div><div class=bfc style="margin-left: 10px">xxxx</div></div></section>)html"
      u8R"html(<section><div class=f><div class=a></div><div class=bfc style="margin-left: 50px">xxxx</div></div></section>)html"
      u8R"html(<section><div class=f><div class=r></div><div class=bfc style="margin-left: -5px">xx</div></div></section>)html"));
  }

  TEST_CASE("BlockLayout: floats in inline content match the render tree",
            "[Layout][BlockLayout][css2:floats]")
  {
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { width: 150px; margin-bottom: 40px }",
      u8R"html(<section>xx <span style="float: right; width: 30px; height: 25px"></span>xx xxx xxxx xx xxx xxxx x</section>)html"
      u8R"html(<section>xxx <span><b style="float: left">yy</b>xx</span> xx xxxx xxx xxxx</section>)html"
      u8R"html(<section><div style="height: 5px"></div>xx <i style="float: left; height: 20px">zz z</i> xx</section>)html"));
  }

  TEST_CASE("BlockLayout: clearance and contained floats match the render tree",
            "[Layout][BlockLayout][css2:flow-control]")
  {
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8".l { float: left; width: 20px } .r { float: right; width: 20px } section { width: 200px }",
      u8R"html(<section><div class=l style="height: 40px"></div><div class=r style="height: 25px"></div>)html"
      u8R"html(<div style="clear: right; height: 10px"></div><div style="clear: left; height: 10px"></div>)html"
      u8R"html(<div style="clear: both; margin-top: 5px">xx</div></section>)html"
      u8R"html(<section style="display: flow-root; border: 1px solid"><div class=l style="height: 50px"></div>x</section>)html"
      u8R"html(<section style="overflow: hidden"><div class=r style="height: 30px"></div></section>)html"
      u8R"html(<section><div style="height: 10px; margin-bottom: 20px"></div><div class=l style="height: 10px"></div>)html"
      u8R"html(<div style="margin-top: 30px; height: 10px"></div></section>)html"));
  }

  TEST_CASE("BlockLayout: floats next to collapsing margins match the render tree",
            "[Layout][BlockLayout][css2:floats]")
  {
    // The second block's margins collapse through it with its child's, so it moves once laid out, and its
    // text then flows around the float where it ends up.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { width: 120px; display: flow-root }",
      u8R"html(<section><div style="float: left; width: 30px; height: 60px"></div>)html"
      u8R"html(<div style="margin-top: 10px"><div style="margin-top: 25px">xx xx xx xx xx xx</div></div></section>)html"));
  }

  TEST_CASE("BlockLayout: block formatting context roots avoid floats as the render tree's do",
            "[Layout][BlockLayout][css2:bfc-next-to-float]")
  {
    // Auto widths narrow beside the floats, fixed widths that don't fit move below them, and positive
    // margins the floats already reach past aren't taken off again.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8".l { float: left; width: 50px; height: 30px } .r { float: right; width: 40px; height: 20px }"
      u8" .bfc { display: flow-root } section { width: 200px; display: flow-root; margin-bottom: 10px }",
      u8R"html(<section><div class=l></div><div class=bfc>xx xx</div></section>)html"
      u8R"html(<section><div class=r></div><div style="overflow: hidden; border: 1px solid">xx xxx xxxx xx</div></section>)html"
      u8R"html(<section><div class=l></div><div class=r></div><div class=bfc style="padding: 2px">x</div></section>)html"
      u8R"html(<section><div class=l style="width: 120px"></div><div class=bfc style="width: 100px; height: 10px"></div></section>)html"
      u8R"html(<section><div class=l></div><div class=bfc style="margin-left: 20px">xx</div></section>)html"
      u8R"html(<section><div class=l></div><div class=bfc style="margin-left: 80px; margin-right: 10px">xx</div></section>)html"
      u8R"html(<section><div class=l></div><div class=bfc style="height: 60px">xx</div><div class=bfc>yy</div></section>)html"
      u8R"html(<section><div class=l style="height: 10px"></div><div class=l style="width: 100px; height: 20px"></div>)html"
      u8R"html(<div class=bfc style="width: 120px; height: 5px"></div></section>)html"));
  }

  TEST_CASE("BlockLayout: a line below a float starts at its exact bottom",
            "[Layout][BlockLayout][css2:floats]")
  {
    ResolverFixture fixture {AhemDocument(
      u8"",
      u8"<div style=\"float: left; width: 20px; height: 20.5px\"></div><div style=\"width: 10px\">xx</div>")};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);
    auto fragments = LayoutBoxTree(tree, BlockLayoutViewportSize);
    // The render tree drops the half pixel.
    const auto &body = fragments.Children.front().Children.front();
    REQUIRE_FALSE(body.Children.back().Lines.empty());
    CHECK(body.Children.back().Lines.back().LineBoxRect.Y() == LayoutUnit(20.5f));
  }

  TEST_CASE("BlockLayout: boxes beside floats, right to left",
            "[Layout][BlockLayout][CSS2:visuren:bfc-next-to-float]")
  {
    // Boxes that avoid floats go beside them, from the line's start, or below them, whichever way their
    // container, its block formatting context and they themselves run.
    CheckBlockLayoutScenes(
      u8".f { width: 30px; height: 30px } .c { width: 100px }",
      {u8R"html(<div class=c dir=rtl><div class=f style="float: right"></div>)html"
       u8R"html(<div style="display: flow-root; height: 20px"></div></div>)html",
       u8R"html(<div class=c dir=rtl><div class=f style="float: left"></div>)html"
       u8R"html(<div style="display: flow-root; height: 20px"></div></div>)html",
       u8R"html(<div class=c dir=rtl><div class=f style="float: left"></div>)html"
       u8R"html(<div style="display: flow-root; height: 20px; width: 50px"></div></div>)html",
       u8R"html(<div class=c dir=rtl><div class=f style="float: right"></div>)html"
       u8R"html(<div style="display: flow-root; height: 20px; width: 50px"></div></div>)html",
       u8R"html(<div class=c dir=rtl style="display: flow-root"><div class=f style="float: right">)html"
       u8R"html(</div><div style="display: flow-root; height: 20px"></div></div>)html",
       u8R"html(<div class=c dir=rtl style="display: flow-root"><div class=f style="float: left">)html"
       u8R"html(</div><div style="display: flow-root; height: 20px"></div></div>)html",
       u8R"html(<div class=c dir=rtl style="display: flow-root"><div class=f style="float: left">)html"
       u8R"html(</div>aa bb cc dd ee</div>)html",
       u8R"html(<div class=c style="display: flow-root"><div dir=rtl>)html"
       u8R"html(<div class=f style="float: left"></div>aa bb cc dd ee</div></div>)html",
       u8R"html(<div class=c dir=rtl style="display: flow-root">)html"
       u8R"html(<div dir=ltr style="margin: 0 10px 0 20px"><div class=f style="float: left">)html"
       u8R"html(</div>aa bb cc dd ee</div></div>)html",
       u8R"html(<div class=c dir=rtl style="display: flow-root">)html"
       u8R"html(<div dir=ltr style="margin: 0 10px 0 20px"><div class=f style="float: left"></div>)html"
       u8R"html(<div style="display: flow-root; height: 20px"></div></div></div>)html",
       u8R"html(<div class=c style="display: flow-root"><div dir=rtl style="margin: 0 10px 0 20px">)html"
       u8R"html(<div class=f style="float: left"></div><div style="display: flow-root; height: )html"
       u8R"html(20px"></div></div></div>)html"});
    // Auto margins centre one in what the floats leave of the line, a width of its content's too.
    CheckBlockLayoutScenes(
      u8".f { width: 30px; height: 30px } .c { width: 100px }",
      {u8R"html(<div class=c><div class=f style="float: left"></div>)html"
       u8R"html(<div style="display: flow-root; height: 20px; width: 50px; margin: 0 auto"></div>)html"
       u8R"html(</div>)html",
       u8R"html(<div class=c><div class=f style="float: left"></div>)html"
       u8R"html(<div style="display: flow-root; height: 20px; max-width: 50px; margin: 0 auto">)html"
       u8R"html(</div></div>)html",
       u8R"html(<div class=c><div class=f style="float: left"></div>)html"
       u8R"html(<div style="display: flow-root; height: 20px; width: min-content; margin: 0 auto">aa)html"
       u8R"html(</div></div>)html"});
    CheckBlockLayoutRects(
      u8".f { width: 30px; height: 30px } .c { width: 100px }",
      {u8R"html(<div rect="0 0 100 20" class=c><div rect="0 0 30 30" class=f style="float: left">)html"
       u8R"html(</div><div rect="30 0 70 20" style="display: flow-root; height: 20px; width: )html"
       u8R"html(fit-content; margin: 0 auto">aa aa aa aa</div></div>)html",
       u8R"html(<div rect="0 0 100 20" class=c><div rect="0 0 30 30" class=f style="float: left">)html"
       u8R"html(</div><div rect="30 0 70 20" style="display: flow-root; height: 20px; width: )html"
       u8R"html(fit-content">aa aa aa aa</div></div>)html"});
  }

  // FIXME: It's placed right below the float it clears, even partway down the line, over its text.
  TEST_CASE("BlockLayout: a cleared float that doesn't fit on its line goes below it",
            "[Layout][BlockLayout][css2:float-position]")
  {
    CheckBlockLayoutRects(
      u8"div { width: 90px; line-height: 20px } p { margin: 0 } i, b { float: left }",
      {u8R"html(<div><i style="width: 20px; height: 50px"></i><p>a<br>a<br>a)html"
       u8R"html(<b rect="0 60 40 10" style="clear: left; width: 40px; height: 10px"></b><br>a</p></div>)html"});
  }

  TEST_CASE("BlockLayout: floats that clear others partway down a line go below it",
            "[Layout][BlockLayout][css2:float-position]")
  {
    CheckBlockLayoutRects(
      u8R"html(div.t { width: 90px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } i, b { )html"
      u8R"html(float: left })html",
      {u8R"html(<div class=t rect="0 0 90 80"><i rect="0 0 20 50" style='width:20px;height:50px')html"
       u8R"html(></i><p rect="0 0 90 80">a<br>a<br><span rect="20 41 8.890625 17">a</span><b rec)html"
       u8R"html(t="0 60 40 10" style='clear:left;width:40px;height:10px;'></b><br><span rect="40)html"
       u8R"html( 61 8.890625 17">a</span></p></div>)html",
       u8R"html(<div class=t rect="0 0 90 40"><i rect="0 0 20 50" style='width:20px;height:50px')html"
       u8R"html(></i><p rect="0 0 90 40"><span rect="20 1 8.890625 17">a</span><b rect="0 50 40 )html"
       u8R"html(10" style='clear:left;width:40px;height:10px;'></b><br><span rect="20 21 8.89062)html"
       u8R"html(5 17">a</span></p></div>)html",
       u8R"html(<div class=t rect="0 0 90 80"><i rect="0 0 20 50" style='width:20px;height:50px')html"
       u8R"html(></i><p rect="0 0 90 80">a<br>a<br><b rect="0 50 40 10" style='clear:left;width:)html"
       u8R"html(40px;height:10px;'></b><span rect="40 41 8.890625 17">a</span><br><span rect="0 )html"
       u8R"html(61 8.890625 17">a</span></p></div>)html",
       u8R"html(<div class=t rect="0 0 90 80"><i rect="0 0 20 50" style='width:20px;height:50px')html"
       u8R"html(></i><p rect="0 0 90 80">a<br>a<br><span rect="20 41 35.59375 17">aaaa</span><b )html"
       u8R"html(rect="0 60 40 10" style='clear:left;width:40px;height:10px;'></b><br><span rect=)html"
       u8R"html("40 61 8.890625 17">a</span></p></div>)html",
       u8R"html(<div class=t rect="0 0 90 80"><i rect="0 0 20 50" style='width:20px;height:50px')html"
       u8R"html(></i><p rect="0 0 90 80">a<br>a<br><span rect="60 41 8.890625 17">a</span><b rec)html"
       u8R"html(t="20 40 40 10" style='clear:right;width:40px;height:10px;'></b><br><span rect=")html"
       u8R"html(0 61 8.890625 17">a</span></p></div>)html",
       u8R"html(<div class=t rect="0 0 90 80"><i rect="0 0 20 50" style='width:20px;height:50px')html"
       u8R"html(></i><p rect="0 0 90 80">a<br>a<br><span rect="20 41 8.890625 17">a</span><b rec)html"
       u8R"html(t="50 60 40 10" style='clear:both;width:40px;height:10px;float:right'></b><br><s)html"
       u8R"html(pan rect="0 61 8.890625 17">a</span></p></div>)html",
       u8R"html(<div class=t rect="0 0 90 80"><i rect="0 0 20 50" style='width:20px;height:50px')html"
       u8R"html(></i><p rect="0 0 90 80">a<br>a<br><span rect="20 41 8.890625 17">a</span><b rec)html"
       u8R"html(t="0 60 40 10" style='clear:left;width:40px;height:10px;'></b> <span>a b c d e f)html"
       u8R"html( g</span></p></div>)html",
       u8R"html(<div class=t rect="0 0 90 60"><i rect="0 0 20 50" style='width:20px;height:50px')html"
       u8R"html(></i><p rect="0 0 90 60">a<br>a<br><span rect="20 41 8.890625 17">a</span><b rec)html"
       u8R"html(t="0 60 40 10" style='clear:left;width:40px;height:10px;'></b><b rect="40 60 20 )html"
       u8R"html(10" style='width:20px;height:10px'></b> <span rect="33.34375 41 48.03125 17">a b)html"
       u8R"html( c d</span></p></div>)html",
       u8R"html(<div class=t rect="0 0 90 80"><i rect="0 0 20 60" style='width:20px;height:60px')html"
       u8R"html(></i><p rect="0 0 90 80">a<br>a<br><span rect="20 41 8.890625 17">a</span><b rec)html"
       u8R"html(t="0 60 40 10" style='clear:left;width:40px;height:10px;'></b><br><span rect="40)html"
       u8R"html( 61 8.890625 17">a</span></p></div>)html",
       u8R"html(<div class=t rect="0 0 90 100"><i rect="0 0 20 45" style='width:20px;height:45px)html"
       u8R"html('></i><p rect="0 0 90 100">a<br>a<br><span rect="20 41 8.890625 17">a</span><b r)html"
       u8R"html(ect="0 60 40 30" style='clear:left;width:40px;height:30px;'></b><br><span>a a a )html"
       u8R"html(a a</span></p></div>)html"});
  }

  TEST_CASE("BlockLayout: floats wider than what they are in", "[Layout][BlockLayout][CSS2:float-rules]")
  {
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .o { float: left; width: 5)html"
      u8R"html(00px; height: 100px } .r { float: right; width: 50px; height: 30px } .n { margin)html"
      u8R"html(-right: 100px } .f { float: left; width: 360px; height: 10px })html",
      {u8R"html(<div class=o rect="0 0 500 100"><div class=r rect="450 0 50 30"></div><div class)html"
       u8R"html(=n rect="0 0 400 0"><div class=f rect="0 0 360 10"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .o { width: 500px; height:)html"
      u8R"html( 100px } .r { float: right; width: 150px; height: 30px } .n { margin-right: 100p)html"
      u8R"html(x } .f { float: left; width: 260px; height: 10px })html",
      {u8R"html(<div class=o rect="0 0 500 100"><div class=r rect="350 0 150 30"></div><div clas)html"
       u8R"html(s=n rect="0 0 400 10">ab<div class=f rect="0 0 260 10"></div>cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .o { float: left; width: 5)html"
      u8R"html(00px; height: 100px } .r { float: right; width: 50px; height: 30px } .n { margin)html"
      u8R"html(-right: 100px } .f { float: left; width: 425px; height: 10px })html",
      {u8R"html(<div class=o rect="0 0 500 100"><div class=r rect="450 0 50 30"></div><div class)html"
       u8R"html(=n rect="0 0 400 0"><div class=f rect="0 0 425 10"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .o { width: 500px; height:)html"
      u8R"html( 100px } .r { float: right; width: 150px; height: 30px } .n { margin-right: 100p)html"
      u8R"html(x } .f { float: left; width: 325px; height: 10px })html",
      {u8R"html(<div class=o rect="0 0 500 100"><div class=r rect="350 0 150 30"></div><div clas)html"
       u8R"html(s=n rect="0 0 400 10">ab<div class=f rect="0 0 325 10"></div>cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .o { float: left; width: 5)html"
      u8R"html(00px; height: 100px } .r { float: right; width: 50px; height: 30px } .n { margin)html"
      u8R"html(-right: 100px } .f { float: left; width: 450px; height: 10px })html",
      {u8R"html(<div class=o rect="0 0 500 100"><div class=r rect="450 0 50 30"></div><div class)html"
       u8R"html(=n rect="0 0 400 0"><div class=f rect="0 0 450 10"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .o { width: 500px; height:)html"
      u8R"html( 100px } .r { float: right; width: 150px; height: 30px } .n { margin-right: 100p)html"
      u8R"html(x } .f { float: left; width: 350px; height: 10px })html",
      {u8R"html(<div class=o rect="0 0 500 100"><div class=r rect="350 0 150 30"></div><div clas)html"
       u8R"html(s=n rect="0 0 400 10">ab<div class=f rect="0 10 350 10"></div>cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .o { width: 500px; height:)html"
      u8R"html( 100px } .r { float: right; width: 150px; height: 30px } .n { margin-right: 100p)html"
      u8R"html(x } .f { float: left; width: 360px; height: 10px })html",
      {u8R"html(<div class=o rect="0 0 500 100"><div class=r rect="350 0 150 30"></div><div clas)html"
       u8R"html(s=n rect="0 0 400 10">ab<div class=f rect="0 30 360 10"></div>cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .o { float: left; width: 5)html"
      u8R"html(00px; height: 100px } .r { float: left; width: 50px; height: 30px } .n { margin-)html"
      u8R"html(left: 100px } .f { float: right; width: 360px; height: 10px })html",
      {u8R"html(<div class=o rect="0 0 500 100"><div class=r rect="0 0 50 30"></div><div class=n)html"
       u8R"html( rect="100 0 400 0"><div class=f rect="140 0 360 10"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .o { width: 500px; height:)html"
      u8R"html( 100px } .r { float: left; width: 150px; height: 30px } .n { margin-left: 100px )html"
      u8R"html(} .f { float: right; width: 260px; height: 10px })html",
      {u8R"html(<div class=o rect="0 0 500 100"><div class=r rect="0 0 150 30"></div><div class=)html"
       u8R"html(n rect="100 0 400 10">ab<div class=f rect="240 0 260 10"></div>cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .o { float: left; width: 5)html"
      u8R"html(00px; height: 100px } .r { float: left; width: 50px; height: 30px } .n { margin-)html"
      u8R"html(left: 100px } .f { float: right; width: 425px; height: 10px })html",
      {u8R"html(<div class=o rect="0 0 500 100"><div class=r rect="0 0 50 30"></div><div class=n)html"
       u8R"html( rect="100 0 400 0"><div class=f rect="75 0 425 10"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .o { width: 500px; height:)html"
      u8R"html( 100px } .r { float: left; width: 150px; height: 30px } .n { margin-left: 100px )html"
      u8R"html(} .f { float: right; width: 325px; height: 10px })html",
      {u8R"html(<div class=o rect="0 0 500 100"><div class=r rect="0 0 150 30"></div><div class=)html"
       u8R"html(n rect="100 0 400 10">ab<div class=f rect="175 0 325 10"></div>cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .o { float: left; width: 5)html"
      u8R"html(00px; height: 100px } .r { float: left; width: 50px; height: 30px } .n { margin-)html"
      u8R"html(left: 100px } .f { float: right; width: 450px; height: 10px })html",
      {u8R"html(<div class=o rect="0 0 500 100"><div class=r rect="0 0 50 30"></div><div class=n)html"
       u8R"html( rect="100 0 400 0"><div class=f rect="50 0 450 10"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .o { width: 500px; height:)html"
      u8R"html( 100px } .r { float: left; width: 150px; height: 30px } .n { margin-left: 100px )html"
      u8R"html(} .f { float: right; width: 350px; height: 10px })html",
      {u8R"html(<div class=o rect="0 0 500 100"><div class=r rect="0 0 150 30"></div><div class=)html"
       u8R"html(n rect="100 0 400 10">ab<div class=f rect="150 10 350 10"></div>cd</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .o { width: 500px; height:)html"
      u8R"html( 100px } .r { float: left; width: 150px; height: 30px } .n { margin-left: 100px )html"
      u8R"html(} .f { float: right; width: 360px; height: 10px })html",
      {u8R"html(<div class=o rect="0 0 500 100"><div class=r rect="0 0 150 30"></div><div class=)html"
       u8R"html(n rect="100 0 400 10">ab<div class=f rect="140 30 360 10"></div>cd</div></div>)html"});
  }

  TEST_CASE("BlockLayout: floated root elements", "[Layout][BlockLayout][CSS2:float-position]")
  {
    CheckBlockLayoutRects(
      u8R"html(html { float: right; width: 200px; height: 50px; margin: 5px } body { font: 10px)html"
      u8R"html(/10px 'Liberation Sans'; margin: 0 })html",
      {u8R"html(<p rect="595 15 200 10">foo</p>)html"});
    CheckBlockLayoutRects(
      u8R"html(html { float: left; width: 200px; height: 50px; margin: 5px } body { font: 10px/)html"
      u8R"html(10px 'Liberation Sans'; margin: 0 })html",
      {u8R"html(<p rect="5 15 200 10">foo</p>)html"});
  }

  TEST_CASE("BlockLayout: floats with others on their side stay in what they are in",
            "[Layout][BlockLayout][CSS2:float-rules]")
  {
    // Chrome lets some stick out.
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .o { float: left; width: 5)html"
      u8R"html(00px; height: 100px } .r { float: left; width: 50px; height: 30px } .n { margin-)html"
      u8R"html(left: 100px } .f { float: left; width: 360px; height: 10px })html",
      {u8R"html(<div class=o rect="0 0 500 100"><div class=r rect="0 0 50 30"></div><div class=n)html"
       u8R"html( rect="100 0 400 0"><div class=f rect="100 0 360 10"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .o { float: left; width: 5)html"
      u8R"html(00px; height: 100px } .r { float: left; width: 100px; height: 30px } .n { margin)html"
      u8R"html(-left: 100px } .f { float: left; width: 360px; height: 10px })html",
      {u8R"html(<div class=o rect="0 0 500 100"><div class=r rect="0 0 100 30"></div><div class=)html"
       u8R"html(n rect="100 0 400 0"><div class=f rect="100 0 360 10"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .o { float: left; width: 5)html"
      u8R"html(00px; height: 100px } .r { float: left; width: 120px; height: 30px } .n { margin)html"
      u8R"html(-left: 100px } .f { float: left; width: 360px; height: 10px })html",
      {u8R"html(<div class=o rect="0 0 500 100"><div class=r rect="0 0 120 30"></div><div class=)html"
       u8R"html(n rect="100 0 400 0"><div class=f rect="120 0 360 10"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .o { float: left; width: 5)html"
      u8R"html(00px; height: 100px } .r { float: left; width: 50px; height: 30px } .n { margin-)html"
      u8R"html(left: 100px } .f { float: left; width: 425px; height: 10px })html",
      {u8R"html(<div class=o rect="0 0 500 100"><div class=r rect="0 0 50 30"></div><div class=n)html"
       u8R"html( rect="100 0 400 0"><div class=f rect="100 30 425 10"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .o { float: left; width: 5)html"
      u8R"html(00px; height: 100px } .r { float: left; width: 100px; height: 30px } .n { margin)html"
      u8R"html(-left: 100px } .f { float: left; width: 425px; height: 10px })html",
      {u8R"html(<div class=o rect="0 0 500 100"><div class=r rect="0 0 100 30"></div><div class=)html"
       u8R"html(n rect="100 0 400 0"><div class=f rect="100 30 425 10"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .o { float: left; width: 5)html"
      u8R"html(00px; height: 100px } .r { float: left; width: 120px; height: 30px } .n { margin)html"
      u8R"html(-left: 100px } .f { float: left; width: 425px; height: 10px })html",
      {u8R"html(<div class=o rect="0 0 500 100"><div class=r rect="0 0 120 30"></div><div class=)html"
       u8R"html(n rect="100 0 400 0"><div class=f rect="100 30 425 10"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .o { float: left; width: 5)html"
      u8R"html(00px; height: 100px } .r { float: right; width: 50px; height: 30px } .n { margin)html"
      u8R"html(-right: 100px } .f { float: right; width: 360px; height: 10px })html",
      {u8R"html(<div class=o rect="0 0 500 100"><div class=r rect="450 0 50 30"></div><div class)html"
       u8R"html(=n rect="0 0 400 0"><div class=f rect="40 0 360 10"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .o { float: left; width: 5)html"
      u8R"html(00px; height: 100px } .r { float: right; width: 100px; height: 30px } .n { margi)html"
      u8R"html(n-right: 100px } .f { float: right; width: 360px; height: 10px })html",
      {u8R"html(<div class=o rect="0 0 500 100"><div class=r rect="400 0 100 30"></div><div clas)html"
       u8R"html(s=n rect="0 0 400 0"><div class=f rect="40 0 360 10"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .o { float: left; width: 5)html"
      u8R"html(00px; height: 100px } .r { float: right; width: 120px; height: 30px } .n { margi)html"
      u8R"html(n-right: 100px } .f { float: right; width: 360px; height: 10px })html",
      {u8R"html(<div class=o rect="0 0 500 100"><div class=r rect="380 0 120 30"></div><div clas)html"
       u8R"html(s=n rect="0 0 400 0"><div class=f rect="20 0 360 10"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .o { float: left; width: 5)html"
      u8R"html(00px; height: 100px } .r { float: right; width: 50px; height: 30px } .n { margin)html"
      u8R"html(-right: 100px } .f { float: right; width: 425px; height: 10px })html",
      {u8R"html(<div class=o rect="0 0 500 100"><div class=r rect="450 0 50 30"></div><div class)html"
       u8R"html(=n rect="0 0 400 0"><div class=f rect="-25 30 425 10"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .o { float: left; width: 5)html"
      u8R"html(00px; height: 100px } .r { float: right; width: 100px; height: 30px } .n { margi)html"
      u8R"html(n-right: 100px } .f { float: right; width: 425px; height: 10px })html",
      {u8R"html(<div class=o rect="0 0 500 100"><div class=r rect="400 0 100 30"></div><div clas)html"
       u8R"html(s=n rect="0 0 400 0"><div class=f rect="-25 30 425 10"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/10px 'Liberation Sans' } .o { float: left; width: 5)html"
      u8R"html(00px; height: 100px } .r { float: right; width: 120px; height: 30px } .n { margi)html"
      u8R"html(n-right: 100px } .f { float: right; width: 425px; height: 10px })html",
      {u8R"html(<div class=o rect="0 0 500 100"><div class=r rect="380 0 120 30"></div><div clas)html"
       u8R"html(s=n rect="0 0 400 0"><div class=f rect="-25 30 425 10"></div></div></div>)html"});
  }
}
