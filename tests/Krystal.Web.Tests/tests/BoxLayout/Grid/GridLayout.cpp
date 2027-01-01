#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/BoxLayout/BlockLayoutTestUtils.hpp"
#include "Krystal.Web.Tests/BoxLayout/LayoutTestUtils.hpp"
#include "Krystal.Web/BoxLayout/LayoutBoxTree.hpp"
#include "Krystal.Web/HTML/Elements/HTMLImageElement.hpp"
#include "Krystal.Web/Loader/Cache/CachedImage.hpp"

namespace krys::web::layout::tests
{
  TEST_CASE("BlockLayout: grid tracks match the render tree", "[Layout][BlockLayout][css-grid-2]")
  {
    // Fixed, percentage, flexible and intrinsic tracks, with gaps, sized by the items in them, spanning ones
    // too; items stretched across their areas by default.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { display: grid; width: 300px; margin-bottom: 10px; border: 1px solid } div { border: 1px "
      u8"solid }",
      u8R"html(<section style="grid-template-columns: 50px 20% 1fr 2fr"><div id=a>x</div><div id=b>xx</div><div id=c>xxx</div><div id=d>x</div><div id=e>xxxxx xx</div></section>)html"
      u8R"html(<section style="grid-template-columns: auto auto 1fr; gap: 5px 7px"><div id=f>xx xx</div><div id=g>xxx</div><div id=h style="grid-column: span 2">xxxxxxxxxx</div><div id=i>x</div></section>)html"
      u8R"html(<section style="grid-template-columns: min-content max-content minmax(30px, 1fr) fit-content(40px)"><div id=j>xx xx</div><div id=k>xx xx</div><div id=l>xx</div><div id=m>xxx xxx xxx</div></section>)html"
      u8R"html(<section style="grid-template-rows: 30px 1fr; height: 120px; grid-template-columns: 1fr 1fr"><div id=n>x</div><div id=o style="grid-row: 1 / 3">xx<br>xx</div><div id=p>x</div></section>)html"
      u8R"html(<section style="grid-template-columns: repeat(3, 60px); grid-auto-rows: 25px"><div id=q style="grid-column: 2; grid-row: 2">x</div><div id=r>x</div><div id=s style="grid-column: 1 / -1">x</div><div id=t style="grid-row: span 2">x<br>x<br>x</div></section>)html"
      u8R"html(<section style="grid-auto-flow: column; grid-template-rows: 20px 20px"><div id=u>x</div><div id=v>xx</div><div id=w>xxx</div></section>)html"
      u8R"html(<section style="grid-template-columns: 100px 100px; grid-auto-flow: row dense"><div id=x style="grid-column: span 2">x</div><div id=y style="grid-column: 2">x</div><div id=z>x</div></section>)html"));
    // Self and content alignment, and auto margins.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { display: grid; width: 300px; height: 100px; margin-bottom: 10px; grid-template-columns: "
      u8"100px 100px; grid-template-rows: 40px 40px } div { border: 1px solid }",
      u8R"html(<section><div id=a style="justify-self: start">x</div><div id=b style="justify-self: center; align-self: end">x</div><div id=c style="justify-self: end; align-self: center">x</div><div id=d style="margin: auto">x</div></section>)html"
      u8R"html(<section style="justify-content: center; align-content: end"><div id=e>x</div><div id=f style="margin-left: auto; margin-top: 5px">x</div></section>)html"
      u8R"html(<section style="justify-content: space-between; align-content: space-around; justify-items: start; align-items: start"><div id=g>x</div><div id=h>x</div><div id=i style="grid-column: span 2">x</div></section>)html"
      u8R"html(<section style="justify-content: space-evenly; align-content: stretch; grid-template-rows: auto auto; direction: rtl"><div id=j>x</div><div id=k>x</div><div id=l style="width: 30px; justify-self: end">x</div></section>)html"));
  }

  TEST_CASE("BlockLayout: grid placement by names and intrinsic grid widths match the render tree",
            "[Layout][BlockLayout][css-grid-2]")
  {
    // Shrink-to-fit grid containers take their columns' intrinsic sizes.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { width: 300px; margin-bottom: 10px } .g { display: grid; float: left; clear: left; border: "
      u8"1px solid; gap: 3px } div div { border: 1px solid }",
      u8R"html(<section><div id=a class=g style="grid-template-columns: auto 1fr 20px"><div>xx xxx</div><div>xxxx</div><div>x</div></div>)html"
      u8R"html(<div id=b class=g style="grid-template-columns: minmax(10px, max-content) fit-content(30px)"><div>xx xxx</div><div>xxxxxx xx</div></div>)html"
      u8R"html(<div id=c class=g><div style="grid-column: span 2">xxxxxxx</div><div>x</div><div>xx</div></div></section>)html"
      u8R"html(<section style="position: relative; height: 40px"><div id=d style="display: grid; position: absolute; grid-template-columns: 1fr 1fr"><div>xx xx</div><div>x</div></div></section>)html"));
    // Named lines and areas, and auto repeats.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { display: grid; width: 300px; margin-bottom: 10px; border: 1px solid } div { border: 1px "
      u8"solid }",
      u8R"html(<section style="grid-template-columns: [a] 50px [b c] 60px [d] 1fr [e]"><div id=a style="grid-column: b / e">x</div><div id=b style="grid-column: a">x</div><div id=c style="grid-column: c / span d">x</div></section>)html"
      u8R"html(<section style="grid-template-areas: 'head head' 'side main'; grid-template-columns: 80px 1fr"><div id=d style="grid-area: main">x</div><div id=e style="grid-area: head">x</div><div id=f style="grid-area: side">x</div><div id=g style="grid-column: main-start / main-end">x</div></section>)html"
      u8R"html(<section style="grid-template-columns: repeat(auto-fill, 70px); gap: 5px"><div id=h>x</div><div id=i>x</div><div id=j>x</div><div id=k>x</div><div id=l>x</div></section>)html"
      u8R"html(<section style="grid-template-columns: repeat(auto-fit, minmax(50px, 1fr))"><div id=m>x</div><div id=n>x</div></section>)html"
      u8R"html(<section style="grid-template-columns: 20px [x] repeat(auto-fill, [y] 40px) 30px; gap: 4px"><div id=o style="grid-column: y 2">x</div><div id=p style="grid-column: -2">x</div></section>)html"
      u8R"html(<section style="grid-template-rows: repeat(auto-fill, 20px); height: 70px; grid-auto-flow: column"><div id=q>x</div><div id=r>x</div><div id=s>x</div><div id=t>x</div></section>)html"
      u8R"html(<div style="width: 300px; margin-bottom: 10px"><div id=s4 style="display: grid; float: left; grid-auto-flow: column; grid-template-rows: repeat(auto-fill, 20px); height: 50px; border: 1px solid"><div>x</div><div>xx</div><div>x</div><div>xxx</div><div>x</div></div></div>)html"
      u8R"html(<div style="width: 300px; clear: left; margin-bottom: 10px"><div id=s5 style="display: grid; float: left; grid-auto-flow: column; grid-template-rows: repeat(auto-fill, 20px); min-height: 45px; border: 1px solid"><div>x</div><div>xx</div><div>x</div><div>xxx</div></div></div>)html"
      u8R"html(<section style="grid-template-columns: 20px repeat(auto-fit, 40px) 30px; gap: 6px; justify-content: space-between"><div id=u>x</div><div id=v style="grid-column: -2">x</div><div id=w style="grid-column: -3">x</div></section>)html"
      u8R"html(<section style="grid-template-rows: repeat(auto-fill, 25px); min-height: 60px; grid-auto-flow: column"><div id=x>x</div><div id=y>x</div><div id=z>x</div><div id=z1>x</div></section>)html"
      u8R"html(<div style="width: 300px; clear: left; margin-bottom: 10px"><div id=s6 style="display: grid; float: left; grid-template-columns: repeat(auto-fill, 30px); aspect-ratio: 2 / 1; min-height: 50px"><div>x</div><div>xx</div><div>x</div><div>x</div><div>x</div></div></div>)html"
      u8R"html(<div style="width: 300px; clear: left; margin-bottom: 10px"><div id=s7 style="display: grid; width: 90px; grid-template-columns: 30px 30px 30px; aspect-ratio: 3 / 1"><div>x<br>x<br>x</div><div>x</div><div>x</div><div>x<br>x<br>x<br>x</div></div></div>)html"));
  }

  TEST_CASE("BlockLayout: grid baselines match the render tree", "[Layout][BlockLayout][css-grid-2]")
  {
    // An inline grid sits on the line by its first row's first item, or one aligned by its baseline there;
    // a grid aligned by its baseline in a flex line by the same, and by its last row's for `last baseline`.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { width: 400px; margin-bottom: 10px } .g { display: inline-grid; grid-template-columns: "
      u8"40px 40px; border: 1px solid; vertical-align: baseline } .g > span { border: 1px solid }",
      u8R"html(<section>xx <span id=a class=g><span style="padding-top: 8px">x</span><span>xx<br>xx</span><span>x</span></span> xx)html"
      u8R"html( <span id=b class=g style="align-items: start"><span style="padding-top: 3px">x</span><span style="align-self: baseline; padding-top: 12px">x</span></span>)html"
      u8R"html( <span id=c class=g><span style="grid-column: 2; grid-row: 1">x</span><span style="grid-column: 1; grid-row: 1 / 3"></span></span>)html"
      u8R"html( <span id=d class=g style="grid-template-rows: 30px"><span style="overflow: hidden">x</span></span> xx</section>)html"
      u8R"html(<section style="display: flex; align-items: baseline"><div id=e style="display: grid; grid-template-columns: 30px 30px; margin-top: 5px"><div>x</div><div style="font-size: 20px">x</div><div>x</div></div>)html"
      u8R"html(<div id=f style="font-size: 30px">x</div><div id=g style="display: grid; align-self: last baseline"><div>x</div><div style="padding-bottom: 9px">x</div></div>)html"
      u8R"html(<div id=h style="display: grid; align-self: last baseline; grid-template-columns: 20px 20px"><div>x</div><div style="grid-row: 1 / 3">x<br>x<br>x</div><div style="padding-top: 2px">x</div></div></section>)html"));
  }

  TEST_CASE("BlockLayout: grid items aligned by their baselines match the render tree",
            "[Layout][BlockLayout][css-grid-2]")
  {
    // Items aligned by their first or last baselines in a row share them, which sizes auto rows; in a
    // column, by their margin boxes' starts or ends.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { display: grid; width: 300px; margin-bottom: 10px; border: 1px solid } div { border: 1px "
      u8"solid }",
      u8R"html(<section style="grid-template-columns: 60px 60px 60px; align-items: baseline"><div id=a style="padding-top: 10px">x</div><div id=b style="font-size: 30px">x</div><div id=c style="margin-top: 7px">x<br>x</div></section>)html"
      u8R"html(<section style="grid-template-columns: 60px 60px 60px; grid-template-rows: 80px; align-items: last baseline"><div id=d style="padding-bottom: 10px">x</div><div id=e>x<br>x</div><div id=f style="font-size: 25px">x</div></section>)html"
      u8R"html(<section style="grid-template-columns: auto auto 1fr"><div id=g style="align-self: baseline">x</div><div id=h style="align-self: baseline; font-size: 24px; padding-top: 4px">x</div><div id=i style="align-self: last baseline">x</div><div id=j style="align-self: baseline; grid-row: span 2">xx<br>xx</div><div id=k style="align-self: baseline; padding-top: 15px">x</div></section>)html"
      u8R"html(<section style="grid-template-columns: 100px; justify-items: baseline"><div id=l style="margin-left: 12px">x</div><div id=m>x</div><div id=n style="justify-self: last baseline; margin-right: 9px">x</div><div id=o style="justify-self: last baseline">xx</div></section>)html"
      u8R"html(<section style="grid-template-columns: auto auto; justify-items: baseline"><div id=p style="margin-left: 20px">x</div><div id=q>xxx</div><div id=r>x</div><div id=s style="direction: rtl; margin-right: 6px">x</div></section>)html"
      u8R"html(<section style="grid-template-columns: 60px 60px; align-items: baseline"><div id=t></div><div id=u style="height: 30px"></div><div id=v style="height: 50%">x</div><div id=w>x</div></section>)html"
      u8R"html(<section style="grid-template-columns: 60px 60px 60px; align-items: baseline; height: 100px"><div id=x style="height: 30%; padding-top: 6px"></div><div id=y style="padding-top: 20px">x</div><div id=z style="font-size: 26px">x</div></section>)html"));
  }

  TEST_CASE("BlockLayout: absolutely positioned grid children match the render tree",
            "[Layout][BlockLayout][css-grid-2]")
  {
    // A positioned grid is its absolutely positioned children's containing block: each's is its grid area,
    // or the padding box's edge where a line is auto or outside the grid. A static grid's are placed at its
    // content box's start.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { display: grid; position: relative; width: 300px; margin-bottom: 10px; padding: 5px 7px; "
      u8"border: 2px solid; grid-template-columns: 50px 1fr 80px; grid-template-rows: 30px 40px; gap: 4px "
      u8"6px } i { position: absolute; border: 1px solid }",
      u8R"html(<section><div id=a>x</div><i id=b style="grid-area: 2 / 2; inset: 0">x</i><i id=c style="grid-column: 1 / 3; grid-row: 1; right: 0">x</i>)html"
      u8R"html(<i id=d style="grid-column: 2 / auto; top: 3px; left: 4px; width: 50%; height: 50%">x</i><i id=e style="grid-row: 3; grid-column: 8">x</i><i id=f>x</i></section>)html"
      u8R"html(<section style="justify-content: center; align-content: space-between; height: 120px; grid-template-columns: 50px 50px"><i id=g style="grid-column: 1 / 2; grid-row: 1 / 2; inset: 0"></i><i id=h style="grid-column: 2; grid-row: 2; bottom: 0; right: 0">x</i></section>)html"
      u8R"html(<section style="height: 60px; grid-template-rows: 1fr"><i id=q style="justify-self: center; align-self: end">x</i><i id=r style="grid-column: 2; justify-self: stretch; align-self: stretch; margin: 3px auto"></i><i id=s style="grid-column: 3; justify-self: end; margin-right: 4px; top: 5px">x</i></section>)html"
      u8R"html(<section style="grid-template-areas: 'p q r' 's t u'"><i id=l style="grid-area: t; inset: 2px">x</i><i id=m style="grid-column: q-start / u-end; grid-row: auto / s; left: 0; top: 0">x</i></section>)html"
      u8R"html(<div style="position: relative; padding: 3px"><section style="position: static"><div id=n>x</div><i id=o>x</i><i id=p style="grid-area: 2 / 2; left: 10px">x</i></section></div>)html"));
  }

  TEST_CASE("BlockLayout: absolutely positioned children of right-to-left grids",
            "[Layout][BlockLayout][css-grid-2]")
  {
    // A right-to-left grid's columns run from the right for its absolutely positioned children's grid areas
    // too, an auto end line at the left padding edge, and their self alignment's start is on the right. (The
    // render tree places their areas from the left.)
    ResolverFixture fixture {
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } section { display: grid; position: relative; )html"
      u8R"html(direction: rtl; width: 300px; padding: 5px 7px; border: 2px solid; grid-template-columns: 50px 1fr 80px; )html"
      u8R"html(grid-template-rows: 30px 40px; gap: 4px 6px } i { position: absolute; height: 10px }</style>)html"
      u8R"html(<body><section><i style="grid-column: 1; grid-row: 2; left: 0; top: 0; width: 10px"></i>)html"
      u8R"html(<i style="grid-column: 2 / -1; inset: 0; height: auto"></i><i style="grid-column: 1; grid-row: 2; width: 12px"></i>)html"
      u8R"html(<i style="grid-column: 1; grid-row: 1; justify-self: center; width: 12px"></i><i style="grid-column: 2; grid-row: 2; justify-self: end; width: 12px"></i>)html"
      u8R"html(<i style="grid-column: 3; grid-row: 1; justify-self: start; margin-right: 3px; width: 12px"></i></section>)html"};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);

    CHECK(DumpFragmentTree(LayoutBoxTree(tree, BlockLayoutViewportSize), tree)
          == u8"(initial containing block) at (0,0) size 800x600\n"
             u8"  html at (0,0) size 800x88\n"
             u8"    body at (0,0) size 800x88\n"
             u8"      section at (0,0) size 318x88\n"
             u8"        i at (2,41) size 10x10\n"
             u8"        i at (9,2) size 244x84\n"
             u8"        i at (297,41) size 12x10\n"
             u8"        i at (149.5,7) size 12x10\n"
             u8"        i at (2,41) size 12x10\n"
             u8"        i at (74,7) size 12x10\n");
  }

  TEST_CASE("BlockLayout: replaced grid items match the render tree", "[Layout][BlockLayout][css-grid-2]")
  {
    // An image sits at its area's start at its natural size, its width or height carried through its ratio,
    // unless its self alignment stretches it; it sizes auto tracks by its own size.
    LoaderFixture loader;
    loader.Strategy.Resources[u8"file:///image.png"] = Span<const uint8>(BlockLayoutTestPNG);
    PageInFrameFixture fixture(
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } section { display: grid; width: 200px; margin-bottom: 10px })html"
      u8R"html( img { border: 1px solid }</style>)html"
      u8R"html(<section style="grid-template-columns: 50px auto 1fr; grid-template-rows: 40px"><img id=a src="file:///image.png"><img id=b src="file:///image.png" style="width: 20px">)html"
      u8R"html(<img id=c src="file:///image.png" style="height: 15px; justify-self: end; align-self: center"></section>)html"
      u8R"html(<section style="grid-template-columns: 60px 60px; grid-template-rows: 30px"><img id=d src="file:///image.png" style="justify-self: stretch"><img id=e src="file:///image.png" style="align-self: stretch; justify-self: stretch"></section>)html"
      u8R"html(<section style="grid-template-columns: auto auto"><img id=f src="file:///image.png" style="width: 50%"><img id=g src="file:///image.png" style="max-width: 5px; margin: 3px"></section>)html"
      u8R"html(<section style="grid-template-columns: min-content 1fr min-content"><img id=h src="file:///image.png" style="width: 50%"><div>x</div><img id=i src="file:///image.png" style="max-width: 80%"></section>)html",
      SizeI(800, 600));
    (void)fixture.Document->UpdateLayout();
    RunNetworkingTasks();
    (void)fixture.Document->UpdateLayout();
    auto *cachedImage = Downcast<HTMLImageElement>(fixture.ById(u8"a")).GetCachedImage();
    REQUIRE(cachedImage);
    REQUIRE(cachedImage->HasImage());

    auto tree = BoxTree::Build(*fixture.Document);
    CheckFragmentsMatchRenderTree(LayoutBoxTree(tree, BlockLayoutViewportSize), LayoutPoint {}, tree);
  }

  TEST_CASE("BlockLayout: table and aspect-ratio grid items match the render tree",
            "[Layout][BlockLayout][css-grid-2]")
  {
    // A table is as wide as its columns within its area unless it's stretched; a box with a ratio takes its
    // height from its width in its area, or its width from a definite height, unless it's stretched
    // explicitly. (The render tree counts a stretched table's top border twice.)
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { display: grid; width: 300px; margin-bottom: 10px } table { border-spacing: 2px } td { "
      u8"padding: 0 }",
      u8R"html(<section style="grid-template-columns: 100px auto"><table id=a><tr><td>xx xx</td><td>x</td></tr></table><table id=b style="justify-self: center"><tr><td>x</td></tr></table></section>)html"
      u8R"html(<section style="grid-template-columns: 20px 1fr; grid-template-rows: 50px"><table id=c><tr><td>xxxx</td></tr></table><table id=d style="width: 100%; border: 2px solid; border-top: 0"><tr><td>x</td></tr><tr><td>x</td></tr></table></section>)html"
      u8R"html(<section style="grid-template-columns: 80px 80px 80px"><div id=e style="aspect-ratio: 2"></div><div id=f style="aspect-ratio: 1; justify-self: start">xx</div><div id=g style="aspect-ratio: 4; align-self: start"></div></section>)html"
      u8R"html(<section style="grid-template-columns: 80px auto; grid-template-rows: 30px"><div id=h style="aspect-ratio: 2"></div><div id=i style="aspect-ratio: 1 / 2; height: 20px"></div></section>)html"));
  }

  TEST_CASE("BlockLayout: grid items with percentage margins and padding match the render tree",
            "[Layout][BlockLayout][css-grid-2]")
  {
    // Percentages of an item's margins and padding are of its grid area's width once its columns are sized,
    // and count as 0 in its contributions to them. (The render tree's preferred widths resolve percentages
    // of padding against a grid area from an earlier layout, if there was one.)
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { display: grid; width: 300px; margin-bottom: 10px } div { border: 1px solid }",
      u8R"html(<section style="grid-template-columns: 100px 200px"><div id=a style="margin: 10%">x</div><div id=b style="padding: 5% 10%">x</div></section>)html"
      u8R"html(<section style="grid-template-columns: auto auto"><div id=c style="margin-left: 10%">xx</div><div id=d style="padding-left: 20%">xxx</div></section>)html"
      u8R"html(<section style="grid-template-columns: 1fr 2fr"><div id=e style="margin: 5%">xx xx</div><div id=f style="padding: 5%">x</div></section>)html"
      u8R"html(<section style="grid-template-columns: min-content max-content"><div id=g style="margin-right: 50%">xx xx</div><div id=h>x</div></section>)html"
      u8R"html(<section style="grid-template-columns: 150px; grid-template-rows: auto"><div id=i style="margin-top: 10%; padding-bottom: 10%">x</div></section>)html"));
  }

  TEST_CASE("BlockLayout: grid scroll containers match the render tree", "[Layout][BlockLayout][css-grid-2]")
  {
    // A grid that clips its overflow scrolls over its tracks and items, its end padding below them, and as
    // far past its start edges as its content alignment pushes them.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { display: grid; width: 200px; height: 60px; padding: 4px 6px; margin-bottom: 10px; "
      u8"overflow: auto } div { border: 1px solid }",
      u8R"html(<section id=s1 style="grid-template-columns: 150px 150px; grid-template-rows: 50px 50px"><div id=a>x</div><div id=b>x</div><div id=c>x</div></section>)html"
      u8R"html(<section id=s2 style="grid-template-columns: 250px; grid-auto-rows: 40px; justify-content: end; align-content: end"><div id=d>x</div><div id=e>x</div></section>)html"
      u8R"html(<section id=s3 style="grid-template-columns: 300px; justify-content: center; overflow: hidden"><div id=f style="margin-left: 20px">x</div></section>)html"
      u8R"html(<section id=s4 style="grid-template-columns: 100px 100px; direction: rtl; overflow-x: scroll"><div id=g style="width: 150px">x</div><div id=h>x</div></section>)html"
      u8R"html(<section id=s5 style="grid-template-columns: 100px; overflow: auto"><div id=i style="height: 100px; margin-bottom: 15px">x</div></section>)html"));
  }

  TEST_CASE("BlockLayout: subgrids match the render tree", "[Layout][BlockLayout][css-grid-2]")
  {
    // A subgrid's tracks are its parent's over its area, less its margins, borders and padding at its edges,
    // and its items size them.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { display: grid; width: 300px; margin-bottom: 10px; border: 1px solid } div { border: 1px "
      u8"solid } .s { display: grid; grid-template-columns: subgrid; grid-column: 1 / -1 }",
      u8R"html(<section style="grid-template-columns: auto auto auto"><div id=a>x</div><div id=b>xx</div><div id=c>x</div><div id=s1 class=s><div id=d>xxxx</div><div id=e>x</div><div id=f>xxx</div></div></section>)html"
      u8R"html(<section style="grid-template-columns: 50px 1fr 2fr; gap: 10px"><div id=s2 class=s style="padding: 0 5px; margin-left: 3px"><div id=g>x</div><div id=h>x</div><div id=i>x</div><div id=j>x</div></div></section>)html"
      u8R"html(<section style="grid-template-columns: min-content 1fr; column-gap: 8px"><div id=s3 class=s style="column-gap: 2px; border-left-width: 20px"><div id=k>xx xx</div><div id=l>x</div></div><div id=m>x</div></section>)html"));
    // Rows, both axes, subgrids in subgrids, inherited line names, and right-to-left grids.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { display: grid; width: 300px; margin-bottom: 10px; border: 1px solid } div { border: 1px "
      u8"solid } .r { display: grid; grid-template-rows: subgrid; grid-row: span 3 } .b { display: grid; "
      u8"grid-template: subgrid / subgrid } .s { display: grid; grid-template-columns: subgrid; grid-column: "
      u8"1 / -1 }",
      u8R"html(<section style="grid-template-columns: 1fr 1fr; grid-auto-rows: auto"><div id=s1 class=r><div id=a>x</div><div id=b>xx<br>xx</div><div id=c>x</div></div><div id=s2 class=r style="padding-top: 6px"><div id=d>x<br>x<br>x</div><div id=e>x</div><div id=f>x</div></div></section>)html"
      u8R"html(<section style="grid-template-columns: auto 50px auto; grid-template-rows: auto auto; gap: 4px"><div id=s3 class=b style="grid-column: 1 / 4; grid-row: 1 / 3; padding: 3px"><div id=g>xxx</div><div id=h class=b style="grid-column: 2 / 4"><div id=i>x</div><div id=j>xxxxx</div></div><div id=k style="grid-row: 2">xx<br>xx</div></div></section>)html"
      u8R"html(<section style="grid-template-columns: [a] 40px [b] auto [c] auto [d]"><div id=s4 class=s style="grid-column: b / d; grid-template-columns: subgrid [x] [y]"><div id=l style="grid-column: b">x</div><div id=m style="grid-column: x">xx</div></div></section>)html"
      u8R"html(<section style="grid-template-columns: 30px auto 60px; direction: rtl"><div id=s5 class=s style="padding-right: 4px"><div id=n>xxx</div><div id=o>x</div><div id=p style="direction: ltr">xx</div></div></section>)html"
      u8R"html(<section style="grid-template-columns: 30px auto 60px"><div id=s6 class=s style="direction: rtl; margin-left: 5px"><div id=q>xxx</div><div id=r>x</div><div id=s>xx</div></div></section>)html"
      u8R"html(<section style="grid-template-columns: 50px 1fr; width: 200px"><div id=s7 class=r style="grid-template-columns: 1fr 1fr; padding: 0 4px"><div id=t>xx xx</div><div id=u>x</div><div id=v style="grid-row: 2">xx xx xx</div></div><div id=w>xxx</div></section>)html"
      u8R"html(<section style="grid-template-columns: auto auto auto; justify-content: start"><div id=s8 class=s style="padding: 0 10px; border-right-width: 6px"><div id=x style="grid-column: 2">x</div></div></section>)html"
      u8R"html(<section style="grid-template-columns: auto auto 60px; justify-content: start"><div id=s9 class=s style="direction: rtl"><div id=y>xxx</div><div id=z>x</div><div id=z2>xx</div></div></section>)html"
      u8R"html(<section style="grid-template-columns: 100px auto 100px"><div id=s10 class=s style="padding: 0 5% 0 10%; margin-right: 4%"><div id=a2>x</div><div id=b2>xx</div><div id=c2>x</div></div></section>)html"
      u8R"html(<section style="grid-template-columns: 1fr 1fr; grid-auto-rows: auto"><div id=s11 class=r style="padding-top: 10%; margin-bottom: 5%"><div id=d2>x</div><div id=e2>x</div><div id=f2>x</div></div><div id=g2>xx<br>xx</div></section>)html"
      u8R"html(<section style="grid-template-columns: 1fr"><div id=s12 class=r style="grid-row: span 2; grid-template-columns: repeat(auto-fill, 50px)"><div id=h2>x</div><div id=i2>x<br>x<br>x</div><div id=j2>x</div><div id=k2>x</div><div id=l2>x</div><div id=m2>x</div><div id=n2>x</div></div></section>)html"));
  }

  TEST_CASE("BlockLayout: masonry containers match the render tree", "[Layout][BlockLayout][css-grid-3]")
  {
    // Items go to the shortest track, within the tolerance, below the items before them, or where their
    // style places them; the grid axis's tracks are sized by the items that may go in them.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { display: grid-lanes; width: 300px; margin-bottom: 10px; border: 1px solid } div { border: "
      u8"1px solid }",
      u8R"html(<section style="grid-template-columns: 50px 50px"><div id=a style="height: 60px">x</div><div id=b>x</div><div id=c>x</div><div id=d>x</div></section>)html"
      u8R"html(<section style="grid-template-columns: auto auto 1fr; gap: 4px 6px"><div id=e>xx xx</div><div id=f>xxxx</div><div id=g style="grid-column: span 2">x</div><div id=h style="grid-column: 3">x<br>x</div><div id=i>xxx</div></section>)html"
      u8R"html(<section style="grid-template-columns: repeat(3, 40px); fit-tolerance: infinite"><div id=j style="height: 40px">x</div><div id=k>x</div><div id=l>x</div><div id=m>x</div><div id=n>x</div></section>)html"
      u8R"html(<section style="grid-template-columns: repeat(3, 40px); fit-tolerance: 0"><div id=o style="height: 25px">x</div><div id=p style="height: 15px">x</div><div id=q>x</div><div id=r>x</div></section>)html"
      u8R"html(<section style="grid-template-columns: repeat(auto-fill, 70px); height: 80px; align-content: center"><div id=s>x</div><div id=t>xx</div><div id=u style="order: -1">xxx</div></section>)html"
      u8R"html(<section style="grid-template-columns: min-content 1fr; float: left; width: auto"><div id=v>xx xx</div><div id=w>xxx</div><div id=x>x</div></section>)html"
      u8R"html(<section style="grid-auto-flow: column; grid-template-rows: 30px 30px; clear: left"><div id=y style="width: 40px">x</div><div id=z>x</div><div id=a2>x</div></section>)html"));
    // Intrinsic widths along masonry columns, `auto-fit` as `auto-fill`, subgrids in the
    // grid axis, baselines, absolutely positioned children, scroll containers and margins.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { display: grid-lanes; width: 300px; margin-bottom: 10px; border: 1px solid } div { border: "
      u8"1px solid }",
      u8R"html(<section id=s1 style="grid-auto-flow: column; grid-template-rows: 20px 20px; float: left; width: auto"><div id=a>xx</div><div id=b>xxxx</div><div id=c>x</div></section>)html"
      u8R"html(<div style="width: 20px; clear: left"><section id=s9 style="grid-auto-flow: column; grid-template-rows: 20px 20px; float: left; width: auto"><div id=y>xx</div><div id=z>xxxx</div><div id=a2>x xx</div></section></div>)html"
      u8R"html(<section id=s3 style="clear: left; grid-template-columns: repeat(auto-fit, 60px); justify-content: center"><div id=f>x</div><div id=g>x</div></section>)html"
      u8R"html(<section id=s4 style="grid-template-columns: 40px auto 40px"><div id=h>x</div><div id=i style="display: grid; grid-template-columns: subgrid; grid-template-rows: subgrid; grid-column: span 2"><div id=j>xxx</div><div id=k>x</div></div><div id=l>x</div></section>)html"
      u8R"html(<p style="margin: 0 0 10px">a <section id=s5 style="display: inline-grid-lanes; width: 60px; grid-template-columns: 1fr 1fr; vertical-align: baseline"><div id=m>x<br>x</div><div id=n>x</div></section> b</p>)html"
      u8R"html(<section id=s6 style="grid-template-columns: 50px 50px; position: relative"><div id=o>x</div><div id=p style="position: absolute; grid-column: 2; top: 0">x</div><div id=q>x</div></section>)html"
      u8R"html(<section id=s7 style="grid-template-columns: 100px 100px; height: 30px; overflow: auto"><div id=r style="height: 50px">x</div><div id=s>x</div><div id=t>x</div></section>)html"
      u8R"html(<section id=s8 style="grid-template-columns: 80px 80px; row-gap: 7px"><div id=u style="margin: 5px 3px">x</div><div id=v style="margin-top: 10px">x</div><div id=w style="margin: 0 auto">x</div><div id=x style="justify-self: end">x</div></section>)html"));
  }

  TEST_CASE("BlockLayout: content alignment along masonry columns", "[Layout][BlockLayout][css-grid-3]")
  {
    // `justify-content` aligns the items along masonry columns by what they take of the container. (The
    // render tree aligns them by the space the columns' gaps leave, as if they took none.)
    ResolverFixture fixture {
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } section { display: grid-lanes; width: 300px; )html"
      u8R"html(grid-auto-flow: column; grid-template-rows: 20px; justify-content: center } div { width: 10px; )html"
      u8R"html(height: 10px }</style><body><section><div></div><div style="width: 20px"></div></section>)html"};
    (void)fixture.Document->UpdateStyleIfNeeded();
    auto tree = BoxTree::Build(*fixture.Document);

    CHECK(DumpFragmentTree(LayoutBoxTree(tree, BlockLayoutViewportSize), tree)
          == u8"(initial containing block) at (0,0) size 800x600\n"
             u8"  html at (0,0) size 800x20\n"
             u8"    body at (0,0) size 800x20\n"
             u8"      section at (0,0) size 300x20\n"
             u8"        div at (135,0) size 10x10\n"
             u8"        div at (145,0) size 20x10\n");
  }

  TEST_CASE("BlockLayout: repeated tracks fill a contained size",
            "[Layout][BlockLayout][css-grid-2:auto-repeat]")
  {
    // A grid with size containment repeats its tracks to fit its explicit size, no further.
    CheckBlockLayoutScenes(
      u8R"html(.g { display: grid; contain: size; contain-intrinsic-size: 70px 80px; width: )html"
      u8R"html(max-content; gap: 5px } .g > div { height: 100% })html",
      {u8R"html(<div class=g style="grid-template: repeat(auto-fit, 10px) / 3fr 4fr"><div></div>)html"
       u8R"html(<div></div><div></div><div></div><div></div><div></div></div>)html",
       u8R"html(<div class=g style="grid-template: 1fr 2fr / repeat(auto-fit, 15px)"><div></div>)html"
       u8R"html(<div></div><div></div><div></div><div></div><div></div></div>)html"});
  }

  TEST_CASE("BlockLayout: static positions in grids follow their alignment",
            "[Layout][BlockLayout][css-grid-2:static-position][css-position-3:resolving-insets]")
  {
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: center; justify-self: center })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="66 46 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; align-items: center; justify-items: center )html"
      u8R"html(} .a { position: absolute; width: 30px; height: 20px; margin: 1px 2px 3px 4px;  )html"
      u8R"html(})html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="66 46 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: end; justify-self: end })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="108 79 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; align-items: end; justify-items: end } .a {)html"
      u8R"html( position: absolute; width: 30px; height: 20px; margin: 1px 2px 3px 4px;  })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="108 79 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: flex-end; justify-self: flex-en)html"
      u8R"html(d })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="108 79 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; align-items: flex-end; justify-items: flex-)html"
      u8R"html(end } .a { position: absolute; width: 30px; height: 20px; margin: 1px 2px 3px 4p)html"
      u8R"html(x;  })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="108 79 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: self-end; justify-self: self-en)html"
      u8R"html(d })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="108 79 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; align-items: self-end; justify-items: self-)html"
      u8R"html(end } .a { position: absolute; width: 30px; height: 20px; margin: 1px 2px 3px 4p)html"
      u8R"html(x;  })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="108 79 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: self-start; justify-self: self-)html"
      u8R"html(start })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 13 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; align-items: self-start; justify-items: sel)html"
      u8R"html(f-start } .a { position: absolute; width: 30px; height: 20px; margin: 1px 2px 3p)html"
      u8R"html(x 4px;  })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 13 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: stretch; justify-self: stretch )html"
      u8R"html(})html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 13 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; align-items: stretch; justify-items: stretc)html"
      u8R"html(h } .a { position: absolute; width: 30px; height: 20px; margin: 1px 2px 3px 4px;)html"
      u8R"html(  })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 13 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: baseline; justify-self: baselin)html"
      u8R"html(e })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 13 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; align-items: baseline; justify-items: basel)html"
      u8R"html(ine } .a { position: absolute; width: 30px; height: 20px; margin: 1px 2px 3px 4p)html"
      u8R"html(x;  })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 13 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: last baseline; justify-self: la)html"
      u8R"html(st baseline })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="108 79 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; align-items: last baseline; justify-items: )html"
      u8R"html(last baseline } .a { position: absolute; width: 30px; height: 20px; margin: 1px )html"
      u8R"html(2px 3px 4px;  })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="108 79 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: normal; justify-self: normal })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 13 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; align-items: normal; justify-items: normal )html"
      u8R"html(} .a { position: absolute; width: 30px; height: 20px; margin: 1px 2px 3px 4px;  )html"
      u8R"html(})html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 13 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; justify-self: left })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 13 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; direction: rtl } .a { position: absolute; w)html"
      u8R"html(idth: 30px; height: 20px; margin: 1px 2px 3px 4px; justify-self: left })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 13 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; justify-self: right })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="108 13 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; direction: rtl } .a { position: absolute; w)html"
      u8R"html(idth: 30px; height: 20px; margin: 1px 2px 3px 4px; justify-self: right })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="108 13 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; direction: rtl } .a { position: absolute; w)html"
      u8R"html(idth: 30px; height: 20px; margin: 1px 2px 3px 4px; align-self: normal; justify-s)html"
      u8R"html(elf: normal })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="108 13 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; direction: rtl } .a { position: absolute; w)html"
      u8R"html(idth: 30px; height: 20px; margin: 1px 2px 3px 4px; align-self: center; justify-s)html"
      u8R"html(elf: center })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="66 46 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; direction: rtl } .a { position: absolute; w)html"
      u8R"html(idth: 30px; height: 20px; margin: 1px 2px 3px 4px; align-self: end; justify-self)html"
      u8R"html(: end })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 79 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; direction: rtl } .a { position: absolute; w)html"
      u8R"html(idth: 30px; height: 20px; margin: 1px 2px 3px 4px; align-self: self-end; justify)html"
      u8R"html(-self: self-end })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 79 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; direction: rtl } .a { position: absolute; w)html"
      u8R"html(idth: 30px; height: 20px; margin: 1px 2px 3px 4px; align-self: self-start; justi)html"
      u8R"html(fy-self: self-start })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="108 13 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; direction: rtl } .a { position: absolute; w)html"
      u8R"html(idth: 30px; height: 20px; margin: 1px 2px 3px 4px; align-self: last baseline; ju)html"
      u8R"html(stify-self: last baseline })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 79 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; writing-mode: vertical-rl } .a { position: )html"
      u8R"html(absolute; width: 30px; height: 20px; margin: 1px 2px 3px 4px; align-self: normal)html"
      u8R"html(; justify-self: normal })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="108 13 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; writing-mode: vertical-rl } .a { position: )html"
      u8R"html(absolute; width: 30px; height: 20px; margin: 1px 2px 3px 4px; align-self: center)html"
      u8R"html(; justify-self: center })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="66 46 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; writing-mode: vertical-rl } .a { position: )html"
      u8R"html(absolute; width: 30px; height: 20px; margin: 1px 2px 3px 4px; align-self: end; j)html"
      u8R"html(ustify-self: end })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 79 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; writing-mode: vertical-rl } .a { position: )html"
      u8R"html(absolute; width: 30px; height: 20px; margin: 1px 2px 3px 4px; align-self: self-e)html"
      u8R"html(nd; justify-self: self-end })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 79 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; writing-mode: vertical-rl } .a { position: )html"
      u8R"html(absolute; width: 30px; height: 20px; margin: 1px 2px 3px 4px; align-self: self-s)html"
      u8R"html(tart; justify-self: self-start })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="108 13 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; writing-mode: vertical-rl } .a { position: )html"
      u8R"html(absolute; width: 30px; height: 20px; margin: 1px 2px 3px 4px; align-self: last b)html"
      u8R"html(aseline; justify-self: last baseline })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 79 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; writing-mode: vertical-lr } .a { position: )html"
      u8R"html(absolute; width: 30px; height: 20px; margin: 1px 2px 3px 4px; align-self: normal)html"
      u8R"html(; justify-self: normal })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 13 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; writing-mode: vertical-lr } .a { position: )html"
      u8R"html(absolute; width: 30px; height: 20px; margin: 1px 2px 3px 4px; align-self: center)html"
      u8R"html(; justify-self: center })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="66 46 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; writing-mode: vertical-lr } .a { position: )html"
      u8R"html(absolute; width: 30px; height: 20px; margin: 1px 2px 3px 4px; align-self: end; j)html"
      u8R"html(ustify-self: end })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="108 79 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; writing-mode: vertical-lr } .a { position: )html"
      u8R"html(absolute; width: 30px; height: 20px; margin: 1px 2px 3px 4px; align-self: self-e)html"
      u8R"html(nd; justify-self: self-end })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="108 79 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; writing-mode: vertical-lr } .a { position: )html"
      u8R"html(absolute; width: 30px; height: 20px; margin: 1px 2px 3px 4px; align-self: self-s)html"
      u8R"html(tart; justify-self: self-start })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 13 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; writing-mode: vertical-lr } .a { position: )html"
      u8R"html(absolute; width: 30px; height: 20px; margin: 1px 2px 3px 4px; align-self: last b)html"
      u8R"html(aseline; justify-self: last baseline })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="108 79 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; writing-mode: vertical-lr; direction: rtl })html"
      u8R"html( .a { position: absolute; width: 30px; height: 20px; margin: 1px 2px 3px 4px; al)html"
      u8R"html(ign-self: normal; justify-self: normal })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 79 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; writing-mode: vertical-lr; direction: rtl })html"
      u8R"html( .a { position: absolute; width: 30px; height: 20px; margin: 1px 2px 3px 4px; al)html"
      u8R"html(ign-self: center; justify-self: center })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="66 46 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; writing-mode: vertical-lr; direction: rtl })html"
      u8R"html( .a { position: absolute; width: 30px; height: 20px; margin: 1px 2px 3px 4px; al)html"
      u8R"html(ign-self: end; justify-self: end })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="108 13 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; writing-mode: vertical-lr; direction: rtl })html"
      u8R"html( .a { position: absolute; width: 30px; height: 20px; margin: 1px 2px 3px 4px; al)html"
      u8R"html(ign-self: self-end; justify-self: self-end })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="108 13 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; writing-mode: vertical-lr; direction: rtl })html"
      u8R"html( .a { position: absolute; width: 30px; height: 20px; margin: 1px 2px 3px 4px; al)html"
      u8R"html(ign-self: self-start; justify-self: self-start })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 79 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; writing-mode: vertical-lr; direction: rtl })html"
      u8R"html( .a { position: absolute; width: 30px; height: 20px; margin: 1px 2px 3px 4px; al)html"
      u8R"html(ign-self: last baseline; justify-self: last baseline })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="108 13 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; writing-mode: sideways-lr } .a { position: )html"
      u8R"html(absolute; width: 30px; height: 20px; margin: 1px 2px 3px 4px; align-self: normal)html"
      u8R"html(; justify-self: normal })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 79 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; writing-mode: sideways-lr } .a { position: )html"
      u8R"html(absolute; width: 30px; height: 20px; margin: 1px 2px 3px 4px; align-self: center)html"
      u8R"html(; justify-self: center })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="66 46 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; writing-mode: sideways-lr } .a { position: )html"
      u8R"html(absolute; width: 30px; height: 20px; margin: 1px 2px 3px 4px; align-self: end; j)html"
      u8R"html(ustify-self: end })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="108 13 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; writing-mode: sideways-lr } .a { position: )html"
      u8R"html(absolute; width: 30px; height: 20px; margin: 1px 2px 3px 4px; align-self: self-e)html"
      u8R"html(nd; justify-self: self-end })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="108 13 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; writing-mode: sideways-lr } .a { position: )html"
      u8R"html(absolute; width: 30px; height: 20px; margin: 1px 2px 3px 4px; align-self: self-s)html"
      u8R"html(tart; justify-self: self-start })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 79 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; writing-mode: sideways-lr } .a { position: )html"
      u8R"html(absolute; width: 30px; height: 20px; margin: 1px 2px 3px 4px; align-self: last b)html"
      u8R"html(aseline; justify-self: last baseline })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="108 13 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: normal; justify-self: normal; d)html"
      u8R"html(irection: rtl })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 13 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: center; justify-self: center; d)html"
      u8R"html(irection: rtl })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="66 46 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: self-end; justify-self: self-en)html"
      u8R"html(d; direction: rtl })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 79 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: self-start; justify-self: self-)html"
      u8R"html(start; direction: rtl })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="108 13 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: last baseline; justify-self: la)html"
      u8R"html(st baseline; direction: rtl })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="108 79 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: baseline; justify-self: baselin)html"
      u8R"html(e; direction: rtl })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 13 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: normal; justify-self: normal; w)html"
      u8R"html(riting-mode: vertical-rl })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 13 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: center; justify-self: center; w)html"
      u8R"html(riting-mode: vertical-rl })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="66 46 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: self-end; justify-self: self-en)html"
      u8R"html(d; writing-mode: vertical-rl })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 79 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: self-start; justify-self: self-)html"
      u8R"html(start; writing-mode: vertical-rl })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="108 13 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: last baseline; justify-self: la)html"
      u8R"html(st baseline; writing-mode: vertical-rl })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="108 79 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: baseline; justify-self: baselin)html"
      u8R"html(e; writing-mode: vertical-rl })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 13 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: normal; justify-self: normal; w)html"
      u8R"html(riting-mode: vertical-lr })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 13 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: center; justify-self: center; w)html"
      u8R"html(riting-mode: vertical-lr })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="66 46 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: self-end; justify-self: self-en)html"
      u8R"html(d; writing-mode: vertical-lr })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="108 79 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: self-start; justify-self: self-)html"
      u8R"html(start; writing-mode: vertical-lr })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 13 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: last baseline; justify-self: la)html"
      u8R"html(st baseline; writing-mode: vertical-lr })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="108 79 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: baseline; justify-self: baselin)html"
      u8R"html(e; writing-mode: vertical-lr })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 13 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: normal; justify-self: normal; w)html"
      u8R"html(riting-mode: vertical-rl; direction: rtl })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 13 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: center; justify-self: center; w)html"
      u8R"html(riting-mode: vertical-rl; direction: rtl })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="66 46 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: self-end; justify-self: self-en)html"
      u8R"html(d; writing-mode: vertical-rl; direction: rtl })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 13 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: self-start; justify-self: self-)html"
      u8R"html(start; writing-mode: vertical-rl; direction: rtl })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="108 79 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: last baseline; justify-self: la)html"
      u8R"html(st baseline; writing-mode: vertical-rl; direction: rtl })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="108 79 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: baseline; justify-self: baselin)html"
      u8R"html(e; writing-mode: vertical-rl; direction: rtl })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 13 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 200px; h)html"
      u8R"html(eight: 150px; align-self: center; justify-self: center })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="-20 -18 200 150"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 200px; h)html"
      u8R"html(eight: 150px; align-self: end; justify-self: end })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="-60 -48 200 150"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 200px; h)html"
      u8R"html(eight: 150px; align-self: safe center; justify-self: safe center })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="0 7 200 150"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 200px; h)html"
      u8R"html(eight: 150px; align-self: safe end; justify-self: safe end })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="0 7 200 150"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 200px; h)html"
      u8R"html(eight: 150px; align-self: unsafe end; justify-self: unsafe end })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="-60 -48 200 150"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; grid-template: 30px 1fr / 40px 1fr } .a { p)html"
      u8R"html(osition: absolute; width: 30px; height: 20px; margin: 1px 2px 3px 4px; grid-area)html"
      u8R"html(: 2 / 2; place-self: center })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="66 46 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; grid-template: 30px 1fr / 40px 1fr; place-c)html"
      u8R"html(ontent: end } .a { position: absolute; place-self: end })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="122.203125 82 17.796875 20">ab</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; place-self: cen)html"
      u8R"html(ter })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="62.65625 37 34.6875 40">ab<br>cd ef</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; place-self: center; left: 5px })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="9 46 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; place-self: center; bottom: 5px })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="66 179 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; place-self: center; margin: auto })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="65 47 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; place-self: str)html"
      u8R"html(etch })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="20 12 17.796875 20">ab</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; place-items: center } .a { position: absolu)html"
      u8R"html(te;  })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div rect="76 24)html"
       u8R"html(.5 8 20">x</div><div class=a rect="71.09375 47 17.796875 20">ab</div><div rect=")html"
       u8R"html(76 69.5 8 20">y</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; padding: 0; place-items: end } .a { positio)html"
      u8R"html(n: absolute; width: 50%; height: 50% })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 124 94"><div class=a rect)html"
       u8R"html(="-21 -1 150 100"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; display: inline-grid; place-items: center })html"
      u8R"html( .a { position: absolute; width: 30px; height: 20px; margin: 1px 2px 3px 4px;  })html",
      {u8R"html(<div class=r rect="0 0 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="66 46 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; display: grid-lanes; place-items: center; g)html"
      u8R"html(rid-template-columns: 1fr 1fr } .a { position: absolute; width: 30px; height: 20)html"
      u8R"html(px; margin: 1px 2px 3px 4px;  })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="66 46 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; overflow: scroll; scrollbar-width: none; pl)html"
      u8R"html(ace-items: end } .a { position: absolute; width: 30px; height: 20px; margin: 1px)html"
      u8R"html( 2px 3px 4px;  })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="108 79 30 20"></div></div></div>)html"});
  }

  TEST_CASE("BlockLayout: subgrids in orthogonal and reversed flows take their parents' tracks",
            "[Layout][BlockLayout][css-grid-2:subgrid-sizing]")
  {
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: horizontal-tb; direction: ltr; font: 16)html"
      u8R"html(px/20px 'Liberation Sans'; grid: 30px 40px 50px / 60px 70px 80px; gap: 4px 6px })html"
      u8R"html( .s { display: grid; writing-mode: vertical-rl; direction: ltr; grid: subgrid / )html"
      u8R"html(subgrid; grid-area: 2 / 2 / 4 / 4 })html",
      {u8R"html(<div class=g rect="0 0 222 128"><div rect="0 0 60 30">xx</div><div class=s rect=)html"
       u8R"html("66 34 156 94"><div rect="142 34 80 40">ab</div><div rect="142 78 80 50">cdef</d)html"
       u8R"html(iv><div rect="66 34 70 40" style='padding:3px 5px 7px 9px'>g</div><div rect="66 )html"
       u8R"html(78 70 50">hi jk</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: horizontal-tb; direction: ltr; font: 16)html"
      u8R"html(px/20px 'Liberation Sans'; grid: auto auto auto / auto auto auto; gap: 4px 6px })html"
      u8R"html( .s { display: grid; writing-mode: vertical-rl; direction: ltr; grid: subgrid / )html"
      u8R"html(subgrid; grid-area: 2 / 2 / 4 / 4; margin: 1px 2px 3px 4px; padding: 5px 6px 7px)html"
      u8R"html( 8px; border: 1px solid })html",
      {u8R"html(<div class=g rect="0 0 104 95.15625"><div rect="0 0 16 20">xx</div><div class=s )html"
       u8R"html(rect="26 25 76 67.15625"><div rect="75 31 20 18.90625">ab</div><div rect="75 53.)html"
       u8R"html(90625 20 30.25">cdef</div><div rect="35 31 34 18.90625" style='padding:3px 5px 7)html"
       u8R"html(px 9px'>g</div><div rect="35 53.90625 34 30.25">hi jk</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: horizontal-tb; direction: ltr; font: 16)html"
      u8R"html(px/20px 'Liberation Sans'; grid: 30px 40px 50px / 60px 70px 80px; gap: 4px 6px })html"
      u8R"html( .s { display: grid; writing-mode: vertical-rl; direction: rtl; grid: subgrid / )html"
      u8R"html(subgrid; grid-area: 2 / 2 / 4 / 4 })html",
      {u8R"html(<div class=g rect="0 0 222 128"><div rect="0 0 60 30">xx</div><div class=s rect=)html"
       u8R"html("66 34 156 94"><div rect="142 78 80 50">ab</div><div rect="142 34 80 40">cdef</d)html"
       u8R"html(iv><div rect="66 78 70 50" style='padding:3px 5px 7px 9px'>g</div><div rect="66 )html"
       u8R"html(34 70 40">hi jk</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: horizontal-tb; direction: ltr; font: 16)html"
      u8R"html(px/20px 'Liberation Sans'; grid: auto auto auto / auto auto auto; gap: 4px 6px })html"
      u8R"html( .s { display: grid; writing-mode: vertical-rl; direction: rtl; grid: subgrid / )html"
      u8R"html(subgrid; grid-area: 2 / 2 / 4 / 4; margin: 1px 2px 3px 4px; padding: 5px 6px 7px)html"
      u8R"html( 8px; border: 1px solid })html",
      {u8R"html(<div class=g rect="0 0 104 95.15625"><div rect="0 0 16 20">xx</div><div class=s )html"
       u8R"html(rect="26 25 76 67.15625"><div rect="75 65.25 20 18.90625">ab</div><div rect="75 )html"
       u8R"html(31 20 30.25">cdef</div><div rect="35 65.25 34 18.90625" style='padding:3px 5px 7)html"
       u8R"html(px 9px'>g</div><div rect="35 31 34 30.25">hi jk</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: horizontal-tb; direction: rtl; font: 16)html"
      u8R"html(px/20px 'Liberation Sans'; grid: 30px 40px 50px / 60px 70px 80px; gap: 4px 6px })html"
      u8R"html( .s { display: grid; writing-mode: vertical-rl; direction: ltr; grid: subgrid / )html"
      u8R"html(subgrid; grid-area: 2 / 2 / 4 / 4 })html",
      {u8R"html(<div class=g rect="0 0 222 128"><div rect="162 0 60 30">xx</div><div class=s rec)html"
       u8R"html(t="0 34 156 94"><div rect="86 34 70 40">ab</div><div rect="86 78 70 50">cdef</di)html"
       u8R"html(v><div rect="0 34 80 40" style='padding:3px 5px 7px 9px'>g</div><div rect="0 78 )html"
       u8R"html(80 50">hi jk</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: horizontal-tb; direction: rtl; font: 16)html"
      u8R"html(px/20px 'Liberation Sans'; grid: auto auto auto / auto auto auto; gap: 4px 6px })html"
      u8R"html( .s { display: grid; writing-mode: vertical-rl; direction: ltr; grid: subgrid / )html"
      u8R"html(subgrid; grid-area: 2 / 2 / 4 / 4; margin: 1px 2px 3px 4px; padding: 5px 6px 7px)html"
      u8R"html( 8px; border: 1px solid })html",
      {u8R"html(<div class=g rect="0 0 104 95.15625"><div rect="88 0 16 20">xx</div><div class=s)html"
       u8R"html( rect="4 25 76 67.15625"><div rect="53 31 20 18.90625">ab</div><div rect="53 53.)html"
       u8R"html(90625 20 30.25">cdef</div><div rect="13 31 34 18.90625" style='padding:3px 5px 7)html"
       u8R"html(px 9px'>g</div><div rect="13 53.90625 34 30.25">hi jk</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: horizontal-tb; direction: ltr; font: 16)html"
      u8R"html(px/20px 'Liberation Sans'; grid: auto auto auto / auto auto auto; gap: 4px 6px })html"
      u8R"html( .s { display: grid; writing-mode: vertical-rl; direction: ltr; grid: auto auto )html"
      u8R"html(/ subgrid; grid-area: 2 / 2 / 4 / 4; padding: 2px 3px 4px 5px })html",
      {u8R"html(<div class=g rect="0 0 84 83.15625"><div rect="0 0 16 20">xx</div><div class=s r)html"
       u8R"html(ect="22 24 62 59.15625"><div rect="61 26 20 18.90625">ab</div><div rect="61 48.9)html"
       u8R"html(0625 20 30.25">cdef</div><div rect="27 26 34 18.90625" style='padding:3px 5px 7p)html"
       u8R"html(x 9px'>g</div><div rect="27 48.90625 34 30.25">hi jk</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: horizontal-tb; direction: ltr; font: 16)html"
      u8R"html(px/20px 'Liberation Sans'; grid: auto auto auto / auto auto auto; gap: 4px 6px })html"
      u8R"html( .s { display: grid; writing-mode: vertical-rl; direction: ltr; grid: subgrid / )html"
      u8R"html(auto auto; grid-area: 2 / 2 / 4 / 4; padding: 2px 3px 4px 5px })html",
      {u8R"html(<div class=g rect="0 0 90 79.15625"><div rect="0 0 16 20">xx</div><div class=s r)html"
       u8R"html(ect="22 24 68 55.15625"><div rect="67 26 20 18.90625">ab</div><div rect="67 44.9)html"
       u8R"html(0625 20 30.25">cdef</div><div rect="27 26 34 18.90625" style='padding:3px 5px 7p)html"
       u8R"html(x 9px'>g</div><div rect="27 44.90625 34 30.25">hi jk</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: horizontal-tb; direction: ltr; font: 16)html"
      u8R"html(px/20px 'Liberation Sans'; grid: auto auto auto / auto auto auto; gap: 4px 6px })html"
      u8R"html( .s { display: grid; writing-mode: vertical-rl; direction: ltr; grid: subgrid / )html"
      u8R"html(subgrid; grid-area: 2 / 2 / 4 / 4; gap: 10px 2px })html",
      {u8R"html(<div class=g rect="0 0 86 75.15625"><div rect="0 0 16 20">xx</div><div class=s r)html"
       u8R"html(ect="22 24 64 51.15625"><div rect="66 24 20 18.90625">ab</div><div rect="66 44.9)html"
       u8R"html(0625 20 30.25">cdef</div><div rect="22 24 34 18.90625" style='padding:3px 5px 7p)html"
       u8R"html(x 9px'>g</div><div rect="22 44.90625 34 30.25">hi jk</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: horizontal-tb; direction: ltr; font: 16)html"
      u8R"html(px/20px 'Liberation Sans'; grid: auto auto auto / auto auto auto; gap: 4px 6px; )html"
      u8R"html(width: 300px; height: 280px } .s { display: grid; writing-mode: vertical-rl; dir)html"
      u8R"html(ection: ltr; grid: subgrid / subgrid; grid-area: 1 / 1 / 4 / 4; padding: 2px 3px)html"
      u8R"html( 4px 5px })html",
      {u8R"html(<div class=g rect="0 0 300 280"><div class=s rect="0 0 299.98438 280"><div rect=)html"
       u8R"html("207.21875 2 89.765625 92.53125">ab</div><div rect="5 98.53125 196.21875 177.468)html"
       u8R"html(75" style='display:grid;grid:subgrid/subgrid;grid-area:2/2/4/4;writing-mode:hori)html"
       u8R"html(zontal-tb;padding:3px 2px 1px 6px'><div rect="11 101.53125 94.65625 94.734375">k)html"
       u8R"html(lm</div><div rect="111.65625 101.53125 87.5625 94.734375">no</div></div></div></)html"
       u8R"html(div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: horizontal-tb; direction: ltr; font: 16)html"
      u8R"html(px/20px 'Liberation Sans'; grid: 30px 40px 50px / 60px 70px 80px; gap: 4px 6px })html"
      u8R"html( .s { display: grid; writing-mode: vertical-lr; direction: ltr; grid: subgrid / )html"
      u8R"html(subgrid; grid-area: 2 / 2 / 4 / 4 })html",
      {u8R"html(<div class=g rect="0 0 222 128"><div rect="0 0 60 30">xx</div><div class=s rect=)html"
       u8R"html("66 34 156 94"><div rect="66 34 70 40">ab</div><div rect="66 78 70 50">cdef</div)html"
       u8R"html(><div rect="142 34 80 40" style='padding:3px 5px 7px 9px'>g</div><div rect="142 )html"
       u8R"html(78 80 50">hi jk</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: horizontal-tb; direction: ltr; font: 16)html"
      u8R"html(px/20px 'Liberation Sans'; grid: auto auto auto / auto auto auto; gap: 4px 6px })html"
      u8R"html( .s { display: grid; writing-mode: vertical-lr; direction: ltr; grid: subgrid / )html"
      u8R"html(subgrid; grid-area: 2 / 2 / 4 / 4; margin: 1px 2px 3px 4px; padding: 5px 6px 7px)html"
      u8R"html( 8px; border: 1px solid })html",
      {u8R"html(<div class=g rect="0 0 104 95.15625"><div rect="0 0 16 20">xx</div><div class=s )html"
       u8R"html(rect="26 25 76 67.15625"><div rect="35 31 20 18.90625">ab</div><div rect="35 53.)html"
       u8R"html(90625 20 30.25">cdef</div><div rect="61 31 34 18.90625" style='padding:3px 5px 7)html"
       u8R"html(px 9px'>g</div><div rect="61 53.90625 34 30.25">hi jk</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: horizontal-tb; direction: ltr; font: 16)html"
      u8R"html(px/20px 'Liberation Sans'; grid: 30px 40px 50px / 60px 70px 80px; gap: 4px 6px })html"
      u8R"html( .s { display: grid; writing-mode: vertical-lr; direction: rtl; grid: subgrid / )html"
      u8R"html(subgrid; grid-area: 2 / 2 / 4 / 4 })html",
      {u8R"html(<div class=g rect="0 0 222 128"><div rect="0 0 60 30">xx</div><div class=s rect=)html"
       u8R"html("66 34 156 94"><div rect="66 78 70 50">ab</div><div rect="66 34 70 40">cdef</div)html"
       u8R"html(><div rect="142 78 80 50" style='padding:3px 5px 7px 9px'>g</div><div rect="142 )html"
       u8R"html(34 80 40">hi jk</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: horizontal-tb; direction: ltr; font: 16)html"
      u8R"html(px/20px 'Liberation Sans'; grid: auto auto auto / auto auto auto; gap: 4px 6px })html"
      u8R"html( .s { display: grid; writing-mode: vertical-lr; direction: rtl; grid: subgrid / )html"
      u8R"html(subgrid; grid-area: 2 / 2 / 4 / 4; margin: 1px 2px 3px 4px; padding: 5px 6px 7px)html"
      u8R"html( 8px; border: 1px solid })html",
      {u8R"html(<div class=g rect="0 0 104 95.15625"><div rect="0 0 16 20">xx</div><div class=s )html"
       u8R"html(rect="26 25 76 67.15625"><div rect="35 65.25 20 18.90625">ab</div><div rect="35 )html"
       u8R"html(31 20 30.25">cdef</div><div rect="61 65.25 34 18.90625" style='padding:3px 5px 7)html"
       u8R"html(px 9px'>g</div><div rect="61 31 34 30.25">hi jk</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: horizontal-tb; direction: rtl; font: 16)html"
      u8R"html(px/20px 'Liberation Sans'; grid: 30px 40px 50px / 60px 70px 80px; gap: 4px 6px })html"
      u8R"html( .s { display: grid; writing-mode: vertical-lr; direction: ltr; grid: subgrid / )html"
      u8R"html(subgrid; grid-area: 2 / 2 / 4 / 4 })html",
      {u8R"html(<div class=g rect="0 0 222 128"><div rect="162 0 60 30">xx</div><div class=s rec)html"
       u8R"html(t="0 34 156 94"><div rect="0 34 80 40">ab</div><div rect="0 78 80 50">cdef</div>)html"
       u8R"html(<div rect="86 34 70 40" style='padding:3px 5px 7px 9px'>g</div><div rect="86 78 )html"
       u8R"html(70 50">hi jk</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: horizontal-tb; direction: rtl; font: 16)html"
      u8R"html(px/20px 'Liberation Sans'; grid: auto auto auto / auto auto auto; gap: 4px 6px })html"
      u8R"html( .s { display: grid; writing-mode: vertical-lr; direction: ltr; grid: subgrid / )html"
      u8R"html(subgrid; grid-area: 2 / 2 / 4 / 4; margin: 1px 2px 3px 4px; padding: 5px 6px 7px)html"
      u8R"html( 8px; border: 1px solid })html",
      {u8R"html(<div class=g rect="0 0 104 95.15625"><div rect="88 0 16 20">xx</div><div class=s)html"
       u8R"html( rect="4 25 76 67.15625"><div rect="13 31 20 18.90625">ab</div><div rect="13 53.)html"
       u8R"html(90625 20 30.25">cdef</div><div rect="39 31 34 18.90625" style='padding:3px 5px 7)html"
       u8R"html(px 9px'>g</div><div rect="39 53.90625 34 30.25">hi jk</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: horizontal-tb; direction: ltr; font: 16)html"
      u8R"html(px/20px 'Liberation Sans'; grid: auto auto auto / auto auto auto; gap: 4px 6px })html"
      u8R"html( .s { display: grid; writing-mode: vertical-lr; direction: ltr; grid: auto auto )html"
      u8R"html(/ subgrid; grid-area: 2 / 2 / 4 / 4; padding: 2px 3px 4px 5px })html",
      {u8R"html(<div class=g rect="0 0 84 83.15625"><div rect="0 0 16 20">xx</div><div class=s r)html"
       u8R"html(ect="22 24 62 59.15625"><div rect="27 26 20 18.90625">ab</div><div rect="27 48.9)html"
       u8R"html(0625 20 30.25">cdef</div><div rect="47 26 34 18.90625" style='padding:3px 5px 7p)html"
       u8R"html(x 9px'>g</div><div rect="47 48.90625 34 30.25">hi jk</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: horizontal-tb; direction: ltr; font: 16)html"
      u8R"html(px/20px 'Liberation Sans'; grid: auto auto auto / auto auto auto; gap: 4px 6px })html"
      u8R"html( .s { display: grid; writing-mode: vertical-lr; direction: ltr; grid: subgrid / )html"
      u8R"html(auto auto; grid-area: 2 / 2 / 4 / 4; padding: 2px 3px 4px 5px })html",
      {u8R"html(<div class=g rect="0 0 90 79.15625"><div rect="0 0 16 20">xx</div><div class=s r)html"
       u8R"html(ect="22 24 68 55.15625"><div rect="27 26 20 18.90625">ab</div><div rect="27 44.9)html"
       u8R"html(0625 20 30.25">cdef</div><div rect="53 26 34 18.90625" style='padding:3px 5px 7p)html"
       u8R"html(x 9px'>g</div><div rect="53 44.90625 34 30.25">hi jk</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: horizontal-tb; direction: ltr; font: 16)html"
      u8R"html(px/20px 'Liberation Sans'; grid: auto auto auto / auto auto auto; gap: 4px 6px })html"
      u8R"html( .s { display: grid; writing-mode: vertical-lr; direction: ltr; grid: subgrid / )html"
      u8R"html(subgrid; grid-area: 2 / 2 / 4 / 4; gap: 10px 2px })html",
      {u8R"html(<div class=g rect="0 0 86 75.15625"><div rect="0 0 16 20">xx</div><div class=s r)html"
       u8R"html(ect="22 24 64 51.15625"><div rect="22 24 20 18.90625">ab</div><div rect="22 44.9)html"
       u8R"html(0625 20 30.25">cdef</div><div rect="52 24 34 18.90625" style='padding:3px 5px 7p)html"
       u8R"html(x 9px'>g</div><div rect="52 44.90625 34 30.25">hi jk</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: horizontal-tb; direction: ltr; font: 16)html"
      u8R"html(px/20px 'Liberation Sans'; grid: auto auto auto / auto auto auto; gap: 4px 6px; )html"
      u8R"html(width: 300px; height: 280px } .s { display: grid; writing-mode: vertical-lr; dir)html"
      u8R"html(ection: ltr; grid: subgrid / subgrid; grid-area: 1 / 1 / 4 / 4; padding: 2px 3px)html"
      u8R"html( 4px 5px })html",
      {u8R"html(<div class=g rect="0 0 300 280"><div class=s rect="0 0 299.98438 280"><div rect=)html"
       u8R"html("5 2 89.765625 92.53125">ab</div><div rect="100.765625 98.53125 196.21875 177.46)html"
       u8R"html(875" style='display:grid;grid:subgrid/subgrid;grid-area:2/2/4/4;writing-mode:hor)html"
       u8R"html(izontal-tb;padding:3px 2px 1px 6px'><div rect="106.765625 101.53125 94.65625 94.)html"
       u8R"html(734375">klm</div><div rect="207.42188 101.53125 87.5625 94.734375">no</div></div)html"
       u8R"html(></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: vertical-rl; direction: ltr; font: 16px)html"
      u8R"html(/20px 'Liberation Sans'; grid: 30px 40px 50px / 60px 70px 80px; gap: 4px 6px } .)html"
      u8R"html(s { display: grid; writing-mode: horizontal-tb; direction: ltr; grid: subgrid / )html"
      u8R"html(subgrid; grid-area: 2 / 2 / 4 / 4 })html",
      {u8R"html(<div class=g rect="0 0 128 222"><div rect="98 0 30 60">xx</div><div class=s rect)html"
       u8R"html(="0 66 94 156"><div rect="0 66 50 70">ab</div><div rect="54 66 40 70">cdef</div>)html"
       u8R"html(<div rect="0 142 50 80" style='padding:3px 5px 7px 9px'>g</div><div rect="54 142)html"
       u8R"html( 40 80">hi jk</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: vertical-rl; direction: ltr; font: 16px)html"
      u8R"html(/20px 'Liberation Sans'; grid: auto auto auto / auto auto auto; gap: 4px 6px } .)html"
      u8R"html(s { display: grid; writing-mode: horizontal-tb; direction: ltr; grid: subgrid / )html"
      u8R"html(subgrid; grid-area: 2 / 2 / 4 / 4; margin: 1px 2px 3px 4px; padding: 5px 6px 7px)html"
      u8R"html( 8px; border: 1px solid })html",
      {u8R"html(<div class=g rect="0 0 103.15625 96"><div rect="83.15625 0 20 16">xx</div><div c)html"
       u8R"html(lass=s rect="4 23 73.15625 70"><div rect="13 29 22.90625 20">ab</div><div rect=")html"
       u8R"html(39.90625 29 30.25 20">cdef</div><div rect="13 55 22.90625 30" style='padding:3px)html"
       u8R"html( 5px 7px 9px'>g</div><div rect="39.90625 55 30.25 30">hi jk</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: vertical-rl; direction: ltr; font: 16px)html"
      u8R"html(/20px 'Liberation Sans'; grid: 30px 40px 50px / 60px 70px 80px; gap: 4px 6px } .)html"
      u8R"html(s { display: grid; writing-mode: horizontal-tb; direction: rtl; grid: subgrid / )html"
      u8R"html(subgrid; grid-area: 2 / 2 / 4 / 4 })html",
      {u8R"html(<div class=g rect="0 0 128 222"><div rect="98 0 30 60">xx</div><div class=s rect)html"
       u8R"html(="0 66 94 156"><div rect="54 66 40 70">ab</div><div rect="0 66 50 70">cdef</div>)html"
       u8R"html(<div rect="54 142 40 80" style='padding:3px 5px 7px 9px'>g</div><div rect="0 142)html"
       u8R"html( 50 80">hi jk</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: vertical-rl; direction: ltr; font: 16px)html"
      u8R"html(/20px 'Liberation Sans'; grid: auto auto auto / auto auto auto; gap: 4px 6px } .)html"
      u8R"html(s { display: grid; writing-mode: horizontal-tb; direction: rtl; grid: subgrid / )html"
      u8R"html(subgrid; grid-area: 2 / 2 / 4 / 4; margin: 1px 2px 3px 4px; padding: 5px 6px 7px)html"
      u8R"html( 8px; border: 1px solid })html",
      {u8R"html(<div class=g rect="0 0 103.15625 96"><div rect="83.15625 0 20 16">xx</div><div c)html"
       u8R"html(lass=s rect="4 23 73.15625 70"><div rect="47.25 29 22.90625 20">ab</div><div rec)html"
       u8R"html(t="13 29 30.25 20">cdef</div><div rect="47.25 55 22.90625 30" style='padding:3px)html"
       u8R"html( 5px 7px 9px'>g</div><div rect="13 55 30.25 30">hi jk</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: vertical-rl; direction: rtl; font: 16px)html"
      u8R"html(/20px 'Liberation Sans'; grid: 30px 40px 50px / 60px 70px 80px; gap: 4px 6px } .)html"
      u8R"html(s { display: grid; writing-mode: horizontal-tb; direction: ltr; grid: subgrid / )html"
      u8R"html(subgrid; grid-area: 2 / 2 / 4 / 4 })html",
      {u8R"html(<div class=g rect="0 0 128 222"><div rect="98 162 30 60">xx</div><div class=s re)html"
       u8R"html(ct="0 0 94 156"><div rect="0 0 50 80">ab</div><div rect="54 0 40 80">cdef</div><)html"
       u8R"html(div rect="0 86 50 70" style='padding:3px 5px 7px 9px'>g</div><div rect="54 86 40)html"
       u8R"html( 70">hi jk</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: vertical-rl; direction: rtl; font: 16px)html"
      u8R"html(/20px 'Liberation Sans'; grid: auto auto auto / auto auto auto; gap: 4px 6px } .)html"
      u8R"html(s { display: grid; writing-mode: horizontal-tb; direction: ltr; grid: subgrid / )html"
      u8R"html(subgrid; grid-area: 2 / 2 / 4 / 4; margin: 1px 2px 3px 4px; padding: 5px 6px 7px)html"
      u8R"html( 8px; border: 1px solid })html",
      {u8R"html(<div class=g rect="0 0 103.15625 96"><div rect="83.15625 80 20 16">xx</div><div )html"
       u8R"html(class=s rect="4 1 73.15625 70"><div rect="13 7 22.90625 20">ab</div><div rect="3)html"
       u8R"html(9.90625 7 30.25 20">cdef</div><div rect="13 33 22.90625 30" style='padding:3px 5)html"
       u8R"html(px 7px 9px'>g</div><div rect="39.90625 33 30.25 30">hi jk</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: vertical-rl; direction: ltr; font: 16px)html"
      u8R"html(/20px 'Liberation Sans'; grid: auto auto auto / auto auto auto; gap: 4px 6px } .)html"
      u8R"html(s { display: grid; writing-mode: horizontal-tb; direction: ltr; grid: auto auto )html"
      u8R"html(/ subgrid; grid-area: 2 / 2 / 4 / 4; padding: 2px 3px 4px 5px })html",
      {u8R"html(<div class=g rect="0 0 89.15625 78"><div rect="69.15625 0 20 16">xx</div><div cl)html"
       u8R"html(ass=s rect="0 22 65.15625 56"><div rect="5 24 22.90625 20">ab</div><div rect="31)html"
       u8R"html(.90625 24 30.25 20">cdef</div><div rect="5 44 22.90625 30" style='padding:3px 5p)html"
       u8R"html(x 7px 9px'>g</div><div rect="31.90625 44 30.25 30">hi jk</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: vertical-rl; direction: ltr; font: 16px)html"
      u8R"html(/20px 'Liberation Sans'; grid: auto auto auto / auto auto auto; gap: 4px 6px } .)html"
      u8R"html(s { display: grid; writing-mode: horizontal-tb; direction: ltr; grid: subgrid / )html"
      u8R"html(auto auto; grid-area: 2 / 2 / 4 / 4; padding: 2px 3px 4px 5px })html",
      {u8R"html(<div class=g rect="0 0 85.15625 84"><div rect="65.15625 0 20 16">xx</div><div cl)html"
       u8R"html(ass=s rect="0 22 61.15625 62"><div rect="5 24 22.90625 20">ab</div><div rect="27)html"
       u8R"html(.90625 24 30.25 20">cdef</div><div rect="5 50 22.90625 30" style='padding:3px 5p)html"
       u8R"html(x 7px 9px'>g</div><div rect="27.90625 50 30.25 30">hi jk</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: vertical-rl; direction: ltr; font: 16px)html"
      u8R"html(/20px 'Liberation Sans'; grid: auto auto auto / auto auto auto; gap: 4px 6px } .)html"
      u8R"html(s { display: grid; writing-mode: horizontal-tb; direction: ltr; grid: subgrid / )html"
      u8R"html(subgrid; grid-area: 2 / 2 / 4 / 4; gap: 10px 2px })html",
      {u8R"html(<div class=g rect="0 0 79.15625 82"><div rect="59.15625 0 20 16">xx</div><div cl)html"
       u8R"html(ass=s rect="0 22 55.15625 60"><div rect="0 22 22.90625 20">ab</div><div rect="24)html"
       u8R"html(.90625 22 30.25 20">cdef</div><div rect="0 52 22.90625 30" style='padding:3px 5p)html"
       u8R"html(x 7px 9px'>g</div><div rect="24.90625 52 30.25 30">hi jk</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: vertical-rl; direction: ltr; font: 16px)html"
      u8R"html(/20px 'Liberation Sans'; grid: auto auto auto / auto auto auto; gap: 4px 6px; wi)html"
      u8R"html(dth: 300px; height: 280px } .s { display: grid; writing-mode: horizontal-tb; dir)html"
      u8R"html(ection: ltr; grid: subgrid / subgrid; grid-area: 1 / 1 / 4 / 4; padding: 2px 3px)html"
      u8R"html( 4px 5px })html",
      {u8R"html(<div class=g rect="0 0 300 280"><div class=s rect="0.03125 0 299.96875 279.96875)html"
       u8R"html("><div rect="5.03125 2 89.625 92.65625">ab</div><div rect="98.65625 100.65625 19)html"
       u8R"html(8.34375 175.3125" style='display:grid;grid:subgrid/subgrid;grid-area:2/2/4/4;wri)html"
       u8R"html(ting-mode:horizontal-tb;padding:3px 2px 1px 6px'><div rect="104.65625 103.65625 )html"
       u8R"html(96.71875 92.65625">klm</div><div rect="205.375 103.65625 89.625 92.65625">no</di)html"
       u8R"html(v></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: vertical-rl; direction: ltr; font: 16px)html"
      u8R"html(/20px 'Liberation Sans'; grid: 30px 40px 50px / 60px 70px 80px; gap: 4px 6px } .)html"
      u8R"html(s { display: grid; writing-mode: vertical-rl; direction: ltr; grid: subgrid / su)html"
      u8R"html(bgrid; grid-area: 2 / 2 / 4 / 4 })html",
      {u8R"html(<div class=g rect="0 0 128 222"><div rect="98 0 30 60">xx</div><div class=s rect)html"
       u8R"html(="0 66 94 156"><div rect="54 66 40 70">ab</div><div rect="54 142 40 80">cdef</di)html"
       u8R"html(v><div rect="0 66 50 70" style='padding:3px 5px 7px 9px'>g</div><div rect="0 142)html"
       u8R"html( 50 80">hi jk</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: vertical-rl; direction: ltr; font: 16px)html"
      u8R"html(/20px 'Liberation Sans'; grid: auto auto auto / auto auto auto; gap: 4px 6px } .)html"
      u8R"html(s { display: grid; writing-mode: vertical-rl; direction: ltr; grid: subgrid / su)html"
      u8R"html(bgrid; grid-area: 2 / 2 / 4 / 4; margin: 1px 2px 3px 4px; padding: 5px 6px 7px 8)html"
      u8R"html(px; border: 1px solid })html",
      {u8R"html(<div class=g rect="0 0 104 95.15625"><div rect="84 0 20 16">xx</div><div class=s)html"
       u8R"html( rect="4 23 74 69.15625"><div rect="51 29 20 18.90625">ab</div><div rect="51 53.)html"
       u8R"html(90625 20 30.25">cdef</div><div rect="13 29 34 18.90625" style='padding:3px 5px 7)html"
       u8R"html(px 9px'>g</div><div rect="13 53.90625 34 30.25">hi jk</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: vertical-rl; direction: ltr; font: 16px)html"
      u8R"html(/20px 'Liberation Sans'; grid: 30px 40px 50px / 60px 70px 80px; gap: 4px 6px } .)html"
      u8R"html(s { display: grid; writing-mode: vertical-rl; direction: rtl; grid: subgrid / su)html"
      u8R"html(bgrid; grid-area: 2 / 2 / 4 / 4 })html",
      {u8R"html(<div class=g rect="0 0 128 222"><div rect="98 0 30 60">xx</div><div class=s rect)html"
       u8R"html(="0 66 94 156"><div rect="54 142 40 80">ab</div><div rect="54 66 40 70">cdef</di)html"
       u8R"html(v><div rect="0 142 50 80" style='padding:3px 5px 7px 9px'>g</div><div rect="0 66)html"
       u8R"html( 50 70">hi jk</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: vertical-rl; direction: ltr; font: 16px)html"
      u8R"html(/20px 'Liberation Sans'; grid: auto auto auto / auto auto auto; gap: 4px 6px } .)html"
      u8R"html(s { display: grid; writing-mode: vertical-rl; direction: rtl; grid: subgrid / su)html"
      u8R"html(bgrid; grid-area: 2 / 2 / 4 / 4; margin: 1px 2px 3px 4px; padding: 5px 6px 7px 8)html"
      u8R"html(px; border: 1px solid })html",
      {u8R"html(<div class=g rect="0 0 104 95.15625"><div rect="84 0 20 16">xx</div><div class=s)html"
       u8R"html( rect="4 23 74 69.15625"><div rect="51 65.25 20 18.90625">ab</div><div rect="51 )html"
       u8R"html(29 20 30.25">cdef</div><div rect="13 65.25 34 18.90625" style='padding:3px 5px 7)html"
       u8R"html(px 9px'>g</div><div rect="13 29 34 30.25">hi jk</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: vertical-rl; direction: rtl; font: 16px)html"
      u8R"html(/20px 'Liberation Sans'; grid: 30px 40px 50px / 60px 70px 80px; gap: 4px 6px } .)html"
      u8R"html(s { display: grid; writing-mode: vertical-rl; direction: ltr; grid: subgrid / su)html"
      u8R"html(bgrid; grid-area: 2 / 2 / 4 / 4 })html",
      {u8R"html(<div class=g rect="0 0 128 222"><div rect="98 162 30 60">xx</div><div class=s re)html"
       u8R"html(ct="0 0 94 156"><div rect="54 0 40 80">ab</div><div rect="54 86 40 70">cdef</div)html"
       u8R"html(><div rect="0 0 50 80" style='padding:3px 5px 7px 9px'>g</div><div rect="0 86 50)html"
       u8R"html( 70">hi jk</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: vertical-rl; direction: rtl; font: 16px)html"
      u8R"html(/20px 'Liberation Sans'; grid: auto auto auto / auto auto auto; gap: 4px 6px } .)html"
      u8R"html(s { display: grid; writing-mode: vertical-rl; direction: ltr; grid: subgrid / su)html"
      u8R"html(bgrid; grid-area: 2 / 2 / 4 / 4; margin: 1px 2px 3px 4px; padding: 5px 6px 7px 8)html"
      u8R"html(px; border: 1px solid })html",
      {u8R"html(<div class=g rect="0 0 104 95.15625"><div rect="84 79.15625 20 16">xx</div><div )html"
       u8R"html(class=s rect="4 1 74 69.15625"><div rect="51 7 20 18.90625">ab</div><div rect="5)html"
       u8R"html(1 31.90625 20 30.25">cdef</div><div rect="13 7 34 18.90625" style='padding:3px 5)html"
       u8R"html(px 7px 9px'>g</div><div rect="13 31.90625 34 30.25">hi jk</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: vertical-rl; direction: ltr; font: 16px)html"
      u8R"html(/20px 'Liberation Sans'; grid: auto auto auto / auto auto auto; gap: 4px 6px } .)html"
      u8R"html(s { display: grid; writing-mode: vertical-rl; direction: ltr; grid: auto auto / )html"
      u8R"html(subgrid; grid-area: 2 / 2 / 4 / 4; padding: 2px 3px 4px 5px })html",
      {u8R"html(<div class=g rect="0 0 86 83.15625"><div rect="66 0 20 16">xx</div><div class=s )html"
       u8R"html(rect="0 22 62 61.15625"><div rect="39 24 20 18.90625">ab</div><div rect="39 48.9)html"
       u8R"html(0625 20 30.25">cdef</div><div rect="5 24 34 18.90625" style='padding:3px 5px 7px)html"
       u8R"html( 9px'>g</div><div rect="5 48.90625 34 30.25">hi jk</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: vertical-rl; direction: ltr; font: 16px)html"
      u8R"html(/20px 'Liberation Sans'; grid: auto auto auto / auto auto auto; gap: 4px 6px } .)html"
      u8R"html(s { display: grid; writing-mode: vertical-rl; direction: ltr; grid: subgrid / au)html"
      u8R"html(to auto; grid-area: 2 / 2 / 4 / 4; padding: 2px 3px 4px 5px })html",
      {u8R"html(<div class=g rect="0 0 90 77.15625"><div rect="70 0 20 16">xx</div><div class=s )html"
       u8R"html(rect="0 22 66 55.15625"><div rect="43 24 20 18.90625">ab</div><div rect="43 42.9)html"
       u8R"html(0625 20 30.25">cdef</div><div rect="5 24 34 18.90625" style='padding:3px 5px 7px)html"
       u8R"html( 9px'>g</div><div rect="5 42.90625 34 30.25">hi jk</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: vertical-rl; direction: ltr; font: 16px)html"
      u8R"html(/20px 'Liberation Sans'; grid: auto auto auto / auto auto auto; gap: 4px 6px } .)html"
      u8R"html(s { display: grid; writing-mode: vertical-rl; direction: ltr; grid: subgrid / su)html"
      u8R"html(bgrid; grid-area: 2 / 2 / 4 / 4; gap: 10px 2px })html",
      {u8R"html(<div class=g rect="0 0 88 73.15625"><div rect="68 0 20 16">xx</div><div class=s )html"
       u8R"html(rect="0 22 64 51.15625"><div rect="44 22 20 18.90625">ab</div><div rect="44 42.9)html"
       u8R"html(0625 20 30.25">cdef</div><div rect="0 22 34 18.90625" style='padding:3px 5px 7px)html"
       u8R"html( 9px'>g</div><div rect="0 42.90625 34 30.25">hi jk</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: vertical-rl; direction: ltr; font: 16px)html"
      u8R"html(/20px 'Liberation Sans'; grid: auto auto auto / auto auto auto; gap: 4px 6px; wi)html"
      u8R"html(dth: 300px; height: 280px } .s { display: grid; writing-mode: vertical-rl; direc)html"
      u8R"html(tion: ltr; grid: subgrid / subgrid; grid-area: 1 / 1 / 4 / 4; padding: 2px 3px 4)html"
      u8R"html(px 5px })html",
      {u8R"html(<div class=g rect="0 0 300 280"><div class=s rect="0.03125 0 299.96875 279.96875)html"
       u8R"html("><div rect="205.90625 2 91.09375 91.1875">ab</div><div rect="5.03125 99.1875 19)html"
       u8R"html(6.875 176.78125" style='display:grid;grid:subgrid/subgrid;grid-area:2/2/4/4;writ)html"
       u8R"html(ing-mode:horizontal-tb;padding:3px 2px 1px 6px'><div rect="11.03125 102.1875 95.)html"
       u8R"html(984375 93.390625">klm</div><div rect="111.015625 102.1875 88.890625 93.390625">n)html"
       u8R"html(o</div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: vertical-rl; direction: ltr; font: 16px)html"
      u8R"html(/20px 'Liberation Sans'; grid: 30px 40px 50px / 60px 70px 80px; gap: 4px 6px } .)html"
      u8R"html(s { display: grid; writing-mode: vertical-lr; direction: ltr; grid: subgrid / su)html"
      u8R"html(bgrid; grid-area: 2 / 2 / 4 / 4 })html",
      {u8R"html(<div class=g rect="0 0 128 222"><div rect="98 0 30 60">xx</div><div class=s rect)html"
       u8R"html(="0 66 94 156"><div rect="0 66 50 70">ab</div><div rect="0 142 50 80">cdef</div>)html"
       u8R"html(<div rect="54 66 40 70" style='padding:3px 5px 7px 9px'>g</div><div rect="54 142)html"
       u8R"html( 40 80">hi jk</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: vertical-rl; direction: ltr; font: 16px)html"
      u8R"html(/20px 'Liberation Sans'; grid: auto auto auto / auto auto auto; gap: 4px 6px } .)html"
      u8R"html(s { display: grid; writing-mode: vertical-lr; direction: ltr; grid: subgrid / su)html"
      u8R"html(bgrid; grid-area: 2 / 2 / 4 / 4; margin: 1px 2px 3px 4px; padding: 5px 6px 7px 8)html"
      u8R"html(px; border: 1px solid })html",
      {u8R"html(<div class=g rect="0 0 104 95.15625"><div rect="84 0 20 16">xx</div><div class=s)html"
       u8R"html( rect="4 23 74 69.15625"><div rect="13 29 20 18.90625">ab</div><div rect="13 53.)html"
       u8R"html(90625 20 30.25">cdef</div><div rect="37 29 34 18.90625" style='padding:3px 5px 7)html"
       u8R"html(px 9px'>g</div><div rect="37 53.90625 34 30.25">hi jk</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: vertical-rl; direction: ltr; font: 16px)html"
      u8R"html(/20px 'Liberation Sans'; grid: 30px 40px 50px / 60px 70px 80px; gap: 4px 6px } .)html"
      u8R"html(s { display: grid; writing-mode: vertical-lr; direction: rtl; grid: subgrid / su)html"
      u8R"html(bgrid; grid-area: 2 / 2 / 4 / 4 })html",
      {u8R"html(<div class=g rect="0 0 128 222"><div rect="98 0 30 60">xx</div><div class=s rect)html"
       u8R"html(="0 66 94 156"><div rect="0 142 50 80">ab</div><div rect="0 66 50 70">cdef</div>)html"
       u8R"html(<div rect="54 142 40 80" style='padding:3px 5px 7px 9px'>g</div><div rect="54 66)html"
       u8R"html( 40 70">hi jk</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: vertical-rl; direction: ltr; font: 16px)html"
      u8R"html(/20px 'Liberation Sans'; grid: auto auto auto / auto auto auto; gap: 4px 6px } .)html"
      u8R"html(s { display: grid; writing-mode: vertical-lr; direction: rtl; grid: subgrid / su)html"
      u8R"html(bgrid; grid-area: 2 / 2 / 4 / 4; margin: 1px 2px 3px 4px; padding: 5px 6px 7px 8)html"
      u8R"html(px; border: 1px solid })html",
      {u8R"html(<div class=g rect="0 0 104 95.15625"><div rect="84 0 20 16">xx</div><div class=s)html"
       u8R"html( rect="4 23 74 69.15625"><div rect="13 65.25 20 18.90625">ab</div><div rect="13 )html"
       u8R"html(29 20 30.25">cdef</div><div rect="37 65.25 34 18.90625" style='padding:3px 5px 7)html"
       u8R"html(px 9px'>g</div><div rect="37 29 34 30.25">hi jk</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: vertical-rl; direction: rtl; font: 16px)html"
      u8R"html(/20px 'Liberation Sans'; grid: 30px 40px 50px / 60px 70px 80px; gap: 4px 6px } .)html"
      u8R"html(s { display: grid; writing-mode: vertical-lr; direction: ltr; grid: subgrid / su)html"
      u8R"html(bgrid; grid-area: 2 / 2 / 4 / 4 })html",
      {u8R"html(<div class=g rect="0 0 128 222"><div rect="98 162 30 60">xx</div><div class=s re)html"
       u8R"html(ct="0 0 94 156"><div rect="0 0 50 80">ab</div><div rect="0 86 50 70">cdef</div><)html"
       u8R"html(div rect="54 0 40 80" style='padding:3px 5px 7px 9px'>g</div><div rect="54 86 40)html"
       u8R"html( 70">hi jk</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: vertical-rl; direction: rtl; font: 16px)html"
      u8R"html(/20px 'Liberation Sans'; grid: auto auto auto / auto auto auto; gap: 4px 6px } .)html"
      u8R"html(s { display: grid; writing-mode: vertical-lr; direction: ltr; grid: subgrid / su)html"
      u8R"html(bgrid; grid-area: 2 / 2 / 4 / 4; margin: 1px 2px 3px 4px; padding: 5px 6px 7px 8)html"
      u8R"html(px; border: 1px solid })html",
      {u8R"html(<div class=g rect="0 0 104 95.15625"><div rect="84 79.15625 20 16">xx</div><div )html"
       u8R"html(class=s rect="4 1 74 69.15625"><div rect="13 7 20 18.90625">ab</div><div rect="1)html"
       u8R"html(3 31.90625 20 30.25">cdef</div><div rect="37 7 34 18.90625" style='padding:3px 5)html"
       u8R"html(px 7px 9px'>g</div><div rect="37 31.90625 34 30.25">hi jk</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: vertical-rl; direction: ltr; font: 16px)html"
      u8R"html(/20px 'Liberation Sans'; grid: auto auto auto / auto auto auto; gap: 4px 6px } .)html"
      u8R"html(s { display: grid; writing-mode: vertical-lr; direction: ltr; grid: auto auto / )html"
      u8R"html(subgrid; grid-area: 2 / 2 / 4 / 4; padding: 2px 3px 4px 5px })html",
      {u8R"html(<div class=g rect="0 0 86 83.15625"><div rect="66 0 20 16">xx</div><div class=s )html"
       u8R"html(rect="0 22 62 61.15625"><div rect="5 24 20 18.90625">ab</div><div rect="5 48.906)html"
       u8R"html(25 20 30.25">cdef</div><div rect="25 24 34 18.90625" style='padding:3px 5px 7px )html"
       u8R"html(9px'>g</div><div rect="25 48.90625 34 30.25">hi jk</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: vertical-rl; direction: ltr; font: 16px)html"
      u8R"html(/20px 'Liberation Sans'; grid: auto auto auto / auto auto auto; gap: 4px 6px } .)html"
      u8R"html(s { display: grid; writing-mode: vertical-lr; direction: ltr; grid: subgrid / au)html"
      u8R"html(to auto; grid-area: 2 / 2 / 4 / 4; padding: 2px 3px 4px 5px })html",
      {u8R"html(<div class=g rect="0 0 90 77.15625"><div rect="70 0 20 16">xx</div><div class=s )html"
       u8R"html(rect="0 22 66 55.15625"><div rect="5 24 20 18.90625">ab</div><div rect="5 42.906)html"
       u8R"html(25 20 30.25">cdef</div><div rect="29 24 34 18.90625" style='padding:3px 5px 7px )html"
       u8R"html(9px'>g</div><div rect="29 42.90625 34 30.25">hi jk</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: vertical-rl; direction: ltr; font: 16px)html"
      u8R"html(/20px 'Liberation Sans'; grid: auto auto auto / auto auto auto; gap: 4px 6px } .)html"
      u8R"html(s { display: grid; writing-mode: vertical-lr; direction: ltr; grid: subgrid / su)html"
      u8R"html(bgrid; grid-area: 2 / 2 / 4 / 4; gap: 10px 2px })html",
      {u8R"html(<div class=g rect="0 0 88 73.15625"><div rect="68 0 20 16">xx</div><div class=s )html"
       u8R"html(rect="0 22 64 51.15625"><div rect="0 22 20 18.90625">ab</div><div rect="0 42.906)html"
       u8R"html(25 20 30.25">cdef</div><div rect="30 22 34 18.90625" style='padding:3px 5px 7px )html"
       u8R"html(9px'>g</div><div rect="30 42.90625 34 30.25">hi jk</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: vertical-rl; direction: ltr; font: 16px)html"
      u8R"html(/20px 'Liberation Sans'; grid: auto auto auto / auto auto auto; gap: 4px 6px; wi)html"
      u8R"html(dth: 300px; height: 280px } .s { display: grid; writing-mode: vertical-lr; direc)html"
      u8R"html(tion: ltr; grid: subgrid / subgrid; grid-area: 1 / 1 / 4 / 4; padding: 2px 3px 4)html"
      u8R"html(px 5px })html",
      {u8R"html(<div class=g rect="0 0 300 280"><div class=s rect="0.03125 0 299.96875 279.96875)html"
       u8R"html("><div rect="5.03125 2 91.09375 91.1875">ab</div><div rect="100.125 99.1875 196.)html"
       u8R"html(875 176.78125" style='display:grid;grid:subgrid/subgrid;grid-area:2/2/4/4;writin)html"
       u8R"html(g-mode:horizontal-tb;padding:3px 2px 1px 6px'><div rect="106.125 102.1875 95.984)html"
       u8R"html(375 93.390625">klm</div><div rect="206.10938 102.1875 88.890625 93.390625">no</d)html"
       u8R"html(iv></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: vertical-lr; direction: ltr; font: 16px)html"
      u8R"html(/20px 'Liberation Sans'; grid: 30px 40px 50px / 60px 70px 80px; gap: 4px 6px } .)html"
      u8R"html(s { display: grid; writing-mode: horizontal-tb; direction: ltr; grid: subgrid / )html"
      u8R"html(subgrid; grid-area: 2 / 2 / 4 / 4 })html",
      {u8R"html(<div class=g rect="0 0 128 222"><div rect="0 0 30 60">xx</div><div class=s rect=)html"
       u8R"html("34 66 94 156"><div rect="34 66 40 70">ab</div><div rect="78 66 50 70">cdef</div)html"
       u8R"html(><div rect="34 142 40 80" style='padding:3px 5px 7px 9px'>g</div><div rect="78 1)html"
       u8R"html(42 50 80">hi jk</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: vertical-lr; direction: ltr; font: 16px)html"
      u8R"html(/20px 'Liberation Sans'; grid: auto auto auto / auto auto auto; gap: 4px 6px } .)html"
      u8R"html(s { display: grid; writing-mode: horizontal-tb; direction: ltr; grid: subgrid / )html"
      u8R"html(subgrid; grid-area: 2 / 2 / 4 / 4; margin: 1px 2px 3px 4px; padding: 5px 6px 7px)html"
      u8R"html( 8px; border: 1px solid })html",
      {u8R"html(<div class=g rect="0 0 103.15625 96"><div rect="0 0 20 16">xx</div><div class=s )html"
       u8R"html(rect="28 23 73.15625 70"><div rect="37 29 22.90625 20">ab</div><div rect="63.906)html"
       u8R"html(25 29 30.25 20">cdef</div><div rect="37 55 22.90625 30" style='padding:3px 5px 7)html"
       u8R"html(px 9px'>g</div><div rect="63.90625 55 30.25 30">hi jk</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: vertical-lr; direction: ltr; font: 16px)html"
      u8R"html(/20px 'Liberation Sans'; grid: 30px 40px 50px / 60px 70px 80px; gap: 4px 6px } .)html"
      u8R"html(s { display: grid; writing-mode: horizontal-tb; direction: rtl; grid: subgrid / )html"
      u8R"html(subgrid; grid-area: 2 / 2 / 4 / 4 })html",
      {u8R"html(<div class=g rect="0 0 128 222"><div rect="0 0 30 60">xx</div><div class=s rect=)html"
       u8R"html("34 66 94 156"><div rect="78 66 50 70">ab</div><div rect="34 66 40 70">cdef</div)html"
       u8R"html(><div rect="78 142 50 80" style='padding:3px 5px 7px 9px'>g</div><div rect="34 1)html"
       u8R"html(42 40 80">hi jk</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: vertical-lr; direction: ltr; font: 16px)html"
      u8R"html(/20px 'Liberation Sans'; grid: auto auto auto / auto auto auto; gap: 4px 6px } .)html"
      u8R"html(s { display: grid; writing-mode: horizontal-tb; direction: rtl; grid: subgrid / )html"
      u8R"html(subgrid; grid-area: 2 / 2 / 4 / 4; margin: 1px 2px 3px 4px; padding: 5px 6px 7px)html"
      u8R"html( 8px; border: 1px solid })html",
      {u8R"html(<div class=g rect="0 0 103.15625 96"><div rect="0 0 20 16">xx</div><div class=s )html"
       u8R"html(rect="28 23 73.15625 70"><div rect="71.25 29 22.90625 20">ab</div><div rect="37 )html"
       u8R"html(29 30.25 20">cdef</div><div rect="71.25 55 22.90625 30" style='padding:3px 5px 7)html"
       u8R"html(px 9px'>g</div><div rect="37 55 30.25 30">hi jk</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: vertical-lr; direction: rtl; font: 16px)html"
      u8R"html(/20px 'Liberation Sans'; grid: 30px 40px 50px / 60px 70px 80px; gap: 4px 6px } .)html"
      u8R"html(s { display: grid; writing-mode: horizontal-tb; direction: ltr; grid: subgrid / )html"
      u8R"html(subgrid; grid-area: 2 / 2 / 4 / 4 })html",
      {u8R"html(<div class=g rect="0 0 128 222"><div rect="0 162 30 60">xx</div><div class=s rec)html"
       u8R"html(t="34 0 94 156"><div rect="34 0 40 80">ab</div><div rect="78 0 50 80">cdef</div>)html"
       u8R"html(<div rect="34 86 40 70" style='padding:3px 5px 7px 9px'>g</div><div rect="78 86 )html"
       u8R"html(50 70">hi jk</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: vertical-lr; direction: rtl; font: 16px)html"
      u8R"html(/20px 'Liberation Sans'; grid: auto auto auto / auto auto auto; gap: 4px 6px } .)html"
      u8R"html(s { display: grid; writing-mode: horizontal-tb; direction: ltr; grid: subgrid / )html"
      u8R"html(subgrid; grid-area: 2 / 2 / 4 / 4; margin: 1px 2px 3px 4px; padding: 5px 6px 7px)html"
      u8R"html( 8px; border: 1px solid })html",
      {u8R"html(<div class=g rect="0 0 103.15625 96"><div rect="0 80 20 16">xx</div><div class=s)html"
       u8R"html( rect="28 1 73.15625 70"><div rect="37 7 22.90625 20">ab</div><div rect="63.9062)html"
       u8R"html(5 7 30.25 20">cdef</div><div rect="37 33 22.90625 30" style='padding:3px 5px 7px)html"
       u8R"html( 9px'>g</div><div rect="63.90625 33 30.25 30">hi jk</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: vertical-lr; direction: ltr; font: 16px)html"
      u8R"html(/20px 'Liberation Sans'; grid: auto auto auto / auto auto auto; gap: 4px 6px } .)html"
      u8R"html(s { display: grid; writing-mode: horizontal-tb; direction: ltr; grid: auto auto )html"
      u8R"html(/ subgrid; grid-area: 2 / 2 / 4 / 4; padding: 2px 3px 4px 5px })html",
      {u8R"html(<div class=g rect="0 0 89.15625 78"><div rect="0 0 20 16">xx</div><div class=s r)html"
       u8R"html(ect="24 22 65.15625 56"><div rect="29 24 22.90625 20">ab</div><div rect="55.9062)html"
       u8R"html(5 24 30.25 20">cdef</div><div rect="29 44 22.90625 30" style='padding:3px 5px 7p)html"
       u8R"html(x 9px'>g</div><div rect="55.90625 44 30.25 30">hi jk</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: vertical-lr; direction: ltr; font: 16px)html"
      u8R"html(/20px 'Liberation Sans'; grid: auto auto auto / auto auto auto; gap: 4px 6px } .)html"
      u8R"html(s { display: grid; writing-mode: horizontal-tb; direction: ltr; grid: subgrid / )html"
      u8R"html(auto auto; grid-area: 2 / 2 / 4 / 4; padding: 2px 3px 4px 5px })html",
      {u8R"html(<div class=g rect="0 0 85.15625 84"><div rect="0 0 20 16">xx</div><div class=s r)html"
       u8R"html(ect="24 22 61.15625 62"><div rect="29 24 22.90625 20">ab</div><div rect="51.9062)html"
       u8R"html(5 24 30.25 20">cdef</div><div rect="29 50 22.90625 30" style='padding:3px 5px 7p)html"
       u8R"html(x 9px'>g</div><div rect="51.90625 50 30.25 30">hi jk</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: vertical-lr; direction: ltr; font: 16px)html"
      u8R"html(/20px 'Liberation Sans'; grid: auto auto auto / auto auto auto; gap: 4px 6px } .)html"
      u8R"html(s { display: grid; writing-mode: horizontal-tb; direction: ltr; grid: subgrid / )html"
      u8R"html(subgrid; grid-area: 2 / 2 / 4 / 4; gap: 10px 2px })html",
      {u8R"html(<div class=g rect="0 0 79.15625 82"><div rect="0 0 20 16">xx</div><div class=s r)html"
       u8R"html(ect="24 22 55.15625 60"><div rect="24 22 22.90625 20">ab</div><div rect="48.9062)html"
       u8R"html(5 22 30.25 20">cdef</div><div rect="24 52 22.90625 30" style='padding:3px 5px 7p)html"
       u8R"html(x 9px'>g</div><div rect="48.90625 52 30.25 30">hi jk</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: vertical-lr; direction: ltr; font: 16px)html"
      u8R"html(/20px 'Liberation Sans'; grid: auto auto auto / auto auto auto; gap: 4px 6px; wi)html"
      u8R"html(dth: 300px; height: 280px } .s { display: grid; writing-mode: horizontal-tb; dir)html"
      u8R"html(ection: ltr; grid: subgrid / subgrid; grid-area: 1 / 1 / 4 / 4; padding: 2px 3px)html"
      u8R"html( 4px 5px })html",
      {u8R"html(<div class=g rect="0 0 300 280"><div class=s rect="0 0 299.96875 279.96875"><div)html"
       u8R"html( rect="5 2 89.625 92.65625">ab</div><div rect="98.625 100.65625 198.34375 175.31)html"
       u8R"html(25" style='display:grid;grid:subgrid/subgrid;grid-area:2/2/4/4;writing-mode:hori)html"
       u8R"html(zontal-tb;padding:3px 2px 1px 6px'><div rect="104.625 103.65625 96.71875 92.6562)html"
       u8R"html(5">klm</div><div rect="205.34375 103.65625 89.625 92.65625">no</div></div></div>)html"
       u8R"html(</div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: vertical-lr; direction: ltr; font: 16px)html"
      u8R"html(/20px 'Liberation Sans'; grid: 30px 40px 50px / 60px 70px 80px; gap: 4px 6px } .)html"
      u8R"html(s { display: grid; writing-mode: vertical-rl; direction: ltr; grid: subgrid / su)html"
      u8R"html(bgrid; grid-area: 2 / 2 / 4 / 4 })html",
      {u8R"html(<div class=g rect="0 0 128 222"><div rect="0 0 30 60">xx</div><div class=s rect=)html"
       u8R"html("34 66 94 156"><div rect="78 66 50 70">ab</div><div rect="78 142 50 80">cdef</di)html"
       u8R"html(v><div rect="34 66 40 70" style='padding:3px 5px 7px 9px'>g</div><div rect="34 1)html"
       u8R"html(42 40 80">hi jk</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: vertical-lr; direction: ltr; font: 16px)html"
      u8R"html(/20px 'Liberation Sans'; grid: auto auto auto / auto auto auto; gap: 4px 6px } .)html"
      u8R"html(s { display: grid; writing-mode: vertical-rl; direction: ltr; grid: subgrid / su)html"
      u8R"html(bgrid; grid-area: 2 / 2 / 4 / 4; margin: 1px 2px 3px 4px; padding: 5px 6px 7px 8)html"
      u8R"html(px; border: 1px solid })html",
      {u8R"html(<div class=g rect="0 0 104 95.15625"><div rect="0 0 20 16">xx</div><div class=s )html"
       u8R"html(rect="28 23 74 69.15625"><div rect="75 29 20 18.90625">ab</div><div rect="75 53.)html"
       u8R"html(90625 20 30.25">cdef</div><div rect="37 29 34 18.90625" style='padding:3px 5px 7)html"
       u8R"html(px 9px'>g</div><div rect="37 53.90625 34 30.25">hi jk</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: vertical-lr; direction: ltr; font: 16px)html"
      u8R"html(/20px 'Liberation Sans'; grid: 30px 40px 50px / 60px 70px 80px; gap: 4px 6px } .)html"
      u8R"html(s { display: grid; writing-mode: vertical-rl; direction: rtl; grid: subgrid / su)html"
      u8R"html(bgrid; grid-area: 2 / 2 / 4 / 4 })html",
      {u8R"html(<div class=g rect="0 0 128 222"><div rect="0 0 30 60">xx</div><div class=s rect=)html"
       u8R"html("34 66 94 156"><div rect="78 142 50 80">ab</div><div rect="78 66 50 70">cdef</di)html"
       u8R"html(v><div rect="34 142 40 80" style='padding:3px 5px 7px 9px'>g</div><div rect="34 )html"
       u8R"html(66 40 70">hi jk</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: vertical-lr; direction: ltr; font: 16px)html"
      u8R"html(/20px 'Liberation Sans'; grid: auto auto auto / auto auto auto; gap: 4px 6px } .)html"
      u8R"html(s { display: grid; writing-mode: vertical-rl; direction: rtl; grid: subgrid / su)html"
      u8R"html(bgrid; grid-area: 2 / 2 / 4 / 4; margin: 1px 2px 3px 4px; padding: 5px 6px 7px 8)html"
      u8R"html(px; border: 1px solid })html",
      {u8R"html(<div class=g rect="0 0 104 95.15625"><div rect="0 0 20 16">xx</div><div class=s )html"
       u8R"html(rect="28 23 74 69.15625"><div rect="75 65.25 20 18.90625">ab</div><div rect="75 )html"
       u8R"html(29 20 30.25">cdef</div><div rect="37 65.25 34 18.90625" style='padding:3px 5px 7)html"
       u8R"html(px 9px'>g</div><div rect="37 29 34 30.25">hi jk</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: vertical-lr; direction: rtl; font: 16px)html"
      u8R"html(/20px 'Liberation Sans'; grid: 30px 40px 50px / 60px 70px 80px; gap: 4px 6px } .)html"
      u8R"html(s { display: grid; writing-mode: vertical-rl; direction: ltr; grid: subgrid / su)html"
      u8R"html(bgrid; grid-area: 2 / 2 / 4 / 4 })html",
      {u8R"html(<div class=g rect="0 0 128 222"><div rect="0 162 30 60">xx</div><div class=s rec)html"
       u8R"html(t="34 0 94 156"><div rect="78 0 50 80">ab</div><div rect="78 86 50 70">cdef</div)html"
       u8R"html(><div rect="34 0 40 80" style='padding:3px 5px 7px 9px'>g</div><div rect="34 86 )html"
       u8R"html(40 70">hi jk</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: vertical-lr; direction: rtl; font: 16px)html"
      u8R"html(/20px 'Liberation Sans'; grid: auto auto auto / auto auto auto; gap: 4px 6px } .)html"
      u8R"html(s { display: grid; writing-mode: vertical-rl; direction: ltr; grid: subgrid / su)html"
      u8R"html(bgrid; grid-area: 2 / 2 / 4 / 4; margin: 1px 2px 3px 4px; padding: 5px 6px 7px 8)html"
      u8R"html(px; border: 1px solid })html",
      {u8R"html(<div class=g rect="0 0 104 95.15625"><div rect="0 79.15625 20 16">xx</div><div c)html"
       u8R"html(lass=s rect="28 1 74 69.15625"><div rect="75 7 20 18.90625">ab</div><div rect="7)html"
       u8R"html(5 31.90625 20 30.25">cdef</div><div rect="37 7 34 18.90625" style='padding:3px 5)html"
       u8R"html(px 7px 9px'>g</div><div rect="37 31.90625 34 30.25">hi jk</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: vertical-lr; direction: ltr; font: 16px)html"
      u8R"html(/20px 'Liberation Sans'; grid: auto auto auto / auto auto auto; gap: 4px 6px } .)html"
      u8R"html(s { display: grid; writing-mode: vertical-rl; direction: ltr; grid: auto auto / )html"
      u8R"html(subgrid; grid-area: 2 / 2 / 4 / 4; padding: 2px 3px 4px 5px })html",
      {u8R"html(<div class=g rect="0 0 86 83.15625"><div rect="0 0 20 16">xx</div><div class=s r)html"
       u8R"html(ect="24 22 62 61.15625"><div rect="63 24 20 18.90625">ab</div><div rect="63 48.9)html"
       u8R"html(0625 20 30.25">cdef</div><div rect="29 24 34 18.90625" style='padding:3px 5px 7p)html"
       u8R"html(x 9px'>g</div><div rect="29 48.90625 34 30.25">hi jk</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: vertical-lr; direction: ltr; font: 16px)html"
      u8R"html(/20px 'Liberation Sans'; grid: auto auto auto / auto auto auto; gap: 4px 6px } .)html"
      u8R"html(s { display: grid; writing-mode: vertical-rl; direction: ltr; grid: subgrid / au)html"
      u8R"html(to auto; grid-area: 2 / 2 / 4 / 4; padding: 2px 3px 4px 5px })html",
      {u8R"html(<div class=g rect="0 0 90 77.15625"><div rect="0 0 20 16">xx</div><div class=s r)html"
       u8R"html(ect="24 22 66 55.15625"><div rect="67 24 20 18.90625">ab</div><div rect="67 42.9)html"
       u8R"html(0625 20 30.25">cdef</div><div rect="29 24 34 18.90625" style='padding:3px 5px 7p)html"
       u8R"html(x 9px'>g</div><div rect="29 42.90625 34 30.25">hi jk</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: vertical-lr; direction: ltr; font: 16px)html"
      u8R"html(/20px 'Liberation Sans'; grid: auto auto auto / auto auto auto; gap: 4px 6px } .)html"
      u8R"html(s { display: grid; writing-mode: vertical-rl; direction: ltr; grid: subgrid / su)html"
      u8R"html(bgrid; grid-area: 2 / 2 / 4 / 4; gap: 10px 2px })html",
      {u8R"html(<div class=g rect="0 0 88 73.15625"><div rect="0 0 20 16">xx</div><div class=s r)html"
       u8R"html(ect="24 22 64 51.15625"><div rect="68 22 20 18.90625">ab</div><div rect="68 42.9)html"
       u8R"html(0625 20 30.25">cdef</div><div rect="24 22 34 18.90625" style='padding:3px 5px 7p)html"
       u8R"html(x 9px'>g</div><div rect="24 42.90625 34 30.25">hi jk</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: vertical-lr; direction: ltr; font: 16px)html"
      u8R"html(/20px 'Liberation Sans'; grid: auto auto auto / auto auto auto; gap: 4px 6px; wi)html"
      u8R"html(dth: 300px; height: 280px } .s { display: grid; writing-mode: vertical-rl; direc)html"
      u8R"html(tion: ltr; grid: subgrid / subgrid; grid-area: 1 / 1 / 4 / 4; padding: 2px 3px 4)html"
      u8R"html(px 5px })html",
      {u8R"html(<div class=g rect="0 0 300 280"><div class=s rect="0 0 299.96875 279.96875"><div)html"
       u8R"html( rect="205.875 2 91.09375 91.1875">ab</div><div rect="5 99.1875 196.875 176.7812)html"
       u8R"html(5" style='display:grid;grid:subgrid/subgrid;grid-area:2/2/4/4;writing-mode:horiz)html"
       u8R"html(ontal-tb;padding:3px 2px 1px 6px'><div rect="11 102.1875 95.984375 93.390625">kl)html"
       u8R"html(m</div><div rect="110.984375 102.1875 88.890625 93.390625">no</div></div></div><)html"
       u8R"html(/div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: vertical-lr; direction: ltr; font: 16px)html"
      u8R"html(/20px 'Liberation Sans'; grid: 30px 40px 50px / 60px 70px 80px; gap: 4px 6px } .)html"
      u8R"html(s { display: grid; writing-mode: vertical-lr; direction: ltr; grid: subgrid / su)html"
      u8R"html(bgrid; grid-area: 2 / 2 / 4 / 4 })html",
      {u8R"html(<div class=g rect="0 0 128 222"><div rect="0 0 30 60">xx</div><div class=s rect=)html"
       u8R"html("34 66 94 156"><div rect="34 66 40 70">ab</div><div rect="34 142 40 80">cdef</di)html"
       u8R"html(v><div rect="78 66 50 70" style='padding:3px 5px 7px 9px'>g</div><div rect="78 1)html"
       u8R"html(42 50 80">hi jk</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: vertical-lr; direction: ltr; font: 16px)html"
      u8R"html(/20px 'Liberation Sans'; grid: auto auto auto / auto auto auto; gap: 4px 6px } .)html"
      u8R"html(s { display: grid; writing-mode: vertical-lr; direction: ltr; grid: subgrid / su)html"
      u8R"html(bgrid; grid-area: 2 / 2 / 4 / 4; margin: 1px 2px 3px 4px; padding: 5px 6px 7px 8)html"
      u8R"html(px; border: 1px solid })html",
      {u8R"html(<div class=g rect="0 0 104 95.15625"><div rect="0 0 20 16">xx</div><div class=s )html"
       u8R"html(rect="28 23 74 69.15625"><div rect="37 29 20 18.90625">ab</div><div rect="37 53.)html"
       u8R"html(90625 20 30.25">cdef</div><div rect="61 29 34 18.90625" style='padding:3px 5px 7)html"
       u8R"html(px 9px'>g</div><div rect="61 53.90625 34 30.25">hi jk</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: vertical-lr; direction: ltr; font: 16px)html"
      u8R"html(/20px 'Liberation Sans'; grid: 30px 40px 50px / 60px 70px 80px; gap: 4px 6px } .)html"
      u8R"html(s { display: grid; writing-mode: vertical-lr; direction: rtl; grid: subgrid / su)html"
      u8R"html(bgrid; grid-area: 2 / 2 / 4 / 4 })html",
      {u8R"html(<div class=g rect="0 0 128 222"><div rect="0 0 30 60">xx</div><div class=s rect=)html"
       u8R"html("34 66 94 156"><div rect="34 142 40 80">ab</div><div rect="34 66 40 70">cdef</di)html"
       u8R"html(v><div rect="78 142 50 80" style='padding:3px 5px 7px 9px'>g</div><div rect="78 )html"
       u8R"html(66 50 70">hi jk</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: vertical-lr; direction: ltr; font: 16px)html"
      u8R"html(/20px 'Liberation Sans'; grid: auto auto auto / auto auto auto; gap: 4px 6px } .)html"
      u8R"html(s { display: grid; writing-mode: vertical-lr; direction: rtl; grid: subgrid / su)html"
      u8R"html(bgrid; grid-area: 2 / 2 / 4 / 4; margin: 1px 2px 3px 4px; padding: 5px 6px 7px 8)html"
      u8R"html(px; border: 1px solid })html",
      {u8R"html(<div class=g rect="0 0 104 95.15625"><div rect="0 0 20 16">xx</div><div class=s )html"
       u8R"html(rect="28 23 74 69.15625"><div rect="37 65.25 20 18.90625">ab</div><div rect="37 )html"
       u8R"html(29 20 30.25">cdef</div><div rect="61 65.25 34 18.90625" style='padding:3px 5px 7)html"
       u8R"html(px 9px'>g</div><div rect="61 29 34 30.25">hi jk</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: vertical-lr; direction: rtl; font: 16px)html"
      u8R"html(/20px 'Liberation Sans'; grid: 30px 40px 50px / 60px 70px 80px; gap: 4px 6px } .)html"
      u8R"html(s { display: grid; writing-mode: vertical-lr; direction: ltr; grid: subgrid / su)html"
      u8R"html(bgrid; grid-area: 2 / 2 / 4 / 4 })html",
      {u8R"html(<div class=g rect="0 0 128 222"><div rect="0 162 30 60">xx</div><div class=s rec)html"
       u8R"html(t="34 0 94 156"><div rect="34 0 40 80">ab</div><div rect="34 86 40 70">cdef</div)html"
       u8R"html(><div rect="78 0 50 80" style='padding:3px 5px 7px 9px'>g</div><div rect="78 86 )html"
       u8R"html(50 70">hi jk</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: vertical-lr; direction: rtl; font: 16px)html"
      u8R"html(/20px 'Liberation Sans'; grid: auto auto auto / auto auto auto; gap: 4px 6px } .)html"
      u8R"html(s { display: grid; writing-mode: vertical-lr; direction: ltr; grid: subgrid / su)html"
      u8R"html(bgrid; grid-area: 2 / 2 / 4 / 4; margin: 1px 2px 3px 4px; padding: 5px 6px 7px 8)html"
      u8R"html(px; border: 1px solid })html",
      {u8R"html(<div class=g rect="0 0 104 95.15625"><div rect="0 79.15625 20 16">xx</div><div c)html"
       u8R"html(lass=s rect="28 1 74 69.15625"><div rect="37 7 20 18.90625">ab</div><div rect="3)html"
       u8R"html(7 31.90625 20 30.25">cdef</div><div rect="61 7 34 18.90625" style='padding:3px 5)html"
       u8R"html(px 7px 9px'>g</div><div rect="61 31.90625 34 30.25">hi jk</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: vertical-lr; direction: ltr; font: 16px)html"
      u8R"html(/20px 'Liberation Sans'; grid: auto auto auto / auto auto auto; gap: 4px 6px } .)html"
      u8R"html(s { display: grid; writing-mode: vertical-lr; direction: ltr; grid: auto auto / )html"
      u8R"html(subgrid; grid-area: 2 / 2 / 4 / 4; padding: 2px 3px 4px 5px })html",
      {u8R"html(<div class=g rect="0 0 86 83.15625"><div rect="0 0 20 16">xx</div><div class=s r)html"
       u8R"html(ect="24 22 62 61.15625"><div rect="29 24 20 18.90625">ab</div><div rect="29 48.9)html"
       u8R"html(0625 20 30.25">cdef</div><div rect="49 24 34 18.90625" style='padding:3px 5px 7p)html"
       u8R"html(x 9px'>g</div><div rect="49 48.90625 34 30.25">hi jk</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: vertical-lr; direction: ltr; font: 16px)html"
      u8R"html(/20px 'Liberation Sans'; grid: auto auto auto / auto auto auto; gap: 4px 6px } .)html"
      u8R"html(s { display: grid; writing-mode: vertical-lr; direction: ltr; grid: subgrid / au)html"
      u8R"html(to auto; grid-area: 2 / 2 / 4 / 4; padding: 2px 3px 4px 5px })html",
      {u8R"html(<div class=g rect="0 0 90 77.15625"><div rect="0 0 20 16">xx</div><div class=s r)html"
       u8R"html(ect="24 22 66 55.15625"><div rect="29 24 20 18.90625">ab</div><div rect="29 42.9)html"
       u8R"html(0625 20 30.25">cdef</div><div rect="53 24 34 18.90625" style='padding:3px 5px 7p)html"
       u8R"html(x 9px'>g</div><div rect="53 42.90625 34 30.25">hi jk</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: vertical-lr; direction: ltr; font: 16px)html"
      u8R"html(/20px 'Liberation Sans'; grid: auto auto auto / auto auto auto; gap: 4px 6px } .)html"
      u8R"html(s { display: grid; writing-mode: vertical-lr; direction: ltr; grid: subgrid / su)html"
      u8R"html(bgrid; grid-area: 2 / 2 / 4 / 4; gap: 10px 2px })html",
      {u8R"html(<div class=g rect="0 0 88 73.15625"><div rect="0 0 20 16">xx</div><div class=s r)html"
       u8R"html(ect="24 22 64 51.15625"><div rect="24 22 20 18.90625">ab</div><div rect="24 42.9)html"
       u8R"html(0625 20 30.25">cdef</div><div rect="54 22 34 18.90625" style='padding:3px 5px 7p)html"
       u8R"html(x 9px'>g</div><div rect="54 42.90625 34 30.25">hi jk</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: vertical-lr; direction: ltr; font: 16px)html"
      u8R"html(/20px 'Liberation Sans'; grid: auto auto auto / auto auto auto; gap: 4px 6px; wi)html"
      u8R"html(dth: 300px; height: 280px } .s { display: grid; writing-mode: vertical-lr; direc)html"
      u8R"html(tion: ltr; grid: subgrid / subgrid; grid-area: 1 / 1 / 4 / 4; padding: 2px 3px 4)html"
      u8R"html(px 5px })html",
      {u8R"html(<div class=g rect="0 0 300 280"><div class=s rect="0 0 299.96875 279.96875"><div)html"
       u8R"html( rect="5 2 91.09375 91.1875">ab</div><div rect="100.09375 99.1875 196.875 176.78)html"
       u8R"html(125" style='display:grid;grid:subgrid/subgrid;grid-area:2/2/4/4;writing-mode:hor)html"
       u8R"html(izontal-tb;padding:3px 2px 1px 6px'><div rect="106.09375 102.1875 95.984375 93.3)html"
       u8R"html(90625">klm</div><div rect="206.07812 102.1875 88.890625 93.390625">no</div></div)html"
       u8R"html(></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.grid { display: inline-grid; grid-auto-columns: 15px; border: 1px solid; vertic)html"
      u8R"html(al-align: top } .s { display: grid; grid-template-columns: subgrid; grid-column:)html"
      u8R"html( 3 / span 4 } .f { grid-template-columns: subgrid repeat(auto-fill, [y]) [z] [z])html"
      u8R"html( [z] [z] } .grid > .s > .v { writing-mode: vertical-lr; grid-template-rows: subg)html"
      u8R"html(rid; grid-template-columns: initial; grid-column: 1 / span 4; grid-auto-columns:)html"
      u8R"html( 8px; grid-auto-flow: column } .v > * { writing-mode: horizontal-tb })html",
      {u8R"html(<div rect="0 0 800 10"><div class=grid rect="0 0 92 10"><div class='s f' rect="3)html"
       u8R"html(1 1 60 8"><div class='s v' rect="31 1 60 8" style=''><div rect="31 1 15 8" style)html"
       u8R"html(="grid-row:1"></div></div></div></div></div>)html",
       u8R"html(<div rect="0 0 800 18"><div class=grid rect="0 0 92 18"><div class='s f' rect="3)html"
       u8R"html(1 1 60 16"><div class='s v' rect="31 1 60 16" style=''><div rect="31 1 15 8" sty)html"
       u8R"html(le="grid-row:1"></div><div rect="31 9 15 8" style="grid-row:1"></div></div></div)html"
       u8R"html(></div></div>)html",
       u8R"html(<div rect="0 0 800 10"><div class=grid rect="0 0 92 10"><div class='s f' rect="3)html"
       u8R"html(1 1 60 8"><div class='s v' rect="31 1 60 8" style=''><div rect="31 1 15 8" style)html"
       u8R"html(="grid-row:1"></div><div rect="46 1 15 8" style="grid-row:2"></div></div></div><)html"
       u8R"html(/div></div>)html",
       u8R"html(<div rect="0 0 800 18"><div class=grid rect="0 0 92 18"><div class='s f' rect="3)html"
       u8R"html(1 1 60 16"><div class='s v' rect="31 1 60 16" style=''><div rect="46 1 15 8" sty)html"
       u8R"html(le="grid-row:z 1"></div><div rect="61 1 15 8" style="grid-row:z 2"></div><div re)html"
       u8R"html(ct="31 9 15 8" style="grid-row:y 1"></div></div></div></div></div>)html",
       u8R"html(<div rect="0 0 800 42"><div class=grid rect="0 0 92 42"><div class='s f' rect="3)html"
       u8R"html(1 1 60 40"><div class='s v' rect="31 1 60 40" style='grid-auto-columns:20px'><di)html"
       u8R"html(v rect="31 1 15 20" style="grid-row:1"></div><div rect="31 21 15 20" style="grid)html"
       u8R"html(-row:1"></div></div></div></div></div>)html",
       u8R"html(<div rect="0 0 800 18"><div class=grid rect="0 0 92 18"><div class='s f' rect="3)html"
       u8R"html(1 1 60 16"><div class='s v' rect="31 1 60 16" style='grid-auto-flow:row'><div re)html"
       u8R"html(ct="31 1 15 8" style="grid-row:1"></div><div rect="31 9 15 8" style="grid-row:1")html"
       u8R"html(></div></div></div></div></div>)html",
       u8R"html(<div rect="0 0 800 10"><div class=grid rect="0 0 92 2"><div class='s f' rect="31)html"
       u8R"html( 1 60 0"><div class='s v' rect="31 1 60 0" style='writing-mode:horizontal-tb;gri)html"
       u8R"html(d-auto-flow:row;grid-auto-rows:8px'><div rect="31 1 8 0" style="grid-row:1"></di)html"
       u8R"html(v><div rect="39 1 8 0" style="grid-row:1"></div></div></div></div></div>)html"});
    // A subgrid's implied span comes from its line names, and lines named in its parent are where they are
    // there whichever way it runs, neither of which Chrome does here.
    // @see https://drafts.csswg.org/css-grid-2/#subgrid-span
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: horizontal-tb; direction: ltr; font: 16)html"
      u8R"html(px/20px 'Liberation Sans'; grid: [p] 30px [q] 40px [r] 50px / [u] 60px [v] 70px )html"
      u8R"html([w] 80px;  } .s { display: grid; writing-mode: vertical-rl; direction: ltr; grid)html"
      u8R"html(: subgrid / subgrid; grid-area: 1 / 1 / 4 / 4 })html",
      {u8R"html(<div class=g rect="0 0 210 120"><div class=s rect="0 0 210 120"><div rect="130 3)html"
       u8R"html(0 80 40" style='grid-column: q'>a</div><div rect="60 0 70 30" style='grid-row: w)html"
       u8R"html('>b</div><div rect="130 70 80 50" style='grid-column: v'>c</div><div rect="0 0 6)html"
       u8R"html(0 30" style='grid-row: r'>d</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: horizontal-tb; direction: ltr; font: 16)html"
      u8R"html(px/20px 'Liberation Sans'; grid: 30px 40px 50px / 60px 70px 80px;  } .s { displa)html"
      u8R"html(y: grid; writing-mode: vertical-rl; direction: ltr; grid: subgrid [a] [b] [c] / )html"
      u8R"html(subgrid [a] [b];  })html",
      {u8R"html(<div class=g rect="0 0 210 120"><div rect="0 0 60 30">xx</div><div class=s rect=)html"
       u8R"html("60 0 150 30"><div rect="130 0 80 30">a</div><div rect="60 0 70 30">b</div></div)html"
       u8R"html(></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: horizontal-tb; direction: ltr; font: 16)html"
      u8R"html(px/20px 'Liberation Sans'; grid: [p] 30px [q] 40px [r] 50px / [u] 60px [v] 70px )html"
      u8R"html([w] 80px;  } .s { display: grid; writing-mode: vertical-lr; direction: ltr; grid)html"
      u8R"html(: subgrid / subgrid; grid-area: 1 / 1 / 4 / 4 })html",
      {u8R"html(<div class=g rect="0 0 210 120"><div class=s rect="0 0 210 120"><div rect="0 30 )html"
       u8R"html(60 40" style='grid-column: q'>a</div><div rect="130 0 80 30" style='grid-row: w')html"
       u8R"html(>b</div><div rect="0 70 60 50" style='grid-column: v'>c</div><div rect="130 30 8)html"
       u8R"html(0 40" style='grid-row: r'>d</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: horizontal-tb; direction: ltr; font: 16)html"
      u8R"html(px/20px 'Liberation Sans'; grid: 30px 40px 50px / 60px 70px 80px;  } .s { displa)html"
      u8R"html(y: grid; writing-mode: vertical-lr; direction: ltr; grid: subgrid [a] [b] [c] / )html"
      u8R"html(subgrid [a] [b];  })html",
      {u8R"html(<div class=g rect="0 0 210 120"><div rect="0 0 60 30">xx</div><div class=s rect=)html"
       u8R"html("60 0 150 30"><div rect="60 0 70 30">a</div><div rect="130 0 80 30">b</div></div)html"
       u8R"html(></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: vertical-rl; direction: ltr; font: 16px)html"
      u8R"html(/20px 'Liberation Sans'; grid: [p] 30px [q] 40px [r] 50px / [u] 60px [v] 70px [w)html"
      u8R"html(] 80px;  } .s { display: grid; writing-mode: horizontal-tb; direction: ltr; grid)html"
      u8R"html(: subgrid / subgrid; grid-area: 1 / 1 / 4 / 4 })html",
      {u8R"html(<div class=g rect="0 0 120 210"><div class=s rect="0 0 120 210"><div rect="90 0 )html"
       u8R"html(30 60" style='grid-column: q'>a</div><div rect="0 130 50 80" style='grid-row: w')html"
       u8R"html(>b</div><div rect="90 60 30 70" style='grid-column: v'>c</div><div rect="50 130 )html"
       u8R"html(40 80" style='grid-row: r'>d</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: vertical-rl; direction: ltr; font: 16px)html"
      u8R"html(/20px 'Liberation Sans'; grid: 30px 40px 50px / 60px 70px 80px;  } .s { display:)html"
      u8R"html( grid; writing-mode: horizontal-tb; direction: ltr; grid: subgrid [a] [b] [c] / )html"
      u8R"html(subgrid [a] [b];  })html",
      {u8R"html(<div class=g rect="0 0 120 210"><div rect="90 0 30 60">xx</div><div class=s rect)html"
       u8R"html(="90 60 30 150"><div rect="90 60 30 70">a</div><div rect="90 130 30 80">b</div><)html"
       u8R"html(/div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: vertical-rl; direction: ltr; font: 16px)html"
      u8R"html(/20px 'Liberation Sans'; grid: [p] 30px [q] 40px [r] 50px / [u] 60px [v] 70px [w)html"
      u8R"html(] 80px;  } .s { display: grid; writing-mode: vertical-rl; direction: ltr; grid: )html"
      u8R"html(subgrid / subgrid; grid-area: 1 / 1 / 4 / 4 })html",
      {u8R"html(<div class=g rect="0 0 120 210"><div class=s rect="0 0 120 210"><div rect="90 13)html"
       u8R"html(0 30 80" style='grid-column: q'>a</div><div rect="0 0 50 60" style='grid-row: w')html"
       u8R"html(>b</div><div rect="50 60 40 70" style='grid-column: v'>c</div><div rect="0 60 50)html"
       u8R"html( 70" style='grid-row: r'>d</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: vertical-rl; direction: ltr; font: 16px)html"
      u8R"html(/20px 'Liberation Sans'; grid: 30px 40px 50px / 60px 70px 80px;  } .s { display:)html"
      u8R"html( grid; writing-mode: vertical-rl; direction: ltr; grid: subgrid [a] [b] [c] / su)html"
      u8R"html(bgrid [a] [b];  })html",
      {u8R"html(<div class=g rect="0 0 120 210"><div rect="90 0 30 60">xx</div><div class=s rect)html"
       u8R"html(="50 60 70 70"><div rect="90 60 30 70">a</div><div rect="50 60 40 70">b</div></d)html"
       u8R"html(iv></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: vertical-rl; direction: ltr; font: 16px)html"
      u8R"html(/20px 'Liberation Sans'; grid: [p] 30px [q] 40px [r] 50px / [u] 60px [v] 70px [w)html"
      u8R"html(] 80px;  } .s { display: grid; writing-mode: vertical-lr; direction: ltr; grid: )html"
      u8R"html(subgrid / subgrid; grid-area: 1 / 1 / 4 / 4 })html",
      {u8R"html(<div class=g rect="0 0 120 210"><div class=s rect="0 0 120 210"><div rect="0 130)html"
       u8R"html( 50 80" style='grid-column: q'>a</div><div rect="90 0 30 60" style='grid-row: w')html"
       u8R"html(>b</div><div rect="50 60 40 70" style='grid-column: v'>c</div><div rect="50 0 40)html"
       u8R"html( 60" style='grid-row: r'>d</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: vertical-rl; direction: ltr; font: 16px)html"
      u8R"html(/20px 'Liberation Sans'; grid: 30px 40px 50px / 60px 70px 80px;  } .s { display:)html"
      u8R"html( grid; writing-mode: vertical-lr; direction: ltr; grid: subgrid [a] [b] [c] / su)html"
      u8R"html(bgrid [a] [b];  })html",
      {u8R"html(<div class=g rect="0 0 120 210"><div rect="90 0 30 60">xx</div><div class=s rect)html"
       u8R"html(="50 60 70 70"><div rect="50 60 40 70">a</div><div rect="90 60 30 70">b</div></d)html"
       u8R"html(iv></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: vertical-lr; direction: ltr; font: 16px)html"
      u8R"html(/20px 'Liberation Sans'; grid: [p] 30px [q] 40px [r] 50px / [u] 60px [v] 70px [w)html"
      u8R"html(] 80px;  } .s { display: grid; writing-mode: horizontal-tb; direction: ltr; grid)html"
      u8R"html(: subgrid / subgrid; grid-area: 1 / 1 / 4 / 4 })html",
      {u8R"html(<div class=g rect="0 0 120 210"><div class=s rect="0 0 120 210"><div rect="30 0 )html"
       u8R"html(40 60" style='grid-column: q'>a</div><div rect="0 130 30 80" style='grid-row: w')html"
       u8R"html(>b</div><div rect="70 0 50 60" style='grid-column: v'>c</div><div rect="30 130 4)html"
       u8R"html(0 80" style='grid-row: r'>d</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: vertical-lr; direction: ltr; font: 16px)html"
      u8R"html(/20px 'Liberation Sans'; grid: 30px 40px 50px / 60px 70px 80px;  } .s { display:)html"
      u8R"html( grid; writing-mode: horizontal-tb; direction: ltr; grid: subgrid [a] [b] [c] / )html"
      u8R"html(subgrid [a] [b];  })html",
      {u8R"html(<div class=g rect="0 0 120 210"><div rect="0 0 30 60">xx</div><div class=s rect=)html"
       u8R"html("0 60 30 150"><div rect="0 60 30 70">a</div><div rect="0 130 30 80">b</div></div)html"
       u8R"html(></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: vertical-lr; direction: ltr; font: 16px)html"
      u8R"html(/20px 'Liberation Sans'; grid: [p] 30px [q] 40px [r] 50px / [u] 60px [v] 70px [w)html"
      u8R"html(] 80px;  } .s { display: grid; writing-mode: vertical-rl; direction: ltr; grid: )html"
      u8R"html(subgrid / subgrid; grid-area: 1 / 1 / 4 / 4 })html",
      {u8R"html(<div class=g rect="0 0 120 210"><div class=s rect="0 0 120 210"><div rect="70 13)html"
       u8R"html(0 50 80" style='grid-column: q'>a</div><div rect="0 0 30 60" style='grid-row: w')html"
       u8R"html(>b</div><div rect="30 60 40 70" style='grid-column: v'>c</div><div rect="30 0 40)html"
       u8R"html( 60" style='grid-row: r'>d</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: vertical-lr; direction: ltr; font: 16px)html"
      u8R"html(/20px 'Liberation Sans'; grid: 30px 40px 50px / 60px 70px 80px;  } .s { display:)html"
      u8R"html( grid; writing-mode: vertical-rl; direction: ltr; grid: subgrid [a] [b] [c] / su)html"
      u8R"html(bgrid [a] [b];  })html",
      {u8R"html(<div class=g rect="0 0 120 210"><div rect="0 0 30 60">xx</div><div class=s rect=)html"
       u8R"html("0 60 70 70"><div rect="30 60 40 70">a</div><div rect="0 60 30 70">b</div></div>)html"
       u8R"html(</div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: vertical-lr; direction: ltr; font: 16px)html"
      u8R"html(/20px 'Liberation Sans'; grid: [p] 30px [q] 40px [r] 50px / [u] 60px [v] 70px [w)html"
      u8R"html(] 80px;  } .s { display: grid; writing-mode: vertical-lr; direction: ltr; grid: )html"
      u8R"html(subgrid / subgrid; grid-area: 1 / 1 / 4 / 4 })html",
      {u8R"html(<div class=g rect="0 0 120 210"><div class=s rect="0 0 120 210"><div rect="0 130)html"
       u8R"html( 30 80" style='grid-column: q'>a</div><div rect="70 0 50 60" style='grid-row: w')html"
       u8R"html(>b</div><div rect="30 60 40 70" style='grid-column: v'>c</div><div rect="70 60 5)html"
       u8R"html(0 70" style='grid-row: r'>d</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; writing-mode: vertical-lr; direction: ltr; font: 16px)html"
      u8R"html(/20px 'Liberation Sans'; grid: 30px 40px 50px / 60px 70px 80px;  } .s { display:)html"
      u8R"html( grid; writing-mode: vertical-lr; direction: ltr; grid: subgrid [a] [b] [c] / su)html"
      u8R"html(bgrid [a] [b];  })html",
      {u8R"html(<div class=g rect="0 0 120 210"><div rect="0 0 30 60">xx</div><div class=s rect=)html"
       u8R"html("0 60 70 70"><div rect="0 60 30 70">a</div><div rect="30 60 40 70">b</div></div>)html"
       u8R"html(</div>)html"});
  }

  TEST_CASE("BlockLayout: absolutely positioned descendants of a grid are in their grid areas",
            "[Layout][BlockLayout][css-grid-2:abspos-items]")
  {
    CheckBlockLayoutRects(
      u8R"html(.g { position: relative; display: grid; grid: 40px 50px 60px / 45px 55px 65px; g)html"
      u8R"html(ap: 3px 5px; border: 2px solid; padding: 2px 4px 6px 1px; width: 200px;  } .i { )html"
      u8R"html(grid-area: 2 / 2;  } .a { position: absolute; grid-column: 1 / 2 } .f { float: l)html"
      u8R"html(eft; width: 20px; height: 15px })html",
      {u8R"html(<div class=g rect="0 0 209 168"><div class=i rect="53 47 55 50"><div class=a rec)html"
       u8R"html(t="53 47 20 30"><div class=f rect="53 47 20 15"></div><div class=f rect="53 62 2)html"
       u8R"html(0 15"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { position: relative; display: grid; grid: 40px 50px 60px / 45px 55px 65px; g)html"
      u8R"html(ap: 3px 5px; border: 2px solid; padding: 2px 4px 6px 1px; width: 200px;  } .i { )html"
      u8R"html(grid-area: 2 / 2;  } .a { position: absolute; grid-column: 2 / 4; grid-row: 1 / )html"
      u8R"html(3; inset: 0 } .f { float: left; width: 20px; height: 15px })html",
      {u8R"html(<div class=g rect="0 0 209 168"><div class=i rect="53 47 55 50"><div class=a rec)html"
       u8R"html(t="53 4 125 93"><div class=f rect="53 4 20 15"></div><div class=f rect="73 4 20 )html"
       u8R"html(15"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { position: relative; display: grid; grid: 40px 50px 60px / 45px 55px 65px; g)html"
      u8R"html(ap: 3px 5px; border: 2px solid; padding: 2px 4px 6px 1px; width: 200px;  } .i { )html"
      u8R"html(grid-area: 2 / 2;  } .a { position: absolute; grid-area: 3 / 3; width: 50%; heig)html"
      u8R"html(ht: 50%; right: 0; bottom: 0 } .f { float: left; width: 20px; height: 15px })html",
      {u8R"html(<div class=g rect="0 0 209 168"><div class=i rect="53 47 55 50"><div class=a rec)html"
       u8R"html(t="160 133 47 33"><div class=f rect="160 133 20 15"></div><div class=f rect="180)html"
       u8R"html( 133 20 15"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { position: relative; display: grid; grid: 40px 50px 60px / 45px 55px 65px; g)html"
      u8R"html(ap: 3px 5px; border: 2px solid; padding: 2px 4px 6px 1px; width: 200px;  } .i { )html"
      u8R"html(grid-area: 2 / 2;  } .a { position: absolute; grid-column-end: 3; left: 3px } .f)html"
      u8R"html( { float: left; width: 20px; height: 15px })html",
      {u8R"html(<div class=g rect="0 0 209 168"><div class=i rect="53 47 55 50"><div class=a rec)html"
       u8R"html(t="5 47 40 15"><div class=f rect="5 47 20 15"></div><div class=f rect="25 47 20 )html"
       u8R"html(15"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { position: relative; display: grid; grid: 40px 50px 60px / 45px 55px 65px; g)html"
      u8R"html(ap: 3px 5px; border: 2px solid; padding: 2px 4px 6px 1px; width: 200px;  } .i { )html"
      u8R"html(grid-area: 2 / 2;  } .a { position: absolute; grid-row: 2 } .f { float: left; wi)html"
      u8R"html(dth: 20px; height: 15px })html",
      {u8R"html(<div class=g rect="0 0 209 168"><div class=i rect="53 47 55 50"><div class=a rec)html"
       u8R"html(t="53 47 40 15"><div class=f rect="53 47 20 15"></div><div class=f rect="73 47 2)html"
       u8R"html(0 15"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { position: relative; display: grid; grid: 40px 50px 60px / 45px 55px 65px; g)html"
      u8R"html(ap: 3px 5px; border: 2px solid; padding: 2px 4px 6px 1px; width: 200px;  } .i { )html"
      u8R"html(grid-area: 2 / 2;  } .a { position: absolute; inset: 4px } .f { float: left; wid)html"
      u8R"html(th: 20px; height: 15px })html",
      {u8R"html(<div class=g rect="0 0 209 168"><div class=i rect="53 47 55 50"><div class=a rec)html"
       u8R"html(t="6 6 197 156"><div class=f rect="6 6 20 15"></div><div class=f rect="26 6 20 1)html"
       u8R"html(5"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { position: relative; display: grid; grid: 40px 50px 60px / 45px 55px 65px; g)html"
      u8R"html(ap: 3px 5px; border: 2px solid; padding: 2px 4px 6px 1px; width: 200px; directio)html"
      u8R"html(n: rtl } .i { grid-area: 2 / 2;  } .a { position: absolute; grid-column: 1 / 2 })html"
      u8R"html( .f { float: left; width: 20px; height: 15px })html",
      {u8R"html(<div class=g rect="0 0 209 168"><div class=i rect="98 47 55 50"><div class=a rec)html"
       u8R"html(t="133 47 20 30"><div class=f rect="133 47 20 15"></div><div class=f rect="133 6)html"
       u8R"html(2 20 15"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { position: relative; display: grid; grid: 40px 50px 60px / 45px 55px 65px; g)html"
      u8R"html(ap: 3px 5px; border: 2px solid; padding: 2px 4px 6px 1px; width: 200px; directio)html"
      u8R"html(n: rtl } .i { grid-area: 2 / 2;  } .a { position: absolute; grid-column: 2 / 4; )html"
      u8R"html(grid-row: 1 / 3; inset: 0 } .f { float: left; width: 20px; height: 15px })html",
      {u8R"html(<div class=g rect="0 0 209 168"><div class=i rect="98 47 55 50"><div class=a rec)html"
       u8R"html(t="28 4 125 93"><div class=f rect="28 4 20 15"></div><div class=f rect="48 4 20 )html"
       u8R"html(15"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { position: relative; display: grid; grid: 40px 50px 60px / 45px 55px 65px; g)html"
      u8R"html(ap: 3px 5px; border: 2px solid; padding: 2px 4px 6px 1px; width: 200px; directio)html"
      u8R"html(n: rtl } .i { grid-area: 2 / 2;  } .a { position: absolute; grid-area: 3 / 3; wi)html"
      u8R"html(dth: 50%; height: 50%; right: 0; bottom: 0 } .f { float: left; width: 20px; heig)html"
      u8R"html(ht: 15px })html",
      {u8R"html(<div class=g rect="0 0 209 168"><div class=i rect="98 47 55 50"><div class=a rec)html"
       u8R"html(t="47.5 133 45.5 33"><div class=f rect="47.5 133 20 15"></div><div class=f rect=)html"
       u8R"html("67.5 133 20 15"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { position: relative; display: grid; grid: 40px 50px 60px / 45px 55px 65px; g)html"
      u8R"html(ap: 3px 5px; border: 2px solid; padding: 2px 4px 6px 1px; width: 200px; directio)html"
      u8R"html(n: rtl } .i { grid-area: 2 / 2;  } .a { position: absolute; grid-column-end: 3; )html"
      u8R"html(left: 3px } .f { float: left; width: 20px; height: 15px })html",
      {u8R"html(<div class=g rect="0 0 209 168"><div class=i rect="98 47 55 50"><div class=a rec)html"
       u8R"html(t="101 47 40 15"><div class=f rect="101 47 20 15"></div><div class=f rect="121 4)html"
       u8R"html(7 20 15"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { position: relative; display: grid; grid: 40px 50px 60px / 45px 55px 65px; g)html"
      u8R"html(ap: 3px 5px; border: 2px solid; padding: 2px 4px 6px 1px; width: 200px; directio)html"
      u8R"html(n: rtl } .i { grid-area: 2 / 2;  } .a { position: absolute; grid-row: 2 } .f { f)html"
      u8R"html(loat: left; width: 20px; height: 15px })html",
      {u8R"html(<div class=g rect="0 0 209 168"><div class=i rect="98 47 55 50"><div class=a rec)html"
       u8R"html(t="113 47 40 15"><div class=f rect="113 47 20 15"></div><div class=f rect="133 4)html"
       u8R"html(7 20 15"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { position: relative; display: grid; grid: 40px 50px 60px / 45px 55px 65px; g)html"
      u8R"html(ap: 3px 5px; border: 2px solid; padding: 2px 4px 6px 1px; width: 200px; directio)html"
      u8R"html(n: rtl } .i { grid-area: 2 / 2;  } .a { position: absolute; inset: 4px } .f { fl)html"
      u8R"html(oat: left; width: 20px; height: 15px })html",
      {u8R"html(<div class=g rect="0 0 209 168"><div class=i rect="98 47 55 50"><div class=a rec)html"
       u8R"html(t="6 6 197 156"><div class=f rect="6 6 20 15"></div><div class=f rect="26 6 20 1)html"
       u8R"html(5"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { position: relative; display: grid; grid: 40px 50px 60px / 45px 55px 65px; g)html"
      u8R"html(ap: 3px 5px; border: 2px solid; padding: 2px 4px 6px 1px; width: 200px; writing-)html"
      u8R"html(mode: vertical-rl } .i { grid-area: 2 / 2;  } .a { position: absolute; grid-colu)html"
      u8R"html(mn: 1 / 2 } .f { float: left; width: 20px; height: 15px })html",
      {u8R"html(<div class=g rect="0 0 209 187"><div class=i rect="110 54 50 55"><div class=a re)html"
       u8R"html(ct="120 54 40 15"><div class=f rect="140 54 20 15"></div><div class=f rect="120 )html"
       u8R"html(54 20 15"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { position: relative; display: grid; grid: 40px 50px 60px / 45px 55px 65px; g)html"
      u8R"html(ap: 3px 5px; border: 2px solid; padding: 2px 4px 6px 1px; width: 200px; writing-)html"
      u8R"html(mode: vertical-rl } .i { grid-area: 2 / 2;  } .a { position: absolute; grid-colu)html"
      u8R"html(mn: 2 / 4; grid-row: 1 / 3; inset: 0 } .f { float: left; width: 20px; height: 15)html"
      u8R"html(px })html",
      {u8R"html(<div class=g rect="0 0 209 187"><div class=i rect="110 54 50 55"><div class=a re)html"
       u8R"html(ct="110 54 93 125"><div class=f rect="183 54 20 15"></div><div class=f rect="183)html"
       u8R"html( 69 20 15"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { position: relative; display: grid; grid: 40px 50px 60px / 45px 55px 65px; g)html"
      u8R"html(ap: 3px 5px; border: 2px solid; padding: 2px 4px 6px 1px; width: 200px; writing-)html"
      u8R"html(mode: vertical-rl } .i { grid-area: 2 / 2;  } .a { position: absolute; grid-area)html"
      u8R"html(: 3 / 3; width: 50%; height: 50%; right: 0; bottom: 0 } .f { float: left; width:)html"
      u8R"html( 20px; height: 15px })html",
      {u8R"html(<div class=g rect="0 0 209 187"><div class=i rect="110 54 50 55"><div class=a re)html"
       u8R"html(ct="54.5 149.5 52.5 35.5"><div class=f rect="87 149.5 20 15"></div><div class=f )html"
       u8R"html(rect="87 164.5 20 15"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { position: relative; display: grid; grid: 40px 50px 60px / 45px 55px 65px; g)html"
      u8R"html(ap: 3px 5px; border: 2px solid; padding: 2px 4px 6px 1px; width: 200px; writing-)html"
      u8R"html(mode: vertical-rl } .i { grid-area: 2 / 2;  } .a { position: absolute; grid-colu)html"
      u8R"html(mn-end: 3; left: 3px } .f { float: left; width: 20px; height: 15px })html",
      {u8R"html(<div class=g rect="0 0 209 187"><div class=i rect="110 54 50 55"><div class=a re)html"
       u8R"html(ct="5 54 20 30"><div class=f rect="5 54 20 15"></div><div class=f rect="5 69 20 )html"
       u8R"html(15"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { position: relative; display: grid; grid: 40px 50px 60px / 45px 55px 65px; g)html"
      u8R"html(ap: 3px 5px; border: 2px solid; padding: 2px 4px 6px 1px; width: 200px; writing-)html"
      u8R"html(mode: vertical-rl } .i { grid-area: 2 / 2;  } .a { position: absolute; grid-row:)html"
      u8R"html( 2 } .f { float: left; width: 20px; height: 15px })html",
      {u8R"html(<div class=g rect="0 0 209 187"><div class=i rect="110 54 50 55"><div class=a re)html"
       u8R"html(ct="140 54 20 30"><div class=f rect="140 54 20 15"></div><div class=f rect="140 )html"
       u8R"html(69 20 15"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { position: relative; display: grid; grid: 40px 50px 60px / 45px 55px 65px; g)html"
      u8R"html(ap: 3px 5px; border: 2px solid; padding: 2px 4px 6px 1px; width: 200px; writing-)html"
      u8R"html(mode: vertical-rl } .i { grid-area: 2 / 2;  } .a { position: absolute; inset: 4p)html"
      u8R"html(x } .f { float: left; width: 20px; height: 15px })html",
      {u8R"html(<div class=g rect="0 0 209 187"><div class=i rect="110 54 50 55"><div class=a re)html"
       u8R"html(ct="6 6 197 175"><div class=f rect="183 6 20 15"></div><div class=f rect="183 21)html"
       u8R"html( 20 15"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { position: relative; display: grid; grid: 40px 50px 60px / 45px 55px 65px; g)html"
      u8R"html(ap: 3px 5px; border: 2px solid; padding: 2px 4px 6px 1px; width: 200px; writing-)html"
      u8R"html(mode: vertical-lr } .i { grid-area: 2 / 2;  } .a { position: absolute; grid-colu)html"
      u8R"html(mn: 1 / 2 } .f { float: left; width: 20px; height: 15px })html",
      {u8R"html(<div class=g rect="0 0 209 187"><div class=i rect="46 54 50 55"><div class=a rec)html"
       u8R"html(t="46 54 40 15"><div class=f rect="46 54 20 15"></div><div class=f rect="66 54 2)html"
       u8R"html(0 15"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { position: relative; display: grid; grid: 40px 50px 60px / 45px 55px 65px; g)html"
      u8R"html(ap: 3px 5px; border: 2px solid; padding: 2px 4px 6px 1px; width: 200px; writing-)html"
      u8R"html(mode: vertical-lr } .i { grid-area: 2 / 2;  } .a { position: absolute; grid-colu)html"
      u8R"html(mn: 2 / 4; grid-row: 1 / 3; inset: 0 } .f { float: left; width: 20px; height: 15)html"
      u8R"html(px })html",
      {u8R"html(<div class=g rect="0 0 209 187"><div class=i rect="46 54 50 55"><div class=a rec)html"
       u8R"html(t="3 54 93 125"><div class=f rect="3 54 20 15"></div><div class=f rect="3 69 20 )html"
       u8R"html(15"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { position: relative; display: grid; grid: 40px 50px 60px / 45px 55px 65px; g)html"
      u8R"html(ap: 3px 5px; border: 2px solid; padding: 2px 4px 6px 1px; width: 200px; writing-)html"
      u8R"html(mode: vertical-lr } .i { grid-area: 2 / 2;  } .a { position: absolute; grid-area)html"
      u8R"html(: 3 / 3; width: 50%; height: 50%; right: 0; bottom: 0 } .f { float: left; width:)html"
      u8R"html( 20px; height: 15px })html",
      {u8R"html(<div class=g rect="0 0 209 187"><div class=i rect="46 54 50 55"><div class=a rec)html"
       u8R"html(t="153 149.5 54 35.5"><div class=f rect="153 149.5 20 15"></div><div class=f rec)html"
       u8R"html(t="153 164.5 20 15"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { position: relative; display: grid; grid: 40px 50px 60px / 45px 55px 65px; g)html"
      u8R"html(ap: 3px 5px; border: 2px solid; padding: 2px 4px 6px 1px; width: 200px; writing-)html"
      u8R"html(mode: vertical-lr } .i { grid-area: 2 / 2;  } .a { position: absolute; grid-colu)html"
      u8R"html(mn-end: 3; left: 3px } .f { float: left; width: 20px; height: 15px })html",
      {u8R"html(<div class=g rect="0 0 209 187"><div class=i rect="46 54 50 55"><div class=a rec)html"
       u8R"html(t="5 54 20 30"><div class=f rect="5 54 20 15"></div><div class=f rect="5 69 20 1)html"
       u8R"html(5"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { position: relative; display: grid; grid: 40px 50px 60px / 45px 55px 65px; g)html"
      u8R"html(ap: 3px 5px; border: 2px solid; padding: 2px 4px 6px 1px; width: 200px; writing-)html"
      u8R"html(mode: vertical-lr } .i { grid-area: 2 / 2;  } .a { position: absolute; grid-row:)html"
      u8R"html( 2 } .f { float: left; width: 20px; height: 15px })html",
      {u8R"html(<div class=g rect="0 0 209 187"><div class=i rect="46 54 50 55"><div class=a rec)html"
       u8R"html(t="46 54 20 30"><div class=f rect="46 54 20 15"></div><div class=f rect="46 69 2)html"
       u8R"html(0 15"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { position: relative; display: grid; grid: 40px 50px 60px / 45px 55px 65px; g)html"
      u8R"html(ap: 3px 5px; border: 2px solid; padding: 2px 4px 6px 1px; width: 200px; writing-)html"
      u8R"html(mode: vertical-lr } .i { grid-area: 2 / 2;  } .a { position: absolute; inset: 4p)html"
      u8R"html(x } .f { float: left; width: 20px; height: 15px })html",
      {u8R"html(<div class=g rect="0 0 209 187"><div class=i rect="46 54 50 55"><div class=a rec)html"
       u8R"html(t="6 6 197 175"><div class=f rect="6 6 20 15"></div><div class=f rect="6 21 20 1)html"
       u8R"html(5"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { position: relative; display: grid; grid: 40px 50px 60px / 45px 55px 65px; g)html"
      u8R"html(ap: 3px 5px; border: 2px solid; padding: 2px 4px 6px 1px; width: 200px;  } .i { )html"
      u8R"html(grid-area: 2 / 2; padding: 3px } .a { position: absolute; grid-column: 1 / 2; wi)html"
      u8R"html(dth: 50% } .f { float: left; width: 20px; height: 15px })html",
      {u8R"html(<div class=g rect="0 0 209 168"><div class=i rect="53 47 55 50"><p rect="56 50 4)html"
       u8R"html(9 7" style="margin:0;height:7px"></p><div class=a rect="56 57 22.5 30"><div clas)html"
       u8R"html(s=f rect="56 57 20 15"></div><div class=f rect="56 72 20 15"></div></div></div><)html"
       u8R"html(/div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { position: relative; display: grid; grid: 40px 50px 60px / 45px 55px 65px; g)html"
      u8R"html(ap: 3px 5px; border: 2px solid; padding: 2px 4px 6px 1px; width: 200px;  } .i { )html"
      u8R"html(grid-area: 2 / 2; display: grid; grid: 10px 10px / 20px 20px } .a { position: ab)html"
      u8R"html(solute; grid-column: 3; inset: 0 } .f { float: left; width: 20px; height: 15px })html",
      {u8R"html(<div class=g rect="0 0 209 168"><div class=i rect="53 47 55 50"><div class=a rec)html"
       u8R"html(t="113 2 94 164"><div class=f rect="113 2 20 15"></div><div class=f rect="133 2 )html"
       u8R"html(20 15"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { position: relative; display: grid; grid: 40px 50px 60px / 45px 55px 65px; g)html"
      u8R"html(ap: 3px 5px; border: 2px solid; padding: 2px 4px 6px 1px; width: 200px;  } .i { )html"
      u8R"html(grid-area: 2 / 2; display: grid; grid: 10px 10px / 20px 20px; position: relative)html"
      u8R"html( } .a { position: absolute; grid-column: 2; inset: 0 } .f { float: left; width: )html"
      u8R"html(20px; height: 15px })html",
      {u8R"html(<div class=g rect="0 0 209 168"><div class=i rect="53 47 55 50"><div class=a rec)html"
       u8R"html(t="73 47 35 50"><div class=f rect="73 47 20 15"></div><div class=f rect="73 62 2)html"
       u8R"html(0 15"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { position: relative; display: grid; grid: 40px 50px 60px / 45px 55px 65px; g)html"
      u8R"html(ap: 3px 5px; border: 2px solid; padding: 2px 4px 6px 1px; width: 200px;  } .i { )html"
      u8R"html(grid-area: 2 / 2; display: flex; align-items: center } .a { position: absolute; )html"
      u8R"html(grid-column: 1 / 3 } .f { float: left; width: 20px; height: 15px })html",
      {u8R"html(<div class=g rect="0 0 209 168"><div class=i rect="53 47 55 50"><div class=a rec)html"
       u8R"html(t="53 64.5 40 15"><div class=f rect="53 64.5 20 15"></div><div class=f rect="73 )html"
       u8R"html(64.5 20 15"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { position: relative; display: grid; grid: 40px 50px 60px / 45px 55px 65px; g)html"
      u8R"html(ap: 3px 5px; border: 2px solid; padding: 2px 4px 6px 1px; width: 200px;  } .i { )html"
      u8R"html(grid-area: 2 / 2; position: relative; left: 5px; display: contents } .a { positi)html"
      u8R"html(on: absolute; grid-column: 1 / 3; inset: 1px } .f { float: left; width: 20px; he)html"
      u8R"html(ight: 15px })html",
      {u8R"html(<div class=g rect="0 0 209 168"><div class=i rect=""><div class=a rect="4 3 103 )html"
       u8R"html(162"><div class=f rect="4 3 20 15"></div><div class=f rect="24 3 20 15"></div></)html"
       u8R"html(div></div></div>)html"});
  }

  TEST_CASE("BlockLayout: subgrids stretch over their tracks whatever their sizes",
            "[Layout][BlockLayout][css-grid-2:subgrid-box-alignment]")
  {
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; grid: 100px / 100px } .s { display: grid; writing-mod)html"
      u8R"html(e: horizontal-tb; grid-template-rows: subgrid; height: 50px; align-self: baselin)html"
      u8R"html(e; justify-self: baseline } .i { width: 10px; height: 10px })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 100 100"><div class=s rect="0 0 1)html"
       u8R"html(0 100"><div class=i rect="0 0 10 10"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; grid: 100px / 100px } .s { display: grid; writing-mod)html"
      u8R"html(e: horizontal-tb; grid-template-rows: subgrid; height: 150px; align-self: baseli)html"
      u8R"html(ne; justify-self: baseline } .i { width: 10px; height: 10px })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 100 100"><div class=s rect="0 0 1)html"
       u8R"html(0 100"><div class=i rect="0 0 10 10"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; grid: 100px / 100px } .s { display: grid; writing-mod)html"
      u8R"html(e: horizontal-tb; grid-template-rows: subgrid; max-height: 50px; align-self: bas)html"
      u8R"html(eline; justify-self: baseline } .i { width: 10px; height: 10px })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 100 100"><div class=s rect="0 0 1)html"
       u8R"html(0 100"><div class=i rect="0 0 10 10"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; grid: 100px / 100px } .s { display: grid; writing-mod)html"
      u8R"html(e: horizontal-tb; grid-template-rows: subgrid; min-height: 150px; align-self: ba)html"
      u8R"html(seline; justify-self: baseline } .i { width: 10px; height: 10px })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 100 100"><div class=s rect="0 0 1)html"
       u8R"html(0 100"><div class=i rect="0 0 10 10"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; grid: 100px / 100px } .s { display: grid; writing-mod)html"
      u8R"html(e: horizontal-tb; grid-template-rows: subgrid; width: 50px; align-self: baseline)html"
      u8R"html(; justify-self: baseline } .i { width: 10px; height: 10px })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 100 100"><div class=s rect="0 0 5)html"
       u8R"html(0 100"><div class=i rect="0 0 10 10"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; grid: 100px / 100px } .s { display: grid; writing-mod)html"
      u8R"html(e: horizontal-tb; grid-template-rows: subgrid; width: 150px; align-self: baselin)html"
      u8R"html(e; justify-self: baseline } .i { width: 10px; height: 10px })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 100 100"><div class=s rect="0 0 1)html"
       u8R"html(50 100"><div class=i rect="0 0 10 10"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; grid: 100px / 100px } .s { display: grid; writing-mod)html"
      u8R"html(e: horizontal-tb; grid-template-rows: subgrid; max-width: 50px; align-self: base)html"
      u8R"html(line; justify-self: baseline } .i { width: 10px; height: 10px })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 100 100"><div class=s rect="0 0 1)html"
       u8R"html(0 100"><div class=i rect="0 0 10 10"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; grid: 100px / 100px } .s { display: grid; writing-mod)html"
      u8R"html(e: horizontal-tb; grid-template-rows: subgrid; min-width: 150px; align-self: bas)html"
      u8R"html(eline; justify-self: baseline } .i { width: 10px; height: 10px })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 100 100"><div class=s rect="0 0 1)html"
       u8R"html(50 100"><div class=i rect="0 0 10 10"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; grid: 100px / 100px } .s { display: grid; writing-mod)html"
      u8R"html(e: horizontal-tb; grid-template-rows: subgrid; width: 50%; height: 30%; align-se)html"
      u8R"html(lf: baseline; justify-self: baseline } .i { width: 10px; height: 10px })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 100 100"><div class=s rect="0 0 5)html"
       u8R"html(0 100"><div class=i rect="0 0 10 10"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; grid: 100px / 100px } .s { display: grid; writing-mod)html"
      u8R"html(e: horizontal-tb; grid-template-rows: subgrid; margin: 3px 4px 5px 6px; box-sizi)html"
      u8R"html(ng: border-box; padding: 5px; width: 20px; height: 20px; align-self: baseline; j)html"
      u8R"html(ustify-self: baseline } .i { width: 10px; height: 10px })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 100 100"><div class=s rect="6 3 2)html"
       u8R"html(0 92"><div class=i rect="11 8 10 10"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; grid: 100px / 100px } .s { display: grid; writing-mod)html"
      u8R"html(e: horizontal-tb; grid-template-columns: subgrid; height: 50px; align-self: base)html"
      u8R"html(line; justify-self: baseline } .i { width: 10px; height: 10px })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 100 100"><div class=s rect="0 0 1)html"
       u8R"html(00 50"><div class=i rect="0 0 10 10"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; grid: 100px / 100px } .s { display: grid; writing-mod)html"
      u8R"html(e: horizontal-tb; grid-template-columns: subgrid; height: 150px; align-self: bas)html"
      u8R"html(eline; justify-self: baseline } .i { width: 10px; height: 10px })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 100 100"><div class=s rect="0 0 1)html"
       u8R"html(00 150"><div class=i rect="0 0 10 10"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; grid: 100px / 100px } .s { display: grid; writing-mod)html"
      u8R"html(e: horizontal-tb; grid-template-columns: subgrid; max-height: 50px; align-self: )html"
      u8R"html(baseline; justify-self: baseline } .i { width: 10px; height: 10px })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 100 100"><div class=s rect="0 0 1)html"
       u8R"html(00 10"><div class=i rect="0 0 10 10"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; grid: 100px / 100px } .s { display: grid; writing-mod)html"
      u8R"html(e: horizontal-tb; grid-template-columns: subgrid; min-height: 150px; align-self:)html"
      u8R"html( baseline; justify-self: baseline } .i { width: 10px; height: 10px })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 100 100"><div class=s rect="0 0 1)html"
       u8R"html(00 150"><div class=i rect="0 0 10 10"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; grid: 100px / 100px } .s { display: grid; writing-mod)html"
      u8R"html(e: horizontal-tb; grid-template-columns: subgrid; width: 50px; align-self: basel)html"
      u8R"html(ine; justify-self: baseline } .i { width: 10px; height: 10px })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 100 100"><div class=s rect="0 0 1)html"
       u8R"html(00 10"><div class=i rect="0 0 10 10"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; grid: 100px / 100px } .s { display: grid; writing-mod)html"
      u8R"html(e: horizontal-tb; grid-template-columns: subgrid; width: 150px; align-self: base)html"
      u8R"html(line; justify-self: baseline } .i { width: 10px; height: 10px })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 100 100"><div class=s rect="0 0 1)html"
       u8R"html(00 10"><div class=i rect="0 0 10 10"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; grid: 100px / 100px } .s { display: grid; writing-mod)html"
      u8R"html(e: horizontal-tb; grid-template-columns: subgrid; max-width: 50px; align-self: b)html"
      u8R"html(aseline; justify-self: baseline } .i { width: 10px; height: 10px })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 100 100"><div class=s rect="0 0 1)html"
       u8R"html(00 10"><div class=i rect="0 0 10 10"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; grid: 100px / 100px } .s { display: grid; writing-mod)html"
      u8R"html(e: horizontal-tb; grid-template-columns: subgrid; min-width: 150px; align-self: )html"
      u8R"html(baseline; justify-self: baseline } .i { width: 10px; height: 10px })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 100 100"><div class=s rect="0 0 1)html"
       u8R"html(00 10"><div class=i rect="0 0 10 10"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; grid: 100px / 100px } .s { display: grid; writing-mod)html"
      u8R"html(e: horizontal-tb; grid-template-columns: subgrid; width: 50%; height: 30%; align)html"
      u8R"html(-self: baseline; justify-self: baseline } .i { width: 10px; height: 10px })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 100 100"><div class=s rect="0 0 1)html"
       u8R"html(00 30"><div class=i rect="0 0 10 10"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; grid: 100px / 100px } .s { display: grid; writing-mod)html"
      u8R"html(e: horizontal-tb; grid-template-columns: subgrid; margin: 3px 4px 5px 6px; box-s)html"
      u8R"html(izing: border-box; padding: 5px; width: 20px; height: 20px; align-self: baseline)html"
      u8R"html(; justify-self: baseline } .i { width: 10px; height: 10px })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 100 100"><div class=s rect="6 3 9)html"
       u8R"html(0 20"><div class=i rect="11 8 10 10"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; grid: 100px / 100px } .s { display: grid; writing-mod)html"
      u8R"html(e: horizontal-tb; grid: subgrid / subgrid; height: 50px; align-self: baseline; j)html"
      u8R"html(ustify-self: baseline } .i { width: 10px; height: 10px })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 100 100"><div class=s rect="0 0 1)html"
       u8R"html(00 100"><div class=i rect="0 0 10 10"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; grid: 100px / 100px } .s { display: grid; writing-mod)html"
      u8R"html(e: horizontal-tb; grid: subgrid / subgrid; height: 150px; align-self: baseline; )html"
      u8R"html(justify-self: baseline } .i { width: 10px; height: 10px })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 100 100"><div class=s rect="0 0 1)html"
       u8R"html(00 100"><div class=i rect="0 0 10 10"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; grid: 100px / 100px } .s { display: grid; writing-mod)html"
      u8R"html(e: horizontal-tb; grid: subgrid / subgrid; max-height: 50px; align-self: baselin)html"
      u8R"html(e; justify-self: baseline } .i { width: 10px; height: 10px })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 100 100"><div class=s rect="0 0 1)html"
       u8R"html(00 100"><div class=i rect="0 0 10 10"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; grid: 100px / 100px } .s { display: grid; writing-mod)html"
      u8R"html(e: horizontal-tb; grid: subgrid / subgrid; min-height: 150px; align-self: baseli)html"
      u8R"html(ne; justify-self: baseline } .i { width: 10px; height: 10px })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 100 100"><div class=s rect="0 0 1)html"
       u8R"html(00 100"><div class=i rect="0 0 10 10"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; grid: 100px / 100px } .s { display: grid; writing-mod)html"
      u8R"html(e: horizontal-tb; grid: subgrid / subgrid; width: 50px; align-self: baseline; ju)html"
      u8R"html(stify-self: baseline } .i { width: 10px; height: 10px })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 100 100"><div class=s rect="0 0 1)html"
       u8R"html(00 100"><div class=i rect="0 0 10 10"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; grid: 100px / 100px } .s { display: grid; writing-mod)html"
      u8R"html(e: horizontal-tb; grid: subgrid / subgrid; width: 150px; align-self: baseline; j)html"
      u8R"html(ustify-self: baseline } .i { width: 10px; height: 10px })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 100 100"><div class=s rect="0 0 1)html"
       u8R"html(00 100"><div class=i rect="0 0 10 10"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; grid: 100px / 100px } .s { display: grid; writing-mod)html"
      u8R"html(e: horizontal-tb; grid: subgrid / subgrid; max-width: 50px; align-self: baseline)html"
      u8R"html(; justify-self: baseline } .i { width: 10px; height: 10px })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 100 100"><div class=s rect="0 0 1)html"
       u8R"html(00 100"><div class=i rect="0 0 10 10"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; grid: 100px / 100px } .s { display: grid; writing-mod)html"
      u8R"html(e: horizontal-tb; grid: subgrid / subgrid; min-width: 150px; align-self: baselin)html"
      u8R"html(e; justify-self: baseline } .i { width: 10px; height: 10px })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 100 100"><div class=s rect="0 0 1)html"
       u8R"html(00 100"><div class=i rect="0 0 10 10"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; grid: 100px / 100px } .s { display: grid; writing-mod)html"
      u8R"html(e: horizontal-tb; grid: subgrid / subgrid; width: 50%; height: 30%; align-self: )html"
      u8R"html(baseline; justify-self: baseline } .i { width: 10px; height: 10px })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 100 100"><div class=s rect="0 0 1)html"
       u8R"html(00 100"><div class=i rect="0 0 10 10"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; grid: 100px / 100px } .s { display: grid; writing-mod)html"
      u8R"html(e: horizontal-tb; grid: subgrid / subgrid; margin: 3px 4px 5px 6px; box-sizing: )html"
      u8R"html(border-box; padding: 5px; width: 20px; height: 20px; align-self: baseline; justi)html"
      u8R"html(fy-self: baseline } .i { width: 10px; height: 10px })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 100 100"><div class=s rect="6 3 9)html"
       u8R"html(0 92"><div class=i rect="11 8 10 10"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; grid: 100px / 100px } .s { display: grid; writing-mod)html"
      u8R"html(e: vertical-rl; grid-template-rows: subgrid; height: 50px; align-self: baseline;)html"
      u8R"html( justify-self: baseline } .i { width: 10px; height: 10px })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 100 100"><div class=s rect="0 0 1)html"
       u8R"html(00 50"><div class=i rect="90 0 10 10"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; grid: 100px / 100px } .s { display: grid; writing-mod)html"
      u8R"html(e: vertical-rl; grid-template-rows: subgrid; height: 150px; align-self: baseline)html"
      u8R"html(; justify-self: baseline } .i { width: 10px; height: 10px })html",
      {u8R"html(<div rect="0 0 800 152"><div class=g rect="0 0 100 100"><div class=s rect="0 0 1)html"
       u8R"html(00 150"><div class=i rect="90 0 10 10"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; grid: 100px / 100px } .s { display: grid; writing-mod)html"
      u8R"html(e: vertical-rl; grid-template-rows: subgrid; max-height: 50px; align-self: basel)html"
      u8R"html(ine; justify-self: baseline } .i { width: 10px; height: 10px })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 100 100"><div class=s rect="0 0 1)html"
       u8R"html(00 10"><div class=i rect="90 0 10 10"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; grid: 100px / 100px } .s { display: grid; writing-mod)html"
      u8R"html(e: vertical-rl; grid-template-rows: subgrid; min-height: 150px; align-self: base)html"
      u8R"html(line; justify-self: baseline } .i { width: 10px; height: 10px })html",
      {u8R"html(<div rect="0 0 800 152"><div class=g rect="0 0 100 100"><div class=s rect="0 0 1)html"
       u8R"html(00 150"><div class=i rect="90 0 10 10"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; grid: 100px / 100px } .s { display: grid; writing-mod)html"
      u8R"html(e: vertical-rl; grid-template-rows: subgrid; width: 50px; align-self: baseline; )html"
      u8R"html(justify-self: baseline } .i { width: 10px; height: 10px })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 100 100"><div class=s rect="0 0 1)html"
       u8R"html(00 10"><div class=i rect="90 0 10 10"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; grid: 100px / 100px } .s { display: grid; writing-mod)html"
      u8R"html(e: vertical-rl; grid-template-rows: subgrid; width: 150px; align-self: baseline;)html"
      u8R"html( justify-self: baseline } .i { width: 10px; height: 10px })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 100 100"><div class=s rect="0 0 1)html"
       u8R"html(00 10"><div class=i rect="90 0 10 10"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; grid: 100px / 100px } .s { display: grid; writing-mod)html"
      u8R"html(e: vertical-rl; grid-template-rows: subgrid; max-width: 50px; align-self: baseli)html"
      u8R"html(ne; justify-self: baseline } .i { width: 10px; height: 10px })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 100 100"><div class=s rect="0 0 1)html"
       u8R"html(00 10"><div class=i rect="90 0 10 10"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; grid: 100px / 100px } .s { display: grid; writing-mod)html"
      u8R"html(e: vertical-rl; grid-template-rows: subgrid; min-width: 150px; align-self: basel)html"
      u8R"html(ine; justify-self: baseline } .i { width: 10px; height: 10px })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 100 100"><div class=s rect="0 0 1)html"
       u8R"html(00 10"><div class=i rect="90 0 10 10"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; grid: 100px / 100px } .s { display: grid; writing-mod)html"
      u8R"html(e: vertical-rl; grid-template-rows: subgrid; width: 50%; height: 30%; align-self)html"
      u8R"html(: baseline; justify-self: baseline } .i { width: 10px; height: 10px })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 100 100"><div class=s rect="0 0 1)html"
       u8R"html(00 30"><div class=i rect="90 0 10 10"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; grid: 100px / 100px } .s { display: grid; writing-mod)html"
      u8R"html(e: vertical-rl; grid-template-rows: subgrid; margin: 3px 4px 5px 6px; box-sizing)html"
      u8R"html(: border-box; padding: 5px; width: 20px; height: 20px; align-self: baseline; jus)html"
      u8R"html(tify-self: baseline } .i { width: 10px; height: 10px })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 100 100"><div class=s rect="6 3 9)html"
       u8R"html(0 20"><div class=i rect="81 8 10 10"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; grid: 100px / 100px } .s { display: grid; writing-mod)html"
      u8R"html(e: vertical-rl; grid-template-columns: subgrid; height: 50px; align-self: baseli)html"
      u8R"html(ne; justify-self: baseline } .i { width: 10px; height: 10px })html",
      {u8R"html(<div rect="0 0 800 102"><div class=g rect="0 0 100 100"><div class=s rect="90 0 )html"
       u8R"html(10 100"><div class=i rect="90 0 10 10"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; grid: 100px / 100px } .s { display: grid; writing-mod)html"
      u8R"html(e: vertical-rl; grid-template-columns: subgrid; height: 150px; align-self: basel)html"
      u8R"html(ine; justify-self: baseline } .i { width: 10px; height: 10px })html",
      {u8R"html(<div rect="0 0 800 102"><div class=g rect="0 0 100 100"><div class=s rect="90 0 )html"
       u8R"html(10 100"><div class=i rect="90 0 10 10"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; grid: 100px / 100px } .s { display: grid; writing-mod)html"
      u8R"html(e: vertical-rl; grid-template-columns: subgrid; max-height: 50px; align-self: ba)html"
      u8R"html(seline; justify-self: baseline } .i { width: 10px; height: 10px })html",
      {u8R"html(<div rect="0 0 800 102"><div class=g rect="0 0 100 100"><div class=s rect="90 0 )html"
       u8R"html(10 100"><div class=i rect="90 0 10 10"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; grid: 100px / 100px } .s { display: grid; writing-mod)html"
      u8R"html(e: vertical-rl; grid-template-columns: subgrid; min-height: 150px; align-self: b)html"
      u8R"html(aseline; justify-self: baseline } .i { width: 10px; height: 10px })html",
      {u8R"html(<div rect="0 0 800 102"><div class=g rect="0 0 100 100"><div class=s rect="90 0 )html"
       u8R"html(10 100"><div class=i rect="90 0 10 10"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; grid: 100px / 100px } .s { display: grid; writing-mod)html"
      u8R"html(e: vertical-rl; grid-template-columns: subgrid; width: 50px; align-self: baselin)html"
      u8R"html(e; justify-self: baseline } .i { width: 10px; height: 10px })html",
      {u8R"html(<div rect="0 0 800 102"><div class=g rect="0 0 100 100"><div class=s rect="50 0 )html"
       u8R"html(50 100"><div class=i rect="90 0 10 10"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; grid: 100px / 100px } .s { display: grid; writing-mod)html"
      u8R"html(e: vertical-rl; grid-template-columns: subgrid; max-width: 50px; align-self: bas)html"
      u8R"html(eline; justify-self: baseline } .i { width: 10px; height: 10px })html",
      {u8R"html(<div rect="0 0 800 102"><div class=g rect="0 0 100 100"><div class=s rect="90 0 )html"
       u8R"html(10 100"><div class=i rect="90 0 10 10"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; grid: 100px / 100px } .s { display: grid; writing-mod)html"
      u8R"html(e: vertical-rl; grid-template-columns: subgrid; width: 50%; height: 30%; align-s)html"
      u8R"html(elf: baseline; justify-self: baseline } .i { width: 10px; height: 10px })html",
      {u8R"html(<div rect="0 0 800 102"><div class=g rect="0 0 100 100"><div class=s rect="50 0 )html"
       u8R"html(50 100"><div class=i rect="90 0 10 10"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; grid: 100px / 100px } .s { display: grid; writing-mod)html"
      u8R"html(e: vertical-rl; grid-template-columns: subgrid; margin: 3px 4px 5px 6px; box-siz)html"
      u8R"html(ing: border-box; padding: 5px; width: 20px; height: 20px; align-self: baseline; )html"
      u8R"html(justify-self: baseline } .i { width: 10px; height: 10px })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 100 100"><div class=s rect="76 3 )html"
       u8R"html(20 92"><div class=i rect="81 8 10 10"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; grid: 100px / 100px } .s { display: grid; writing-mod)html"
      u8R"html(e: vertical-rl; grid: subgrid / subgrid; height: 50px; align-self: baseline; jus)html"
      u8R"html(tify-self: baseline } .i { width: 10px; height: 10px })html",
      {u8R"html(<div rect="0 0 800 102"><div class=g rect="0 0 100 100"><div class=s rect="0 0 1)html"
       u8R"html(00 100"><div class=i rect="90 0 10 10"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; grid: 100px / 100px } .s { display: grid; writing-mod)html"
      u8R"html(e: vertical-rl; grid: subgrid / subgrid; height: 150px; align-self: baseline; ju)html"
      u8R"html(stify-self: baseline } .i { width: 10px; height: 10px })html",
      {u8R"html(<div rect="0 0 800 102"><div class=g rect="0 0 100 100"><div class=s rect="0 0 1)html"
       u8R"html(00 100"><div class=i rect="90 0 10 10"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; grid: 100px / 100px } .s { display: grid; writing-mod)html"
      u8R"html(e: vertical-rl; grid: subgrid / subgrid; max-height: 50px; align-self: baseline;)html"
      u8R"html( justify-self: baseline } .i { width: 10px; height: 10px })html",
      {u8R"html(<div rect="0 0 800 102"><div class=g rect="0 0 100 100"><div class=s rect="0 0 1)html"
       u8R"html(00 100"><div class=i rect="90 0 10 10"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; grid: 100px / 100px } .s { display: grid; writing-mod)html"
      u8R"html(e: vertical-rl; grid: subgrid / subgrid; min-height: 150px; align-self: baseline)html"
      u8R"html(; justify-self: baseline } .i { width: 10px; height: 10px })html",
      {u8R"html(<div rect="0 0 800 102"><div class=g rect="0 0 100 100"><div class=s rect="0 0 1)html"
       u8R"html(00 100"><div class=i rect="90 0 10 10"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; grid: 100px / 100px } .s { display: grid; writing-mod)html"
      u8R"html(e: vertical-rl; grid: subgrid / subgrid; width: 50px; align-self: baseline; just)html"
      u8R"html(ify-self: baseline } .i { width: 10px; height: 10px })html",
      {u8R"html(<div rect="0 0 800 102"><div class=g rect="0 0 100 100"><div class=s rect="0 0 1)html"
       u8R"html(00 100"><div class=i rect="90 0 10 10"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; grid: 100px / 100px } .s { display: grid; writing-mod)html"
      u8R"html(e: vertical-rl; grid: subgrid / subgrid; width: 150px; align-self: baseline; jus)html"
      u8R"html(tify-self: baseline } .i { width: 10px; height: 10px })html",
      {u8R"html(<div rect="0 0 800 102"><div class=g rect="0 0 100 100"><div class=s rect="0 0 1)html"
       u8R"html(00 100"><div class=i rect="90 0 10 10"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; grid: 100px / 100px } .s { display: grid; writing-mod)html"
      u8R"html(e: vertical-rl; grid: subgrid / subgrid; max-width: 50px; align-self: baseline; )html"
      u8R"html(justify-self: baseline } .i { width: 10px; height: 10px })html",
      {u8R"html(<div rect="0 0 800 102"><div class=g rect="0 0 100 100"><div class=s rect="0 0 1)html"
       u8R"html(00 100"><div class=i rect="90 0 10 10"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; grid: 100px / 100px } .s { display: grid; writing-mod)html"
      u8R"html(e: vertical-rl; grid: subgrid / subgrid; min-width: 150px; align-self: baseline;)html"
      u8R"html( justify-self: baseline } .i { width: 10px; height: 10px })html",
      {u8R"html(<div rect="0 0 800 102"><div class=g rect="0 0 100 100"><div class=s rect="0 0 1)html"
       u8R"html(00 100"><div class=i rect="90 0 10 10"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; grid: 100px / 100px } .s { display: grid; writing-mod)html"
      u8R"html(e: vertical-rl; grid: subgrid / subgrid; width: 50%; height: 30%; align-self: ba)html"
      u8R"html(seline; justify-self: baseline } .i { width: 10px; height: 10px })html",
      {u8R"html(<div rect="0 0 800 102"><div class=g rect="0 0 100 100"><div class=s rect="0 0 1)html"
       u8R"html(00 100"><div class=i rect="90 0 10 10"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; grid: 100px / 100px } .s { display: grid; writing-mod)html"
      u8R"html(e: vertical-rl; grid: subgrid / subgrid; margin: 3px 4px 5px 6px; box-sizing: bo)html"
      u8R"html(rder-box; padding: 5px; width: 20px; height: 20px; align-self: baseline; justify)html"
      u8R"html(-self: baseline } .i { width: 10px; height: 10px })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 100 100"><div class=s rect="6 3 9)html"
       u8R"html(0 92"><div class=i rect="81 8 10 10"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; grid-template: repeat(4, minmax(0, 1fr)) / repeat(10,)html"
      u8R"html( minmax(0, 1fr)) } .s { width: 50px; height: 50px; display: grid; grid-area: 1 /)html"
      u8R"html( 1 / -1 / -1; grid-template: subgrid / subgrid } .i { width: 10px; height: 25px )html"
      u8R"html(})html",
      {u8R"html(<div rect="0 0 800 100"><div rect="0 0 100 100" class=g><div rect="0 0 100 100" )html"
       u8R"html(class=s><div class=i rect="0 0 10 25"></div></div></div></div>)html"});
    // An item alone in its baseline group is aligned safely, so it doesn't overflow the start; in Chrome it
    // does.
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; grid: 100px / 100px } .s { display: grid; writing-mod)html"
      u8R"html(e: vertical-rl; grid-template-columns: subgrid; width: 150px; align-self: baseli)html"
      u8R"html(ne; justify-self: baseline } .i { width: 10px; height: 10px })html",
      {u8R"html(<div rect="0 0 800 102"><div class=g rect="0 0 100 100"><div class=s rect="0 0 1)html"
       u8R"html(50 100"><div class=i rect="140 0 10 10"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: inline-grid; grid: 100px / 100px } .s { display: grid; writing-mod)html"
      u8R"html(e: vertical-rl; grid-template-columns: subgrid; min-width: 150px; align-self: ba)html"
      u8R"html(seline; justify-self: baseline } .i { width: 10px; height: 10px })html",
      {u8R"html(<div rect="0 0 800 102"><div class=g rect="0 0 100 100"><div class=s rect="0 0 1)html"
       u8R"html(50 100"><div class=i rect="140 0 10 10"></div></div></div></div>)html"});
  }

  TEST_CASE("BlockLayout: items share baselines across nested subgrids",
            "[Layout][BlockLayout][css-grid-2:subgrid-item-contribution]")
  {
    CheckBlockLayoutRects(
      u8"body { margin: 0; font: 15px/1 Ahem } div { align-items: baseline; display: inline-grid; "
      u8"grid-template: 30px / 60px } .s { grid-template: subgrid / repeat(2, 30px) } .i { grid-template: "
      u8"auto / subgrid } .i:nth-child(2) { font-size: 30px }",
      {u8R"html(<div><div class=s><div class=i rect="0 12 30 15">X</div><div class=i rect="30 0 30 30">X</div></div></div>)html"});
  }

  TEST_CASE("BlockLayout: grid lanes' items share baselines in their tracks",
            "[Layout][BlockLayout][css-grid-3:masonry-align-items]")
  {
    // Each track is as high, or wide, as its items need once they're aligned.
    CheckBlockLayoutRects(
      u8"body { margin: 0 } .g { display: grid-lanes; font-size: 0; width: 200px; "
      u8"align-items: baseline } .g > *::before { content: ''; display: inline-block; width: 25px; height: "
      u8"25px } .a { padding-top: 25px } .b { padding-bottom: 25px }",
      {u8R"html(<div class=g rect="0 0 200 75" style="grid-template-rows: auto"><div class=a rect="0 0 25 50"></div><div class=b rect="25 25 25 50"></div></div>)html",
       u8R"html(<div class=g rect="0 0 200 80" style="grid-template-rows: auto 30px"><div class=b style="grid-row: 1" rect="0 0 25 50"></div><div class=a style="grid-row: 2" rect="0 50 25 50"></div></div>)html"});
  }

  TEST_CASE("BlockLayout: an inline grid's baseline in vertical text", "[Layout][BlockLayout][css-grid-2]")
  {
    // An item with nothing to share its baseline with goes to its own start side, which is the left for a
    // horizontal one: web platform test grid-container-baseline-001 wants the grid's, as Chrome does.
    CheckBlockLayoutRects(
      u8"body { margin: 0 } section { writing-mode: vertical-rl; text-orientation: sideways; line-height: 0; "
      u8"width: 150px } b { display: inline-block; width: 20px; height: 10px } .g { display: inline-grid; "
      u8"grid-auto-flow: column } .g > :nth-child(1) { width: 150px; height: 100px } .g > :nth-child(2) { "
      u8"align-self: baseline; width: 75px; height: 50px } .g > :nth-child(3) { width: 100px; height: 75px }",
      {u8R"html(<section><b rect="75 0 20 10"></b><div class=g><div></div><div rect="75 110 75 50"></div><div></div></div><b rect="75 235 20 10"></b></section>)html",
       u8R"html(<section><b rect="0 0 20 10"></b><div class=g><div></div><div style="writing-mode: horizontal-tb" rect="0 110 75 50"></div><div></div></div><b rect="0 235 20 10"></b></section>)html"});
  }

  TEST_CASE("BlockLayout: items in subgrids share baselines across the parent grid's tracks",
            "[Layout][BlockLayout][css-grid-2:subgrid-item-contribution]")
  {
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; grid: 20px repeat(4, auto) 30px / 30px repeat(4, auto) 20px;)html"
      u8R"html( place-content: start; place-items: baseline start; border: 1px solid; font: 16p)html"
      u8R"html(x/16px 'Liberation Sans' } .s { display: grid; grid: subgrid / auto; grid-column)html"
      u8R"html(: 2 / span 4; grid-row: 3 / span 2; place-items: inherit;  } .x { min-width: 20p)html"
      u8R"html(x; min-height: 10px } .g { place-items: baseline start })html",
      {u8R"html(<div class=g rect="0 0 800 142"><div rect="1 38 10.671875 16" style='grid-area:3)html"
       u8R"html(/1'>A</div><div class=s rect="31 21 33.359375 90"><div rect="31 61 33.359375 50")html"
       u8R"html( class=x style='grid-row:2;font-size:50px;line-height:50px'>A</div><div rect="31)html"
       u8R"html( 38 20 16" class=x>b</div></div><div rect="64.359375 21 15 40" style='grid-area:)html"
       u8R"html(3/6;font-size:30px;line-height:40px'>z</div></div>)html",
       u8R"html(<div class=g rect="0 0 800 120"><div rect="1 66 10.671875 16" style='grid-area:4)html"
       u8R"html(/1'>A</div><div class=s rect="31 21 33.359375 68"><div rect="31 37 33.359375 50")html"
       u8R"html( class=x style='grid-row:2;font-size:50px;line-height:50px'>A</div><div rect="31)html"
       u8R"html( 21 20 16" class=x>b</div></div><div rect="64.359375 49 15 40" style='grid-area:)html"
       u8R"html(4/6;font-size:30px;line-height:40px'>z</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; grid: 20px repeat(4, auto) 30px / 30px repeat(4, auto) 20px;)html"
      u8R"html( place-content: start; place-items: baseline start; border: 1px solid; font: 16p)html"
      u8R"html(x/16px 'Liberation Sans' } .s { display: grid; grid: subgrid / auto; grid-column)html"
      u8R"html(: 2 / span 4; grid-row: 3 / span 2; place-items: inherit; padding-top: 20px; mar)html"
      u8R"html(gin: 3px 4px 5px 6px; border: 1px solid } .x { min-width: 20px; min-height: 10px)html"
      u8R"html( } .g { place-items: baseline start })html",
      {u8R"html(<div class=g rect="0 0 800 155"><div rect="1 45 10.671875 16" style='grid-area:3)html"
       u8R"html(/1'>A</div><div class=s rect="37 24 35.359375 95"><div rect="38 68 33.359375 50")html"
       u8R"html( class=x style='grid-row:2;font-size:50px;line-height:50px'>A</div><div rect="38)html"
       u8R"html( 45 20 16" class=x>b</div></div><div rect="76.359375 28 15 40" style='grid-area:)html"
       u8R"html(3/6;font-size:30px;line-height:40px'>z</div></div>)html",
       u8R"html(<div class=g rect="0 0 800 148"><div rect="1 90 10.671875 16" style='grid-area:4)html"
       u8R"html(/1'>A</div><div class=s rect="37 24 35.359375 88"><div rect="38 61 33.359375 50")html"
       u8R"html( class=x style='grid-row:2;font-size:50px;line-height:50px'>A</div><div rect="38)html"
       u8R"html( 45 20 16" class=x>b</div></div><div rect="76.359375 73 15 40" style='grid-area:)html"
       u8R"html(4/6;font-size:30px;line-height:40px'>z</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; grid: 20px repeat(4, auto) 30px / 30px repeat(4, auto) 20px;)html"
      u8R"html( place-content: start; place-items: baseline start; border: 1px solid; font: 16p)html"
      u8R"html(x/16px 'Liberation Sans' } .s { display: grid; grid: subgrid / auto; grid-column)html"
      u8R"html(: 2 / span 4; grid-row: 3 / span 2; place-items: inherit; gap: 10px; padding-bot)html"
      u8R"html(tom: 9px } .x { min-width: 20px; min-height: 10px } .g { place-items: baseline s)html"
      u8R"html(tart })html",
      {u8R"html(<div class=g rect="0 0 800 156"><div rect="1 38 10.671875 16" style='grid-area:3)html"
       u8R"html(/1'>A</div><div class=s rect="31 21 33.359375 104"><div rect="31 66 33.359375 50)html"
       u8R"html(" class=x style='grid-row:2;font-size:50px;line-height:50px'>A</div><div rect="3)html"
       u8R"html(1 38 20 16" class=x>b</div></div><div rect="64.359375 21 15 40" style='grid-area)html"
       u8R"html(:3/6;font-size:30px;line-height:40px'>z</div></div>)html",
       u8R"html(<div class=g rect="0 0 800 137"><div rect="1 76 10.671875 16" style='grid-area:4)html"
       u8R"html(/1'>A</div><div class=s rect="31 21 33.359375 85"><div rect="31 47 33.359375 50")html"
       u8R"html( class=x style='grid-row:2;font-size:50px;line-height:50px'>A</div><div rect="31)html"
       u8R"html( 21 20 16" class=x>b</div></div><div rect="64.359375 59 15 40" style='grid-area:)html"
       u8R"html(4/6;font-size:30px;line-height:40px'>z</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; grid: 20px repeat(4, auto) 30px / 30px repeat(4, auto) 20px;)html"
      u8R"html( place-content: start; place-items: baseline start; border: 1px solid; font: 16p)html"
      u8R"html(x/16px 'Liberation Sans' } .s { display: grid; grid: subgrid / auto; grid-column)html"
      u8R"html(: 2 / span 4; grid-row: 3 / span 2; place-items: inherit; writing-mode: vertical)html"
      u8R"html(-rl } .x { min-width: 20px; min-height: 10px } .g { place-items: baseline start )html"
      u8R"html(})html",
      {u8R"html(<div class=g rect="0 0 800 92"><div rect="1 38 10.671875 16" style='grid-area:4/)html"
       u8R"html(1'>A</div><div class=s rect="31 21 70 33.359375"><div rect="31 21 50 33.359375" )html"
       u8R"html(class=x style='grid-row:2;font-size:50px;line-height:50px'>A</div><div rect="81 )html"
       u8R"html(21 20 10" class=x>b</div></div><div rect="101 21 15 40" style='grid-area:4/6;fon)html"
       u8R"html(t-size:30px;line-height:40px'>z</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; grid: 20px repeat(4, auto) 30px / 30px repeat(4, auto) 20px;)html"
      u8R"html( place-content: start; place-items: baseline start; border: 1px solid; font: 16p)html"
      u8R"html(x/16px 'Liberation Sans' } .s { display: grid; grid: subgrid / auto; grid-column)html"
      u8R"html(: 2 / span 4; grid-row: 3 / span 2; place-items: inherit; direction: rtl } .x { )html"
      u8R"html(min-width: 20px; min-height: 10px } .g { place-items: baseline start })html",
      {u8R"html(<div class=g rect="0 0 800 142"><div rect="1 38 10.671875 16" style='grid-area:3)html"
       u8R"html(/1'>A</div><div class=s rect="31 21 33.359375 90"><div rect="31 61 33.359375 50")html"
       u8R"html( class=x style='grid-row:2;font-size:50px;line-height:50px'>A</div><div rect="44)html"
       u8R"html(.359375 38 20 16" class=x>b</div></div><div rect="64.359375 21 15 40" style='gri)html"
       u8R"html(d-area:3/6;font-size:30px;line-height:40px'>z</div></div>)html",
       u8R"html(<div class=g rect="0 0 800 120"><div rect="1 66 10.671875 16" style='grid-area:4)html"
       u8R"html(/1'>A</div><div class=s rect="31 21 33.359375 68"><div rect="31 37 33.359375 50")html"
       u8R"html( class=x style='grid-row:2;font-size:50px;line-height:50px'>A</div><div rect="44)html"
       u8R"html(.359375 21 20 16" class=x>b</div></div><div rect="64.359375 49 15 40" style='gri)html"
       u8R"html(d-area:4/6;font-size:30px;line-height:40px'>z</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; grid: 20px repeat(4, auto) 30px / 30px repeat(4, auto) 20px;)html"
      u8R"html( place-content: start; place-items: baseline start; border: 1px solid; font: 16p)html"
      u8R"html(x/16px 'Liberation Sans' } .s { display: grid; grid: auto auto / subgrid; grid-c)html"
      u8R"html(olumn: 2 / span 4; grid-row: 3 / span 2; place-items: inherit;  } .x { min-width)html"
      u8R"html(: 20px; min-height: 10px } .g { place-items: baseline baseline })html",
      {u8R"html(<div class=g rect="0 0 800 118"><div rect="1 64 10.671875 16" style='grid-area:4)html"
       u8R"html(/1'>A</div><div class=s rect="31 21 33.359375 66"><div rect="31 37 33.359375 50")html"
       u8R"html( class=x style='grid-row:2;font-size:50px;line-height:50px'>A</div><div rect="31)html"
       u8R"html( 21 20 16" class=x>b</div></div><div rect="64.359375 47 15 40" style='grid-area:)html"
       u8R"html(4/6;font-size:30px;line-height:40px'>z</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; grid: 20px repeat(4, auto) 30px / 30px repeat(4, auto) 20px;)html"
      u8R"html( place-content: start; place-items: baseline start; border: 1px solid; font: 16p)html"
      u8R"html(x/16px 'Liberation Sans' } .s { display: grid; grid: auto auto / subgrid; grid-c)html"
      u8R"html(olumn: 2 / span 4; grid-row: 3 / span 2; place-items: inherit; padding-top: 20px)html"
      u8R"html(; margin: 3px 4px 5px 6px; border: 1px solid } .x { min-width: 20px; min-height:)html"
      u8R"html( 10px } .g { place-items: baseline baseline })html",
      {u8R"html(<div class=g rect="0 0 800 148"><div rect="1 45 10.671875 16" style='grid-area:3)html"
       u8R"html(/1'>A</div><div class=s rect="37 24 35.359375 88"><div rect="38 61 33.359375 50")html"
       u8R"html( class=x style='grid-row:2;font-size:50px;line-height:50px'>A</div><div rect="38)html"
       u8R"html( 45 20 16" class=x>b</div></div><div rect="76.359375 28 15 40" style='grid-area:)html"
       u8R"html(3/6;font-size:30px;line-height:40px'>z</div></div>)html",
       u8R"html(<div class=g rect="0 0 800 148"><div rect="1 94 10.671875 16" style='grid-area:4)html"
       u8R"html(/1'>A</div><div class=s rect="37 24 35.359375 88"><div rect="38 61 33.359375 50")html"
       u8R"html( class=x style='grid-row:2;font-size:50px;line-height:50px'>A</div><div rect="38)html"
       u8R"html( 45 20 16" class=x>b</div></div><div rect="76.359375 77 15 40" style='grid-area:)html"
       u8R"html(4/6;font-size:30px;line-height:40px'>z</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; grid: 20px repeat(4, auto) 30px / 30px repeat(4, auto) 20px;)html"
      u8R"html( place-content: start; place-items: baseline start; border: 1px solid; font: 16p)html"
      u8R"html(x/16px 'Liberation Sans' } .s { display: grid; grid: auto auto / subgrid; grid-c)html"
      u8R"html(olumn: 2 / span 4; grid-row: 3 / span 2; place-items: inherit; gap: 10px; paddin)html"
      u8R"html(g-bottom: 9px } .x { min-width: 20px; min-height: 10px } .g { place-items: basel)html"
      u8R"html(ine baseline })html",
      {u8R"html(<div class=g rect="0 0 800 137"><div rect="1 83 10.671875 16" style='grid-area:4)html"
       u8R"html(/1'>A</div><div class=s rect="31 21 38.359375 85"><div rect="31 47 33.359375 50")html"
       u8R"html( class=x style='grid-row:2;font-size:50px;line-height:50px'>A</div><div rect="31)html"
       u8R"html( 21 20 16" class=x>b</div></div><div rect="69.359375 66 15 40" style='grid-area:)html"
       u8R"html(4/6;font-size:30px;line-height:40px'>z</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; grid: 20px repeat(4, auto) 30px / 30px repeat(4, auto) 20px;)html"
      u8R"html( place-content: start; place-items: baseline start; border: 1px solid; font: 16p)html"
      u8R"html(x/16px 'Liberation Sans' } .s { display: grid; grid: auto auto / subgrid; grid-c)html"
      u8R"html(olumn: 2 / span 4; grid-row: 3 / span 2; place-items: inherit; writing-mode: ver)html"
      u8R"html(tical-rl } .x { min-width: 20px; min-height: 10px } .g { place-items: baseline b)html"
      u8R"html(aseline })html",
      {u8R"html(<div class=g rect="0 0 800 98.6875"><div rect="1 38 10.671875 16" style='grid-ar)html"
       u8R"html(ea:3/1'>A</div><div class=s rect="31 21 70 46.6875"><div rect="31 34.328125 50 3)html"
       u8R"html(3.359375" class=x style='grid-row:2;font-size:50px;line-height:50px'>A</div><div)html"
       u8R"html( rect="81 46 20 10" class=x>b</div></div><div rect="101 21 15 40" style='grid-ar)html"
       u8R"html(ea:3/6;font-size:30px;line-height:40px'>z</div></div>)html",
       u8R"html(<div class=g rect="0 0 800 125.359375"><div rect="1 71.359375 10.671875 16" styl)html"
       u8R"html(e='grid-area:4/1'>A</div><div class=s rect="31 21 70 73.359375"><div rect="31 21)html"
       u8R"html( 50 33.359375" class=x style='grid-row:2;font-size:50px;line-height:50px'>A</div)html"
       u8R"html(><div rect="81 32.671875 20 10" class=x>b</div></div><div rect="101 54.359375 15)html"
       u8R"html( 40" style='grid-area:4/6;font-size:30px;line-height:40px'>z</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; grid: 20px repeat(4, auto) 30px / 30px repeat(4, auto) 20px;)html"
      u8R"html( place-content: start; place-items: baseline start; border: 1px solid; font: 16p)html"
      u8R"html(x/16px 'Liberation Sans' } .s { display: grid; grid: subgrid / subgrid; grid-col)html"
      u8R"html(umn: 2 / span 4; grid-row: 3 / span 2; place-items: inherit;  } .x { min-width: )html"
      u8R"html(20px; min-height: 10px } .g { place-items: baseline baseline })html",
      {u8R"html(<div class=g rect="0 0 800 142"><div rect="1 38 10.671875 16" style='grid-area:3)html"
       u8R"html(/1'>A</div><div class=s rect="31 21 33.359375 90"><div rect="31 61 33.359375 50")html"
       u8R"html( class=x style='grid-row:2;font-size:50px;line-height:50px'>A</div><div rect="31)html"
       u8R"html( 38 20 16" class=x>b</div></div><div rect="64.359375 21 15 40" style='grid-area:)html"
       u8R"html(3/6;font-size:30px;line-height:40px'>z</div></div>)html",
       u8R"html(<div class=g rect="0 0 800 120"><div rect="1 66 10.671875 16" style='grid-area:4)html"
       u8R"html(/1'>A</div><div class=s rect="31 21 33.359375 68"><div rect="31 37 33.359375 50")html"
       u8R"html( class=x style='grid-row:2;font-size:50px;line-height:50px'>A</div><div rect="31)html"
       u8R"html( 21 20 16" class=x>b</div></div><div rect="64.359375 49 15 40" style='grid-area:)html"
       u8R"html(4/6;font-size:30px;line-height:40px'>z</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; grid: 20px repeat(4, auto) 30px / 30px repeat(4, auto) 20px;)html"
      u8R"html( place-content: start; place-items: baseline start; border: 1px solid; font: 16p)html"
      u8R"html(x/16px 'Liberation Sans' } .s { display: grid; grid: subgrid / subgrid; grid-col)html"
      u8R"html(umn: 2 / span 4; grid-row: 3 / span 2; place-items: inherit; padding-top: 20px; )html"
      u8R"html(margin: 3px 4px 5px 6px; border: 1px solid } .x { min-width: 20px; min-height: 1)html"
      u8R"html(0px } .g { place-items: baseline baseline })html",
      {u8R"html(<div class=g rect="0 0 800 155"><div rect="1 45 10.671875 16" style='grid-area:3)html"
       u8R"html(/1'>A</div><div class=s rect="37 24 35.359375 95"><div rect="38 68 33.359375 50")html"
       u8R"html( class=x style='grid-row:2;font-size:50px;line-height:50px'>A</div><div rect="38)html"
       u8R"html( 45 20 16" class=x>b</div></div><div rect="76.359375 28 15 40" style='grid-area:)html"
       u8R"html(3/6;font-size:30px;line-height:40px'>z</div></div>)html",
       u8R"html(<div class=g rect="0 0 800 148"><div rect="1 90 10.671875 16" style='grid-area:4)html"
       u8R"html(/1'>A</div><div class=s rect="37 24 35.359375 88"><div rect="38 61 33.359375 50")html"
       u8R"html( class=x style='grid-row:2;font-size:50px;line-height:50px'>A</div><div rect="38)html"
       u8R"html( 45 20 16" class=x>b</div></div><div rect="76.359375 73 15 40" style='grid-area:)html"
       u8R"html(4/6;font-size:30px;line-height:40px'>z</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; grid: 20px repeat(4, auto) 30px / 30px repeat(4, auto) 20px;)html"
      u8R"html( place-content: start; place-items: baseline start; border: 1px solid; font: 16p)html"
      u8R"html(x/16px 'Liberation Sans' } .s { display: grid; grid: subgrid / subgrid; grid-col)html"
      u8R"html(umn: 2 / span 4; grid-row: 3 / span 2; place-items: inherit; gap: 10px; padding-)html"
      u8R"html(bottom: 9px } .x { min-width: 20px; min-height: 10px } .g { place-items: baselin)html"
      u8R"html(e baseline })html",
      {u8R"html(<div class=g rect="0 0 800 156"><div rect="1 38 10.671875 16" style='grid-area:3)html"
       u8R"html(/1'>A</div><div class=s rect="31 21 38.359375 104"><div rect="31 66 33.359375 50)html"
       u8R"html(" class=x style='grid-row:2;font-size:50px;line-height:50px'>A</div><div rect="3)html"
       u8R"html(1 38 20 16" class=x>b</div></div><div rect="69.359375 21 15 40" style='grid-area)html"
       u8R"html(:3/6;font-size:30px;line-height:40px'>z</div></div>)html",
       u8R"html(<div class=g rect="0 0 800 137"><div rect="1 76 10.671875 16" style='grid-area:4)html"
       u8R"html(/1'>A</div><div class=s rect="31 21 38.359375 85"><div rect="31 47 33.359375 50")html"
       u8R"html( class=x style='grid-row:2;font-size:50px;line-height:50px'>A</div><div rect="31)html"
       u8R"html( 21 20 16" class=x>b</div></div><div rect="69.359375 59 15 40" style='grid-area:)html"
       u8R"html(4/6;font-size:30px;line-height:40px'>z</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; grid: 20px repeat(4, auto) 30px / 30px repeat(4, auto) 20px;)html"
      u8R"html( place-content: start; place-items: baseline start; border: 1px solid; font: 16p)html"
      u8R"html(x/16px 'Liberation Sans' } .s { display: grid; grid: subgrid / subgrid; grid-col)html"
      u8R"html(umn: 2 / span 4; grid-row: 3 / span 2; place-items: inherit; writing-mode: verti)html"
      u8R"html(cal-rl } .x { min-width: 20px; min-height: 10px } .g { place-items: baseline bas)html"
      u8R"html(eline })html",
      {u8R"html(<div class=g rect="0 0 800 98.6875"><div rect="1 38 10.671875 16" style='grid-ar)html"
       u8R"html(ea:3/1'>A</div><div class=s rect="31 21 70 46.6875"><div rect="31 34.328125 50 3)html"
       u8R"html(3.359375" class=x style='grid-row:2;font-size:50px;line-height:50px'>A</div><div)html"
       u8R"html( rect="81 46 20 10" class=x>b</div></div><div rect="101 21 15 40" style='grid-ar)html"
       u8R"html(ea:3/6;font-size:30px;line-height:40px'>z</div></div>)html",
       u8R"html(<div class=g rect="0 0 800 125.359375"><div rect="1 71.359375 10.671875 16" styl)html"
       u8R"html(e='grid-area:4/1'>A</div><div class=s rect="31 21 70 73.359375"><div rect="31 21)html"
       u8R"html( 50 33.359375" class=x style='grid-row:2;font-size:50px;line-height:50px'>A</div)html"
       u8R"html(><div rect="81 32.671875 20 10" class=x>b</div></div><div rect="101 54.359375 15)html"
       u8R"html( 40" style='grid-area:4/6;font-size:30px;line-height:40px'>z</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; grid: 20px repeat(4, auto) 30px / 30px repeat(4, auto) 20px;)html"
      u8R"html( place-content: start; place-items: baseline start; border: 1px solid; font: 16p)html"
      u8R"html(x/16px 'Liberation Sans' } .s { display: grid; grid: subgrid / auto; grid-column)html"
      u8R"html(: 2 / span 4; grid-row: 3 / span 2; place-items: inherit;  } .x { min-width: 20p)html"
      u8R"html(x; min-height: 10px } .g { place-items: last baseline start })html",
      {u8R"html(<div class=g rect="0 0 800 142"><div rect="1 38 10.671875 16" style='grid-area:3)html"
       u8R"html(/1'>A</div><div class=s rect="31 21 33.359375 90"><div rect="31 61 33.359375 50")html"
       u8R"html( class=x style='grid-row:2;font-size:50px;line-height:50px'>A</div><div rect="31)html"
       u8R"html( 38 20 16" class=x>b</div></div><div rect="64.359375 21 15 40" style='grid-area:)html"
       u8R"html(3/6;font-size:30px;line-height:40px'>z</div></div>)html",
       u8R"html(<div class=g rect="0 0 800 120"><div rect="1 66 10.671875 16" style='grid-area:4)html"
       u8R"html(/1'>A</div><div class=s rect="31 21 33.359375 68"><div rect="31 37 33.359375 50")html"
       u8R"html( class=x style='grid-row:2;font-size:50px;line-height:50px'>A</div><div rect="31)html"
       u8R"html( 21 20 16" class=x>b</div></div><div rect="64.359375 49 15 40" style='grid-area:)html"
       u8R"html(4/6;font-size:30px;line-height:40px'>z</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; grid: 20px repeat(4, auto) 30px / 30px repeat(4, auto) 20px;)html"
      u8R"html( place-content: start; place-items: baseline start; border: 1px solid; font: 16p)html"
      u8R"html(x/16px 'Liberation Sans' } .s { display: grid; grid: subgrid / auto; grid-column)html"
      u8R"html(: 2 / span 4; grid-row: 3 / span 2; place-items: inherit; padding-top: 20px; mar)html"
      u8R"html(gin: 3px 4px 5px 6px; border: 1px solid } .x { min-width: 20px; min-height: 10px)html"
      u8R"html( } .g { place-items: last baseline start })html",
      {u8R"html(<div class=g rect="0 0 800 155"><div rect="1 45 10.671875 16" style='grid-area:3)html"
       u8R"html(/1'>A</div><div class=s rect="37 24 35.359375 95"><div rect="38 68 33.359375 50")html"
       u8R"html( class=x style='grid-row:2;font-size:50px;line-height:50px'>A</div><div rect="38)html"
       u8R"html( 45 20 16" class=x>b</div></div><div rect="76.359375 28 15 40" style='grid-area:)html"
       u8R"html(3/6;font-size:30px;line-height:40px'>z</div></div>)html",
       u8R"html(<div class=g rect="0 0 800 148"><div rect="1 90 10.671875 16" style='grid-area:4)html"
       u8R"html(/1'>A</div><div class=s rect="37 24 35.359375 88"><div rect="38 61 33.359375 50")html"
       u8R"html( class=x style='grid-row:2;font-size:50px;line-height:50px'>A</div><div rect="38)html"
       u8R"html( 45 20 16" class=x>b</div></div><div rect="76.359375 73 15 40" style='grid-area:)html"
       u8R"html(4/6;font-size:30px;line-height:40px'>z</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; grid: 20px repeat(4, auto) 30px / 30px repeat(4, auto) 20px;)html"
      u8R"html( place-content: start; place-items: baseline start; border: 1px solid; font: 16p)html"
      u8R"html(x/16px 'Liberation Sans' } .s { display: grid; grid: subgrid / auto; grid-column)html"
      u8R"html(: 2 / span 4; grid-row: 3 / span 2; place-items: inherit; gap: 10px; padding-bot)html"
      u8R"html(tom: 9px } .x { min-width: 20px; min-height: 10px } .g { place-items: last basel)html"
      u8R"html(ine start })html",
      {u8R"html(<div class=g rect="0 0 800 156"><div rect="1 38 10.671875 16" style='grid-area:3)html"
       u8R"html(/1'>A</div><div class=s rect="31 21 33.359375 104"><div rect="31 66 33.359375 50)html"
       u8R"html(" class=x style='grid-row:2;font-size:50px;line-height:50px'>A</div><div rect="3)html"
       u8R"html(1 38 20 16" class=x>b</div></div><div rect="64.359375 21 15 40" style='grid-area)html"
       u8R"html(:3/6;font-size:30px;line-height:40px'>z</div></div>)html",
       u8R"html(<div class=g rect="0 0 800 137"><div rect="1 76 10.671875 16" style='grid-area:4)html"
       u8R"html(/1'>A</div><div class=s rect="31 21 33.359375 85"><div rect="31 47 33.359375 50")html"
       u8R"html( class=x style='grid-row:2;font-size:50px;line-height:50px'>A</div><div rect="31)html"
       u8R"html( 21 20 16" class=x>b</div></div><div rect="64.359375 59 15 40" style='grid-area:)html"
       u8R"html(4/6;font-size:30px;line-height:40px'>z</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; grid: 20px repeat(4, auto) 30px / 30px repeat(4, auto) 20px;)html"
      u8R"html( place-content: start; place-items: baseline start; border: 1px solid; font: 16p)html"
      u8R"html(x/16px 'Liberation Sans' } .s { display: grid; grid: subgrid / auto; grid-column)html"
      u8R"html(: 2 / span 4; grid-row: 3 / span 2; place-items: inherit; writing-mode: vertical)html"
      u8R"html(-rl } .x { min-width: 20px; min-height: 10px } .g { place-items: last baseline s)html"
      u8R"html(tart })html",
      {u8R"html(<div class=g rect="0 0 800 92"><div rect="1 38 10.671875 16" style='grid-area:3/)html"
       u8R"html(1'>A</div><div class=s rect="31 27.640625 70 33.359375"><div rect="31 27.640625 )html"
       u8R"html(50 33.359375" class=x style='grid-row:2;font-size:50px;line-height:50px'>A</div>)html"
       u8R"html(<div rect="81 27.640625 20 10" class=x>b</div></div><div rect="101 21 15 40" sty)html"
       u8R"html(le='grid-area:3/6;font-size:30px;line-height:40px'>z</div></div>)html",
       u8R"html(<div class=g rect="0 0 800 95.359375"><div rect="1 41.359375 10.671875 16" style)html"
       u8R"html(='grid-area:4/1'>A</div><div class=s rect="31 21 70 33.359375"><div rect="31 21 )html"
       u8R"html(50 33.359375" class=x style='grid-row:2;font-size:50px;line-height:50px'>A</div>)html"
       u8R"html(<div rect="81 21 20 10" class=x>b</div></div><div rect="101 24.359375 15 40" sty)html"
       u8R"html(le='grid-area:4/6;font-size:30px;line-height:40px'>z</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; grid: 20px repeat(4, auto) 30px / 30px repeat(4, auto) 20px;)html"
      u8R"html( place-content: start; place-items: baseline start; border: 1px solid; font: 16p)html"
      u8R"html(x/16px 'Liberation Sans' } .s { display: grid; grid: subgrid / auto; grid-column)html"
      u8R"html(: 2 / span 4; grid-row: 3 / span 2; place-items: inherit; direction: rtl } .x { )html"
      u8R"html(min-width: 20px; min-height: 10px } .g { place-items: last baseline start })html",
      {u8R"html(<div class=g rect="0 0 800 142"><div rect="1 38 10.671875 16" style='grid-area:3)html"
       u8R"html(/1'>A</div><div class=s rect="31 21 33.359375 90"><div rect="31 61 33.359375 50")html"
       u8R"html( class=x style='grid-row:2;font-size:50px;line-height:50px'>A</div><div rect="44)html"
       u8R"html(.359375 38 20 16" class=x>b</div></div><div rect="64.359375 21 15 40" style='gri)html"
       u8R"html(d-area:3/6;font-size:30px;line-height:40px'>z</div></div>)html",
       u8R"html(<div class=g rect="0 0 800 120"><div rect="1 66 10.671875 16" style='grid-area:4)html"
       u8R"html(/1'>A</div><div class=s rect="31 21 33.359375 68"><div rect="31 37 33.359375 50")html"
       u8R"html( class=x style='grid-row:2;font-size:50px;line-height:50px'>A</div><div rect="44)html"
       u8R"html(.359375 21 20 16" class=x>b</div></div><div rect="64.359375 49 15 40" style='gri)html"
       u8R"html(d-area:4/6;font-size:30px;line-height:40px'>z</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; grid: 20px repeat(4, auto) 30px / 30px repeat(4, auto) 20px;)html"
      u8R"html( place-content: start; place-items: baseline start; border: 1px solid; font: 16p)html"
      u8R"html(x/16px 'Liberation Sans' } .s { display: grid; grid: auto auto / subgrid; grid-c)html"
      u8R"html(olumn: 2 / span 4; grid-row: 3 / span 2; place-items: inherit;  } .x { min-width)html"
      u8R"html(: 20px; min-height: 10px } .g { place-items: last baseline last baseline })html",
      {u8R"html(<div class=g rect="0 0 800 118"><div rect="20.328125 38 10.671875 16" style='gri)html"
       u8R"html(d-area:3/1'>A</div><div class=s rect="31 21 33.359375 66"><div rect="31 37 33.35)html"
       u8R"html(9375 50" class=x style='grid-row:2;font-size:50px;line-height:50px'>A</div><div )html"
       u8R"html(rect="31 21 20 16" class=x>b</div></div><div rect="69.359375 21 15 40" style='gr)html"
       u8R"html(id-area:3/6;font-size:30px;line-height:40px'>z</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; grid: 20px repeat(4, auto) 30px / 30px repeat(4, auto) 20px;)html"
      u8R"html( place-content: start; place-items: baseline start; border: 1px solid; font: 16p)html"
      u8R"html(x/16px 'Liberation Sans' } .s { display: grid; grid: auto auto / subgrid; grid-c)html"
      u8R"html(olumn: 2 / span 4; grid-row: 3 / span 2; place-items: inherit; padding-top: 20px)html"
      u8R"html(; margin: 3px 4px 5px 6px; border: 1px solid } .x { min-width: 20px; min-height:)html"
      u8R"html( 10px } .g { place-items: last baseline last baseline })html",
      {u8R"html(<div class=g rect="0 0 800 148"><div rect="20.328125 38 10.671875 16" style='gri)html"
       u8R"html(d-area:3/1'>A</div><div class=s rect="37 24 35.359375 88"><div rect="38 61 33.35)html"
       u8R"html(9375 50" class=x style='grid-row:2;font-size:50px;line-height:50px'>A</div><div )html"
       u8R"html(rect="38 45 20 16" class=x>b</div></div><div rect="81.359375 21 15 40" style='gr)html"
       u8R"html(id-area:3/6;font-size:30px;line-height:40px'>z</div></div>)html",
       u8R"html(<div class=g rect="0 0 800 148"><div rect="20.328125 90 10.671875 16" style='gri)html"
       u8R"html(d-area:4/1'>A</div><div class=s rect="37 24 35.359375 88"><div rect="38 61 33.35)html"
       u8R"html(9375 50" class=x style='grid-row:2;font-size:50px;line-height:50px'>A</div><div )html"
       u8R"html(rect="38 45 20 16" class=x>b</div></div><div rect="81.359375 73 15 40" style='gr)html"
       u8R"html(id-area:4/6;font-size:30px;line-height:40px'>z</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; grid: 20px repeat(4, auto) 30px / 30px repeat(4, auto) 20px;)html"
      u8R"html( place-content: start; place-items: baseline start; border: 1px solid; font: 16p)html"
      u8R"html(x/16px 'Liberation Sans' } .s { display: grid; grid: auto auto / subgrid; grid-c)html"
      u8R"html(olumn: 2 / span 4; grid-row: 3 / span 2; place-items: inherit; gap: 10px; paddin)html"
      u8R"html(g-bottom: 9px } .x { min-width: 20px; min-height: 10px } .g { place-items: last )html"
      u8R"html(baseline last baseline })html",
      {u8R"html(<div class=g rect="0 0 800 137"><div rect="20.328125 38 10.671875 16" style='gri)html"
       u8R"html(d-area:3/1'>A</div><div class=s rect="31 21 38.359375 85"><div rect="31 47 33.35)html"
       u8R"html(9375 50" class=x style='grid-row:2;font-size:50px;line-height:50px'>A</div><div )html"
       u8R"html(rect="31 21 20 16" class=x>b</div></div><div rect="74.359375 21 15 40" style='gr)html"
       u8R"html(id-area:3/6;font-size:30px;line-height:40px'>z</div></div>)html",
       u8R"html(<div class=g rect="0 0 800 137"><div rect="20.328125 76 10.671875 16" style='gri)html"
       u8R"html(d-area:4/1'>A</div><div class=s rect="31 21 38.359375 85"><div rect="31 47 33.35)html"
       u8R"html(9375 50" class=x style='grid-row:2;font-size:50px;line-height:50px'>A</div><div )html"
       u8R"html(rect="31 21 20 16" class=x>b</div></div><div rect="74.359375 59 15 40" style='gr)html"
       u8R"html(id-area:4/6;font-size:30px;line-height:40px'>z</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; grid: 20px repeat(4, auto) 30px / 30px repeat(4, auto) 20px;)html"
      u8R"html( place-content: start; place-items: baseline start; border: 1px solid; font: 16p)html"
      u8R"html(x/16px 'Liberation Sans' } .s { display: grid; grid: auto auto / subgrid; grid-c)html"
      u8R"html(olumn: 2 / span 4; grid-row: 3 / span 2; place-items: inherit; writing-mode: ver)html"
      u8R"html(tical-rl } .x { min-width: 20px; min-height: 10px } .g { place-items: last basel)html"
      u8R"html(ine last baseline })html",
      {u8R"html(<div class=g rect="0 0 800 98.6875"><div rect="20.328125 38 10.671875 16" style=)html"
       u8R"html('grid-area:3/1'>A</div><div class=s rect="31 21 70 46.6875"><div rect="31 34.328)html"
       u8R"html(125 50 33.359375" class=x style='grid-row:2;font-size:50px;line-height:50px'>A</)html"
       u8R"html(div><div rect="81 46 20 10" class=x>b</div></div><div rect="106 21 15 40" style=)html"
       u8R"html('grid-area:3/6;font-size:30px;line-height:40px'>z</div></div>)html",
       u8R"html(<div class=g rect="0 0 800 125.359375"><div rect="20.328125 71.359375 10.671875 )html"
       u8R"html(16" style='grid-area:4/1'>A</div><div class=s rect="31 21 70 73.359375"><div rec)html"
       u8R"html(t="31 21 50 33.359375" class=x style='grid-row:2;font-size:50px;line-height:50px)html"
       u8R"html('>A</div><div rect="81 32.671875 20 10" class=x>b</div></div><div rect="106 54.3)html"
       u8R"html(59375 15 40" style='grid-area:4/6;font-size:30px;line-height:40px'>z</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; grid: 20px repeat(4, auto) 30px / 30px repeat(4, auto) 20px;)html"
      u8R"html( place-content: start; place-items: baseline start; border: 1px solid; font: 16p)html"
      u8R"html(x/16px 'Liberation Sans' } .s { display: grid; grid: subgrid / subgrid; grid-col)html"
      u8R"html(umn: 2 / span 4; grid-row: 3 / span 2; place-items: inherit;  } .x { min-width: )html"
      u8R"html(20px; min-height: 10px } .g { place-items: last baseline last baseline })html",
      {u8R"html(<div class=g rect="0 0 800 142"><div rect="20.328125 38 10.671875 16" style='gri)html"
       u8R"html(d-area:3/1'>A</div><div class=s rect="31 21 33.359375 90"><div rect="31 61 33.35)html"
       u8R"html(9375 50" class=x style='grid-row:2;font-size:50px;line-height:50px'>A</div><div )html"
       u8R"html(rect="31 38 20 16" class=x>b</div></div><div rect="69.359375 21 15 40" style='gr)html"
       u8R"html(id-area:3/6;font-size:30px;line-height:40px'>z</div></div>)html",
       u8R"html(<div class=g rect="0 0 800 120"><div rect="20.328125 66 10.671875 16" style='gri)html"
       u8R"html(d-area:4/1'>A</div><div class=s rect="31 21 33.359375 68"><div rect="31 37 33.35)html"
       u8R"html(9375 50" class=x style='grid-row:2;font-size:50px;line-height:50px'>A</div><div )html"
       u8R"html(rect="31 21 20 16" class=x>b</div></div><div rect="69.359375 49 15 40" style='gr)html"
       u8R"html(id-area:4/6;font-size:30px;line-height:40px'>z</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; grid: 20px repeat(4, auto) 30px / 30px repeat(4, auto) 20px;)html"
      u8R"html( place-content: start; place-items: baseline start; border: 1px solid; font: 16p)html"
      u8R"html(x/16px 'Liberation Sans' } .s { display: grid; grid: subgrid / subgrid; grid-col)html"
      u8R"html(umn: 2 / span 4; grid-row: 3 / span 2; place-items: inherit; padding-top: 20px; )html"
      u8R"html(margin: 3px 4px 5px 6px; border: 1px solid } .x { min-width: 20px; min-height: 1)html"
      u8R"html(0px } .g { place-items: last baseline last baseline })html",
      {u8R"html(<div class=g rect="0 0 800 155"><div rect="20.328125 45 10.671875 16" style='gri)html"
       u8R"html(d-area:3/1'>A</div><div class=s rect="37 24 35.359375 95"><div rect="38 68 33.35)html"
       u8R"html(9375 50" class=x style='grid-row:2;font-size:50px;line-height:50px'>A</div><div )html"
       u8R"html(rect="38 45 20 16" class=x>b</div></div><div rect="81.359375 28 15 40" style='gr)html"
       u8R"html(id-area:3/6;font-size:30px;line-height:40px'>z</div></div>)html",
       u8R"html(<div class=g rect="0 0 800 148"><div rect="20.328125 90 10.671875 16" style='gri)html"
       u8R"html(d-area:4/1'>A</div><div class=s rect="37 24 35.359375 88"><div rect="38 61 33.35)html"
       u8R"html(9375 50" class=x style='grid-row:2;font-size:50px;line-height:50px'>A</div><div )html"
       u8R"html(rect="38 45 20 16" class=x>b</div></div><div rect="81.359375 73 15 40" style='gr)html"
       u8R"html(id-area:4/6;font-size:30px;line-height:40px'>z</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; grid: 20px repeat(4, auto) 30px / 30px repeat(4, auto) 20px;)html"
      u8R"html( place-content: start; place-items: baseline start; border: 1px solid; font: 16p)html"
      u8R"html(x/16px 'Liberation Sans' } .s { display: grid; grid: subgrid / subgrid; grid-col)html"
      u8R"html(umn: 2 / span 4; grid-row: 3 / span 2; place-items: inherit; gap: 10px; padding-)html"
      u8R"html(bottom: 9px } .x { min-width: 20px; min-height: 10px } .g { place-items: last ba)html"
      u8R"html(seline last baseline })html",
      {u8R"html(<div class=g rect="0 0 800 156"><div rect="20.328125 38 10.671875 16" style='gri)html"
       u8R"html(d-area:3/1'>A</div><div class=s rect="31 21 38.359375 104"><div rect="31 66 33.3)html"
       u8R"html(59375 50" class=x style='grid-row:2;font-size:50px;line-height:50px'>A</div><div)html"
       u8R"html( rect="31 38 20 16" class=x>b</div></div><div rect="74.359375 21 15 40" style='g)html"
       u8R"html(rid-area:3/6;font-size:30px;line-height:40px'>z</div></div>)html",
       u8R"html(<div class=g rect="0 0 800 137"><div rect="20.328125 76 10.671875 16" style='gri)html"
       u8R"html(d-area:4/1'>A</div><div class=s rect="31 21 38.359375 85"><div rect="31 47 33.35)html"
       u8R"html(9375 50" class=x style='grid-row:2;font-size:50px;line-height:50px'>A</div><div )html"
       u8R"html(rect="31 21 20 16" class=x>b</div></div><div rect="74.359375 59 15 40" style='gr)html"
       u8R"html(id-area:4/6;font-size:30px;line-height:40px'>z</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; grid: 20px repeat(4, auto) 30px / 30px repeat(4, auto) 20px;)html"
      u8R"html( place-content: start; place-items: baseline start; border: 1px solid; font: 16p)html"
      u8R"html(x/16px 'Liberation Sans' } .s { display: grid; grid: subgrid / subgrid; grid-col)html"
      u8R"html(umn: 2 / span 4; grid-row: 3 / span 2; place-items: inherit; writing-mode: verti)html"
      u8R"html(cal-rl } .x { min-width: 20px; min-height: 10px } .g { place-items: last baselin)html"
      u8R"html(e last baseline })html",
      {u8R"html(<div class=g rect="0 0 800 98.6875"><div rect="20.328125 38 10.671875 16" style=)html"
       u8R"html('grid-area:3/1'>A</div><div class=s rect="31 21 70 46.6875"><div rect="31 34.328)html"
       u8R"html(125 50 33.359375" class=x style='grid-row:2;font-size:50px;line-height:50px'>A</)html"
       u8R"html(div><div rect="81 46 20 10" class=x>b</div></div><div rect="106 21 15 40" style=)html"
       u8R"html('grid-area:3/6;font-size:30px;line-height:40px'>z</div></div>)html",
       u8R"html(<div class=g rect="0 0 800 125.359375"><div rect="20.328125 71.359375 10.671875 )html"
       u8R"html(16" style='grid-area:4/1'>A</div><div class=s rect="31 21 70 73.359375"><div rec)html"
       u8R"html(t="31 21 50 33.359375" class=x style='grid-row:2;font-size:50px;line-height:50px)html"
       u8R"html('>A</div><div rect="81 32.671875 20 10" class=x>b</div></div><div rect="106 54.3)html"
       u8R"html(59375 15 40" style='grid-area:4/6;font-size:30px;line-height:40px'>z</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; grid: 20px repeat(4, auto) 30px / 30px repeat(4, auto) 20px;)html"
      u8R"html( place-content: start; place-items: baseline start; border: 1px solid; font: 16p)html"
      u8R"html(x/16px 'Liberation Sans' } .s { display: grid; grid: subgrid / auto; grid-column)html"
      u8R"html(: 2 / span 4; grid-row: 3 / span 2; place-items: inherit } .x { min-width: 20px;)html"
      u8R"html( min-height: 10px })html",
      {u8R"html(<div class=g rect="0 0 800 109"><div rect="1 57 10.671875 16" style='grid-area:4)html"
       u8R"html(/1'>A</div><div class=s rect="31 21 42.265625 57"><div rect="31 21 33.359375 57")html"
       u8R"html( style='display:grid;grid:subgrid/auto;grid-row:1/span 2;padding-top:7px;place-i)html"
       u8R"html(tems:inherit'><div rect="31 28 33.359375 50" style='font-size:50px;line-height:5)html"
       u8R"html(0px;grid-row:2'>A</div></div><div rect="64.359375 57 8.90625 16" style='grid-row)html"
       u8R"html(:2'>b</div></div></div>)html"});
    // Tracks make room for what an item spanning them moves for its baseline, where it overflows them in
    // Chrome, which also puts a right-to-left subgrid's items far outside it.
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; grid: 20px repeat(4, auto) 30px / 30px repeat(4, auto) 20px;)html"
      u8R"html( place-content: start; place-items: baseline start; border: 1px solid; font: 16p)html"
      u8R"html(x/16px 'Liberation Sans' } .s { display: grid; grid: subgrid / auto; grid-column)html"
      u8R"html(: 2 / span 4; grid-row: 3 / span 2; place-items: inherit; writing-mode: vertical)html"
      u8R"html(-rl } .x { min-width: 20px; min-height: 10px } .g { place-items: baseline start )html"
      u8R"html(})html",
      {u8R"html(<div class=g rect="0 0 800 95.359375"><div rect="1 41.359375 10.671875 16" style)html"
       u8R"html(='grid-area:3/1'>A</div><div class=s rect="31 21 70 33.359375"><div rect="31 21 )html"
       u8R"html(50 33.359375" class=x style='grid-row:2;font-size:50px;line-height:50px'>A</div>)html"
       u8R"html(<div rect="81 21 20 10" class=x>b</div></div><div rect="101 24.359375 15 40" sty)html"
       u8R"html(le='grid-area:3/6;font-size:30px;line-height:40px'>z</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; grid: 20px repeat(4, auto) 30px / 30px repeat(4, auto) 20px;)html"
      u8R"html( place-content: start; place-items: baseline start; border: 1px solid; font: 16p)html"
      u8R"html(x/16px 'Liberation Sans' } .s { display: grid; grid: auto auto / subgrid; grid-c)html"
      u8R"html(olumn: 2 / span 4; grid-row: 3 / span 2; place-items: inherit;  } .x { min-width)html"
      u8R"html(: 20px; min-height: 10px } .g { place-items: baseline baseline })html",
      {u8R"html(<div class=g rect="0 0 800 135"><div rect="1 38 10.671875 16" style='grid-area:3)html"
       u8R"html(/1'>A</div><div class=s rect="31 38 33.359375 66"><div rect="31 54 33.359375 50")html"
       u8R"html( class=x style='grid-row:2;font-size:50px;line-height:50px'>A</div><div rect="31)html"
       u8R"html( 38 20 16" class=x>b</div></div><div rect="64.359375 21 15 40" style='grid-area:)html"
       u8R"html(3/6;font-size:30px;line-height:40px'>z</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; grid: 20px repeat(4, auto) 30px / 30px repeat(4, auto) 20px;)html"
      u8R"html( place-content: start; place-items: baseline start; border: 1px solid; font: 16p)html"
      u8R"html(x/16px 'Liberation Sans' } .s { display: grid; grid: auto auto / subgrid; grid-c)html"
      u8R"html(olumn: 2 / span 4; grid-row: 3 / span 2; place-items: inherit; gap: 10px; paddin)html"
      u8R"html(g-bottom: 9px } .x { min-width: 20px; min-height: 10px } .g { place-items: basel)html"
      u8R"html(ine baseline })html",
      {u8R"html(<div class=g rect="0 0 800 154"><div rect="1 38 10.671875 16" style='grid-area:3)html"
       u8R"html(/1'>A</div><div class=s rect="31 38 38.359375 85"><div rect="31 64 33.359375 50")html"
       u8R"html( class=x style='grid-row:2;font-size:50px;line-height:50px'>A</div><div rect="31)html"
       u8R"html( 38 20 16" class=x>b</div></div><div rect="69.359375 21 15 40" style='grid-area:)html"
       u8R"html(3/6;font-size:30px;line-height:40px'>z</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; grid: 20px repeat(4, auto) 30px / 30px repeat(4, auto) 20px;)html"
      u8R"html( place-content: start; place-items: baseline start; border: 1px solid; font: 16p)html"
      u8R"html(x/16px 'Liberation Sans' } .s { display: grid; grid: auto auto / subgrid; grid-c)html"
      u8R"html(olumn: 2 / span 4; grid-row: 3 / span 2; place-items: inherit; direction: rtl } )html"
      u8R"html(.x { min-width: 20px; min-height: 10px } .g { place-items: baseline baseline })html",
      {u8R"html(<div class=g rect="0 0 800 135"><div rect="1 38 10.671875 16" style='grid-area:3)html"
       u8R"html(/1'>A</div><div class=s rect="31 38 33.359375 66"><div rect="31 54 33.359375 50")html"
       u8R"html( class=x style='grid-row:2;font-size:50px;line-height:50px'>A</div><div rect="31)html"
       u8R"html( 38 20 16" class=x>b</div></div><div rect="64.359375 21 15 40" style='grid-area:)html"
       u8R"html(3/6;font-size:30px;line-height:40px'>z</div></div>)html",
       u8R"html(<div class=g rect="0 0 800 118"><div rect="1 64 10.671875 16" style='grid-area:4)html"
       u8R"html(/1'>A</div><div class=s rect="31 21 33.359375 66"><div rect="31 37 33.359375 50")html"
       u8R"html( class=x style='grid-row:2;font-size:50px;line-height:50px'>A</div><div rect="31)html"
       u8R"html( 21 20 16" class=x>b</div></div><div rect="64.359375 47 15 40" style='grid-area:)html"
       u8R"html(4/6;font-size:30px;line-height:40px'>z</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; grid: 20px repeat(4, auto) 30px / 30px repeat(4, auto) 20px;)html"
      u8R"html( place-content: start; place-items: baseline start; border: 1px solid; font: 16p)html"
      u8R"html(x/16px 'Liberation Sans' } .s { display: grid; grid: subgrid / subgrid; grid-col)html"
      u8R"html(umn: 2 / span 4; grid-row: 3 / span 2; place-items: inherit; direction: rtl } .x)html"
      u8R"html( { min-width: 20px; min-height: 10px } .g { place-items: baseline baseline })html",
      {u8R"html(<div class=g rect="0 0 800 142"><div rect="1 38 10.671875 16" style='grid-area:3)html"
       u8R"html(/1'>A</div><div class=s rect="31 21 33.359375 90"><div rect="31 61 33.359375 50")html"
       u8R"html( class=x style='grid-row:2;font-size:50px;line-height:50px'>A</div><div rect="31)html"
       u8R"html( 38 20 16" class=x>b</div></div><div rect="64.359375 21 15 40" style='grid-area:)html"
       u8R"html(3/6;font-size:30px;line-height:40px'>z</div></div>)html",
       u8R"html(<div class=g rect="0 0 800 120"><div rect="1 66 10.671875 16" style='grid-area:4)html"
       u8R"html(/1'>A</div><div class=s rect="31 21 33.359375 68"><div rect="31 37 33.359375 50")html"
       u8R"html( class=x style='grid-row:2;font-size:50px;line-height:50px'>A</div><div rect="31)html"
       u8R"html( 21 20 16" class=x>b</div></div><div rect="64.359375 49 15 40" style='grid-area:)html"
       u8R"html(4/6;font-size:30px;line-height:40px'>z</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; grid: 20px repeat(4, auto) 30px / 30px repeat(4, auto) 20px;)html"
      u8R"html( place-content: start; place-items: baseline start; border: 1px solid; font: 16p)html"
      u8R"html(x/16px 'Liberation Sans' } .s { display: grid; grid: auto auto / subgrid; grid-c)html"
      u8R"html(olumn: 2 / span 4; grid-row: 3 / span 2; place-items: inherit;  } .x { min-width)html"
      u8R"html(: 20px; min-height: 10px } .g { place-items: last baseline last baseline })html",
      {u8R"html(<div class=g rect="0 0 800 120"><div rect="20.328125 66 10.671875 16" style='gri)html"
       u8R"html(d-area:4/1'>A</div><div class=s rect="31 21 33.359375 66"><div rect="31 37 33.35)html"
       u8R"html(9375 50" class=x style='grid-row:2;font-size:50px;line-height:50px'>A</div><div )html"
       u8R"html(rect="31 21 20 16" class=x>b</div></div><div rect="69.359375 49 15 40" style='gr)html"
       u8R"html(id-area:4/6;font-size:30px;line-height:40px'>z</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; grid: 20px repeat(4, auto) 30px / 30px repeat(4, auto) 20px;)html"
      u8R"html( place-content: start; place-items: baseline start; border: 1px solid; font: 16p)html"
      u8R"html(x/16px 'Liberation Sans' } .s { display: grid; grid: auto auto / subgrid; grid-c)html"
      u8R"html(olumn: 2 / span 4; grid-row: 3 / span 2; place-items: inherit; direction: rtl } )html"
      u8R"html(.x { min-width: 20px; min-height: 10px } .g { place-items: last baseline last ba)html"
      u8R"html(seline })html",
      {u8R"html(<div class=g rect="0 0 800 118"><div rect="20.328125 38 10.671875 16" style='gri)html"
       u8R"html(d-area:3/1'>A</div><div class=s rect="31 21 33.359375 66"><div rect="31 37 33.35)html"
       u8R"html(9375 50" class=x style='grid-row:2;font-size:50px;line-height:50px'>A</div><div )html"
       u8R"html(rect="31 21 20 16" class=x>b</div></div><div rect="69.359375 21 15 40" style='gr)html"
       u8R"html(id-area:3/6;font-size:30px;line-height:40px'>z</div></div>)html",
       u8R"html(<div class=g rect="0 0 800 120"><div rect="20.328125 66 10.671875 16" style='gri)html"
       u8R"html(d-area:4/1'>A</div><div class=s rect="31 21 33.359375 66"><div rect="31 37 33.35)html"
       u8R"html(9375 50" class=x style='grid-row:2;font-size:50px;line-height:50px'>A</div><div )html"
       u8R"html(rect="31 21 20 16" class=x>b</div></div><div rect="69.359375 49 15 40" style='gr)html"
       u8R"html(id-area:4/6;font-size:30px;line-height:40px'>z</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; grid: 20px repeat(4, auto) 30px / 30px repeat(4, auto) 20px;)html"
      u8R"html( place-content: start; place-items: baseline start; border: 1px solid; font: 16p)html"
      u8R"html(x/16px 'Liberation Sans' } .s { display: grid; grid: subgrid / subgrid; grid-col)html"
      u8R"html(umn: 2 / span 4; grid-row: 3 / span 2; place-items: inherit; direction: rtl } .x)html"
      u8R"html( { min-width: 20px; min-height: 10px } .g { place-items: last baseline last base)html"
      u8R"html(line })html",
      {u8R"html(<div class=g rect="0 0 800 142"><div rect="20.328125 38 10.671875 16" style='gri)html"
       u8R"html(d-area:3/1'>A</div><div class=s rect="31 21 33.359375 90"><div rect="31 61 33.35)html"
       u8R"html(9375 50" class=x style='grid-row:2;font-size:50px;line-height:50px'>A</div><div )html"
       u8R"html(rect="31 38 20 16" class=x>b</div></div><div rect="69.359375 21 15 40" style='gr)html"
       u8R"html(id-area:3/6;font-size:30px;line-height:40px'>z</div></div>)html",
       u8R"html(<div class=g rect="0 0 800 120"><div rect="20.328125 66 10.671875 16" style='gri)html"
       u8R"html(d-area:4/1'>A</div><div class=s rect="31 21 33.359375 68"><div rect="31 37 33.35)html"
       u8R"html(9375 50" class=x style='grid-row:2;font-size:50px;line-height:50px'>A</div><div )html"
       u8R"html(rect="31 21 20 16" class=x>b</div></div><div rect="69.359375 49 15 40" style='gr)html"
       u8R"html(id-area:4/6;font-size:30px;line-height:40px'>z</div></div>)html"});
  }

  TEST_CASE("BlockLayout: min sizes along the columns of vertical grids",
            "[Layout][BlockLayout][css-grid-2:min-size-auto]")
  {
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; grid: repeat(4, auto) / repeat(5, auto); place-content: star)html"
      u8R"html(t; font: 12px/12px 'Liberation Sans'; writing-mode: vertical-rl } .s { display: )html"
      u8R"html(grid; writing-mode: horizontal-tb; grid-column: 2 / span 5; grid-row: 2 / span 5)html"
      u8R"html(;  })html",
      {u8R"html(<div class=g rect="0 0 128.67188 42"><div class=s rect="0 0 128.67188 42"><div r)html"
       u8R"html(ect="0 0 128.67188 12" style='grid-column:span 12'>A BC</div><div rect="0 12 100)html"
       u8R"html( 30" style='width:100px;height:30px'></div><div rect="100 12 28.671875 30">C DE<)html"
       u8R"html(/div></div></div>)html",
       u8R"html(<div class=g rect="0 0 138.67188 98"><div rect="128.67188 0 10 0" style='grid-co)html"
       u8R"html(lumn:1;height:0px;min-width:10px'></div><div rect="128.67188 0 10 16" style='gri)html"
       u8R"html(d-column:2;height:16px;min-width:10px'></div><div rect="128.67188 16 10 30" styl)html"
       u8R"html(e='grid-column:3;height:30px;min-width:10px'></div><div rect="128.67188 46 10 52)html"
       u8R"html(" style='grid-column:4;height:52px;min-width:10px'></div><div class=s rect="0 0 )html"
       u8R"html(128.67188 98"><div rect="0 0 128.67188 40" style='grid-column:span 12'>A BC</div)html"
       u8R"html(><div rect="0 40 100 30" style='width:100px;height:30px'></div><div rect="100 40)html"
       u8R"html( 28.671875 58">C DE</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; grid: repeat(4, auto) / repeat(5, auto); place-content: star)html"
      u8R"html(t; font: 12px/12px 'Liberation Sans'; writing-mode: vertical-rl } .s { display: )html"
      u8R"html(grid; writing-mode: horizontal-tb; grid-column: 2 / span 5; grid-row: 2 / span 5)html"
      u8R"html(; padding: 1px 3px 5px 7px; margin: 3px 11px 7px 5px; border: 0 solid; border-bo)html"
      u8R"html(ttom-width: 40px })html",
      {u8R"html(<div class=g rect="0 0 154.67188 98"><div class=s rect="5 3 138.67188 88"><div r)html"
       u8R"html(ect="12 4 128.67188 12" style='grid-column:span 12'>A BC</div><div rect="12 16 1)html"
       u8R"html(00 30" style='width:100px;height:30px'></div><div rect="112 16 28.671875 30">C D)html"
       u8R"html(E</div></div></div>)html",
       u8R"html(<div class=g rect="0 0 164.67188 98"><div rect="154.67188 0 10 0" style='grid-co)html"
       u8R"html(lumn:1;height:0px;min-width:10px'></div><div rect="154.67188 0 10 16" style='gri)html"
       u8R"html(d-column:2;height:16px;min-width:10px'></div><div rect="154.67188 16 10 30" styl)html"
       u8R"html(e='grid-column:3;height:30px;min-width:10px'></div><div rect="154.67188 46 10 52)html"
       u8R"html(" style='grid-column:4;height:52px;min-width:10px'></div><div class=s rect="5 3 )html"
       u8R"html(138.67188 88"><div rect="12 4 128.67188 12" style='grid-column:span 12'>A BC</di)html"
       u8R"html(v><div rect="12 16 100 30" style='width:100px;height:30px'></div><div rect="112 )html"
       u8R"html(16 28.671875 30">C DE</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; grid: repeat(4, auto) / repeat(5, auto); place-content: star)html"
      u8R"html(t; font: 12px/12px 'Liberation Sans'; writing-mode: vertical-rl } .s { display: )html"
      u8R"html(block; writing-mode: horizontal-tb; grid-column: 2 / span 5; grid-row: 2 / span )html"
      u8R"html(5;  })html",
      {u8R"html(<div class=g rect="0 0 100 54"><div class=s rect="0 0 100 54"><div rect="0 0 100)html"
       u8R"html( 12" style='grid-column:span 12'>A BC</div><div rect="0 12 100 30" style='width:)html"
       u8R"html(100px;height:30px'></div><div rect="0 42 100 12">C DE</div></div></div>)html",
       u8R"html(<div class=g rect="0 0 110 98"><div rect="100 0 10 0" style='grid-column:1;heigh)html"
       u8R"html(t:0px;min-width:10px'></div><div rect="100 0 10 16" style='grid-column:2;height:)html"
       u8R"html(16px;min-width:10px'></div><div rect="100 16 10 30" style='grid-column:3;height:)html"
       u8R"html(30px;min-width:10px'></div><div rect="100 46 10 52" style='grid-column:4;height:)html"
       u8R"html(52px;min-width:10px'></div><div class=s rect="0 0 100 98"><div rect="0 0 100 12")html"
       u8R"html( style='grid-column:span 12'>A BC</div><div rect="0 12 100 30" style='width:100p)html"
       u8R"html(x;height:30px'></div><div rect="0 42 100 12">C DE</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; grid: repeat(4, auto) / repeat(5, auto); place-content: star)html"
      u8R"html(t; font: 12px/12px 'Liberation Sans'; writing-mode: vertical-rl } .s { display: )html"
      u8R"html(block; writing-mode: horizontal-tb; grid-column: 2 / span 5; grid-row: 2 / span )html"
      u8R"html(5; padding: 1px 3px 5px 7px; margin: 3px 11px 7px 5px; border: 0 solid; border-b)html"
      u8R"html(ottom-width: 40px })html",
      {u8R"html(<div class=g rect="0 0 126 110"><div class=s rect="5 3 110 100"><div rect="12 4 )html"
       u8R"html(100 12" style='grid-column:span 12'>A BC</div><div rect="12 16 100 30" style='wi)html"
       u8R"html(dth:100px;height:30px'></div><div rect="12 46 100 12">C DE</div></div></div>)html",
       u8R"html(<div class=g rect="0 0 136 110"><div rect="126 0 10 0" style='grid-column:1;heig)html"
       u8R"html(ht:0px;min-width:10px'></div><div rect="126 0 10 16" style='grid-column:2;height)html"
       u8R"html(:16px;min-width:10px'></div><div rect="126 16 10 30" style='grid-column:3;height)html"
       u8R"html(:30px;min-width:10px'></div><div rect="126 46 10 52" style='grid-column:4;height)html"
       u8R"html(:52px;min-width:10px'></div><div class=s rect="5 3 110 100"><div rect="12 4 100 )html"
       u8R"html(12" style='grid-column:span 12'>A BC</div><div rect="12 16 100 30" style='width:)html"
       u8R"html(100px;height:30px'></div><div rect="12 46 100 12">C DE</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; grid: repeat(4, auto) / repeat(5, auto); place-content: star)html"
      u8R"html(t; font: 12px/12px 'Liberation Sans'; writing-mode: vertical-rl } .s { display: )html"
      u8R"html(flex; writing-mode: horizontal-tb; grid-column: 2 / span 5; grid-row: 2 / span 5)html"
      u8R"html(;  })html",
      {u8R"html(<div class=g rect="0 0 156.03125 30"><div class=s rect="0 0 156.03125 30"><div r)html"
       u8R"html(ect="0 0 27.359375 30" style='grid-column:span 12'>A BC</div><div rect="27.35937)html"
       u8R"html(5 0 100 30" style='width:100px;height:30px'></div><div rect="127.359375 0 28.671)html"
       u8R"html(875 30">C DE</div></div></div>)html",
       u8R"html(<div class=g rect="0 0 166.03125 98"><div rect="156.03125 0 10 0" style='grid-co)html"
       u8R"html(lumn:1;height:0px;min-width:10px'></div><div rect="156.03125 0 10 16" style='gri)html"
       u8R"html(d-column:2;height:16px;min-width:10px'></div><div rect="156.03125 16 10 30" styl)html"
       u8R"html(e='grid-column:3;height:30px;min-width:10px'></div><div rect="156.03125 46 10 52)html"
       u8R"html(" style='grid-column:4;height:52px;min-width:10px'></div><div class=s rect="0 0 )html"
       u8R"html(156.03125 98"><div rect="0 0 27.359375 98" style='grid-column:span 12'>A BC</div)html"
       u8R"html(><div rect="27.359375 0 100 30" style='width:100px;height:30px'></div><div rect=)html"
       u8R"html("127.359375 0 28.671875 98">C DE</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; grid: repeat(4, auto) / repeat(5, auto); place-content: star)html"
      u8R"html(t; font: 12px/12px 'Liberation Sans'; writing-mode: vertical-rl } .s { display: )html"
      u8R"html(flex; writing-mode: horizontal-tb; grid-column: 2 / span 5; grid-row: 2 / span 5)html"
      u8R"html(; padding: 1px 3px 5px 7px; margin: 3px 11px 7px 5px; border: 0 solid; border-bo)html"
      u8R"html(ttom-width: 40px })html",
      {u8R"html(<div class=g rect="0 0 182.03125 86"><div class=s rect="5 3 166.03125 76"><div r)html"
       u8R"html(ect="12 4 27.359375 30" style='grid-column:span 12'>A BC</div><div rect="39.3593)html"
       u8R"html(75 4 100 30" style='width:100px;height:30px'></div><div rect="139.35938 4 28.671)html"
       u8R"html(875 30">C DE</div></div></div>)html",
       u8R"html(<div class=g rect="0 0 192.03125 98"><div rect="182.03125 0 10 0" style='grid-co)html"
       u8R"html(lumn:1;height:0px;min-width:10px'></div><div rect="182.03125 0 10 16" style='gri)html"
       u8R"html(d-column:2;height:16px;min-width:10px'></div><div rect="182.03125 16 10 30" styl)html"
       u8R"html(e='grid-column:3;height:30px;min-width:10px'></div><div rect="182.03125 46 10 52)html"
       u8R"html(" style='grid-column:4;height:52px;min-width:10px'></div><div class=s rect="5 3 )html"
       u8R"html(166.03125 88"><div rect="12 4 27.359375 42" style='grid-column:span 12'>A BC</di)html"
       u8R"html(v><div rect="39.359375 4 100 30" style='width:100px;height:30px'></div><div rect)html"
       u8R"html(="139.35938 4 28.671875 42">C DE</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; grid: repeat(4, auto) / repeat(5, auto); place-content: star)html"
      u8R"html(t; font: 12px/12px 'Liberation Sans'; writing-mode: horizontal-tb } .s { display)html"
      u8R"html(: grid; writing-mode: vertical-lr; grid-column: 2 / span 5; grid-row: 2 / span 5)html"
      u8R"html(;  })html",
      {u8R"html(<div class=g rect="0 0 800 58.671875"><div class=s rect="0 0 112 58.671875"><div)html"
       u8R"html( rect="0 0 12 58.671875" style='grid-column:span 12'>A BC</div><div rect="12 0 1)html"
       u8R"html(00 30" style='width:100px;height:30px'></div><div rect="12 30 100 28.671875">C D)html"
       u8R"html(E</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; grid: repeat(4, auto) / repeat(5, auto); place-content: star)html"
      u8R"html(t; font: 12px/12px 'Liberation Sans'; writing-mode: horizontal-tb } .s { display)html"
      u8R"html(: grid; writing-mode: vertical-lr; grid-column: 2 / span 5; grid-row: 2 / span 5)html"
      u8R"html(; padding: 1px 3px 5px 7px; margin: 3px 11px 7px 5px; border: 0 solid; border-bo)html"
      u8R"html(ttom-width: 40px })html",
      {u8R"html(<div class=g rect="0 0 800 114.671875"><div class=s rect="5 3 122 104.671875"><d)html"
       u8R"html(iv rect="12 4 12 58.671875" style='grid-column:span 12'>A BC</div><div rect="24 )html"
       u8R"html(4 100 30" style='width:100px;height:30px'></div><div rect="24 34 100 28.671875">)html"
       u8R"html(C DE</div></div></div>)html",
       u8R"html(<div class=g rect="0 0 800 114.671875"><div rect="0 0 10 0" style='grid-row:1;he)html"
       u8R"html(ight:0px;min-width:10px'></div><div rect="0 0 10 16" style='grid-row:2;height:16)html"
       u8R"html(px;min-width:10px'></div><div rect="0 16 10 30" style='grid-row:3;height:30px;mi)html"
       u8R"html(n-width:10px'></div><div rect="0 46 10 52" style='grid-row:4;height:52px;min-wid)html"
       u8R"html(th:10px'></div><div class=s rect="15 3 122 104.671875"><div rect="22 4 12 58.671)html"
       u8R"html(875" style='grid-column:span 12'>A BC</div><div rect="34 4 100 30" style='width:)html"
       u8R"html(100px;height:30px'></div><div rect="34 34 100 28.671875">C DE</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; grid: repeat(4, auto) / repeat(5, auto); place-content: star)html"
      u8R"html(t; font: 12px/12px 'Liberation Sans'; writing-mode: horizontal-tb } .s { display)html"
      u8R"html(: block; writing-mode: vertical-lr; grid-column: 2 / span 5; grid-row: 2 / span )html"
      u8R"html(5;  })html",
      {u8R"html(<div class=g rect="0 0 800 30"><div class=s rect="0 0 124 30"><div rect="0 0 12 )html"
       u8R"html(30" style='grid-column:span 12'>A BC</div><div rect="12 0 100 30" style='width:1)html"
       u8R"html(00px;height:30px'></div><div rect="112 0 12 30">C DE</div></div></div>)html",
       u8R"html(<div class=g rect="0 0 800 98"><div rect="0 0 10 0" style='grid-row:1;height:0px)html"
       u8R"html(;min-width:10px'></div><div rect="0 0 10 16" style='grid-row:2;height:16px;min-w)html"
       u8R"html(idth:10px'></div><div rect="0 16 10 30" style='grid-row:3;height:30px;min-width:)html"
       u8R"html(10px'></div><div rect="0 46 10 52" style='grid-row:4;height:52px;min-width:10px')html"
       u8R"html(></div><div class=s rect="10 0 124 98"><div rect="10 0 12 98" style='grid-column)html"
       u8R"html(:span 12'>A BC</div><div rect="22 0 100 30" style='width:100px;height:30px'></di)html"
       u8R"html(v><div rect="122 0 12 98">C DE</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; grid: repeat(4, auto) / repeat(5, auto); place-content: star)html"
      u8R"html(t; font: 12px/12px 'Liberation Sans'; writing-mode: horizontal-tb } .s { display)html"
      u8R"html(: block; writing-mode: vertical-lr; grid-column: 2 / span 5; grid-row: 2 / span )html"
      u8R"html(5; padding: 1px 3px 5px 7px; margin: 3px 11px 7px 5px; border: 0 solid; border-b)html"
      u8R"html(ottom-width: 40px })html",
      {u8R"html(<div class=g rect="0 0 800 86"><div class=s rect="5 3 134 76"><div rect="12 4 12)html"
       u8R"html( 30" style='grid-column:span 12'>A BC</div><div rect="24 4 100 30" style='width:)html"
       u8R"html(100px;height:30px'></div><div rect="124 4 12 30">C DE</div></div></div>)html",
       u8R"html(<div class=g rect="0 0 800 98"><div rect="0 0 10 0" style='grid-row:1;height:0px)html"
       u8R"html(;min-width:10px'></div><div rect="0 0 10 16" style='grid-row:2;height:16px;min-w)html"
       u8R"html(idth:10px'></div><div rect="0 16 10 30" style='grid-row:3;height:30px;min-width:)html"
       u8R"html(10px'></div><div rect="0 46 10 52" style='grid-row:4;height:52px;min-width:10px')html"
       u8R"html(></div><div class=s rect="15 3 134 88"><div rect="22 4 12 42" style='grid-column)html"
       u8R"html(:span 12'>A BC</div><div rect="34 4 100 30" style='width:100px;height:30px'></di)html"
       u8R"html(v><div rect="134 4 12 42">C DE</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; grid: repeat(4, auto) / repeat(5, auto); place-content: star)html"
      u8R"html(t; font: 12px/12px 'Liberation Sans'; writing-mode: horizontal-tb } .s { display)html"
      u8R"html(: flex; writing-mode: vertical-lr; grid-column: 2 / span 5; grid-row: 2 / span 5)html"
      u8R"html(;  })html",
      {u8R"html(<div class=g rect="0 0 800 86.03125"><div class=s rect="0 0 100 86.03125"><div r)html"
       u8R"html(ect="0 0 100 27.359375" style='grid-column:span 12'>A BC</div><div rect="0 27.35)html"
       u8R"html(9375 100 30" style='width:100px;height:30px'></div><div rect="0 57.359375 100 28)html"
       u8R"html(.671875">C DE</div></div></div>)html",
       u8R"html(<div class=g rect="0 0 800 98"><div rect="0 0 10 0" style='grid-row:1;height:0px)html"
       u8R"html(;min-width:10px'></div><div rect="0 0 10 16" style='grid-row:2;height:16px;min-w)html"
       u8R"html(idth:10px'></div><div rect="0 16 10 30" style='grid-row:3;height:30px;min-width:)html"
       u8R"html(10px'></div><div rect="0 46 10 52" style='grid-row:4;height:52px;min-width:10px')html"
       u8R"html(></div><div class=s rect="10 0 100 98"><div rect="10 0 100 27.359375" style='gri)html"
       u8R"html(d-column:span 12'>A BC</div><div rect="10 27.359375 100 30" style='width:100px;h)html"
       u8R"html(eight:30px'></div><div rect="10 57.359375 100 28.671875">C DE</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; grid: repeat(4, auto) / repeat(5, auto); place-content: star)html"
      u8R"html(t; font: 12px/12px 'Liberation Sans'; writing-mode: horizontal-tb } .s { display)html"
      u8R"html(: flex; writing-mode: vertical-lr; grid-column: 2 / span 5; grid-row: 2 / span 5)html"
      u8R"html(; padding: 1px 3px 5px 7px; margin: 3px 11px 7px 5px; border: 0 solid; border-bo)html"
      u8R"html(ttom-width: 40px })html",
      {u8R"html(<div class=g rect="0 0 800 142.03125"><div class=s rect="5 3 110 132.03125"><div)html"
       u8R"html( rect="12 4 100 27.359375" style='grid-column:span 12'>A BC</div><div rect="12 3)html"
       u8R"html(1.359375 100 30" style='width:100px;height:30px'></div><div rect="12 61.359375 1)html"
       u8R"html(00 28.671875">C DE</div></div></div>)html",
       u8R"html(<div class=g rect="0 0 800 142.03125"><div rect="0 0 10 0" style='grid-row:1;hei)html"
       u8R"html(ght:0px;min-width:10px'></div><div rect="0 0 10 16" style='grid-row:2;height:16p)html"
       u8R"html(x;min-width:10px'></div><div rect="0 16 10 30" style='grid-row:3;height:30px;min)html"
       u8R"html(-width:10px'></div><div rect="0 46 10 52" style='grid-row:4;height:52px;min-widt)html"
       u8R"html(h:10px'></div><div class=s rect="15 3 110 132.03125"><div rect="22 4 100 27.3593)html"
       u8R"html(75" style='grid-column:span 12'>A BC</div><div rect="22 31.359375 100 30" style=)html"
       u8R"html('width:100px;height:30px'></div><div rect="22 61.359375 100 28.671875">C DE</div)html"
       u8R"html(></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; grid: repeat(4, auto) / repeat(5, auto); place-content: star)html"
      u8R"html(t; border: 1px solid; font: 12px/12px 'Liberation Sans'; writing-mode: vertical-)html"
      u8R"html(rl } .s { display: grid; writing-mode: horizontal-tb; grid: subgrid / auto; grid)html"
      u8R"html(-column: 2 / span 5; grid-row: 2 / span 5; min-width: 10px; min-height: 0; borde)html"
      u8R"html(r: 0 solid; border-bottom-width: 40px; padding: 1px 3px 5px 7px; margin: 3px 11p)html"
      u8R"html(x 7px 5px } .x { min-width: 10px; min-height: 0 })html",
      {u8R"html(<div class=g rect="0 0 158.67188 152"><div rect="147.67188 1 10 0" class=x style)html"
       u8R"html(='grid-column:1;height:0px'></div><div rect="147.67188 1 10 16" class=x style='g)html"
       u8R"html(rid-column:2;height:16px'></div><div rect="147.67188 17 10 30" class=x style='gr)html"
       u8R"html(id-column:3;height:30px'></div><div rect="147.67188 47 10 52" class=x style='gri)html"
       u8R"html(d-column:4;height:52px'></div><div class=s rect="6 4 130.67188 140"><div rect="1)html"
       u8R"html(3 5 120.671875 12" class=x style='grid-column:span 12'>A B</div><div rect="13 17)html"
       u8R"html( 100 30" class=x style='width:100px;height:30px'></div><div rect="113 17 20.6718)html"
       u8R"html(75 30" class=x>C D</div></div></div>)html",
       u8R"html(<div class=g rect="0 0 158.67188 100"><div rect="147.67188 1 10 0" class=x style)html"
       u8R"html(='grid-column:1'></div><div rect="147.67188 1 10 16" class=x style='grid-column:)html"
       u8R"html(2'></div><div rect="147.67188 17 10 30" class=x style='grid-column:3'></div><div)html"
       u8R"html( rect="147.67188 47 10 0" class=x style='grid-column:4'></div><div rect="147.671)html"
       u8R"html(88 47 10 0" class=x style='grid-column:5'></div><div rect="147.67188 47 10 52" c)html"
       u8R"html(lass=x style='grid-column:6'></div><div class=s rect="6 4 130.67188 88"><div rec)html"
       u8R"html(t="13 5 120.671875 12" class=x style='grid-column:span 12'>A B</div><div rect="1)html"
       u8R"html(3 17 100 30" class=x style='width:100px;height:30px'></div><div rect="113 17 20.)html"
       u8R"html(671875 30" class=x>C D</div></div></div>)html",
       u8R"html(<div class=g rect="0 0 158.67188 100"><div rect="147.67188 1 10 0" class=x style)html"
       u8R"html(='grid-column:1'></div><div rect="147.67188 1 10 16" class=x style='grid-column:)html"
       u8R"html(2'></div><div rect="147.67188 17 10 30" class=x style='grid-column:3'></div><div)html"
       u8R"html( rect="147.67188 47 10 0" class=x style='grid-column:4'></div><div class=s rect=)html"
       u8R"html("6 4 130.67188 88"><div rect="13 5 120.671875 12" class=x style='grid-column:spa)html"
       u8R"html(n 12'>A B</div><div rect="13 17 100 30" class=x style='width:100px;height:30px'>)html"
       u8R"html(</div><div rect="113 17 20.671875 30" class=x>C D</div></div></div>)html",
       u8R"html(<div class=g rect="0 0 148.67188 100"><div class=s rect="6 4 130.67188 88"><div )html"
       u8R"html(rect="13 5 120.671875 12" class=x style='grid-column:span 12'>A B</div><div rect)html"
       u8R"html(="13 17 100 30" class=x style='width:100px;height:30px'></div><div rect="113 17 )html"
       u8R"html(20.671875 30" class=x>C D</div></div></div>)html",
       u8R"html(<div class=g rect="0 0 46.6875 70"><div class=s rect="6 4 28.6875 58"><div rect=)html"
       u8R"html("13 5 18.6875 12" class=x>A B</div></div></div>)html",
       u8R"html(<div class=g rect="0 0 56.6875 70"><div rect="45.6875 1 10 0" class=x style='gri)html"
       u8R"html(d-column:1;height:0px'></div><div class=s rect="6 4 28.6875 58"><div rect="13 5 )html"
       u8R"html(18.6875 12" class=x>A B</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; grid: repeat(4, auto) / repeat(5, auto); place-content: star)html"
      u8R"html(t; border: 1px solid; font: 12px/12px 'Liberation Sans'; writing-mode: vertical-)html"
      u8R"html(rl } .s { display: grid; writing-mode: horizontal-tb; grid: subgrid / auto; grid)html"
      u8R"html(-column: 2 / span 5; grid-row: 2 / span 5; min-width: 10px; min-height: 0; borde)html"
      u8R"html(r: 0 solid; border-bottom-width: 40px; padding: 1px 3px 5px 7px; margin: 3px 11p)html"
      u8R"html(x 7px 5px } .x { min-width: 10px; min-height: 0 } .s { margin: 0 })html",
      {u8R"html(<div class=g rect="0 0 30.6875 60"><div class=s rect="1 1 28.6875 58"><div rect=)html"
       u8R"html("8 2 18.6875 12" class=x>A B</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; grid: repeat(4, auto) / repeat(5, auto); place-content: star)html"
      u8R"html(t; border: 1px solid; font: 12px/12px 'Liberation Sans'; writing-mode: vertical-)html"
      u8R"html(rl } .s { display: grid; writing-mode: horizontal-tb; grid: subgrid / auto; grid)html"
      u8R"html(-column: 2 / span 5; grid-row: 2 / span 5; min-width: 10px; min-height: 0; borde)html"
      u8R"html(r: 0 solid; border-bottom-width: 40px; padding: 1px 3px 5px 7px; margin: 3px 11p)html"
      u8R"html(x 7px 5px } .x { min-width: 10px; min-height: 0 } .s { margin: 0; padding: 0; bo)html"
      u8R"html(rder: 0 })html",
      {u8R"html(<div class=g rect="0 0 20.6875 14"><div class=s rect="1 1 18.6875 12"><div rect=)html"
       u8R"html("1 1 18.6875 12" class=x>A B</div></div></div>)html"});
  }

  TEST_CASE("BlockLayout: grids that columns break", "[Layout][BlockLayout][css-grid-2:pagination]")
  {
    CheckBlockLayoutRects(
      u8R"html(.m { columns: 4; width: 100px; height: 100px; column-gap: 0; column-fill: auto })html",
      {u8R"html(<div class=m rect="0 0 100 100"><div style='overflow-x:clip;display:grid;height:)html"
       u8R"html(200px'><div style='width:100px'><div style='width:25px;height:400px'></div></div)html"
       u8R"html(></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.m { columns: 2; width: 100px; height: 100px; column-gap: 0; column-fill: auto })html",
      {u8R"html(<div class=m rect="0 0 100 100"><div style='display:grid;position:relative;grid-)html"
       u8R"html(template:auto 30px / auto'><div><div rect="0 0 50 70" style='height:70px;break-i)html"
       u8R"html(nside:avoid'></div><div rect="50 0 50 70" style='height:70px;break-inside:avoid')html"
       u8R"html(></div></div><div rect="50 70 50 30" style='position:absolute;top:0;left:0;width)html"
       u8R"html(:50px;height:30px;grid-row-start:2;grid-row-end:2'></div></div></div>)html",
       u8R"html(<div class=m rect="0 0 100 100"><div style='display:grid;orphans:2;widows:2;line)html"
       u8R"html(-height:0'><div rect="0 0 50 70" style='height:70px'></div><div style='break-bef)html"
       u8R"html(ore:avoid'><span rect="0 70 50 30" style='display:inline-block;height:30px;width)html"
       u8R"html(:50px'></span> <span rect="50 0 50 70" style='display:inline-block;height:70px;w)html"
       u8R"html(idth:50px'></span></div></div></div>)html",
       u8R"html(<div class=m rect="0 0 100 100"><div style='display:grid;orphans:2;widows:2;line)html"
       u8R"html(-height:0;grid-template-columns:0% 100%'><div rect="0 0 50 70" style='height:70p)html"
       u8R"html(x;grid-column:1 / span 2'></div><div style='break-before:avoid'></div><div><span)html"
       u8R"html( rect="0 70 50 30" style='display:inline-block;height:30px;width:50px'></span> <)html"
       u8R"html(span rect="50 0 50 70" style='display:inline-block;height:70px;width:50px'></spa)html"
       u8R"html(n></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.m { columns: 4; width: 100px; height: 100px; column-gap: 0; column-fill: auto })html",
      {u8R"html(<div class=m rect="0 0 100 100"><div style='overflow-x:clip;height:200px'><div s)html"
       u8R"html(tyle='width:100px;height:400px'></div></div><div rect="50 0 25 20" style='height)html"
       u8R"html(:20px'></div></div>)html",
       u8R"html(<div class=m rect="0 0 100 100"><div style='overflow-x:clip;height:150px'><div s)html"
       u8R"html(tyle='width:100px;height:400px'></div></div><div rect="25 50 25 20" style='heigh)html"
       u8R"html(t:20px'></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.m { columns: 2; width: 100px; height: 100px; column-gap: 0; column-fill: auto })html",
      {u8R"html(<div class=m rect="0 0 100 100"><div style='display:grid'><div rect="0 0 50 70" )html"
       u8R"html(style='height:70px'></div><div style='break-before:avoid'><div style='height:40p)html"
       u8R"html(x'></div><div rect="50 10 50 40" style='height:40px'></div></div></div></div>)html",
       u8R"html(<div class=m rect="0 0 100 100"><div style='display:grid'><div rect="0 0 50 70" )html"
       u8R"html(style='height:70px'></div><div style='break-before:avoid'><div rect="0 70 50 30")html"
       u8R"html( style='height:30px'></div><div rect="50 0 50 40" style='height:40px'></div></di)html"
       u8R"html(v></div></div>)html",
       u8R"html(<div class=m rect="0 0 100 100"><div style='display:grid;orphans:2;widows:2;font)html"
       u8R"html(:10px/30px Ahem'><div rect="0 0 50 70" style='height:70px'></div><div style='bre)html"
       u8R"html(ak-before:avoid'>x<br>x</div></div></div>)html",
       u8R"html(<div class=m rect="0 0 100 100"><div style='orphans:2;widows:2;font:10px/30px Ah)html"
       u8R"html(em'><div rect="0 0 50 70" style='height:70px'></div><div style='break-before:avo)html"
       u8R"html(id'>x<br>x</div></div></div>)html",
       u8R"html(<div class=m rect="0 0 100 100"><div style='display:flex;flex-direction:column;o)html"
       u8R"html(rphans:2;widows:2;font:10px/30px Ahem'><div rect="0 0 50 70" style='height:70px')html"
       u8R"html(></div><div style='break-before:avoid'>x<br>x</div></div></div>)html"});
  }

  TEST_CASE("BlockLayout: positioned grid items with one inset",
            "[Layout][BlockLayout][css-grid-2:abspos-items]")
  {
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .g { position: relative; display: grid; wi)html"
      u8R"html(dth: 250px; grid: 150px 100px / 100px 150px } .a { position: absolute; grid-area)html"
      u8R"html(: 1 / 1 / 2 / 2; align-self: end; justify-self: right; writing-mode: vertical-lr)html"
      u8R"html(; left: 5px })html",
      {u8R"html(<div class=g rect="0 0 250 250"><div class=a rect="5 90 10 60">a aa a</div></div)html"
       u8R"html(>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .g { position: relative; display: grid; wi)html"
      u8R"html(dth: 250px; grid: 150px 100px / 100px 150px } .a { position: absolute; grid-area)html"
      u8R"html(: 1 / 1 / 2 / 2; align-self: end; justify-self: right; writing-mode: vertical-lr)html"
      u8R"html(; right: 5px })html",
      {u8R"html(<div class=g rect="0 0 250 250"><div class=a rect="85 90 10 60">a aa a</div></di)html"
       u8R"html(v>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .g { position: relative; display: grid; wi)html"
      u8R"html(dth: 250px; grid: 150px 100px / 100px 150px } .a { position: absolute; grid-area)html"
      u8R"html(: 1 / 1 / 2 / 2; align-self: end; justify-self: right; writing-mode: vertical-lr)html"
      u8R"html(; top: 5px })html",
      {u8R"html(<div class=g rect="0 0 250 250"><div class=a rect="90 5 10 60">a aa a</div></div)html"
       u8R"html(>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .g { position: relative; display: grid; wi)html"
      u8R"html(dth: 250px; grid: 150px 100px / 100px 150px } .a { position: absolute; grid-area)html"
      u8R"html(: 1 / 1 / 2 / 2; align-self: end; justify-self: right; writing-mode: vertical-lr)html"
      u8R"html(; bottom: 5px })html",
      {u8R"html(<div class=g rect="0 0 250 250"><div class=a rect="90 85 10 60">a aa a</div></di)html"
       u8R"html(v>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .g { position: relative; display: grid; wi)html"
      u8R"html(dth: 250px; grid: 150px 100px / 100px 150px } .a { position: absolute; grid-area)html"
      u8R"html(: 1 / 1 / 2 / 2; align-self: end; justify-self: right; writing-mode: vertical-rl)html"
      u8R"html(; left: 5px })html",
      {u8R"html(<div class=g rect="0 0 250 250"><div class=a rect="5 90 10 60">a aa a</div></div)html"
       u8R"html(>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .g { position: relative; display: grid; wi)html"
      u8R"html(dth: 250px; grid: 150px 100px / 100px 150px } .a { position: absolute; grid-area)html"
      u8R"html(: 1 / 1 / 2 / 2; align-self: end; justify-self: right; writing-mode: vertical-rl)html"
      u8R"html(; right: 5px })html",
      {u8R"html(<div class=g rect="0 0 250 250"><div class=a rect="85 90 10 60">a aa a</div></di)html"
       u8R"html(v>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .g { position: relative; display: grid; wi)html"
      u8R"html(dth: 250px; grid: 150px 100px / 100px 150px } .a { position: absolute; grid-area)html"
      u8R"html(: 1 / 1 / 2 / 2; align-self: end; justify-self: right; writing-mode: vertical-rl)html"
      u8R"html(; top: 5px })html",
      {u8R"html(<div class=g rect="0 0 250 250"><div class=a rect="90 5 10 60">a aa a</div></div)html"
       u8R"html(>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .g { position: relative; display: grid; wi)html"
      u8R"html(dth: 250px; grid: 150px 100px / 100px 150px } .a { position: absolute; grid-area)html"
      u8R"html(: 1 / 1 / 2 / 2; align-self: end; justify-self: right; writing-mode: vertical-rl)html"
      u8R"html(; bottom: 5px })html",
      {u8R"html(<div class=g rect="0 0 250 250"><div class=a rect="90 85 10 60">a aa a</div></di)html"
       u8R"html(v>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .g { position: relative; display: grid; wi)html"
      u8R"html(dth: 250px; grid: 150px 100px / 100px 150px } .a { position: absolute; grid-area)html"
      u8R"html(: 1 / 1 / 2 / 2; align-self: end; justify-self: right; writing-mode: horizontal-)html"
      u8R"html(tb; left: 5px })html",
      {u8R"html(<div class=g rect="0 0 250 250"><div class=a rect="5 140 60 10">a aa a</div></di)html"
       u8R"html(v>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .g { position: relative; display: grid; wi)html"
      u8R"html(dth: 250px; grid: 150px 100px / 100px 150px } .a { position: absolute; grid-area)html"
      u8R"html(: 1 / 1 / 2 / 2; align-self: end; justify-self: right; writing-mode: horizontal-)html"
      u8R"html(tb; right: 5px })html",
      {u8R"html(<div class=g rect="0 0 250 250"><div class=a rect="35 140 60 10">a aa a</div></d)html"
       u8R"html(iv>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .g { position: relative; display: grid; wi)html"
      u8R"html(dth: 250px; grid: 150px 100px / 100px 150px } .a { position: absolute; grid-area)html"
      u8R"html(: 1 / 1 / 2 / 2; align-self: end; justify-self: right; writing-mode: horizontal-)html"
      u8R"html(tb; top: 5px })html",
      {u8R"html(<div class=g rect="0 0 250 250"><div class=a rect="40 5 60 10">a aa a</div></div)html"
       u8R"html(>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .g { position: relative; display: grid; wi)html"
      u8R"html(dth: 250px; grid: 150px 100px / 100px 150px } .a { position: absolute; grid-area)html"
      u8R"html(: 1 / 1 / 2 / 2; align-self: end; justify-self: right; writing-mode: horizontal-)html"
      u8R"html(tb; bottom: 5px })html",
      {u8R"html(<div class=g rect="0 0 250 250"><div class=a rect="40 135 60 10">a aa a</div></d)html"
       u8R"html(iv>)html"});
  }

  TEST_CASE("BlockLayout: percentage limits on grids sized by their content",
            "[Layout][BlockLayout][css-grid-2:auto-repeat]")
  {
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .w { width: 600px } .g { display: grid; gr)html"
      u8R"html(id: 50px / repeat(auto-fill, 100px); width: min-content; max-width: 50% } .i { g)html"
      u8R"html(rid-column: -2 })html",
      {u8R"html(<div class=w rect="0 0 600 50"><div class=g rect="0 0 300 50"><div class=i rect=)html"
       u8R"html("200 0 100 50"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .w { width: 600px } .g { display: grid; gr)html"
      u8R"html(id: 50px / repeat(auto-fill, 100px); width: min-content; min-width: 50% } .i { g)html"
      u8R"html(rid-column: -2 })html",
      {u8R"html(<div class=w rect="0 0 600 50"><div class=g rect="0 0 300 50"><div class=i rect=)html"
       u8R"html("200 0 100 50"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .w { width: 600px } .g { display: grid; gr)html"
      u8R"html(id: 50px / repeat(auto-fill, 100px); width: min-content; max-width: 300px; box-s)html"
      u8R"html(izing: border-box; padding: 10% } .i { grid-column: -2 })html",
      {u8R"html(<div class=w rect="0 0 600 170"><div class=g rect="0 0 220 170"><div class=i rec)html"
       u8R"html(t="60 60 100 50"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .w { width: 600px } .g { display: grid; gr)html"
      u8R"html(id: 50px / repeat(auto-fill, 100px); width: max-content; max-width: 50% } .i { g)html"
      u8R"html(rid-column: -2 })html",
      {u8R"html(<div class=w rect="0 0 600 50"><div class=g rect="0 0 300 50"><div class=i rect=)html"
       u8R"html("200 0 100 50"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .w { width: 600px } .g { display: grid; gr)html"
      u8R"html(id: 50px / repeat(auto-fill, 100px); width: max-content; min-width: 50% } .i { g)html"
      u8R"html(rid-column: -2 })html",
      {u8R"html(<div class=w rect="0 0 600 50"><div class=g rect="0 0 300 50"><div class=i rect=)html"
       u8R"html("200 0 100 50"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .w { width: 600px } .g { display: grid; gr)html"
      u8R"html(id: 50px / repeat(auto-fill, 100px); width: max-content; max-width: 300px; box-s)html"
      u8R"html(izing: border-box; padding: 10% } .i { grid-column: -2 })html",
      {u8R"html(<div class=w rect="0 0 600 170"><div class=g rect="0 0 220 170"><div class=i rec)html"
       u8R"html(t="60 60 100 50"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .w { width: 600px } .g { display: grid; gr)html"
      u8R"html(id: 50px / repeat(auto-fill, 100px); width: fit-content; max-width: 50% } .i { g)html"
      u8R"html(rid-column: -2 })html",
      {u8R"html(<div class=w rect="0 0 600 50"><div class=g rect="0 0 300 50"><div class=i rect=)html"
       u8R"html("200 0 100 50"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .w { width: 600px } .g { display: grid; gr)html"
      u8R"html(id: 50px / repeat(auto-fill, 100px); width: fit-content; min-width: 50% } .i { g)html"
      u8R"html(rid-column: -2 })html",
      {u8R"html(<div class=w rect="0 0 600 50"><div class=g rect="0 0 300 50"><div class=i rect=)html"
       u8R"html("200 0 100 50"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .w { width: 600px } .g { display: grid; gr)html"
      u8R"html(id: 50px / repeat(auto-fill, 100px); width: fit-content; max-width: 300px; box-s)html"
      u8R"html(izing: border-box; padding: 10% } .i { grid-column: -2 })html",
      {u8R"html(<div class=w rect="0 0 600 170"><div class=g rect="0 0 220 170"><div class=i rec)html"
       u8R"html(t="60 60 100 50"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .w { width: 600px } .g { display: grid; gr)html"
      u8R"html(id: 50px / repeat(auto-fill, 100px); width: auto; max-width: 50% } .i { grid-col)html"
      u8R"html(umn: -2 })html",
      {u8R"html(<div class=w rect="0 0 600 50"><div class=g rect="0 0 300 50"><div class=i rect=)html"
       u8R"html("200 0 100 50"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .w { width: 600px } .g { display: grid; gr)html"
      u8R"html(id: 50px / repeat(auto-fill, 100px); width: auto; min-width: 50% } .i { grid-col)html"
      u8R"html(umn: -2 })html",
      {u8R"html(<div class=w rect="0 0 600 50"><div class=g rect="0 0 600 50"><div class=i rect=)html"
       u8R"html("500 0 100 50"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .w { width: 600px } .g { display: grid; gr)html"
      u8R"html(id: 50px / repeat(auto-fill, 100px); width: auto; max-width: 300px; box-sizing: )html"
      u8R"html(border-box; padding: 10% } .i { grid-column: -2 })html",
      {u8R"html(<div class=w rect="0 0 600 170"><div class=g rect="0 0 300 170"><div class=i rec)html"
       u8R"html(t="60 60 100 50"></div></div></div>)html"});
  }

  TEST_CASE("BlockLayout: more grids inside grids", "[Layout][BlockLayout][css-grid-2:subgrids]")
  {
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .g { display: inline-grid; grid-template: )html"
      u8R"html(auto auto / auto auto; gap: 4px; writing-mode: vertical-rl; justify-items: basel)html"
      u8R"html(ine } .s { display: grid; grid-area: 1 / 1 / 3 / 3; direction: rtl; grid-templat)html"
      u8R"html(e: subgrid / subgrid; gap: 0; justify-items: baseline; padding: 3px } .b { font-)html"
      u8R"html(size: 20px } .x { grid-area: 1 / 1 } .y { grid-area: 1 / 2 } .z { grid-area: 2 /)html"
      u8R"html( 1 } .u { grid-area: 1 / 1; writing-mode: vertical-lr })html",
      {u8R"html(<div class=g rect="0 0 46 48"><div class=s rect="0 0 46 48"><div class=x rect="2)html"
       u8R"html(3 30 20 10">a</div><div class='b y' rect="23 3 20 20">b</div><div class=z rect=")html"
       u8R"html(3 25 20 20">cc<br>c</div></div><div class='b u' rect="25 3 21 20">d</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .g { display: inline-grid; grid-template-r)html"
      u8R"html(ows: 60px 50px; grid-template-columns: auto auto; gap: 4px; writing-mode: horizo)html"
      u8R"html(ntal-tb;  } .s { display: grid; grid-area: 1 / 1 / 3 / 3; writing-mode: vertical)html"
      u8R"html(-lr; grid-template: subgrid / subgrid; padding: 3px; gap: 6px } .x { margin: 10%)html"
      u8R"html( })html",
      {u8R"html(<div class=g rect="0 0 48 128"><div class=s rect="0 0 48 114"><div class=x rect=)html"
       u8R"html("8.59375 8.59375 14.8125 44.8125">aa b</div><div rect="3 65 26 46">c</div><div r)html"
       u8R"html(ect="35 3 10 56">dd</div></div><div rect="0 118 30 10">eee</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .g { display: inline-grid; grid-template-r)html"
      u8R"html(ows: auto auto; grid-template-columns: auto auto; gap: 4px; writing-mode: horizo)html"
      u8R"html(ntal-tb;  } .s { display: grid; grid-area: 1 / 1 / 3 / 3; writing-mode: vertical)html"
      u8R"html(-lr; grid-template: subgrid / subgrid; padding: 3px; gap: 6px } .x { writing-mod)html"
      u8R"html(e: horizontal-tb; width: 50% })html",
      {u8R"html(<div class=g rect="0 0 62 56"><div class=s rect="0 0 62 42"><div class=x rect="3)html"
       u8R"html( 3 20 20">aa b</div><div rect="3 29 40 10">c</div><div rect="49 3 10 20">dd</div)html"
       u8R"html(></div><div rect="0 46 44 10">eee</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .g { display: inline-grid; grid-template-r)html"
      u8R"html(ows: auto auto; grid-template-columns: auto auto; gap: 4px; writing-mode: horizo)html"
      u8R"html(ntal-tb;  } .s { display: grid; grid-area: 1 / 1 / 3 / 3; grid-template-columns:)html"
      u8R"html( subgrid; padding: 3px; gap: 6px } .x { aspect-ratio: 2; height: 100% })html",
      {u8R"html(<div class=g rect="0 0 62 56"><div class=s rect="0 0 62 42"><div class=x rect="3)html"
       u8R"html( 3 40 20">aa b</div><div rect="49 3 10 20">c</div><div rect="3 29 40 10">dd</div)html"
       u8R"html(></div><div rect="0 46 44 10">eee</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .g { display: inline-grid; grid-template-r)html"
      u8R"html(ows: 60px 50px; grid-template-columns: auto auto; gap: 4px; writing-mode: horizo)html"
      u8R"html(ntal-tb;  } .s { display: grid; grid-area: 1 / 1 / 3 / 3; grid-template: subgrid)html"
      u8R"html( / subgrid; padding: 3px; gap: 6px } .x { aspect-ratio: 2; height: 100% })html",
      {u8R"html(<div class=g rect="0 0 134 128"><div class=s rect="0 0 134 114"><div class=x rec)html"
       u8R"html(t="3 3 112 56">aa b</div><div rect="121 3 10 56">c</div><div rect="3 65 112 46">)html"
       u8R"html(dd</div></div><div rect="0 118 116 10">eee</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .g { display: inline-grid; grid-template-r)html"
      u8R"html(ows: auto auto; grid-template-columns: auto auto; gap: 4px; writing-mode: vertic)html"
      u8R"html(al-rl;  } .s { display: grid; grid-area: 1 / 1 / 3 / 3; writing-mode: vertical-l)html"
      u8R"html(r; grid-template: subgrid / subgrid; padding: 3px; gap: 6px } .x { margin-right:)html"
      u8R"html( 20% })html",
      {u8R"html(<div class=g rect="0 0 54 62"><div class=s rect="14 0 40 62"><div class=x rect=")html"
       u8R"html(17 3 10 40">aa b</div><div rect="17 49 18 10">c</div><div rect="41 3 10 40">dd</)html"
       u8R"html(div></div><div rect="0 0 10 44">eee</div></div>)html"});
  }

  TEST_CASE("BlockLayout: positioned boxes in several rows of grids that columns break",
            "[Layout][BlockLayout][css-grid-2:pagination]")
  {
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { columns: 4; column-gap: 0; column-fil)html"
      u8R"html(l: auto; width: 400px; height: 60px } .g { display: grid; position: relative; gr)html"
      u8R"html(id-template-rows: auto auto } .m { height: 30px } .n { height: 50px; break-insid)html"
      u8R"html(e: avoid } .p { position: absolute; grid-row: 1; bottom: 0; width: 9px; min-heig)html"
      u8R"html(ht: 5px })html",
      {u8R"html(<div class=c rect="0 0 400 60"><div class=g><div class=m rect="0 0 100 30"></div)html"
       u8R"html(><div class=n rect="100 0 100 50"></div><div class=p rect="100 45 9 5"></div></d)html"
       u8R"html(iv><div rect="100 50 100 4" style='height: 4px'></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { columns: 4; column-gap: 0; column-fil)html"
      u8R"html(l: auto; width: 400px; height: 60px } .g { display: grid; position: relative; gr)html"
      u8R"html(id-template-rows: auto auto } .m { height: 30px } .n { height: 50px; break-insid)html"
      u8R"html(e: avoid } .p { position: absolute; grid-row: 2; bottom: 0; width: 9px; min-heig)html"
      u8R"html(ht: 5px })html",
      {u8R"html(<div class=c rect="0 0 400 60"><div class=g><div class=m rect="0 0 100 30"></div)html"
       u8R"html(><div class=n rect="100 0 100 50"></div><div class=p rect="100 45 9 5"></div></d)html"
       u8R"html(iv><div rect="100 50 100 4" style='height: 4px'></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { columns: 4; column-gap: 0; column-fil)html"
      u8R"html(l: auto; width: 400px; height: 60px } .g { display: grid; position: relative; gr)html"
      u8R"html(id-template-rows: auto auto } .m { height: 30px } .n { height: 50px; break-insid)html"
      u8R"html(e: avoid } .p { position: absolute; grid-row: 1 / 3; bottom: 0; width: 9px; min-)html"
      u8R"html(height: 5px })html",
      {u8R"html(<div class=c rect="0 0 400 60"><div class=g><div class=m rect="0 0 100 30"></div)html"
       u8R"html(><div class=n rect="100 0 100 50"></div><div class=p rect="100 15 9 5"></div></d)html"
       u8R"html(iv><div rect="100 50 100 4" style='height: 4px'></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { columns: 4; column-gap: 0; column-fil)html"
      u8R"html(l: auto; width: 400px; height: 60px } .g { display: grid; position: relative; gr)html"
      u8R"html(id-template-rows: auto auto } .m { height: 30px } .n { height: 50px; break-insid)html"
      u8R"html(e: avoid } .p { position: absolute; grid-row: 1; inset: 0; width: 9px; min-heigh)html"
      u8R"html(t: 5px })html",
      {u8R"html(<div class=c rect="0 0 400 60"><div class=g><div class=m rect="0 0 100 30"></div)html"
       u8R"html(><div class=n rect="100 0 100 50"></div><div class=p></div></div><div rect="100 )html"
       u8R"html(50 100 4" style='height: 4px'></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { columns: 4; column-gap: 0; column-fil)html"
      u8R"html(l: auto; width: 400px; height: 60px } .g { display: grid; position: relative; gr)html"
      u8R"html(id-template-rows: auto auto } .m { height: 30px } .n { height: 50px; break-insid)html"
      u8R"html(e: avoid } .p { position: absolute; grid-row: 1 / 3; inset: 0; width: 9px; min-h)html"
      u8R"html(eight: 5px })html",
      {u8R"html(<div class=c rect="0 0 400 60"><div class=g><div class=m rect="0 0 100 30"></div)html"
       u8R"html(><div class=n rect="100 0 100 50"></div><div class=p></div></div><div rect="100 )html"
       u8R"html(50 100 4" style='height: 4px'></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { columns: 4; column-gap: 0; column-fil)html"
      u8R"html(l: auto; width: 400px; height: 60px } .g { display: grid; position: relative; gr)html"
      u8R"html(id-template-rows: auto auto } .m { height: 30px } .n { height: 50px; break-insid)html"
      u8R"html(e: avoid } .p { position: absolute; grid-row: 1; align-self: end; width: 9px; mi)html"
      u8R"html(n-height: 5px })html",
      {u8R"html(<div class=c rect="0 0 400 60"><div class=g><div class=m rect="0 0 100 30"></div)html"
       u8R"html(><div class=n rect="100 0 100 50"></div><div class=p rect="100 45 9 5"></div></d)html"
       u8R"html(iv><div rect="100 50 100 4" style='height: 4px'></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { columns: 4; column-gap: 0; column-fil)html"
      u8R"html(l: auto; width: 400px; height: 60px } .g { display: grid; position: relative; gr)html"
      u8R"html(id-template-rows: auto auto } .m { height: 30px } .n { height: 50px; break-insid)html"
      u8R"html(e: avoid } .p { position: absolute; grid-row: 2; align-self: end; width: 9px; mi)html"
      u8R"html(n-height: 5px })html",
      {u8R"html(<div class=c rect="0 0 400 60"><div class=g><div class=m rect="0 0 100 30"></div)html"
       u8R"html(><div class=n rect="100 0 100 50"></div><div class=p rect="100 45 9 5"></div></d)html"
       u8R"html(iv><div rect="100 50 100 4" style='height: 4px'></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { columns: 4; column-gap: 0; column-fil)html"
      u8R"html(l: auto; width: 400px; height: 60px } .g { display: grid; position: relative; gr)html"
      u8R"html(id-template-rows: auto auto } .m { height: 30px } .n { height: 50px; break-insid)html"
      u8R"html(e: avoid } .p { position: absolute; grid-row: 1 / 3; align-self: end; width: 9px)html"
      u8R"html(; min-height: 5px })html",
      {u8R"html(<div class=c rect="0 0 400 60"><div class=g><div class=m rect="0 0 100 30"></div)html"
       u8R"html(><div class=n rect="100 0 100 50"></div><div class=p rect="100 15 9 5"></div></d)html"
       u8R"html(iv><div rect="100 50 100 4" style='height: 4px'></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { columns: 4; column-gap: 0; column-fil)html"
      u8R"html(l: auto; width: 400px; height: 60px } .g { display: grid; position: relative; gr)html"
      u8R"html(id-template-rows: auto auto } .m { height: 75px } .n { height: 50px; break-insid)html"
      u8R"html(e: avoid } .p { position: absolute; grid-row: 1; bottom: 0; width: 9px; min-heig)html"
      u8R"html(ht: 5px })html",
      {u8R"html(<div class=c rect="0 0 400 60"><div class=g><div class=m></div><div class=n rect)html"
       u8R"html(="200 0 100 50"></div><div class=p rect="200 45 9 5"></div></div><div rect="200 )html"
       u8R"html(50 100 4" style='height: 4px'></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { columns: 4; column-gap: 0; column-fil)html"
      u8R"html(l: auto; width: 400px; height: 60px } .g { display: grid; position: relative; gr)html"
      u8R"html(id-template-rows: auto auto } .m { height: 75px } .n { height: 50px; break-insid)html"
      u8R"html(e: avoid } .p { position: absolute; grid-row: 2; bottom: 0; width: 9px; min-heig)html"
      u8R"html(ht: 5px })html",
      {u8R"html(<div class=c rect="0 0 400 60"><div class=g><div class=m></div><div class=n rect)html"
       u8R"html(="200 0 100 50"></div><div class=p rect="200 45 9 5"></div></div><div rect="200 )html"
       u8R"html(50 100 4" style='height: 4px'></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { columns: 4; column-gap: 0; column-fil)html"
      u8R"html(l: auto; width: 400px; height: 60px } .g { display: grid; position: relative; gr)html"
      u8R"html(id-template-rows: auto auto } .m { height: 75px } .n { height: 50px; break-insid)html"
      u8R"html(e: avoid } .p { position: absolute; grid-row: 1 / 3; bottom: 0; width: 9px; min-)html"
      u8R"html(height: 5px })html",
      {u8R"html(<div class=c rect="0 0 400 60"><div class=g><div class=m></div><div class=n rect)html"
       u8R"html(="200 0 100 50"></div><div class=p rect="200 0 9 5"></div></div><div rect="200 5)html"
       u8R"html(0 100 4" style='height: 4px'></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { columns: 4; column-gap: 0; column-fil)html"
      u8R"html(l: auto; width: 400px; height: 60px } .g { display: grid; position: relative; gr)html"
      u8R"html(id-template-rows: auto auto } .m { height: 75px } .n { height: 50px; break-insid)html"
      u8R"html(e: avoid } .p { position: absolute; grid-row: 1; inset: 0; width: 9px; min-heigh)html"
      u8R"html(t: 5px })html",
      {u8R"html(<div class=c rect="0 0 400 60"><div class=g><div class=m></div><div class=n rect)html"
       u8R"html(="200 0 100 50"></div><div class=p></div></div><div rect="200 50 100 4" style='h)html"
       u8R"html(eight: 4px'></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { columns: 4; column-gap: 0; column-fil)html"
      u8R"html(l: auto; width: 400px; height: 60px } .g { display: grid; position: relative; gr)html"
      u8R"html(id-template-rows: auto auto } .m { height: 75px } .n { height: 50px; break-insid)html"
      u8R"html(e: avoid } .p { position: absolute; grid-row: 1 / 3; inset: 0; width: 9px; min-h)html"
      u8R"html(eight: 5px })html",
      {u8R"html(<div class=c rect="0 0 400 60"><div class=g><div class=m></div><div class=n rect)html"
       u8R"html(="200 0 100 50"></div><div class=p></div></div><div rect="200 50 100 4" style='h)html"
       u8R"html(eight: 4px'></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { columns: 4; column-gap: 0; column-fil)html"
      u8R"html(l: auto; width: 400px; height: 60px } .g { display: grid; position: relative; gr)html"
      u8R"html(id-template-rows: auto auto } .m { height: 75px } .n { height: 50px; break-insid)html"
      u8R"html(e: avoid } .p { position: absolute; grid-row: 1; align-self: end; width: 9px; mi)html"
      u8R"html(n-height: 5px })html",
      {u8R"html(<div class=c rect="0 0 400 60"><div class=g><div class=m></div><div class=n rect)html"
       u8R"html(="200 0 100 50"></div><div class=p rect="200 45 9 5"></div></div><div rect="200 )html"
       u8R"html(50 100 4" style='height: 4px'></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { columns: 4; column-gap: 0; column-fil)html"
      u8R"html(l: auto; width: 400px; height: 60px } .g { display: grid; position: relative; gr)html"
      u8R"html(id-template-rows: auto auto } .m { height: 75px } .n { height: 50px; break-insid)html"
      u8R"html(e: avoid } .p { position: absolute; grid-row: 2; align-self: end; width: 9px; mi)html"
      u8R"html(n-height: 5px })html",
      {u8R"html(<div class=c rect="0 0 400 60"><div class=g><div class=m></div><div class=n rect)html"
       u8R"html(="200 0 100 50"></div><div class=p rect="200 45 9 5"></div></div><div rect="200 )html"
       u8R"html(50 100 4" style='height: 4px'></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { columns: 4; column-gap: 0; column-fil)html"
      u8R"html(l: auto; width: 400px; height: 60px } .g { display: grid; position: relative; gr)html"
      u8R"html(id-template-rows: auto auto } .m { height: 75px } .n { height: 50px; break-insid)html"
      u8R"html(e: avoid } .p { position: absolute; grid-row: 1 / 3; align-self: end; width: 9px)html"
      u8R"html(; min-height: 5px })html",
      {u8R"html(<div class=c rect="0 0 400 60"><div class=g><div class=m></div><div class=n rect)html"
       u8R"html(="200 0 100 50"></div><div class=p rect="200 0 9 5"></div></div><div rect="200 5)html"
       u8R"html(0 100 4" style='height: 4px'></div></div>)html"});
  }

  TEST_CASE("BlockLayout: margins, trimmed ends and grid lines on one side alone",
            "[Layout][BlockLayout][css-grid-2:abspos]")
  {
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .g { display: grid; position: relative; gr)html"
      u8R"html(id-template: 30px 40px / 50px 60px; padding: 5px; width: 130px } .q { position: )html"
      u8R"html(absolute; width: 6px; height: 7px; grid-row-start: 2; inset: 0 })html",
      {u8R"html(<div class=g rect="0 0 140 80"><div rect="5 5 50 30" style='padding: 3px'>a<div )html"
       u8R"html(class=q rect="0 35 6 7"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .g { display: grid; position: relative; gr)html"
      u8R"html(id-template: 30px 40px / 50px 60px; padding: 5px; width: 130px } .q { position: )html"
      u8R"html(absolute; width: 6px; height: 7px; grid-row-end: 2; bottom: 0; right: 0 })html",
      {u8R"html(<div class=g rect="0 0 140 80"><div rect="5 5 50 30" style='padding: 3px'>a<div )html"
       u8R"html(class=q rect="134 28 6 7"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .g { display: grid; width: 160px; grid-tem)html"
      u8R"html(plate-columns: 80px } .a { margin-bottom: 25%; writing-mode: horizontal-tb })html",
      {u8R"html(<div class=g rect="0 0 160 40"><div class=a rect="0 0 80 10">aa</div><div rect=")html"
       u8R"html(0 30 80 10">b</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .b { block-step-size: 20px; margin: 4px 0;)html"
      u8R"html( block-step-insert: padding-box } .n { height: 5px; margin: 7px 0 })html",
      {u8R"html(<div rect="0 9 60 45" style='width: 60px'><div rect="0 9 60 4" style='height: 4p)html"
       u8R"html(x; margin: 9px 0'></div><div class=b rect="0 22 60 20">aa<br>b</div><div class=n)html"
       u8R"html( rect="0 49 60 5"></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .b { block-step-size: 20px; margin: 4px 0;)html"
      u8R"html( block-step-align: start } .n { height: 5px; margin: 7px 0 })html",
      {u8R"html(<div rect="0 9 60 45" style='width: 60px'><div rect="0 9 60 4" style='height: 4p)html"
       u8R"html(x; margin: 9px 0'></div><div class=b rect="0 22 60 20">aa<br>b</div><div class=n)html"
       u8R"html( rect="0 49 60 5"></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .b { block-step-size: 20px; margin: 4px 0;)html"
      u8R"html( block-step-round: down } .n { height: 5px; margin: 7px 0 })html",
      {u8R"html(<div rect="0 9 60 45" style='width: 60px'><div rect="0 9 60 4" style='height: 4p)html"
       u8R"html(x; margin: 9px 0'></div><div class=b rect="0 22 60 20">aa<br>b</div><div class=n)html"
       u8R"html( rect="0 49 60 5"></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .t { text-indent: 20px hanging; width: 60p)html"
      u8R"html(x; display: block })html",
      {u8R"html(<div class=t rect="0 0 60 50">aa bb cc<div rect="0 20 60 10">dd ee</div>ff gg</d)html"
       u8R"html(iv>)html"});
  }

  TEST_CASE("BlockLayout: items laid out to be measured and again to be placed match the render tree",
            "[Layout][BlockLayout][css-grid-2][css-flexbox-1]")
  {
    // Cards as tall as their rows and shorter, whose content comes out the same each time, and content that
    // doesn't: percentages of a height that's only definite the second time, and what grows into it.
    CheckBlockLayoutMatchesRenderTree(
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
      u8R"html(/style><style>.g { display: grid; grid-template-columns: 90px 120px; gap: 5px })html"
      u8R"html( .c { display: flex; flex-direction: column; border: 1px solid; padding: 3px }<)html"
      u8R"html(/style><div class=g><div class=c><b>Card</b><p>Some text in it that wraps</p><b)html"
      u8R"html(utton>Open</button></div><div class=c><b>Card</b><p>Text</p></div><div class=c>)html"
      u8R"html(<div style="height: 50%">half</div><p>And more</p></div><div class=c><div styl)html"
      u8R"html(e="flex: 1">grows</div><div>last</div></div><div class=c style="align-self: sta)html"
      u8R"html(rt"><i>short</i></div><div><div style="height: 100%">all</div></div><div class=c)html"
      u8R"html(><div style="overflow: auto; flex: 1">scrolls</div>one<br>two<br>three</div><di)html"
      u8R"html(v class=c style="min-height: 100%; box-sizing: border-box"><span>tall</span></div></div>)html");
  }
}
