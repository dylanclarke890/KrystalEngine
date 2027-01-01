#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/BoxLayout/BlockLayoutTestUtils.hpp"
#include "Krystal.Web.Tests/BoxLayout/LayoutTestUtils.hpp"
#include "Krystal.Web/BoxLayout/LayoutBoxTree.hpp"
#include "Krystal.Web/HTML/Elements/HTMLImageElement.hpp"
#include "Krystal.Web/Loader/Cache/CachedImage.hpp"

namespace krys::web::layout::tests
{
  TEST_CASE("BlockLayout: flex rows match the render tree", "[Layout][BlockLayout][css-flexbox-1]")
  {
    // Items sized by their flex basis, or their content, then grown or shrunk by their flex factors within
    // their min and max widths (an auto min width being their content's minimum), placed by
    // `justify-content`, auto margins and gaps, and stretched or aligned in the line.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { display: flex; width: 300px; margin-bottom: 10px } div { height: 10px }",
      u8R"html(<section><div id=a>xx</div><div id=b>xxxx</div><div id=c style="width: 50px"></div></section>)html"
      u8R"html(<section><div id=d style="flex: 1"></div><div id=e style="flex: 2 1 30px"></div><div id=f style="flex-grow: 1; max-width: 40px"></div></section>)html"
      u8R"html(<section><div id=g style="width: 200px"></div><div id=h style="width: 200px; flex-shrink: 3"></div><div id=i style="width: 200px; min-width: 150px"></div></section>)html"
      u8R"html(<section style="width: 50px"><div id=j>xxx xxx</div><div id=k style="width: 10px; overflow: hidden">xxxx</div></section>)html"
      u8R"html(<section style="justify-content: center; gap: 7px"><div id=l style="width: 20px"></div><div id=m style="width: 30px"></div></section>)html"
      u8R"html(<section style="justify-content: space-between"><div id=n style="width: 20px"></div><div id=o style="width: 30px"></div><div id=p style="width: 30px"></div></section>)html"
      u8R"html(<section style="justify-content: space-around; flex-direction: row-reverse"><div id=q style="width: 20px"></div><div id=r style="width: 30px"></div></section>)html"
      u8R"html(<section style="justify-content: flex-end; padding: 5px 9px; border: 3px solid"><div id=s style="width: 20px; margin: 0 4px"></div><div id=t style="width: 30px; margin-left: auto"></div></section>)html"
      u8R"html(<section style="justify-content: space-evenly; direction: rtl"><div id=u style="width: 20px"></div><div id=v style="width: 30px"></div></section>)html"));
    // Items stretch to the line, or align in it, and auto margins in the cross axis take the room left.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { display: flex; width: 300px; margin-bottom: 10px } div { width: 40px }",
      u8R"html(<section><div id=a>x</div><div id=b style="height: 30px"></div><div id=c style="max-height: 15px"></div><div id=d style="padding: 2px; border: 1px solid"></div></section>)html"
      u8R"html(<section style="align-items: center; height: 50px"><div id=e style="height: 20px"></div><div id=f style="align-self: flex-end">x</div><div id=g style="align-self: flex-start; margin: 3px">x</div><div id=h style="margin-top: auto">x</div><div id=i style="margin: auto 0">x</div></section>)html"
      u8R"html(<section style="height: 40px"><div id=j><p id=k style="height: 50%; margin: 0"></p></div><div id=l style="height: 50%"></div><div id=m style="order: -1; height: 5px; position: relative; top: 3px"></div></section>)html"
      u8R"html(<section>xxx <div id=n>x</div> xx xx <span id=o>yy</span><div id=p style="position: absolute; top: 0">x</div></section>)html"));
    // Items are as small as their content at least, however wide they're to be.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { display: flex; margin-bottom: 10px }",
      u8R"html(<section style="width: 100px"><div id=m1 style="width: 90px">xxxxxxx xx</div><div id=m2 style="width: 90px; flex-shrink: 3">xx xxxx</div><div id=m3 style="width: 90px; max-width: 40px">xxxxxx</div></section>)html"
      u8R"html(<section style="width: 60px; flex-wrap: wrap"><div id=m4 style="width: 30px">xxxxxxxxx</div><div id=m5 style="width: 90px">xxxxxxxxxx x</div><div id=m6 style="width: 90px">x</div></section>)html"
      u8R"html(<section style="width: 60px"><div id=m7 style="flex: 0 1 80px; width: 40px">xxxxxxxx</div><div id=m8 style="width: 80px; overflow: hidden">xxxxxxxx</div><div id=m9 style="width: 50px; padding: 0 3px; box-sizing: border-box">xxxxx</div></section>)html"));
    // Wrapping lines, placed by `align-content` (stretched by default) and gaps, or from the bottom up.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { display: flex; flex-wrap: wrap; width: 100px; margin-bottom: 10px } div { width: 40px; "
      u8"height: 10px }",
      u8R"html(<section><div id=a></div><div id=b style="height: 20px"></div><div id=c style="flex: 1"></div><div id=d style="height: auto">x</div></section>)html"
      u8R"html(<section style="height: 80px"><div id=e></div><div id=f></div><div id=g></div><div id=h style="height: auto"></div></section>)html"
      u8R"html(<section style="height: 80px; align-content: center; gap: 5px 4px"><div id=i></div><div id=j></div><div id=k></div></section>)html"
      u8R"html(<section style="height: 80px; align-content: space-between"><div id=l></div><div id=m></div><div id=n></div><div id=o></div><div id=p></div></section>)html"
      u8R"html(<section style="height: 80px; flex-wrap: wrap-reverse"><div id=q></div><div id=r></div><div id=s style="align-self: flex-start"></div><div id=t style="height: auto"></div></section>)html"));
    // A flex container shrinks to fit as a float, from its items' widths.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { display: flex; float: left; clear: left; column-gap: 3px }",
      u8R"html(<section><div id=a>xx xx</div><div id=b style="width: 30px; margin-left: 5px"></div><div id=c>x</div></section>)html"
      u8R"html(<section style="flex-wrap: wrap; width: 20px"><div id=d>xx xx</div><div id=e>xxx</div></section>)html"));
  }

  TEST_CASE("BlockLayout: flex columns match the render tree", "[Layout][BlockLayout][css-flexbox-1]")
  {
    // Items as high as their content, or their flex basis or height, grown or shrunk in a column whose
    // height is definite (or in one with an auto height, only as far as its min and max heights take it),
    // and as wide as the column when they stretch, or else as their content.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { display: flex; flex-direction: column; width: 200px; margin-bottom: 10px } div { width: "
      u8"40px }",
      u8R"html(<section><div id=a>xx xx</div><div id=b style="width: auto">xx xx xx</div><div id=c style="height: 15px; margin: 3px 5px"></div></section>)html"
      u8R"html(<section style="height: 100px"><div id=d style="flex: 1"></div><div id=e style="flex: 2 1 10px"></div><div id=f style="flex-grow: 1; max-height: 15px"></div></section>)html"
      u8R"html(<section style="height: 50px"><div id=g style="height: 40px"></div><div id=h style="height: 40px; flex-shrink: 3"></div><div id=i>xx xx xx</div></section>)html"
      u8R"html(<section style="min-height: 80px; justify-content: center; gap: 4px"><div id=j style="height: 10px"></div><div id=k style="flex: 1"></div></section>)html"
      u8R"html(<section style="height: 60px; justify-content: space-between; flex-direction: column-reverse"><div id=l style="height: 10px; margin-bottom: 3px"></div><div id=m style="height: 10px"></div><div id=n style="height: 10px"></div></section>)html"
      u8R"html(<section style="height: 60px"><div id=o style="height: 10px; margin-top: auto"></div><div id=p style="height: 10px; overflow: hidden">xx xx xx</div></section>)html"));
    // Items stretch across the column, or align in it, auto margins taking the room left; in a
    // right-to-left column from the right.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { display: flex; flex-direction: column; width: 200px; margin-bottom: 10px } div { height: "
      u8"10px }",
      u8R"html(<section style="align-items: center"><div id=a>xx</div><div id=b style="align-self: flex-end; padding: 0 3px">x</div><div id=c style="align-self: stretch; max-width: 50px"></div><div id=d style="margin-left: auto">x</div><div id=e style="margin: 0 auto">x</div></section>)html"
      u8R"html(<section style="direction: rtl; padding: 0 5px 0 9px"><div id=f></div><div id=g style="width: 30px"></div><div id=h style="align-self: flex-start">xx</div><div id=i style="margin-right: 7px; width: 20px"></div></section>)html"
      u8R"html(<section>xx <div id=j>x</div> xxx<span id=k>yy</span></section>)html"));
    // Columns wrap in their height, or max height, into lines placed across by `align-content`.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { display: flex; flex-direction: column; flex-wrap: wrap; width: 200px; margin-bottom: 10px "
      u8"} div { width: 40px; height: 20px }",
      u8R"html(<section style="height: 50px"><div id=a></div><div id=b style="width: 60px"></div><div id=c></div><div id=d style="width: auto">x</div></section>)html"
      u8R"html(<section style="max-height: 45px; align-content: center; column-gap: 10px"><div id=e></div><div id=f></div><div id=g></div></section>)html"
      u8R"html(<section style="height: 45px; flex-wrap: wrap-reverse; direction: rtl"><div id=h></div><div id=i></div><div id=j style="width: auto">x</div></section>)html"));
    // A column floated shrinks to fit its widest item.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { display: flex; flex-direction: column; float: left }",
      u8R"html(<section><div id=a>xx xx</div><div id=b style="width: 30px; margin-left: 5px"></div><div id=c>xxxx</div></section>)html"));
  }

  TEST_CASE("BlockLayout: flex baselines match the render tree", "[Layout][BlockLayout][css-flexbox-1]")
  {
    // Items aligned by their first or last baselines (or their bottom edges, without one) share them, and the
    // line grows to hold them; a last-baseline group goes as far towards the end as it can.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { display: flex; width: 300px; margin-bottom: 10px; align-items: baseline } div { width: "
      u8"50px }",
      u8R"html(<section><div id=a style="font-size: 20px">x</div><div id=b style="padding-top: 7px">x</div><div id=c style="height: 12px"></div><div id=d style="margin-top: 4px">x<br>x</div></section>)html"
      u8R"html(<section style="height: 80px"><div id=e style="align-self: last baseline">x<br>x</div><div id=f style="align-self: last baseline; font-size: 20px">x</div><div id=g>x</div><div id=h style="align-self: center">x</div></section>)html"
      u8R"html(<section style="flex-wrap: wrap-reverse; height: 60px"><div id=i>x</div><div id=j style="font-size: 30px">x</div></section>)html"
      u8R"html(<section><div id=k style="overflow: hidden; height: 5px">x</div><div id=l style="margin-top: auto">x</div><div id=m style="font-size: 25px">x</div></section>)html"));
    // An inline flex container sits on its line by its first baseline: its first item aligned by its
    // baseline, or else its first item's (a reversed row's last); and a flex container in an inline-block
    // gives it its last.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"p { margin: 0 0 10px; width: 300px } span { display: inline-flex; vertical-align: baseline }",
      u8R"html(<p>x<span id=a><b id=b style="padding-top: 9px">x</b><b id=c style="font-size: 25px">x</b></span>x</p>)html"
      u8R"html(<p>x<span id=d style="align-items: flex-end; height: 40px"><b id=e>x</b><b id=f style="align-self: baseline; font-size: 30px">x</b></span>x</p>)html"
      u8R"html(<p>x<span id=g style="flex-direction: row-reverse"><b id=h>x<br>x</b><b id=i style="height: 20px"></b></span>x</p>)html"
      u8R"html(<p>x<span id=j style="flex-direction: column; width: 40px"><b id=k>x</b><b id=l style="font-size: 20px">x</b></span>x</p>)html"
      u8R"html(<p>x<span id=m style="width: 20px; height: 20px"></span>x<i id=n style="display: inline-block"><div id=o style="display: flex"><b id=q>x<br>x</b></div></i>x</p>)html"));
  }

  TEST_CASE("BlockLayout: absolutely positioned flex children match the render tree",
            "[Layout][BlockLayout][css-flexbox-1:abspos-items]")
  {
    // An absolutely positioned child's static position is where it would go as the container's only item:
    // placed by `justify-content` along the main axis and its `align-self` across it.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { display: flex; position: relative; width: 200px; height: 60px; margin-bottom: 10px; "
      u8"padding: 3px 7px }"
      u8" i { position: absolute; width: 30px; height: 10px; margin: 2px 4px }",
      u8R"html(<section style="justify-content: center; align-items: center"><div id=a style="width: 20px; height: 20px"></div><i id=b></i></section>)html"
      u8R"html(<section style="justify-content: flex-end; align-items: flex-end"><i id=c></i><i id=d style="align-self: flex-start; left: 5px"></i><i id=e style="top: 9px; width: auto">xx</i></section>)html"
      u8R"html(<section style="flex-direction: row-reverse; justify-content: space-around"><i id=f></i></section>)html"
      u8R"html(<section style="flex-direction: column; justify-content: space-evenly; align-items: center"><i id=g></i></section>)html"
      u8R"html(<section style="direction: rtl; align-items: flex-end"><i id=h></i></section>)html"
      u8R"html(<section style="direction: rtl; flex-direction: column; align-items: flex-start; flex-wrap: wrap-reverse"><i id=i></i></section>)html"));
  }

  TEST_CASE("BlockLayout: replaced flex items match the render tree", "[Layout][BlockLayout][css-flexbox-1]")
  {
    // An image's flex base size is its width (or its height carried through its ratio), its height follows
    // the width it's flexed to unless it's stretched, and in a column it keeps its width until it's
    // stretched.
    LoaderFixture loader;
    loader.Strategy.Resources[u8"file:///image.png"] = Span<const uint8>(BlockLayoutTestPNG);
    PageInFrameFixture fixture(
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } section { display: flex; width: 200px; margin-bottom: 10px })html"
      u8R"html( img { min-width: 0 }</style>)html"
      u8R"html(<section style="align-items: flex-start"><img id=a src="file:///image.png"><img id=b src="file:///image.png" style="flex: 1">)html"
      u8R"html(<img id=c src="file:///image.png" style="height: 20px"><img id=d src="file:///image.png" style="width: 30px; max-height: 12px"></section>)html"
      u8R"html(<section style="height: 40px"><img id=e src="file:///image.png"><img id=f src="file:///image.png" style="width: 20px; align-self: center"></section>)html"
      u8R"html(<section style="flex-direction: column; height: 100px"><img id=g src="file:///image.png"><img id=h src="file:///image.png" style="flex: 1; align-self: center">)html"
      u8R"html(<img id=i src="file:///image.png" style="width: 16px; align-self: flex-end"></section>)html",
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

  TEST_CASE("BlockLayout: table flex items match the render tree", "[Layout][BlockLayout][css-flexbox-1]")
  {
    // A table flexes from its columns' widths, never below its minimum, and stretches its rows across the
    // line.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { display: flex; width: 300px; margin-bottom: 10px } table { border-spacing: 2px } td { "
      u8"padding: 0 }",
      u8R"html(<section><table id=a><tr><td id=b>xx xx</td><td id=c>x</td></tr></table><div id=d style="flex: 1; height: 10px"></div></section>)html"
      u8R"html(<section style="height: 50px"><table id=e style="flex: 1; border: 3px solid; border-top: 0"><tr><td id=f>xx</td></tr><tr><td id=g>x</td></tr></table><div id=h style="width: 50px">x</div></section>)html"
      u8R"html(<section style="width: 30px"><table id=i style="flex-shrink: 1"><tr><td id=j>xxxx</td><td id=k>xx</td></tr></table><table id=l style="min-width: 0"><tr><td id=m>xxx</td></tr></table></section>)html"
      u8R"html(<section style="flex-direction: column; width: 100px"><table id=n><tr><td id=o>xx</td></tr></table><table id=p style="align-self: center"><tr><td id=q>x</td></tr></table></section>)html"));
  }

  TEST_CASE("BlockLayout: flex items with aspect ratios match the render tree",
            "[Layout][BlockLayout][css-flexbox-1][css-sizing-4:aspect-ratio]")
  {
    // An item's flex base size comes through its ratio from a definite cross size, its own or its single
    // line's when it's stretched; its height follows the width it's flexed to, and in a column its height
    // laid out at its width.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { display: flex; width: 200px; margin-bottom: 10px } div { aspect-ratio: 2 }",
      u8R"html(<section style="align-items: flex-start"><div id=a style="height: 20px"></div><div id=b style="width: 30px"></div><div id=c style="flex: 1">x</div></section>)html"
      u8R"html(<section style="height: 30px"><div id=d></div><div id=e style="align-self: center">xx</div><div id=f style="height: 10px; box-sizing: border-box; padding: 2px; min-width: 0"></div></section>)html"
      u8R"html(<section style="flex-direction: column; height: 150px"><div id=g></div><div id=h style="width: 40px"></div><div id=i style="align-self: flex-start">xxx</div></section>)html"
      u8R"html(<section style="flex-direction: column"><div id=j style="width: 60px; flex: 1"></div><div id=k style="aspect-ratio: 1 / 2; align-self: center; width: 10px"></div></section>)html"));
  }

  TEST_CASE("BlockLayout: flex items' cross limits through their ratios match the render tree",
            "[Layout][BlockLayout][css-flexbox-1][css-sizing-4:aspect-ratio]")
  {
    // An item's min and max cross sizes, carried through its ratio, limit a flex base size from the ratio
    // and its automatic minimum size.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { display: flex; width: 200px; height: 30px; margin-bottom: 10px } div { aspect-ratio: 2 }",
      u8R"html(<section><div id=a style="max-height: 20px"></div><div id=b style="height: 10px; min-height: 15px"></div><div id=c style="min-height: 25px; height: 5px; flex-shrink: 0"></div></section>)html"
      u8R"html(<section><div id=d style="max-height: 12px; flex-grow: 1">xxxxxxxx</div><div id=e style="height: 10px; padding: 2px; align-self: flex-start"></div></section>)html"
      u8R"html(<section style="flex-direction: column; height: auto; width: 100px"><div id=f style="max-width: 40px"></div><div id=g style="width: 10px; min-width: 20px"></div></section>)html"));

    LoaderFixture loader;
    loader.Strategy.Resources[u8"file:///image.png"] = Span<const uint8>(BlockLayoutTestPNG);
    PageInFrameFixture fixture(
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } section { display: flex; width: 300px; height: 40px }</style>)html"
      u8R"html(<section><img id=a src="file:///image.png" style="max-height: 16px"><img id=b src="file:///image.png" style="height: 10px; min-height: 20px; min-width: 0">)html"
      u8R"html(<img id=c src="file:///image.png" style="min-height: 24px"></section>)html"
      u8R"html(<section style="width: 2px"><img id=d src="file:///image.png" style="max-height: 4px"></section>)html"
      u8R"html(<section style="width: 2px; height: auto; align-items: flex-start"><img id=e src="file:///image.png" style="min-height: 20px"></section>)html"
      u8R"html(<section style="width: 2px; height: auto; align-items: flex-start"><div id=f style="aspect-ratio: 2; min-height: 20px"></div></section>)html"
      u8R"html(<section style="flex-direction: column; height: 2px; width: 100px; align-items: flex-start"><img id=g src="file:///image.png" style="max-width: 4px"><img id=h src="file:///image.png" style="min-width: 20px"></section>)html"
      u8R"html(<section style="flex-direction: column; height: 2px; width: 30px"><img id=i src="file:///image.png" style="max-width: 4px"></section>)html"
      u8R"html(<section style="flex-direction: column; height: 2px; width: 10px"><img id=j src="file:///image.png" style="min-width: 20px"></section>)html",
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

  TEST_CASE("BlockLayout: tables in flex containers match the render tree",
            "[Layout][BlockLayout][css-flexbox-1][css-tables-3]")
  {
    // A stretched table's height takes in its captions below it as well as above; and a table in a flex
    // container, however deep, doesn't scale its columns to their percentages.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { display: flex; width: 300px; height: 80px; margin-bottom: 10px } td { padding: 0 }",
      u8R"html(<section><table id=a><caption id=b style="caption-side: bottom">xx</caption><tr><td>x</td></tr></table>)html"
      u8R"html(<table id=c><caption id=d>x</caption><caption id=e style="caption-side: bottom; margin: 3px">x</caption><tr><td>x</td></tr></table></section>)html"
      u8R"html(<section style="height: auto"><table id=f><tr><td style="width: 100%">x</td><td style="width: 50px">xx</td></tr></table>)html"
      u8R"html(<div id=g><table id=h><tr><td style="width: 100%">x</td><td style="width: 50px">xx</td></tr></table></div></section>)html"));
  }

  TEST_CASE("BlockLayout: flex scroll containers match the render tree",
            "[Layout][BlockLayout][css-flexbox-1][css-overflow-3]")
  {
    // A flex container that scrolls lays its items out inside its scrollbars, and scrolls over them in
    // either direction, reversed too; an item that scrolls takes its scrollbars into its sizes.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { display: flex; width: 100px; height: 50px; margin-bottom: 10px } div { width: 40px; "
      u8"height: 30px; flex-shrink: 0; border: 1px solid }",
      u8R"html(<section id=a style="overflow: auto"><div id=b></div><div id=c></div><div id=d></div></section>)html"
      u8R"html(<section id=e style="overflow: auto; flex-direction: row-reverse"><div id=f></div><div id=g></div><div id=h></div></section>)html"
      u8R"html(<section id=i style="overflow: auto; flex-direction: column"><div id=j></div><div id=k></div></section>)html"
      u8R"html(<section id=l style="overflow: scroll; flex-direction: column-reverse"><div id=m></div><div id=n></div></section>)html"
      u8R"html(<section id=o style="overflow: auto; flex-wrap: wrap"><div id=p style="width: 60px"></div><div id=q style="width: 60px"></div></section>)html"
      u8R"html(<section id=r style="overflow-y: scroll; height: auto"><div id=s style="flex: 1"></div><div id=t style="flex: 1; align-self: flex-end"></div></section>)html"
      u8R"html(<section id=u style="overflow: auto; direction: rtl"><div id=v></div><div id=w></div><div id=x></div></section>)html"
      u8R"html(<section><div id=y style="overflow: scroll; width: auto; flex-shrink: 1">xx</div><div id=z style="overflow-x: scroll; height: auto; width: auto">x</div></section>)html"
      u8R"html(<section style="flex-direction: column; height: auto"><div id=z1 style="overflow-y: scroll; width: auto; height: auto">xx</div></section>)html"));
    // Content alignment pushing items out of the start lets scrolling reach them; padding goes below the
    // items' margin boxes.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { display: flex; width: 100px; height: 50px; margin-bottom: 10px; overflow: auto } div { "
      u8"width: 40px; height: 30px; flex-shrink: 0 }",
      u8R"html(<section id=a style="justify-content: center"><div></div><div></div><div></div></section>)html"
      u8R"html(<section id=b style="justify-content: flex-end; padding: 3px 4px"><div></div><div></div><div></div></section>)html"
      u8R"html(<section id=c style="justify-content: space-around"><div></div><div></div><div></div></section>)html"
      u8R"html(<section id=d style="justify-content: safe center"><div></div><div></div><div></div></section>)html"
      u8R"html(<section id=e style="flex-wrap: wrap; align-content: flex-end"><div style="width: 80px"></div><div style="width: 80px"></div></section>)html"
      u8R"html(<section id=f style="flex-wrap: wrap; align-content: center; padding-bottom: 5px"><div style="width: 80px; margin-bottom: 4px"></div><div style="width: 80px"></div></section>)html"
      u8R"html(<section id=g style="flex-direction: column; justify-content: flex-end; padding: 2px"><div></div><div></div></section>)html"
      u8R"html(<section id=h style="flex-wrap: wrap-reverse"><div style="width: 80px"></div><div style="width: 80px"></div></section>)html"));
  }

  TEST_CASE("BlockLayout: percentages in flex containers match the render tree",
            "[Layout][BlockLayout][css-flexbox-1]")
  {
    // A percentage flex basis or height in a column with no definite height counts as `content`; an item's
    // children resolve percentage heights against its stretched or flexed size, which counts as definite.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { display: flex; width: 200px; margin-bottom: 10px; border: 1px solid } div { border: 1px "
      u8"solid }",
      u8R"html(<section style="flex-direction: column"><div id=a style="flex-basis: 50%">x</div><div id=b style="height: 50%">x</div><div id=c style="flex: 1 1 30%">xx</div></section>)html"
      u8R"html(<section style="flex-direction: column; height: 100px"><div id=d style="flex-basis: 50%">x</div><div id=e style="height: 20%">x</div><div id=f style="flex: 1"><div id=g style="height: 50%"></div></div></section>)html"
      u8R"html(<section style="height: 60px"><div id=h><div id=i style="height: 50%"></div></div><div id=j style="align-self: flex-start"><div id=k style="height: 50%">x</div></div></section>)html"
      u8R"html(<section><div id=l style="height: 40px"></div><div id=m><div id=n style="height: 50%"></div></div></section>)html"
      u8R"html(<section style="flex-direction: column; height: 80px"><div id=o style="flex: 1 0 0"><div id=p style="height: 25%"></div></div><div id=q style="flex: 2 0 0"><div id=r style="height: 100%; min-height: 0"></div></div></section>)html"
      u8R"html(<section style="flex-direction: column; min-height: 50px"><div id=s style="flex: 1"><div id=t style="height: 50%"></div></div></section>)html"
      u8R"html(<section style="flex-wrap: wrap; height: 60px"><div id=u style="width: 150px"><div id=v style="height: 50%"></div></div><div id=w style="width: 150px">x</div></section>)html"
      u8R"html(<section style="flex-direction: column; height: 70px"><div id=x style="flex-basis: 10%; flex-shrink: 0"><div id=y style="height: 100%"></div></div><div id=z style="height: 40%; flex-shrink: 0"></div></section>)html"
      u8R"html(<section style="flex-direction: column"><div id=a1 style="flex: 0 0 40px"><div id=a2 style="height: 50%"></div></div><div id=a3 style="height: 30px"><div id=a4 style="height: 50%"></div></div>)html"
      u8R"html(<div id=a5 style="height: 30px; flex-grow: 1; min-height: 40px"><div id=a6 style="height: 50%"></div></div></section>)html"));
  }

  TEST_CASE("BlockLayout: flex edge cases match the render tree", "[Layout][BlockLayout][css-flexbox-1]")
  {
    // Order, percentage margins and padding (of the container's width), floated and `display: contents`
    // children, auto cross margins in too little room, baselines in a column, nested containers,
    // percentage gaps, and relatively positioned items.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { display: flex; width: 200px; margin-bottom: 10px; border: 1px solid } div { border: 1px "
      u8"solid }",
      u8R"html(<section><div id=a style="order: 2">a</div><div id=b style="order: -1">bb</div><div id=c>c</div></section>)html"
      u8R"html(<section style="height: 40px"><div id=d style="margin: 5% 10%; padding: 2% 1%">x</div><div id=e style="float: left; width: 30px">x</div></section>)html"
      u8R"html(<section><span id=f style="display: contents"><div id=g>x</div><div id=h>xx</div></span>text</section>)html"
      u8R"html(<section style="height: 20px; align-items: flex-start"><div id=i style="margin: auto 0; height: 40px"></div><div id=j style="margin-top: auto; height: 50px"></div></section>)html"
      u8R"html(<section style="flex-direction: column; align-items: baseline"><div id=k style="font-size: 20px">x</div><div id=l>x</div></section>)html"
      u8R"html(<section><div id=m style="display: flex; flex: 1; flex-direction: column"><div id=n style="flex: 1">x</div></div><div id=o style="display: flex; width: 50px; flex-wrap: wrap"><div id=p style="width: 30px">x</div><div id=q style="width: 30px">x</div></div></section>)html"
      u8R"html(<section style="gap: 5% 10%; flex-wrap: wrap; height: 100px"><div id=r style="width: 90px">x</div><div id=s style="width: 90px">x</div><div id=t style="width: 90px">x</div></section>)html"
      u8R"html(<section><div id=u style="position: relative; left: 10px; top: 5px">x</div><div id=v style="flex: 1; min-width: 0; overflow: hidden">xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx</div></section>)html"
      u8R"html(<section style="flex-direction: column; height: 60px; flex-wrap: wrap; align-content: space-between; width: 100px"><div id=w style="height: 40px; width: 20px"></div><div id=x style="height: 40px; width: 30px"></div></section>)html"
      u8R"html(<section style="align-items: last baseline; flex-wrap: wrap-reverse"><div id=y style="font-size: 30px">x<br>x</div><div id=z>x</div></section>)html"));
  }

  TEST_CASE("BlockLayout: flex containers' intrinsic widths match the render tree",
            "[Layout][BlockLayout][css-flexbox-1]")
  {
    // Shrink-to-fit flex containers: rows and columns, wrapping, with gaps, items' limits and margins.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { width: 300px; margin-bottom: 10px } .f { display: flex; float: left; clear: left; border: "
      u8"1px solid } div div { border: 1px solid }",
      u8R"html(<section><div id=a class=f style="flex-direction: column"><div>xx xxx</div><div>x</div></div>)html"
      u8R"html(<div id=b class=f style="flex-wrap: wrap"><div>xx xxx</div><div>xxxx</div></div>)html"
      u8R"html(<div id=c class=f style="gap: 7px"><div>xx</div><div style="margin: 0 4px">x</div><div>xxx</div></div>)html"
      u8R"html(<div id=d class=f><div style="max-width: 20px">xx xxx</div><div style="min-width: 60px">x</div><div style="width: 30px; flex-basis: 50px">x</div></div>)html"
      u8R"html(<div id=e class=f style="flex-direction: column; flex-wrap: wrap; height: 40px"><div style="height: 30px">xx</div><div style="height: 30px">xxx</div></div></section>)html"
      u8R"html(<section style="position: relative; height: 60px"><div id=f style="display: flex; position: absolute; gap: 3px"><div>xx xx</div><div>x x x</div></div>)html"
      u8R"html(<div id=g style="display: flex; position: absolute; top: 30px; right: 0; flex-direction: column"><div>xx xx</div><div>x</div></div></section>)html"
      u8R"html(<section style="width: 30px"><div id=h class=f><div>xx xxx</div><div>xxxx xx</div></div></section>)html"));
  }

  TEST_CASE("BlockLayout: static positions in flex containers stay where it's safe",
            "[Layout][BlockLayout][css-flexbox-1:abspos-items][css-position-3:resolving-insets]")
  {
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: flex; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: center; justify-self: center })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 46 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: flex; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; align-items: center; justify-items: center )html"
      u8R"html(} .a { position: absolute; width: 30px; height: 20px; margin: 1px 2px 3px 4px;  )html"
      u8R"html(})html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 46 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: flex; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: flex-end; justify-self: flex-en)html"
      u8R"html(d })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 79 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: flex; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans'; align-items: flex-end; justify-items: flex-)html"
      u8R"html(end } .a { position: absolute; width: 30px; height: 20px; margin: 1px 2px 3px 4p)html"
      u8R"html(x;  })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 79 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: flex; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; justify-self: left })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 13 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: flex; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; justify-self: right })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 13 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: flex; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: normal; justify-self: normal; d)html"
      u8R"html(irection: rtl })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 13 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: flex; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: center; justify-self: center; d)html"
      u8R"html(irection: rtl })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 46 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: flex; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: last baseline; justify-self: la)html"
      u8R"html(st baseline; direction: rtl })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 79 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: flex; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: baseline; justify-self: baselin)html"
      u8R"html(e; direction: rtl })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 13 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: flex; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: normal; justify-self: normal; w)html"
      u8R"html(riting-mode: vertical-rl })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 13 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: flex; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: center; justify-self: center; w)html"
      u8R"html(riting-mode: vertical-rl })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 46 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: flex; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: last baseline; justify-self: la)html"
      u8R"html(st baseline; writing-mode: vertical-rl })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 79 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: flex; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: center; justify-self: center; w)html"
      u8R"html(riting-mode: vertical-lr })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 46 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: flex; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: last baseline; justify-self: la)html"
      u8R"html(st baseline; writing-mode: vertical-lr })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 79 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: flex; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: center; justify-self: center; w)html"
      u8R"html(riting-mode: vertical-rl; direction: rtl })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 46 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: flex; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 30px; he)html"
      u8R"html(ight: 20px; margin: 1px 2px 3px 4px; align-self: last baseline; justify-self: la)html"
      u8R"html(st baseline; writing-mode: vertical-rl; direction: rtl })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="24 79 30 20"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: flex; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 200px; h)html"
      u8R"html(eight: 150px; align-self: center; justify-self: center })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="20 -18 200 150"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: flex; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 200px; h)html"
      u8R"html(eight: 150px; align-self: end; justify-self: end })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="20 -48 200 150"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: flex; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 200px; h)html"
      u8R"html(eight: 150px; align-self: safe center; justify-self: safe center })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="20 7 200 150"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: flex; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 200px; h)html"
      u8R"html(eight: 150px; align-self: safe end; justify-self: safe end })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="20 7 200 150"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: flex; width)html"
      u8R"html(: 120px; height: 90px; margin: 7px; padding: 3px 5px 9px 11px; border: 2px solid)html"
      u8R"html(; font: 16px/20px 'Liberation Sans';  } .a { position: absolute; width: 200px; h)html"
      u8R"html(eight: 150px; align-self: unsafe end; justify-self: unsafe end })html",
      {u8R"html(<div class=r rect="0 7 300 200"><div class=g rect="7 7 140 106"><div class=a rec)html"
       u8R"html(t="20 -48 200 150"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: flex; width)html"
      u8R"html(: 120px; height: 90px; margin: 27px; padding: 3px 5px 9px 11px; border: 2px soli)html"
      u8R"html(d; font: 16px/20px 'Liberation Sans'; direction: rtl; justify-content: safe cent)html"
      u8R"html(er } .a { position: absolute; width: 200px; height: 150px; align-self: safe cent)html"
      u8R"html(er; justify-self: safe center })html",
      {u8R"html(<div class=r rect="0 27 300 200"><div class=g rect="27 27 140 106"><div class=a )html"
       u8R"html(rect="0 27 200 150"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 27px; padding: 3px 5px 9px 11px; border: 2px soli)html"
      u8R"html(d; font: 16px/20px 'Liberation Sans'; direction: rtl; justify-content: safe cent)html"
      u8R"html(er } .a { position: absolute; width: 200px; height: 150px; align-self: safe cent)html"
      u8R"html(er; justify-self: safe center })html",
      {u8R"html(<div class=r rect="0 27 300 200"><div class=g rect="27 27 140 106"><div class=a )html"
       u8R"html(rect="0 27 200 150"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: flex; width)html"
      u8R"html(: 120px; height: 90px; margin: 27px; padding: 3px 5px 9px 11px; border: 2px soli)html"
      u8R"html(d; font: 16px/20px 'Liberation Sans'; flex-direction: column; justify-content: s)html"
      u8R"html(afe center } .a { position: absolute; width: 200px; height: 150px; align-self: s)html"
      u8R"html(afe center; justify-self: safe center })html",
      {u8R"html(<div class=r rect="0 27 300 200"><div class=g rect="27 27 140 106"><div class=a )html"
       u8R"html(rect="0 27 200 150"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 27px; padding: 3px 5px 9px 11px; border: 2px soli)html"
      u8R"html(d; font: 16px/20px 'Liberation Sans'; flex-direction: column; justify-content: s)html"
      u8R"html(afe center } .a { position: absolute; width: 200px; height: 150px; align-self: s)html"
      u8R"html(afe center; justify-self: safe center })html",
      {u8R"html(<div class=r rect="0 27 300 200"><div class=g rect="27 27 140 106"><div class=a )html"
       u8R"html(rect="0 27 200 150"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: flex; width)html"
      u8R"html(: 120px; height: 90px; margin: 27px; padding: 3px 5px 9px 11px; border: 2px soli)html"
      u8R"html(d; font: 16px/20px 'Liberation Sans'; flex-wrap: wrap-reverse; justify-content: )html"
      u8R"html(safe center } .a { position: absolute; width: 200px; height: 150px; align-self: )html"
      u8R"html(safe center; justify-self: safe center })html",
      {u8R"html(<div class=r rect="0 27 300 200"><div class=g rect="27 27 140 106"><div class=a )html"
       u8R"html(rect="0 27 200 150"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 27px; padding: 3px 5px 9px 11px; border: 2px soli)html"
      u8R"html(d; font: 16px/20px 'Liberation Sans'; flex-wrap: wrap-reverse; justify-content: )html"
      u8R"html(safe center } .a { position: absolute; width: 200px; height: 150px; align-self: )html"
      u8R"html(safe center; justify-self: safe center })html",
      {u8R"html(<div class=r rect="0 27 300 200"><div class=g rect="27 27 140 106"><div class=a )html"
       u8R"html(rect="0 27 200 150"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: flex; width)html"
      u8R"html(: 120px; height: 90px; margin: 27px; padding: 3px 5px 9px 11px; border: 2px soli)html"
      u8R"html(d; font: 16px/20px 'Liberation Sans'; direction: rtl; justify-content: safe end )html"
      u8R"html(} .a { position: absolute; width: 200px; height: 150px; align-self: safe end; ju)html"
      u8R"html(stify-self: safe end })html",
      {u8R"html(<div class=r rect="0 27 300 200"><div class=g rect="27 27 140 106"><div class=a )html"
       u8R"html(rect="40 27 200 150"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 27px; padding: 3px 5px 9px 11px; border: 2px soli)html"
      u8R"html(d; font: 16px/20px 'Liberation Sans'; direction: rtl; justify-content: safe end )html"
      u8R"html(} .a { position: absolute; width: 200px; height: 150px; align-self: safe end; ju)html"
      u8R"html(stify-self: safe end })html",
      {u8R"html(<div class=r rect="0 27 300 200"><div class=g rect="27 27 140 106"><div class=a )html"
       u8R"html(rect="40 27 200 150"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: flex; width)html"
      u8R"html(: 120px; height: 90px; margin: 27px; padding: 3px 5px 9px 11px; border: 2px soli)html"
      u8R"html(d; font: 16px/20px 'Liberation Sans'; flex-direction: column; justify-content: s)html"
      u8R"html(afe end } .a { position: absolute; width: 200px; height: 150px; align-self: safe)html"
      u8R"html( end; justify-self: safe end })html",
      {u8R"html(<div class=r rect="0 27 300 200"><div class=g rect="27 27 140 106"><div class=a )html"
       u8R"html(rect="0 27 200 150"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 27px; padding: 3px 5px 9px 11px; border: 2px soli)html"
      u8R"html(d; font: 16px/20px 'Liberation Sans'; flex-direction: column; justify-content: s)html"
      u8R"html(afe end } .a { position: absolute; width: 200px; height: 150px; align-self: safe)html"
      u8R"html( end; justify-self: safe end })html",
      {u8R"html(<div class=r rect="0 27 300 200"><div class=g rect="27 27 140 106"><div class=a )html"
       u8R"html(rect="0 27 200 150"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: flex; width)html"
      u8R"html(: 120px; height: 90px; margin: 27px; padding: 3px 5px 9px 11px; border: 2px soli)html"
      u8R"html(d; font: 16px/20px 'Liberation Sans'; flex-wrap: wrap-reverse; justify-content: )html"
      u8R"html(safe end } .a { position: absolute; width: 200px; height: 150px; align-self: saf)html"
      u8R"html(e end; justify-self: safe end })html",
      {u8R"html(<div class=r rect="0 27 300 200"><div class=g rect="27 27 140 106"><div class=a )html"
       u8R"html(rect="0 27 200 150"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.r { position: relative; width: 300px; height: 200px } .g { display: grid; width)html"
      u8R"html(: 120px; height: 90px; margin: 27px; padding: 3px 5px 9px 11px; border: 2px soli)html"
      u8R"html(d; font: 16px/20px 'Liberation Sans'; flex-wrap: wrap-reverse; justify-content: )html"
      u8R"html(safe end } .a { position: absolute; width: 200px; height: 150px; align-self: saf)html"
      u8R"html(e end; justify-self: safe end })html",
      {u8R"html(<div class=r rect="0 27 300 200"><div class=g rect="27 27 140 106"><div class=a )html"
       u8R"html(rect="0 27 200 150"></div></div></div>)html"});
  }

  TEST_CASE("BlockLayout: only white space generates no flex or grid item",
            "[Layout][BlockLayout][css-flexbox-1:flex-items]")
  {
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 100%; grid: 100px / 100px } .c { position: relative; )html"
      u8R"html(grid-area: 1 / 1 } .b { position: absolute; width: 100px; height: 100px; grid-ar)html"
      u8R"html(ea: 1 / 1 } .a { position: absolute; width: 100%; height: 100% })html",
      {u8R"html(<div rect="0 0 800 100" class=g><div rect="0 0 100 100" class=c><div class=a rec)html"
       u8R"html(t="0 0 100 100"></div></div><div class=b rect="0 0 100 100"></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; white-space: pre; font: 16px/20px 'Liberation Sans' } .a { w)html"
      u8R"html(idth: 30px; height: 10px })html",
      {u8R"html(<div class=g rect="0 0 800 30">  <div class=a rect="0 0 30 10"></div> &#9; <div )html"
       u8R"html(rect="0 10 800 20">x</div>  </div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; white-space: pre-wrap; font: 16px/20px 'Liberation Sans' } .)html"
      u8R"html(a { width: 30px; height: 10px })html",
      {u8R"html(<div class=g rect="0 0 800 30">  <div class=a rect="0 0 30 10"></div> &#9; <div )html"
       u8R"html(rect="0 10 800 20">x</div>  </div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; white-space: break-spaces; font: 16px/20px 'Liberation Sans')html"
      u8R"html( } .a { width: 30px; height: 10px })html",
      {u8R"html(<div class=g rect="0 0 800 30">  <div class=a rect="0 0 30 10"></div> &#9; <div )html"
       u8R"html(rect="0 10 800 20">x</div>  </div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; white-space: pre-line; font: 16px/20px 'Liberation Sans' } .)html"
      u8R"html(a { width: 30px; height: 10px })html",
      {u8R"html(<div class=g rect="0 0 800 30">  <div class=a rect="0 0 30 10"></div> &#9; <div )html"
       u8R"html(rect="0 10 800 20">x</div>  </div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; white-space: preserve-spaces; font: 16px/20px 'Liberation Sa)html"
      u8R"html(ns' } .a { width: 30px; height: 10px })html",
      {u8R"html(<div class=g rect="0 0 800 30">  <div class=a rect="0 0 30 10"></div> &#9; <div )html"
       u8R"html(rect="0 10 800 20">x</div>  </div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; white-space: pre; font: 16px/20px 'Liberation Sans' })html",
      {u8R"html(<div class=g rect="0 0 800 120">  <div rect="0 0 800 20">a</div> &#9; x <div rec)html"
       u8R"html(t="0 40 800 20">x</div> <span rect="0 60 800 20"> </span> &nbsp;<b rect="0 100 8)html"
       u8R"html(00 20">x</b></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; white-space: pre; font: 16px/20px 'Liberation Sans' } .a { w)html"
      u8R"html(idth: 30px; height: 10px })html",
      {u8R"html(<div class=g rect="0 0 800 20">  <div class=a rect="0 0 30 10"></div> &#9; <div )html"
       u8R"html(rect="30 0 8 20">x</div>  </div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; white-space: pre-wrap; font: 16px/20px 'Liberation Sans' } .)html"
      u8R"html(a { width: 30px; height: 10px })html",
      {u8R"html(<div class=g rect="0 0 800 20">  <div class=a rect="0 0 30 10"></div> &#9; <div )html"
       u8R"html(rect="30 0 8 20">x</div>  </div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; white-space: break-spaces; font: 16px/20px 'Liberation Sans')html"
      u8R"html( } .a { width: 30px; height: 10px })html",
      {u8R"html(<div class=g rect="0 0 800 20">  <div class=a rect="0 0 30 10"></div> &#9; <div )html"
       u8R"html(rect="30 0 8 20">x</div>  </div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; white-space: pre-line; font: 16px/20px 'Liberation Sans' } .)html"
      u8R"html(a { width: 30px; height: 10px })html",
      {u8R"html(<div class=g rect="0 0 800 20">  <div class=a rect="0 0 30 10"></div> &#9; <div )html"
       u8R"html(rect="30 0 8 20">x</div>  </div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; white-space: preserve-spaces; font: 16px/20px 'Liberation Sa)html"
      u8R"html(ns' } .a { width: 30px; height: 10px })html",
      {u8R"html(<div class=g rect="0 0 800 20">  <div class=a rect="0 0 30 10"></div> &#9; <div )html"
       u8R"html(rect="30 0 8 20">x</div>  </div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; white-space: pre; font: 16px/20px 'Liberation Sans' })html",
      {u8R"html(<div class=g rect="0 0 800 20">  <div rect="0 0 8.90625 20">a</div> &#9; x <div )html"
       u8R"html(rect="61.359375 0 8 20">x</div> <span rect="69.359375 0 4.453125 20"> </span> &n)html"
       u8R"html(bsp;<b rect="82.703125 0 8 20">x</b></div>)html"});
  }

  TEST_CASE("BlockLayout: tables as flex items take the sizes they're flexed to",
            "[Layout][BlockLayout][css-flexbox-1:algo-main-item]")
  {
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; height: 200px; width: 120px } .a { d)html"
      u8R"html(isplay: table; height: 150px; flex: 1 0 auto } .c { display: table-cell } .i { w)html"
      u8R"html(idth: 30px; height: 20px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 120 200"><div class=a rect="0 0 1)html"
       u8R"html(20 174.5"><div class=c rect="0 0 120 174.5"><div class=i rect="0 0 30 20"></div>)html"
       u8R"html(</div></div><div rect="0 174.5 120 25.5" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; height: 200px; width: 120px } .a { d)html"
      u8R"html(isplay: table; box-sizing: content-box; border: 3px solid; padding: 4px; height:)html"
      u8R"html( 150px; flex: 1 0 auto } .c { display: table-cell } .i { width: 30px; height: 20)html"
      u8R"html(px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 120 200"><div class=a rect="0 0 1)html"
       u8R"html(20 181.5"><div class=c rect="7 7 106 167.5"><div class=i rect="7 7 30 20"></div>)html"
       u8R"html(</div></div><div rect="0 181.5 120 18.5" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; height: 200px; width: 120px } .a { d)html"
      u8R"html(isplay: table; min-height: 80px; flex: 1 0 auto } .c { display: table-cell } .i )html"
      u8R"html({ width: 30px; height: 20px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 120 200"><div class=a rect="0 0 1)html"
       u8R"html(20 109.5"><div class=c rect="0 0 120 109.5"><div class=i rect="0 0 30 20"></div>)html"
       u8R"html(</div></div><div rect="0 109.5 120 90.5" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; height: 200px; width: 120px } .a { d)html"
      u8R"html(isplay: table; box-sizing: content-box; border: 3px solid; padding: 4px; min-hei)html"
      u8R"html(ght: 80px; flex: 1 0 auto } .c { display: table-cell } .i { width: 30px; height:)html"
      u8R"html( 20px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 120 200"><div class=a rect="0 0 1)html"
       u8R"html(20 116.5"><div class=c rect="7 7 106 102.5"><div class=i rect="7 7 30 20"></div>)html"
       u8R"html(</div></div><div rect="0 116.5 120 83.5" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; height: 200px; width: 120px } .a { d)html"
      u8R"html(isplay: table; max-height: 60px; flex: 1 0 auto } .c { display: table-cell } .i )html"
      u8R"html({ width: 30px; height: 20px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 120 200"><div class=a rect="0 0 1)html"
       u8R"html(20 60"><div class=c rect="0 0 120 60"><div class=i rect="0 0 30 20"></div></div>)html"
       u8R"html(</div><div rect="0 60 120 140" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; height: 200px; width: 120px } .a { d)html"
      u8R"html(isplay: table; box-sizing: content-box; border: 3px solid; padding: 4px; max-hei)html"
      u8R"html(ght: 60px; flex: 1 0 auto } .c { display: table-cell } .i { width: 30px; height:)html"
      u8R"html( 20px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 120 200"><div class=a rect="0 0 1)html"
       u8R"html(20 74"><div class=c rect="7 7 106 60"><div class=i rect="7 7 30 20"></div></div>)html"
       u8R"html(</div><div rect="0 74 120 126" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; height: 200px; width: 120px } .a { d)html"
      u8R"html(isplay: table; width: 70px; flex: 1 0 auto } .c { display: table-cell } .i { wid)html"
      u8R"html(th: 30px; height: 20px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 120 200"><div class=a rect="0 0 7)html"
       u8R"html(0 109.5"><div class=c rect="0 0 70 109.5"><div class=i rect="0 0 30 20"></div></)html"
       u8R"html(div></div><div rect="0 109.5 120 90.5" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; height: 200px; width: 120px } .a { d)html"
      u8R"html(isplay: table; box-sizing: content-box; border: 3px solid; padding: 4px; width: )html"
      u8R"html(70px; flex: 1 0 auto } .c { display: table-cell } .i { width: 30px; height: 20px)html"
      u8R"html( })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 120 200"><div class=a rect="0 0 8)html"
       u8R"html(4 116.5"><div class=c rect="7 7 70 102.5"><div class=i rect="7 7 30 20"></div></)html"
       u8R"html(div></div><div rect="0 116.5 120 83.5" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; height: 200px; width: 120px } .a { d)html"
      u8R"html(isplay: table; ; flex: 1 0 auto } .c { display: table-cell } .i { width: 30px; h)html"
      u8R"html(eight: 20px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 120 200"><div class=a rect="0 0 1)html"
       u8R"html(20 109.5"><div class=c rect="0 0 120 109.5"><div class=i rect="0 0 30 20"></div>)html"
       u8R"html(</div></div><div rect="0 109.5 120 90.5" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; height: 200px; width: 120px } .a { d)html"
      u8R"html(isplay: table; box-sizing: content-box; border: 3px solid; padding: 4px; ; flex:)html"
      u8R"html( 1 0 auto } .c { display: table-cell } .i { width: 30px; height: 20px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 120 200"><div class=a rect="0 0 1)html"
       u8R"html(20 116.5"><div class=c rect="7 7 106 102.5"><div class=i rect="7 7 30 20"></div>)html"
       u8R"html(</div></div><div rect="0 116.5 120 83.5" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; height: 200px; width: 120px } .a { d)html"
      u8R"html(isplay: table; writing-mode: vertical-lr; height: 150px; flex: 1 0 auto } .c { d)html"
      u8R"html(isplay: table-cell } .i { width: 30px; height: 20px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 120 200"><div class=a rect="0 0 1)html"
       u8R"html(20 174.5"><div class=c rect="0 0 120 174.5"><div class=i rect="0 0 30 20"></div>)html"
       u8R"html(</div></div><div rect="0 174.5 120 25.5" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; height: 200px; width: 120px } .a { d)html"
      u8R"html(isplay: table; writing-mode: vertical-lr; box-sizing: content-box; border: 3px s)html"
      u8R"html(olid; padding: 4px; height: 150px; flex: 1 0 auto } .c { display: table-cell } .)html"
      u8R"html(i { width: 30px; height: 20px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 120 200"><div class=a rect="0 0 1)html"
       u8R"html(20 181.5"><div class=c rect="7 7 106 167.5"><div class=i rect="7 7 30 20"></div>)html"
       u8R"html(</div></div><div rect="0 181.5 120 18.5" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; height: 200px; width: 120px } .a { d)html"
      u8R"html(isplay: table; writing-mode: vertical-lr; min-height: 80px; flex: 1 0 auto } .c )html"
      u8R"html({ display: table-cell } .i { width: 30px; height: 20px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 120 200"><div class=a rect="0 0 1)html"
       u8R"html(20 109.5"><div class=c rect="0 0 120 109.5"><div class=i rect="0 0 30 20"></div>)html"
       u8R"html(</div></div><div rect="0 109.5 120 90.5" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; height: 200px; width: 120px } .a { d)html"
      u8R"html(isplay: table; writing-mode: vertical-lr; box-sizing: content-box; border: 3px s)html"
      u8R"html(olid; padding: 4px; min-height: 80px; flex: 1 0 auto } .c { display: table-cell )html"
      u8R"html(} .i { width: 30px; height: 20px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 120 200"><div class=a rect="0 0 1)html"
       u8R"html(20 116.5"><div class=c rect="7 7 106 102.5"><div class=i rect="7 7 30 20"></div>)html"
       u8R"html(</div></div><div rect="0 116.5 120 83.5" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; height: 200px; width: 120px } .a { d)html"
      u8R"html(isplay: table; writing-mode: vertical-lr; max-height: 60px; flex: 1 0 auto } .c )html"
      u8R"html({ display: table-cell } .i { width: 30px; height: 20px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 120 200"><div class=a rect="0 0 1)html"
       u8R"html(20 60"><div class=c rect="0 0 120 60"><div class=i rect="0 0 30 20"></div></div>)html"
       u8R"html(</div><div rect="0 60 120 140" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; height: 200px; width: 120px } .a { d)html"
      u8R"html(isplay: table; writing-mode: vertical-lr; box-sizing: content-box; border: 3px s)html"
      u8R"html(olid; padding: 4px; max-height: 60px; flex: 1 0 auto } .c { display: table-cell )html"
      u8R"html(} .i { width: 30px; height: 20px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 120 200"><div class=a rect="0 0 1)html"
       u8R"html(20 74"><div class=c rect="7 7 106 60"><div class=i rect="7 7 30 20"></div></div>)html"
       u8R"html(</div><div rect="0 74 120 126" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; height: 200px; width: 120px } .a { d)html"
      u8R"html(isplay: table; writing-mode: vertical-lr; width: 70px; flex: 1 0 auto } .c { dis)html"
      u8R"html(play: table-cell } .i { width: 30px; height: 20px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 120 200"><div class=a rect="0 0 7)html"
       u8R"html(0 109.5"><div class=c rect="0 0 70 109.5"><div class=i rect="0 0 30 20"></div></)html"
       u8R"html(div></div><div rect="0 109.5 120 90.5" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; height: 200px; width: 120px } .a { d)html"
      u8R"html(isplay: table; writing-mode: vertical-lr; box-sizing: content-box; border: 3px s)html"
      u8R"html(olid; padding: 4px; width: 70px; flex: 1 0 auto } .c { display: table-cell } .i )html"
      u8R"html({ width: 30px; height: 20px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 120 200"><div class=a rect="0 0 8)html"
       u8R"html(4 116.5"><div class=c rect="7 7 70 102.5"><div class=i rect="7 7 30 20"></div></)html"
       u8R"html(div></div><div rect="0 116.5 120 83.5" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; height: 200px; width: 120px } .a { d)html"
      u8R"html(isplay: table; writing-mode: vertical-lr; ; flex: 1 0 auto } .c { display: table)html"
      u8R"html(-cell } .i { width: 30px; height: 20px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 120 200"><div class=a rect="0 0 1)html"
       u8R"html(20 109.5"><div class=c rect="0 0 120 109.5"><div class=i rect="0 0 30 20"></div>)html"
       u8R"html(</div></div><div rect="0 109.5 120 90.5" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; height: 200px; width: 120px } .a { d)html"
      u8R"html(isplay: table; writing-mode: vertical-lr; box-sizing: content-box; border: 3px s)html"
      u8R"html(olid; padding: 4px; ; flex: 1 0 auto } .c { display: table-cell } .i { width: 30)html"
      u8R"html(px; height: 20px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 120 200"><div class=a rect="0 0 1)html"
       u8R"html(20 116.5"><div class=c rect="7 7 106 102.5"><div class=i rect="7 7 30 20"></div>)html"
       u8R"html(</div></div><div rect="0 116.5 120 83.5" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; height: 200px; width: 120px } .a { d)html"
      u8R"html(isplay: table; height: 150px; flex: 0 1 auto } .c { display: table-cell } .i { w)html"
      u8R"html(idth: 30px; height: 20px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 120 200"><div class=a rect="0 0 1)html"
       u8R"html(20 150"><div class=c rect="0 0 120 150"><div class=i rect="0 0 30 20"></div></di)html"
       u8R"html(v></div><div rect="0 150 120 50" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; height: 200px; width: 120px } .a { d)html"
      u8R"html(isplay: table; box-sizing: content-box; border: 3px solid; padding: 4px; height:)html"
      u8R"html( 150px; flex: 0 1 auto } .c { display: table-cell } .i { width: 30px; height: 20)html"
      u8R"html(px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 120 200"><div class=a rect="0 0 1)html"
       u8R"html(20 164"><div class=c rect="7 7 106 150"><div class=i rect="7 7 30 20"></div></di)html"
       u8R"html(v></div><div rect="0 164 120 36" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; height: 200px; width: 120px } .a { d)html"
      u8R"html(isplay: table; min-height: 80px; flex: 0 1 auto } .c { display: table-cell } .i )html"
      u8R"html({ width: 30px; height: 20px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 120 200"><div class=a rect="0 0 1)html"
       u8R"html(20 80"><div class=c rect="0 0 120 80"><div class=i rect="0 0 30 20"></div></div>)html"
       u8R"html(</div><div rect="0 80 120 120" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; height: 200px; width: 120px } .a { d)html"
      u8R"html(isplay: table; box-sizing: content-box; border: 3px solid; padding: 4px; min-hei)html"
      u8R"html(ght: 80px; flex: 0 1 auto } .c { display: table-cell } .i { width: 30px; height:)html"
      u8R"html( 20px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 120 200"><div class=a rect="0 0 1)html"
       u8R"html(20 94"><div class=c rect="7 7 106 80"><div class=i rect="7 7 30 20"></div></div>)html"
       u8R"html(</div><div rect="0 94 120 106" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; height: 200px; width: 120px } .a { d)html"
      u8R"html(isplay: table; max-height: 60px; flex: 0 1 auto } .c { display: table-cell } .i )html"
      u8R"html({ width: 30px; height: 20px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 120 200"><div class=a rect="0 0 1)html"
       u8R"html(20 20"><div class=c rect="0 0 120 20"><div class=i rect="0 0 30 20"></div></div>)html"
       u8R"html(</div><div rect="0 20 120 180" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; height: 200px; width: 120px } .a { d)html"
      u8R"html(isplay: table; box-sizing: content-box; border: 3px solid; padding: 4px; max-hei)html"
      u8R"html(ght: 60px; flex: 0 1 auto } .c { display: table-cell } .i { width: 30px; height:)html"
      u8R"html( 20px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 120 200"><div class=a rect="0 0 1)html"
       u8R"html(20 34"><div class=c rect="7 7 106 20"><div class=i rect="7 7 30 20"></div></div>)html"
       u8R"html(</div><div rect="0 34 120 166" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; height: 200px; width: 120px } .a { d)html"
      u8R"html(isplay: table; width: 70px; flex: 0 1 auto } .c { display: table-cell } .i { wid)html"
      u8R"html(th: 30px; height: 20px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 120 200"><div class=a rect="0 0 7)html"
       u8R"html(0 20"><div class=c rect="0 0 70 20"><div class=i rect="0 0 30 20"></div></div></)html"
       u8R"html(div><div rect="0 20 120 180" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; height: 200px; width: 120px } .a { d)html"
      u8R"html(isplay: table; box-sizing: content-box; border: 3px solid; padding: 4px; width: )html"
      u8R"html(70px; flex: 0 1 auto } .c { display: table-cell } .i { width: 30px; height: 20px)html"
      u8R"html( })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 120 200"><div class=a rect="0 0 8)html"
       u8R"html(4 34"><div class=c rect="7 7 70 20"><div class=i rect="7 7 30 20"></div></div></)html"
       u8R"html(div><div rect="0 34 120 166" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; height: 200px; width: 120px } .a { d)html"
      u8R"html(isplay: table; ; flex: 0 1 auto } .c { display: table-cell } .i { width: 30px; h)html"
      u8R"html(eight: 20px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 120 200"><div class=a rect="0 0 1)html"
       u8R"html(20 20"><div class=c rect="0 0 120 20"><div class=i rect="0 0 30 20"></div></div>)html"
       u8R"html(</div><div rect="0 20 120 180" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; height: 200px; width: 120px } .a { d)html"
      u8R"html(isplay: table; box-sizing: content-box; border: 3px solid; padding: 4px; ; flex:)html"
      u8R"html( 0 1 auto } .c { display: table-cell } .i { width: 30px; height: 20px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 120 200"><div class=a rect="0 0 1)html"
       u8R"html(20 34"><div class=c rect="7 7 106 20"><div class=i rect="7 7 30 20"></div></div>)html"
       u8R"html(</div><div rect="0 34 120 166" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; height: 200px; width: 120px } .a { d)html"
      u8R"html(isplay: table; writing-mode: vertical-lr; height: 150px; flex: 0 1 auto } .c { d)html"
      u8R"html(isplay: table-cell } .i { width: 30px; height: 20px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 120 200"><div class=a rect="0 0 1)html"
       u8R"html(20 150"><div class=c rect="0 0 120 150"><div class=i rect="0 0 30 20"></div></di)html"
       u8R"html(v></div><div rect="0 150 120 50" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; height: 200px; width: 120px } .a { d)html"
      u8R"html(isplay: table; writing-mode: vertical-lr; box-sizing: content-box; border: 3px s)html"
      u8R"html(olid; padding: 4px; height: 150px; flex: 0 1 auto } .c { display: table-cell } .)html"
      u8R"html(i { width: 30px; height: 20px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 120 200"><div class=a rect="0 0 1)html"
       u8R"html(20 164"><div class=c rect="7 7 106 150"><div class=i rect="7 7 30 20"></div></di)html"
       u8R"html(v></div><div rect="0 164 120 36" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; height: 200px; width: 120px } .a { d)html"
      u8R"html(isplay: table; writing-mode: vertical-lr; min-height: 80px; flex: 0 1 auto } .c )html"
      u8R"html({ display: table-cell } .i { width: 30px; height: 20px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 120 200"><div class=a rect="0 0 1)html"
       u8R"html(20 80"><div class=c rect="0 0 120 80"><div class=i rect="0 0 30 20"></div></div>)html"
       u8R"html(</div><div rect="0 80 120 120" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; height: 200px; width: 120px } .a { d)html"
      u8R"html(isplay: table; writing-mode: vertical-lr; box-sizing: content-box; border: 3px s)html"
      u8R"html(olid; padding: 4px; min-height: 80px; flex: 0 1 auto } .c { display: table-cell )html"
      u8R"html(} .i { width: 30px; height: 20px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 120 200"><div class=a rect="0 0 1)html"
       u8R"html(20 94"><div class=c rect="7 7 106 80"><div class=i rect="7 7 30 20"></div></div>)html"
       u8R"html(</div><div rect="0 94 120 106" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; height: 200px; width: 120px } .a { d)html"
      u8R"html(isplay: table; writing-mode: vertical-lr; max-height: 60px; flex: 0 1 auto } .c )html"
      u8R"html({ display: table-cell } .i { width: 30px; height: 20px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 120 200"><div class=a rect="0 0 1)html"
       u8R"html(20 20"><div class=c rect="0 0 120 20"><div class=i rect="0 0 30 20"></div></div>)html"
       u8R"html(</div><div rect="0 20 120 180" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; height: 200px; width: 120px } .a { d)html"
      u8R"html(isplay: table; writing-mode: vertical-lr; box-sizing: content-box; border: 3px s)html"
      u8R"html(olid; padding: 4px; max-height: 60px; flex: 0 1 auto } .c { display: table-cell )html"
      u8R"html(} .i { width: 30px; height: 20px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 120 200"><div class=a rect="0 0 1)html"
       u8R"html(20 34"><div class=c rect="7 7 106 20"><div class=i rect="7 7 30 20"></div></div>)html"
       u8R"html(</div><div rect="0 34 120 166" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; height: 200px; width: 120px } .a { d)html"
      u8R"html(isplay: table; writing-mode: vertical-lr; width: 70px; flex: 0 1 auto } .c { dis)html"
      u8R"html(play: table-cell } .i { width: 30px; height: 20px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 120 200"><div class=a rect="0 0 7)html"
       u8R"html(0 20"><div class=c rect="0 0 70 20"><div class=i rect="0 0 30 20"></div></div></)html"
       u8R"html(div><div rect="0 20 120 180" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; height: 200px; width: 120px } .a { d)html"
      u8R"html(isplay: table; writing-mode: vertical-lr; box-sizing: content-box; border: 3px s)html"
      u8R"html(olid; padding: 4px; width: 70px; flex: 0 1 auto } .c { display: table-cell } .i )html"
      u8R"html({ width: 30px; height: 20px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 120 200"><div class=a rect="0 0 8)html"
       u8R"html(4 34"><div class=c rect="7 7 70 20"><div class=i rect="7 7 30 20"></div></div></)html"
       u8R"html(div><div rect="0 34 120 166" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; height: 200px; width: 120px } .a { d)html"
      u8R"html(isplay: table; writing-mode: vertical-lr; ; flex: 0 1 auto } .c { display: table)html"
      u8R"html(-cell } .i { width: 30px; height: 20px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 120 200"><div class=a rect="0 0 1)html"
       u8R"html(20 20"><div class=c rect="0 0 120 20"><div class=i rect="0 0 30 20"></div></div>)html"
       u8R"html(</div><div rect="0 20 120 180" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; height: 200px; width: 120px } .a { d)html"
      u8R"html(isplay: table; writing-mode: vertical-lr; box-sizing: content-box; border: 3px s)html"
      u8R"html(olid; padding: 4px; ; flex: 0 1 auto } .c { display: table-cell } .i { width: 30)html"
      u8R"html(px; height: 20px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 120 200"><div class=a rect="0 0 1)html"
       u8R"html(20 34"><div class=c rect="7 7 106 20"><div class=i rect="7 7 30 20"></div></div>)html"
       u8R"html(</div><div rect="0 34 120 166" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; height: 200px; width: 120px } .a { d)html"
      u8R"html(isplay: table; height: 150px; flex: 0 0 100px } .c { display: table-cell } .i { )html"
      u8R"html(width: 30px; height: 20px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 120 200"><div class=a rect="0 0 1)html"
       u8R"html(20 100"><div class=c rect="0 0 120 100"><div class=i rect="0 0 30 20"></div></di)html"
       u8R"html(v></div><div rect="0 100 120 100" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; height: 200px; width: 120px } .a { d)html"
      u8R"html(isplay: table; box-sizing: content-box; border: 3px solid; padding: 4px; height:)html"
      u8R"html( 150px; flex: 0 0 100px } .c { display: table-cell } .i { width: 30px; height: 2)html"
      u8R"html(0px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 120 200"><div class=a rect="0 0 1)html"
       u8R"html(20 114"><div class=c rect="7 7 106 100"><div class=i rect="7 7 30 20"></div></di)html"
       u8R"html(v></div><div rect="0 114 120 86" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; height: 200px; width: 120px } .a { d)html"
      u8R"html(isplay: table; min-height: 80px; flex: 0 0 100px } .c { display: table-cell } .i)html"
      u8R"html( { width: 30px; height: 20px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 120 200"><div class=a rect="0 0 1)html"
       u8R"html(20 100"><div class=c rect="0 0 120 100"><div class=i rect="0 0 30 20"></div></di)html"
       u8R"html(v></div><div rect="0 100 120 100" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; height: 200px; width: 120px } .a { d)html"
      u8R"html(isplay: table; box-sizing: content-box; border: 3px solid; padding: 4px; min-hei)html"
      u8R"html(ght: 80px; flex: 0 0 100px } .c { display: table-cell } .i { width: 30px; height)html"
      u8R"html(: 20px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 120 200"><div class=a rect="0 0 1)html"
       u8R"html(20 114"><div class=c rect="7 7 106 100"><div class=i rect="7 7 30 20"></div></di)html"
       u8R"html(v></div><div rect="0 114 120 86" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; height: 200px; width: 120px } .a { d)html"
      u8R"html(isplay: table; max-height: 60px; flex: 0 0 100px } .c { display: table-cell } .i)html"
      u8R"html( { width: 30px; height: 20px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 120 200"><div class=a rect="0 0 1)html"
       u8R"html(20 60"><div class=c rect="0 0 120 60"><div class=i rect="0 0 30 20"></div></div>)html"
       u8R"html(</div><div rect="0 60 120 140" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; height: 200px; width: 120px } .a { d)html"
      u8R"html(isplay: table; box-sizing: content-box; border: 3px solid; padding: 4px; max-hei)html"
      u8R"html(ght: 60px; flex: 0 0 100px } .c { display: table-cell } .i { width: 30px; height)html"
      u8R"html(: 20px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 120 200"><div class=a rect="0 0 1)html"
       u8R"html(20 74"><div class=c rect="7 7 106 60"><div class=i rect="7 7 30 20"></div></div>)html"
       u8R"html(</div><div rect="0 74 120 126" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; height: 200px; width: 120px } .a { d)html"
      u8R"html(isplay: table; width: 70px; flex: 0 0 100px } .c { display: table-cell } .i { wi)html"
      u8R"html(dth: 30px; height: 20px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 120 200"><div class=a rect="0 0 7)html"
       u8R"html(0 100"><div class=c rect="0 0 70 100"><div class=i rect="0 0 30 20"></div></div>)html"
       u8R"html(</div><div rect="0 100 120 100" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; height: 200px; width: 120px } .a { d)html"
      u8R"html(isplay: table; box-sizing: content-box; border: 3px solid; padding: 4px; width: )html"
      u8R"html(70px; flex: 0 0 100px } .c { display: table-cell } .i { width: 30px; height: 20p)html"
      u8R"html(x })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 120 200"><div class=a rect="0 0 8)html"
       u8R"html(4 114"><div class=c rect="7 7 70 100"><div class=i rect="7 7 30 20"></div></div>)html"
       u8R"html(</div><div rect="0 114 120 86" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; height: 200px; width: 120px } .a { d)html"
      u8R"html(isplay: table; ; flex: 0 0 100px } .c { display: table-cell } .i { width: 30px; )html"
      u8R"html(height: 20px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 120 200"><div class=a rect="0 0 1)html"
       u8R"html(20 100"><div class=c rect="0 0 120 100"><div class=i rect="0 0 30 20"></div></di)html"
       u8R"html(v></div><div rect="0 100 120 100" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; height: 200px; width: 120px } .a { d)html"
      u8R"html(isplay: table; box-sizing: content-box; border: 3px solid; padding: 4px; ; flex:)html"
      u8R"html( 0 0 100px } .c { display: table-cell } .i { width: 30px; height: 20px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 120 200"><div class=a rect="0 0 1)html"
       u8R"html(20 114"><div class=c rect="7 7 106 100"><div class=i rect="7 7 30 20"></div></di)html"
       u8R"html(v></div><div rect="0 114 120 86" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; height: 200px; width: 120px } .a { d)html"
      u8R"html(isplay: table; writing-mode: vertical-lr; height: 150px; flex: 0 0 100px } .c { )html"
      u8R"html(display: table-cell } .i { width: 30px; height: 20px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 120 200"><div class=a rect="0 0 1)html"
       u8R"html(20 100"><div class=c rect="0 0 120 100"><div class=i rect="0 0 30 20"></div></di)html"
       u8R"html(v></div><div rect="0 100 120 100" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; height: 200px; width: 120px } .a { d)html"
      u8R"html(isplay: table; writing-mode: vertical-lr; box-sizing: content-box; border: 3px s)html"
      u8R"html(olid; padding: 4px; height: 150px; flex: 0 0 100px } .c { display: table-cell } )html"
      u8R"html(.i { width: 30px; height: 20px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 120 200"><div class=a rect="0 0 1)html"
       u8R"html(20 114"><div class=c rect="7 7 106 100"><div class=i rect="7 7 30 20"></div></di)html"
       u8R"html(v></div><div rect="0 114 120 86" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; height: 200px; width: 120px } .a { d)html"
      u8R"html(isplay: table; writing-mode: vertical-lr; min-height: 80px; flex: 0 0 100px } .c)html"
      u8R"html( { display: table-cell } .i { width: 30px; height: 20px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 120 200"><div class=a rect="0 0 1)html"
       u8R"html(20 100"><div class=c rect="0 0 120 100"><div class=i rect="0 0 30 20"></div></di)html"
       u8R"html(v></div><div rect="0 100 120 100" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; height: 200px; width: 120px } .a { d)html"
      u8R"html(isplay: table; writing-mode: vertical-lr; box-sizing: content-box; border: 3px s)html"
      u8R"html(olid; padding: 4px; min-height: 80px; flex: 0 0 100px } .c { display: table-cell)html"
      u8R"html( } .i { width: 30px; height: 20px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 120 200"><div class=a rect="0 0 1)html"
       u8R"html(20 114"><div class=c rect="7 7 106 100"><div class=i rect="7 7 30 20"></div></di)html"
       u8R"html(v></div><div rect="0 114 120 86" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; height: 200px; width: 120px } .a { d)html"
      u8R"html(isplay: table; writing-mode: vertical-lr; max-height: 60px; flex: 0 0 100px } .c)html"
      u8R"html( { display: table-cell } .i { width: 30px; height: 20px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 120 200"><div class=a rect="0 0 1)html"
       u8R"html(20 60"><div class=c rect="0 0 120 60"><div class=i rect="0 0 30 20"></div></div>)html"
       u8R"html(</div><div rect="0 60 120 140" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; height: 200px; width: 120px } .a { d)html"
      u8R"html(isplay: table; writing-mode: vertical-lr; box-sizing: content-box; border: 3px s)html"
      u8R"html(olid; padding: 4px; max-height: 60px; flex: 0 0 100px } .c { display: table-cell)html"
      u8R"html( } .i { width: 30px; height: 20px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 120 200"><div class=a rect="0 0 1)html"
       u8R"html(20 74"><div class=c rect="7 7 106 60"><div class=i rect="7 7 30 20"></div></div>)html"
       u8R"html(</div><div rect="0 74 120 126" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; height: 200px; width: 120px } .a { d)html"
      u8R"html(isplay: table; writing-mode: vertical-lr; width: 70px; flex: 0 0 100px } .c { di)html"
      u8R"html(splay: table-cell } .i { width: 30px; height: 20px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 120 200"><div class=a rect="0 0 7)html"
       u8R"html(0 100"><div class=c rect="0 0 70 100"><div class=i rect="0 0 30 20"></div></div>)html"
       u8R"html(</div><div rect="0 100 120 100" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; height: 200px; width: 120px } .a { d)html"
      u8R"html(isplay: table; writing-mode: vertical-lr; box-sizing: content-box; border: 3px s)html"
      u8R"html(olid; padding: 4px; width: 70px; flex: 0 0 100px } .c { display: table-cell } .i)html"
      u8R"html( { width: 30px; height: 20px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 120 200"><div class=a rect="0 0 8)html"
       u8R"html(4 114"><div class=c rect="7 7 70 100"><div class=i rect="7 7 30 20"></div></div>)html"
       u8R"html(</div><div rect="0 114 120 86" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; height: 200px; width: 120px } .a { d)html"
      u8R"html(isplay: table; writing-mode: vertical-lr; ; flex: 0 0 100px } .c { display: tabl)html"
      u8R"html(e-cell } .i { width: 30px; height: 20px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 120 200"><div class=a rect="0 0 1)html"
       u8R"html(20 100"><div class=c rect="0 0 120 100"><div class=i rect="0 0 30 20"></div></di)html"
       u8R"html(v></div><div rect="0 100 120 100" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; height: 200px; width: 120px } .a { d)html"
      u8R"html(isplay: table; writing-mode: vertical-lr; box-sizing: content-box; border: 3px s)html"
      u8R"html(olid; padding: 4px; ; flex: 0 0 100px } .c { display: table-cell } .i { width: 3)html"
      u8R"html(0px; height: 20px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 120 200"><div class=a rect="0 0 1)html"
       u8R"html(20 114"><div class=c rect="7 7 106 100"><div class=i rect="7 7 30 20"></div></di)html"
       u8R"html(v></div><div rect="0 114 120 86" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; height: 200px; width: 120px } .a { d)html"
      u8R"html(isplay: table; height: 150px; flex: 0 0 auto } .c { display: table-cell } .i { w)html"
      u8R"html(idth: 30px; height: 20px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 120 200"><div class=a rect="0 0 1)html"
       u8R"html(20 150"><div class=c rect="0 0 120 150"><div class=i rect="0 0 30 20"></div></di)html"
       u8R"html(v></div><div rect="0 150 120 50" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; height: 200px; width: 120px } .a { d)html"
      u8R"html(isplay: table; box-sizing: content-box; border: 3px solid; padding: 4px; height:)html"
      u8R"html( 150px; flex: 0 0 auto } .c { display: table-cell } .i { width: 30px; height: 20)html"
      u8R"html(px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 120 200"><div class=a rect="0 0 1)html"
       u8R"html(20 164"><div class=c rect="7 7 106 150"><div class=i rect="7 7 30 20"></div></di)html"
       u8R"html(v></div><div rect="0 164 120 36" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; height: 200px; width: 120px } .a { d)html"
      u8R"html(isplay: table; min-height: 80px; flex: 0 0 auto } .c { display: table-cell } .i )html"
      u8R"html({ width: 30px; height: 20px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 120 200"><div class=a rect="0 0 1)html"
       u8R"html(20 80"><div class=c rect="0 0 120 80"><div class=i rect="0 0 30 20"></div></div>)html"
       u8R"html(</div><div rect="0 80 120 120" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; height: 200px; width: 120px } .a { d)html"
      u8R"html(isplay: table; box-sizing: content-box; border: 3px solid; padding: 4px; min-hei)html"
      u8R"html(ght: 80px; flex: 0 0 auto } .c { display: table-cell } .i { width: 30px; height:)html"
      u8R"html( 20px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 120 200"><div class=a rect="0 0 1)html"
       u8R"html(20 94"><div class=c rect="7 7 106 80"><div class=i rect="7 7 30 20"></div></div>)html"
       u8R"html(</div><div rect="0 94 120 106" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; height: 200px; width: 120px } .a { d)html"
      u8R"html(isplay: table; max-height: 60px; flex: 0 0 auto } .c { display: table-cell } .i )html"
      u8R"html({ width: 30px; height: 20px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 120 200"><div class=a rect="0 0 1)html"
       u8R"html(20 20"><div class=c rect="0 0 120 20"><div class=i rect="0 0 30 20"></div></div>)html"
       u8R"html(</div><div rect="0 20 120 180" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; height: 200px; width: 120px } .a { d)html"
      u8R"html(isplay: table; box-sizing: content-box; border: 3px solid; padding: 4px; max-hei)html"
      u8R"html(ght: 60px; flex: 0 0 auto } .c { display: table-cell } .i { width: 30px; height:)html"
      u8R"html( 20px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 120 200"><div class=a rect="0 0 1)html"
       u8R"html(20 34"><div class=c rect="7 7 106 20"><div class=i rect="7 7 30 20"></div></div>)html"
       u8R"html(</div><div rect="0 34 120 166" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; height: 200px; width: 120px } .a { d)html"
      u8R"html(isplay: table; width: 70px; flex: 0 0 auto } .c { display: table-cell } .i { wid)html"
      u8R"html(th: 30px; height: 20px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 120 200"><div class=a rect="0 0 7)html"
       u8R"html(0 20"><div class=c rect="0 0 70 20"><div class=i rect="0 0 30 20"></div></div></)html"
       u8R"html(div><div rect="0 20 120 180" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; height: 200px; width: 120px } .a { d)html"
      u8R"html(isplay: table; box-sizing: content-box; border: 3px solid; padding: 4px; width: )html"
      u8R"html(70px; flex: 0 0 auto } .c { display: table-cell } .i { width: 30px; height: 20px)html"
      u8R"html( })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 120 200"><div class=a rect="0 0 8)html"
       u8R"html(4 34"><div class=c rect="7 7 70 20"><div class=i rect="7 7 30 20"></div></div></)html"
       u8R"html(div><div rect="0 34 120 166" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; height: 200px; width: 120px } .a { d)html"
      u8R"html(isplay: table; ; flex: 0 0 auto } .c { display: table-cell } .i { width: 30px; h)html"
      u8R"html(eight: 20px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 120 200"><div class=a rect="0 0 1)html"
       u8R"html(20 20"><div class=c rect="0 0 120 20"><div class=i rect="0 0 30 20"></div></div>)html"
       u8R"html(</div><div rect="0 20 120 180" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; height: 200px; width: 120px } .a { d)html"
      u8R"html(isplay: table; box-sizing: content-box; border: 3px solid; padding: 4px; ; flex:)html"
      u8R"html( 0 0 auto } .c { display: table-cell } .i { width: 30px; height: 20px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 120 200"><div class=a rect="0 0 1)html"
       u8R"html(20 34"><div class=c rect="7 7 106 20"><div class=i rect="7 7 30 20"></div></div>)html"
       u8R"html(</div><div rect="0 34 120 166" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; height: 200px; width: 120px } .a { d)html"
      u8R"html(isplay: table; writing-mode: vertical-lr; height: 150px; flex: 0 0 auto } .c { d)html"
      u8R"html(isplay: table-cell } .i { width: 30px; height: 20px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 120 200"><div class=a rect="0 0 1)html"
       u8R"html(20 150"><div class=c rect="0 0 120 150"><div class=i rect="0 0 30 20"></div></di)html"
       u8R"html(v></div><div rect="0 150 120 50" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; height: 200px; width: 120px } .a { d)html"
      u8R"html(isplay: table; writing-mode: vertical-lr; box-sizing: content-box; border: 3px s)html"
      u8R"html(olid; padding: 4px; height: 150px; flex: 0 0 auto } .c { display: table-cell } .)html"
      u8R"html(i { width: 30px; height: 20px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 120 200"><div class=a rect="0 0 1)html"
       u8R"html(20 164"><div class=c rect="7 7 106 150"><div class=i rect="7 7 30 20"></div></di)html"
       u8R"html(v></div><div rect="0 164 120 36" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; height: 200px; width: 120px } .a { d)html"
      u8R"html(isplay: table; writing-mode: vertical-lr; min-height: 80px; flex: 0 0 auto } .c )html"
      u8R"html({ display: table-cell } .i { width: 30px; height: 20px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 120 200"><div class=a rect="0 0 1)html"
       u8R"html(20 80"><div class=c rect="0 0 120 80"><div class=i rect="0 0 30 20"></div></div>)html"
       u8R"html(</div><div rect="0 80 120 120" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; height: 200px; width: 120px } .a { d)html"
      u8R"html(isplay: table; writing-mode: vertical-lr; box-sizing: content-box; border: 3px s)html"
      u8R"html(olid; padding: 4px; min-height: 80px; flex: 0 0 auto } .c { display: table-cell )html"
      u8R"html(} .i { width: 30px; height: 20px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 120 200"><div class=a rect="0 0 1)html"
       u8R"html(20 94"><div class=c rect="7 7 106 80"><div class=i rect="7 7 30 20"></div></div>)html"
       u8R"html(</div><div rect="0 94 120 106" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; height: 200px; width: 120px } .a { d)html"
      u8R"html(isplay: table; writing-mode: vertical-lr; max-height: 60px; flex: 0 0 auto } .c )html"
      u8R"html({ display: table-cell } .i { width: 30px; height: 20px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 120 200"><div class=a rect="0 0 1)html"
       u8R"html(20 20"><div class=c rect="0 0 120 20"><div class=i rect="0 0 30 20"></div></div>)html"
       u8R"html(</div><div rect="0 20 120 180" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; height: 200px; width: 120px } .a { d)html"
      u8R"html(isplay: table; writing-mode: vertical-lr; box-sizing: content-box; border: 3px s)html"
      u8R"html(olid; padding: 4px; max-height: 60px; flex: 0 0 auto } .c { display: table-cell )html"
      u8R"html(} .i { width: 30px; height: 20px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 120 200"><div class=a rect="0 0 1)html"
       u8R"html(20 34"><div class=c rect="7 7 106 20"><div class=i rect="7 7 30 20"></div></div>)html"
       u8R"html(</div><div rect="0 34 120 166" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; height: 200px; width: 120px } .a { d)html"
      u8R"html(isplay: table; writing-mode: vertical-lr; width: 70px; flex: 0 0 auto } .c { dis)html"
      u8R"html(play: table-cell } .i { width: 30px; height: 20px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 120 200"><div class=a rect="0 0 7)html"
       u8R"html(0 20"><div class=c rect="0 0 70 20"><div class=i rect="0 0 30 20"></div></div></)html"
       u8R"html(div><div rect="0 20 120 180" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; height: 200px; width: 120px } .a { d)html"
      u8R"html(isplay: table; writing-mode: vertical-lr; box-sizing: content-box; border: 3px s)html"
      u8R"html(olid; padding: 4px; width: 70px; flex: 0 0 auto } .c { display: table-cell } .i )html"
      u8R"html({ width: 30px; height: 20px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 120 200"><div class=a rect="0 0 8)html"
       u8R"html(4 34"><div class=c rect="7 7 70 20"><div class=i rect="7 7 30 20"></div></div></)html"
       u8R"html(div><div rect="0 34 120 166" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; height: 200px; width: 120px } .a { d)html"
      u8R"html(isplay: table; writing-mode: vertical-lr; ; flex: 0 0 auto } .c { display: table)html"
      u8R"html(-cell } .i { width: 30px; height: 20px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 120 200"><div class=a rect="0 0 1)html"
       u8R"html(20 20"><div class=c rect="0 0 120 20"><div class=i rect="0 0 30 20"></div></div>)html"
       u8R"html(</div><div rect="0 20 120 180" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; height: 200px; width: 120px } .a { d)html"
      u8R"html(isplay: table; writing-mode: vertical-lr; box-sizing: content-box; border: 3px s)html"
      u8R"html(olid; padding: 4px; ; flex: 0 0 auto } .c { display: table-cell } .i { width: 30)html"
      u8R"html(px; height: 20px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 120 200"><div class=a rect="0 0 1)html"
       u8R"html(20 34"><div class=c rect="7 7 106 20"><div class=i rect="7 7 30 20"></div></div>)html"
       u8R"html(</div><div rect="0 34 120 166" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column } .a { display: table; box-sizing: co)html"
      u8R"html(ntent-box; border: 10px solid; width: 80px; flex: 0 0 50px } .k { display: table)html"
      u8R"html(-caption; height: 10px; border: 10px solid })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 800 100"><div class=a rect="0 0 1)html"
       u8R"html(00 100"><div class=k rect="0 0 100 30"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; height: 100px } .a { display: table; writing-mode: vertical-)html"
      u8R"html(lr; width: 500px; flex: 0 0 100px })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 800 100"><div class=a rect="0 0 1)html"
       u8R"html(00 100"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; height: 100px } .a { display: table; width: 500px; flex: 0 0)html"
      u8R"html( 100px })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 800 100"><div class=a rect="0 0 1)html"
       u8R"html(00 100"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; width: 50px } .a { display: table } )html"
      u8R"html(.c { display: table-cell } .i { width: 100px; height: 100px })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 50 100"><div class=a rect="0 0 10)html"
       u8R"html(0 100"><div class=c rect="0 0 100 100"><div class=i rect="0 0 100 100"></div></d)html"
       u8R"html(iv></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; width: 100px } .a { display: table; )html"
      u8R"html(width: 100px; height: 500px; flex: 0 0 100px })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 100 100"><div class=a rect="0 0 1)html"
       u8R"html(00 100"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; width: 50px; align-items: stretch } )html"
      u8R"html(.a { display: table; border: 2px solid } .c { display: table-cell } .i { width: )html"
      u8R"html(100px; height: 10px })html",
      {u8R"html(<div rect="0 0 800 14"><div class=g rect="0 0 50 14"><div class=a rect="0 0 104 )html"
       u8R"html(14"><div class=c rect="2 2 100 10"><div class=i rect="2 2 100 10"></div></div></)html"
       u8R"html(div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; width: 50px; align-items: flex-start)html"
      u8R"html( } .a { display: table; border: 2px solid } .c { display: table-cell } .i { widt)html"
      u8R"html(h: 100px; height: 10px })html",
      {u8R"html(<div rect="0 0 800 14"><div class=g rect="0 0 50 14"><div class=a rect="0 0 104 )html"
       u8R"html(14"><div class=c rect="2 2 100 10"><div class=i rect="2 2 100 10"></div></div></)html"
       u8R"html(div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; width: 50px; align-items: center } .)html"
      u8R"html(a { display: table; border: 2px solid } .c { display: table-cell } .i { width: 1)html"
      u8R"html(00px; height: 10px })html",
      {u8R"html(<div rect="0 0 800 14"><div class=g rect="0 0 50 14"><div class=a rect="-27 0 10)html"
       u8R"html(4 14"><div class=c rect="-25 2 100 10"><div class=i rect="-25 2 100 10"></div></)html"
       u8R"html(div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; width: auto; align-items: stretch } )html"
      u8R"html(.a { display: table; border: 2px solid } .c { display: table-cell } .i { width: )html"
      u8R"html(100px; height: 10px })html",
      {u8R"html(<div rect="0 0 800 14"><div class=g rect="0 0 800 14"><div class=a rect="0 0 800)html"
       u8R"html( 14"><div class=c rect="2 2 796 10"><div class=i rect="2 2 100 10"></div></div><)html"
       u8R"html(/div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; width: auto; align-items: flex-start)html"
      u8R"html( } .a { display: table; border: 2px solid } .c { display: table-cell } .i { widt)html"
      u8R"html(h: 100px; height: 10px })html",
      {u8R"html(<div rect="0 0 800 14"><div class=g rect="0 0 800 14"><div class=a rect="0 0 104)html"
       u8R"html( 14"><div class=c rect="2 2 100 10"><div class=i rect="2 2 100 10"></div></div><)html"
       u8R"html(/div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; width: auto; align-items: center } .)html"
      u8R"html(a { display: table; border: 2px solid } .c { display: table-cell } .i { width: 1)html"
      u8R"html(00px; height: 10px })html",
      {u8R"html(<div rect="0 0 800 14"><div class=g rect="0 0 800 14"><div class=a rect="348 0 1)html"
       u8R"html(04 14"><div class=c rect="350 2 100 10"><div class=i rect="350 2 100 10"></div><)html"
       u8R"html(/div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; width: 150px; align-items: stretch })html"
      u8R"html( .a { display: table; border: 2px solid } .c { display: table-cell } .i { width:)html"
      u8R"html( 100px; height: 10px })html",
      {u8R"html(<div rect="0 0 800 14"><div class=g rect="0 0 150 14"><div class=a rect="0 0 150)html"
       u8R"html( 14"><div class=c rect="2 2 146 10"><div class=i rect="2 2 100 10"></div></div><)html"
       u8R"html(/div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; width: 150px; align-items: flex-star)html"
      u8R"html(t } .a { display: table; border: 2px solid } .c { display: table-cell } .i { wid)html"
      u8R"html(th: 100px; height: 10px })html",
      {u8R"html(<div rect="0 0 800 14"><div class=g rect="0 0 150 14"><div class=a rect="0 0 104)html"
       u8R"html( 14"><div class=c rect="2 2 100 10"><div class=i rect="2 2 100 10"></div></div><)html"
       u8R"html(/div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; width: 150px; align-items: center } )html"
      u8R"html(.a { display: table; border: 2px solid } .c { display: table-cell } .i { width: )html"
      u8R"html(100px; height: 10px })html",
      {u8R"html(<div rect="0 0 800 14"><div class=g rect="0 0 150 14"><div class=a rect="23 0 10)html"
       u8R"html(4 14"><div class=c rect="25 2 100 10"><div class=i rect="25 2 100 10"></div></di)html"
       u8R"html(v></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; height: 100px; width: 300px } .a { display: table; writing-m)html"
      u8R"html(ode: vertical-lr; width: 50px; flex: 0 0 100px } .i { width: 30px; height: 20px )html"
      u8R"html(})html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 300 100"><div class=a rect="0 0 1)html"
       u8R"html(00 100"><div class=i rect="0 0 30 20"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; height: 100px; width: 300px } .a { display: table; writing-m)html"
      u8R"html(ode: vertical-lr; ; flex: 0 0 100px } .i { width: 30px; height: 20px })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 300 100"><div class=a rect="0 0 1)html"
       u8R"html(00 100"><div class=i rect="0 0 30 20"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; height: 100px; width: 300px } .a { display: table; writing-m)html"
      u8R"html(ode: vertical-lr; min-width: 80px; flex: 0 0 100px } .i { width: 30px; height: 2)html"
      u8R"html(0px })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 300 100"><div class=a rect="0 0 1)html"
       u8R"html(00 100"><div class=i rect="0 0 30 20"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; height: 100px; width: 300px } .a { display: table; writing-m)html"
      u8R"html(ode: vertical-lr; width: 500px; flex: 1 0 auto } .i { width: 30px; height: 20px )html"
      u8R"html(})html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 300 100"><div class=a rect="0 0 5)html"
       u8R"html(00 100"><div class=i rect="0 0 30 20"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; height: 100px; width: 300px } .a { display: table; writing-m)html"
      u8R"html(ode: vertical-lr; width: 50px; flex: 1 0 auto } .i { width: 30px; height: 20px })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 300 100"><div class=a rect="0 0 3)html"
       u8R"html(00 100"><div class=i rect="0 0 30 20"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; height: 100px; width: 300px } .a { display: table; writing-m)html"
      u8R"html(ode: vertical-lr; ; flex: 1 0 auto } .i { width: 30px; height: 20px })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 300 100"><div class=a rect="0 0 3)html"
       u8R"html(00 100"><div class=i rect="0 0 30 20"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; height: 100px; width: 300px } .a { display: table; writing-m)html"
      u8R"html(ode: vertical-lr; min-width: 80px; flex: 1 0 auto } .i { width: 30px; height: 20)html"
      u8R"html(px })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 300 100"><div class=a rect="0 0 3)html"
       u8R"html(00 100"><div class=i rect="0 0 30 20"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; height: 100px; width: 300px } .a { display: table; writing-m)html"
      u8R"html(ode: vertical-lr; width: 50px; flex: 0 1 auto } .i { width: 30px; height: 20px })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 300 100"><div class=a rect="0 0 5)html"
       u8R"html(0 100"><div class=i rect="0 0 30 20"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; height: 100px; width: 300px } .a { display: table; writing-m)html"
      u8R"html(ode: vertical-lr; ; flex: 0 1 auto } .i { width: 30px; height: 20px })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 300 100"><div class=a rect="0 0 3)html"
       u8R"html(0 100"><div class=i rect="0 0 30 20"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; height: 100px; width: 300px } .a { display: table; writing-m)html"
      u8R"html(ode: vertical-lr; min-width: 80px; flex: 0 1 auto } .i { width: 30px; height: 20)html"
      u8R"html(px })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 300 100"><div class=a rect="0 0 8)html"
       u8R"html(0 100"><div class=i rect="0 0 30 20"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; height: 100px; width: 300px } .a { display: table; writing-m)html"
      u8R"html(ode: vertical-lr; width: 50px; flex: 1 1 0 } .i { width: 30px; height: 20px })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 300 100"><div class=a rect="0 0 3)html"
       u8R"html(00 100"><div class=i rect="0 0 30 20"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; height: 100px; width: 300px } .a { display: table; writing-m)html"
      u8R"html(ode: vertical-lr; ; flex: 1 1 0 } .i { width: 30px; height: 20px })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 300 100"><div class=a rect="0 0 3)html"
       u8R"html(00 100"><div class=i rect="0 0 30 20"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; height: 100px; width: 300px } .a { display: table; writing-m)html"
      u8R"html(ode: vertical-lr; min-width: 80px; flex: 1 1 0 } .i { width: 30px; height: 20px )html"
      u8R"html(})html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 300 100"><div class=a rect="0 0 3)html"
       u8R"html(00 100"><div class=i rect="0 0 30 20"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; height: 100px } .a { display: table; writing-mode: vertical-)html"
      u8R"html(lr } .a { width: 500px; flex: 0 0 100px })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 800 100"><div class=a rect="0 0 1)html"
       u8R"html(00 100"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; height: 100px } .a { display: table; writing-mode: vertical-)html"
      u8R"html(lr } .a { width: 500px; flex: 0 0 auto })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 800 100"><div class=a rect="0 0 5)html"
       u8R"html(00 100"></div></div></div>)html",
       u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 800 100"><div class=a rect="0 0 5)html"
       u8R"html(00 100"><div rect="0 0 30 20" style='width:30px;height:20px'></div></div></div><)html"
       u8R"html(/div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; height: 100px } .a { display: table; writing-mode: vertical-)html"
      u8R"html(lr } .a { width: 500px; flex: 0 0 100px; min-width: 0 })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 800 100"><div class=a rect="0 0 1)html"
       u8R"html(00 100"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; height: 100px } .a { display: table; writing-mode: vertical-)html"
      u8R"html(lr } .g { width: 300px } .a { width: 500px; flex: 0 0 100px })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 300 100"><div class=a rect="0 0 1)html"
       u8R"html(00 100"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; height: 100px } .a { display: table; writing-mode: vertical-)html"
      u8R"html(lr } .a { width: 500px; flex: 0 0 100px; align-self: start })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 800 100"><div class=a rect="0 0 1)html"
       u8R"html(00 0"></div></div></div>)html"});
    // One in an orthogonal flow does too, where Chrome keeps it as wide as its style says if it has content.
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; height: 100px; width: 300px } .a { display: table; writing-m)html"
      u8R"html(ode: vertical-lr; width: 500px; flex: 0 0 100px } .i { width: 30px; height: 20px)html"
      u8R"html( })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 300 100"><div class=a rect="0 0 1)html"
       u8R"html(00 100"><div class=i rect="0 0 30 20"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; height: 100px; width: 300px } .a { display: table; writing-m)html"
      u8R"html(ode: vertical-lr; width: 500px; flex: 0 1 auto } .i { width: 30px; height: 20px )html"
      u8R"html(})html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 300 100"><div class=a rect="0 0 3)html"
       u8R"html(00 100"><div class=i rect="0 0 30 20"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; height: 100px; width: 300px } .a { display: table; writing-m)html"
      u8R"html(ode: vertical-lr; width: 500px; flex: 1 1 0 } .i { width: 30px; height: 20px })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 300 100"><div class=a rect="0 0 3)html"
       u8R"html(00 100"><div class=i rect="0 0 30 20"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; height: 100px } .a { display: table; writing-mode: vertical-)html"
      u8R"html(lr } .a { width: 500px; flex: 0 0 100px })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 800 100"><div class=a rect="0 0 1)html"
       u8R"html(00 100"><div rect="0 0 30 20" style='width:30px;height:20px'></div></div></div><)html"
       u8R"html(/div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; height: 100px } .a { display: table; writing-mode: vertical-)html"
      u8R"html(lr } .a { width: 500px; flex: 0 0 100px; min-width: 0 })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 800 100"><div class=a rect="0 0 1)html"
       u8R"html(00 100"><div rect="0 0 30 20" style='width:30px;height:20px'></div></div></div><)html"
       u8R"html(/div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; height: 100px } .a { display: table; writing-mode: vertical-)html"
      u8R"html(lr } .g { width: 300px } .a { width: 500px; flex: 0 0 100px })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 300 100"><div class=a rect="0 0 1)html"
       u8R"html(00 100"><div rect="0 0 30 20" style='width:30px;height:20px'></div></div></div><)html"
       u8R"html(/div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; height: 100px } .a { display: table; writing-mode: vertical-)html"
      u8R"html(lr } .a { width: 500px; flex: 0 0 100px; align-self: start })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 800 100"><div class=a rect="0 0 1)html"
       u8R"html(00 20"><div rect="0 0 30 20" style='width:30px;height:20px'></div></div></div></)html"
       u8R"html(div>)html"});
  }

  TEST_CASE("BlockLayout: flex items with ratios in columns",
            "[Layout][BlockLayout][css-flexbox-1:algo-main-item]")
  {
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; width: 200px; align-items: flex-star)html"
      u8R"html(t } .a { min-height: 100px; flex: 1 0 auto })html",
      {u8R"html(<div rect="0 0 800 201"><div class=g rect="0 0 200 201"><svg class=a rect="0 0 2)html"
       u8R"html(00 200" viewBox='0 0 1 1'></svg><div rect="0 200 0 1" style='flex:1 0 1px'></div)html"
       u8R"html(></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: row; width: 200px; align-items: flex-start })html"
      u8R"html( .a { aspect-ratio: 1 / 1; min-height: 100px; flex: 1 0 auto })html",
      {u8R"html(<div rect="0 0 800 149.5"><div class=g rect="0 0 200 149.5"><div class=a rect="0)html"
       u8R"html( 0 149.5 149.5"></div><div rect="149.5 0 50.5 0" style='flex:1 0 1px'></div></di)html"
       u8R"html(v></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; width: 200px; height: 200px; align-i)html"
      u8R"html(tems: flex-start } .a { max-width: 100px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 200 200"><svg class=a rect="0 0 1)html"
       u8R"html(00 100" viewBox='0 0 1 1'></svg><div rect="0 100 0 100" style='flex:1 0 1px'></d)html"
       u8R"html(iv></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: row; width: 200px; height: 200px; align-item)html"
      u8R"html(s: flex-start } .a { aspect-ratio: 1 / 1; max-width: 100px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 200 200"><div class=a rect="0 0 0)html"
       u8R"html( 0"></div><div rect="0 0 200 0" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: row; width: 200px; align-items: flex-start })html"
      u8R"html( .a { max-width: 100px })html",
      {u8R"html(<div rect="0 0 800 100"><div class=g rect="0 0 200 100"><svg class=a rect="0 0 1)html"
       u8R"html(00 100" viewBox='0 0 1 1'></svg><div rect="100 0 100 0" style='flex:1 0 1px'></d)html"
       u8R"html(iv></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; width: 200px; align-items: flex-star)html"
      u8R"html(t } .a { aspect-ratio: 1 / 1; min-height: 90px })html",
      {u8R"html(<div rect="0 0 800 91"><div class=g rect="0 0 200 91"><div class=a rect="0 0 90 )html"
       u8R"html(90"></div><div rect="0 90 0 1" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: row; width: 200px; height: 200px; align-item)html"
      u8R"html(s: flex-start } .a { min-height: 90px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 200 200"><svg class=a rect="0 0 1)html"
       u8R"html(99 199" viewBox='0 0 1 1'></svg><div rect="199 0 1 0" style='flex:1 0 1px'></div)html"
       u8R"html(></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; width: 200px; height: 200px; align-i)html"
      u8R"html(tems: flex-start } .a { aspect-ratio: 1 / 1; height: 80px; max-height: 60px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 200 200"><div class=a rect="0 0 6)html"
       u8R"html(0 60"></div><div rect="0 60 0 140" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; width: 200px; align-items: flex-star)html"
      u8R"html(t } .a { height: 80px; max-height: 60px })html",
      {u8R"html(<div rect="0 0 800 61"><div class=g rect="0 0 200 61"><svg class=a rect="0 0 60 )html"
       u8R"html(60" viewBox='0 0 1 1'></svg><div rect="0 60 0 1" style='flex:1 0 1px'></div></di)html"
       u8R"html(v></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: row; width: 200px; align-items: flex-start })html"
      u8R"html( .a { aspect-ratio: 1 / 1; height: 80px; max-height: 60px })html",
      {u8R"html(<div rect="0 0 800 60"><div class=g rect="0 0 200 60"><div class=a rect="0 0 60 )html"
       u8R"html(60"></div><div rect="60 0 140 0" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; width: 200px; height: 200px; align-i)html"
      u8R"html(tems: flex-start } .a { min-width: 70px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 200 200"><svg class=a rect="0 0 1)html"
       u8R"html(99 199" viewBox='0 0 1 1'></svg><div rect="0 199 0 1" style='flex:1 0 1px'></div)html"
       u8R"html(></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: row; width: 200px; height: 200px; align-item)html"
      u8R"html(s: flex-start } .a { aspect-ratio: 1 / 1; min-width: 70px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 200 200"><div class=a rect="0 0 7)html"
       u8R"html(0 70"></div><div rect="70 0 130 0" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: row; width: 200px; align-items: flex-start })html"
      u8R"html( .a { min-width: 70px })html",
      {u8R"html(<div rect="0 0 800 199"><div class=g rect="0 0 200 199"><svg class=a rect="0 0 1)html"
       u8R"html(99 199" viewBox='0 0 1 1'></svg><div rect="199 0 1 0" style='flex:1 0 1px'></div)html"
       u8R"html(></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; width: 200px; align-items: flex-star)html"
      u8R"html(t } .a { aspect-ratio: 1 / 1; flex: 0 0 60px })html",
      {u8R"html(<div rect="0 0 800 61"><div class=g rect="0 0 200 61"><div class=a rect="0 0 60 )html"
       u8R"html(60"></div><div rect="0 60 0 1" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: row; width: 200px; height: 200px; align-item)html"
      u8R"html(s: flex-start } .a { flex: 0 0 60px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 200 200"><svg class=a rect="0 0 6)html"
       u8R"html(0 60" viewBox='0 0 1 1'></svg><div rect="60 0 140 0" style='flex:1 0 1px'></div>)html"
       u8R"html(</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; width: 200px; height: 200px; align-i)html"
      u8R"html(tems: flex-start } .a { aspect-ratio: 1 / 1; flex: 1 1 0; min-height: 0 })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 200 200"><div class=a rect="0 0 9)html"
       u8R"html(9.5 99.5"></div><div rect="0 99.5 0 100.5" style='flex:1 0 1px'></div></div></di)html"
       u8R"html(v>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; width: 200px; align-items: flex-star)html"
      u8R"html(t } .a { flex: 1 1 0; min-height: 0 })html",
      {u8R"html(<div rect="0 0 800 1"><div class=g rect="0 0 200 1"><svg class=a rect="0 0 0 0" )html"
       u8R"html(viewBox='0 0 1 1'></svg><div rect="0 0 0 1" style='flex:1 0 1px'></div></div></d)html"
       u8R"html(iv>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: row; width: 200px; align-items: flex-start })html"
      u8R"html( .a { aspect-ratio: 1 / 1; flex: 1 1 0; min-height: 0 })html",
      {u8R"html(<div rect="0 0 800 99.5"><div class=g rect="0 0 200 99.5"><div class=a rect="0 0)html"
       u8R"html( 99.5 99.5"></div><div rect="99.5 0 100.5 0" style='flex:1 0 1px'></div></div></)html"
       u8R"html(div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; width: 200px; height: 200px; align-i)html"
      u8R"html(tems: flex-start } .a { max-height: 40px; padding: 5px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 200 200"><svg class=a rect="0 0 5)html"
       u8R"html(0 50" viewBox='0 0 1 1'></svg><div rect="0 50 0 150" style='flex:1 0 1px'></div>)html"
       u8R"html(</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: row; width: 200px; height: 200px; align-item)html"
      u8R"html(s: flex-start } .a { aspect-ratio: 1 / 1; max-height: 40px; padding: 5px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 200 200"><div class=a rect="0 0 1)html"
       u8R"html(0 10"></div><div rect="10 0 190 0" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: row; width: 200px; align-items: flex-start })html"
      u8R"html( .a { max-height: 40px; padding: 5px })html",
      {u8R"html(<div rect="0 0 800 50"><div class=g rect="0 0 200 50"><svg class=a rect="0 0 50 )html"
       u8R"html(50" viewBox='0 0 1 1'></svg><div rect="50 0 150 0" style='flex:1 0 1px'></div></)html"
       u8R"html(div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; width: 200px; align-items: stretch })html"
      u8R"html( .a { aspect-ratio: 1 / 1; min-height: 100px; flex: 1 0 auto })html",
      {u8R"html(<div rect="0 0 800 201"><div class=g rect="0 0 200 201"><div class=a rect="0 0 2)html"
       u8R"html(00 200"></div><div rect="0 200 200 1" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: row; width: 200px; height: 200px; align-item)html"
      u8R"html(s: stretch } .a { min-height: 100px; flex: 1 0 auto })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 200 200"><svg class=a rect="0 0 2)html"
       u8R"html(00 200" viewBox='0 0 1 1'></svg><div rect="200 0 1 200" style='flex:1 0 1px'></d)html"
       u8R"html(iv></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; width: 200px; height: 200px; align-i)html"
      u8R"html(tems: stretch } .a { aspect-ratio: 1 / 1; max-width: 100px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 200 200"><div class=a rect="0 0 1)html"
       u8R"html(00 100"></div><div rect="0 100 200 100" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; width: 200px; align-items: stretch })html"
      u8R"html( .a { max-width: 100px })html",
      {u8R"html(<div rect="0 0 800 101"><div class=g rect="0 0 200 101"><svg class=a rect="0 0 1)html"
       u8R"html(00 100" viewBox='0 0 1 1'></svg><div rect="0 100 200 1" style='flex:1 0 1px'></d)html"
       u8R"html(iv></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: row; width: 200px; align-items: stretch } .a)html"
      u8R"html( { aspect-ratio: 1 / 1; max-width: 100px })html",
      {u8R"html(<div rect="0 0 800 0"><div class=g rect="0 0 200 0"><div class=a rect="0 0 0 0">)html"
       u8R"html(</div><div rect="0 0 200 0" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; width: 200px; height: 200px; align-i)html"
      u8R"html(tems: stretch } .a { min-height: 90px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 200 200"><svg class=a rect="0 0 2)html"
       u8R"html(00 199" viewBox='0 0 1 1'></svg><div rect="0 199 200 1" style='flex:1 0 1px'></d)html"
       u8R"html(iv></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: row; width: 200px; height: 200px; align-item)html"
      u8R"html(s: stretch } .a { aspect-ratio: 1 / 1; min-height: 90px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 200 200"><div class=a rect="0 0 2)html"
       u8R"html(00 200"></div><div rect="200 0 1 200" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: row; width: 200px; align-items: stretch } .a)html"
      u8R"html( { min-height: 90px })html",
      {u8R"html(<div rect="0 0 800 199"><div class=g rect="0 0 200 199"><svg class=a rect="0 0 1)html"
       u8R"html(99 199" viewBox='0 0 1 1'></svg><div rect="199 0 1 199" style='flex:1 0 1px'></d)html"
       u8R"html(iv></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; width: 200px; align-items: stretch })html"
      u8R"html( .a { aspect-ratio: 1 / 1; height: 80px; max-height: 60px })html",
      {u8R"html(<div rect="0 0 800 61"><div class=g rect="0 0 200 61"><div class=a rect="0 0 200)html"
       u8R"html( 60"></div><div rect="0 60 200 1" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: row; width: 200px; height: 200px; align-item)html"
      u8R"html(s: stretch } .a { height: 80px; max-height: 60px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 200 200"><svg class=a rect="0 0 6)html"
       u8R"html(0 60" viewBox='0 0 1 1'></svg><div rect="60 0 140 200" style='flex:1 0 1px'></di)html"
       u8R"html(v></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; width: 200px; height: 200px; align-i)html"
      u8R"html(tems: stretch } .a { aspect-ratio: 1 / 1; min-width: 70px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 200 200"><div class=a rect="0 0 2)html"
       u8R"html(00 200"></div><div rect="0 200 200 1" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; width: 200px; align-items: stretch })html"
      u8R"html( .a { min-width: 70px })html",
      {u8R"html(<div rect="0 0 800 201"><div class=g rect="0 0 200 201"><svg class=a rect="0 0 2)html"
       u8R"html(00 200" viewBox='0 0 1 1'></svg><div rect="0 200 200 1" style='flex:1 0 1px'></d)html"
       u8R"html(iv></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: row; width: 200px; align-items: stretch } .a)html"
      u8R"html( { aspect-ratio: 1 / 1; min-width: 70px })html",
      {u8R"html(<div rect="0 0 800 70"><div class=g rect="0 0 200 70"><div class=a rect="0 0 70 )html"
       u8R"html(70"></div><div rect="70 0 130 70" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; width: 200px; height: 200px; align-i)html"
      u8R"html(tems: stretch } .a { flex: 0 0 60px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 200 200"><svg class=a rect="0 0 2)html"
       u8R"html(00 60" viewBox='0 0 1 1'></svg><div rect="0 60 200 140" style='flex:1 0 1px'></d)html"
       u8R"html(iv></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: row; width: 200px; height: 200px; align-item)html"
      u8R"html(s: stretch } .a { aspect-ratio: 1 / 1; flex: 0 0 60px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 200 200"><div class=a rect="0 0 2)html"
       u8R"html(00 200"></div><div rect="200 0 1 200" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: row; width: 200px; align-items: stretch } .a)html"
      u8R"html( { flex: 0 0 60px })html",
      {u8R"html(<div rect="0 0 800 60"><div class=g rect="0 0 200 60"><svg class=a rect="0 0 60 )html"
       u8R"html(60" viewBox='0 0 1 1'></svg><div rect="60 0 140 60" style='flex:1 0 1px'></div><)html"
       u8R"html(/div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; width: 200px; align-items: stretch })html"
      u8R"html( .a { aspect-ratio: 1 / 1; flex: 1 1 0; min-height: 0 })html",
      {u8R"html(<div rect="0 0 800 1"><div class=g rect="0 0 200 1"><div class=a rect="0 0 200 0)html"
       u8R"html("></div><div rect="0 0 200 1" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: row; width: 200px; height: 200px; align-item)html"
      u8R"html(s: stretch } .a { flex: 1 1 0; min-height: 0 })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 200 200"><svg class=a rect="0 0 9)html"
       u8R"html(9.5 200" viewBox='0 0 1 1'></svg><div rect="99.5 0 100.5 200" style='flex:1 0 1p)html"
       u8R"html(x'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; width: 200px; height: 200px; align-i)html"
      u8R"html(tems: stretch } .a { aspect-ratio: 1 / 1; max-height: 40px; padding: 5px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 200 200"><div class=a rect="0 0 2)html"
       u8R"html(00 50"></div><div rect="0 50 200 150" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; width: 200px; align-items: stretch })html"
      u8R"html( .a { max-height: 40px; padding: 5px })html",
      {u8R"html(<div rect="0 0 800 51"><div class=g rect="0 0 200 51"><svg class=a rect="0 0 200)html"
       u8R"html( 50" viewBox='0 0 1 1'></svg><div rect="0 50 200 1" style='flex:1 0 1px'></div><)html"
       u8R"html(/div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: row; width: 200px; align-items: stretch } .a)html"
      u8R"html( { aspect-ratio: 1 / 1; max-height: 40px; padding: 5px })html",
      {u8R"html(<div rect="0 0 800 10"><div class=g rect="0 0 200 10"><div class=a rect="0 0 10 )html"
       u8R"html(10"></div><div rect="10 0 190 10" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; width: 200px; height: 200px; align-i)html"
      u8R"html(tems: center } .a { min-height: 100px; flex: 1 0 auto })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 200 200"><svg class=a rect="0 0 2)html"
       u8R"html(00 200" viewBox='0 0 1 1'></svg><div rect="100 200 0 1" style='flex:1 0 1px'></d)html"
       u8R"html(iv></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: row; width: 200px; height: 200px; align-item)html"
      u8R"html(s: center } .a { aspect-ratio: 1 / 1; min-height: 100px; flex: 1 0 auto })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 200 200"><div class=a rect="0 25.)html"
       u8R"html(25 149.5 149.5"></div><div rect="149.5 100 50.5 0" style='flex:1 0 1px'></div></)html"
       u8R"html(div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: row; width: 200px; align-items: center } .a )html"
      u8R"html({ min-height: 100px; flex: 1 0 auto })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 200 200"><svg class=a rect="0 0 2)html"
       u8R"html(00 200" viewBox='0 0 1 1'></svg><div rect="200 100 1 0" style='flex:1 0 1px'></d)html"
       u8R"html(iv></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; width: 200px; align-items: center } )html"
      u8R"html(.a { aspect-ratio: 1 / 1; max-width: 100px })html",
      {u8R"html(<div rect="0 0 800 1"><div class=g rect="0 0 200 1"><div class=a rect="100 0 0 0)html"
       u8R"html("></div><div rect="100 0 0 1" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: row; width: 200px; height: 200px; align-item)html"
      u8R"html(s: center } .a { max-width: 100px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 200 200"><svg class=a rect="0 50 )html"
       u8R"html(100 100" viewBox='0 0 1 1'></svg><div rect="100 100 100 0" style='flex:1 0 1px'>)html"
       u8R"html(</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; width: 200px; height: 200px; align-i)html"
      u8R"html(tems: center } .a { aspect-ratio: 1 / 1; min-height: 90px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 200 200"><div class=a rect="55 0 )html"
       u8R"html(90 90"></div><div rect="100 90 0 110" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; width: 200px; align-items: center } )html"
      u8R"html(.a { min-height: 90px })html",
      {u8R"html(<div rect="0 0 800 201"><div class=g rect="0 0 200 201"><svg class=a rect="0 0 2)html"
       u8R"html(00 200" viewBox='0 0 1 1'></svg><div rect="100 200 0 1" style='flex:1 0 1px'></d)html"
       u8R"html(iv></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: row; width: 200px; align-items: center } .a )html"
      u8R"html({ aspect-ratio: 1 / 1; min-height: 90px })html",
      {u8R"html(<div rect="0 0 800 90"><div class=g rect="0 0 200 90"><div class=a rect="0 0 90 )html"
       u8R"html(90"></div><div rect="90 45 110 0" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; width: 200px; height: 200px; align-i)html"
      u8R"html(tems: center } .a { height: 80px; max-height: 60px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 200 200"><svg class=a rect="70 0 )html"
       u8R"html(60 60" viewBox='0 0 1 1'></svg><div rect="100 60 0 140" style='flex:1 0 1px'></d)html"
       u8R"html(iv></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: row; width: 200px; height: 200px; align-item)html"
      u8R"html(s: center } .a { aspect-ratio: 1 / 1; height: 80px; max-height: 60px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 200 200"><div class=a rect="0 70 )html"
       u8R"html(60 60"></div><div rect="60 100 140 0" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: row; width: 200px; align-items: center } .a )html"
      u8R"html({ height: 80px; max-height: 60px })html",
      {u8R"html(<div rect="0 0 800 60"><div class=g rect="0 0 200 60"><svg class=a rect="0 0 60 )html"
       u8R"html(60" viewBox='0 0 1 1'></svg><div rect="60 30 140 0" style='flex:1 0 1px'></div><)html"
       u8R"html(/div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; width: 200px; align-items: center } )html"
      u8R"html(.a { aspect-ratio: 1 / 1; min-width: 70px })html",
      {u8R"html(<div rect="0 0 800 71"><div class=g rect="0 0 200 71"><div class=a rect="65 0 70)html"
       u8R"html( 70"></div><div rect="100 70 0 1" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: row; width: 200px; height: 200px; align-item)html"
      u8R"html(s: center } .a { min-width: 70px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 200 200"><svg class=a rect="0 0.5)html"
       u8R"html( 199 199" viewBox='0 0 1 1'></svg><div rect="199 100 1 0" style='flex:1 0 1px'><)html"
       u8R"html(/div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; width: 200px; height: 200px; align-i)html"
      u8R"html(tems: center } .a { aspect-ratio: 1 / 1; flex: 0 0 60px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 200 200"><div class=a rect="70 0 )html"
       u8R"html(60 60"></div><div rect="100 60 0 140" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; width: 200px; align-items: center } )html"
      u8R"html(.a { flex: 0 0 60px })html",
      {u8R"html(<div rect="0 0 800 61"><div class=g rect="0 0 200 61"><svg class=a rect="70 0 60)html"
       u8R"html( 60" viewBox='0 0 1 1'></svg><div rect="100 60 0 1" style='flex:1 0 1px'></div><)html"
       u8R"html(/div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: row; width: 200px; align-items: center } .a )html"
      u8R"html({ aspect-ratio: 1 / 1; flex: 0 0 60px })html",
      {u8R"html(<div rect="0 0 800 60"><div class=g rect="0 0 200 60"><div class=a rect="0 0 60 )html"
       u8R"html(60"></div><div rect="60 30 140 0" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; width: 200px; height: 200px; align-i)html"
      u8R"html(tems: center } .a { flex: 1 1 0; min-height: 0 })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 200 200"><svg class=a rect="50.25)html"
       u8R"html( 0 99.5 99.5" viewBox='0 0 1 1'></svg><div rect="100 99.5 0 100.5" style='flex:1)html"
       u8R"html( 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: row; width: 200px; height: 200px; align-item)html"
      u8R"html(s: center } .a { aspect-ratio: 1 / 1; flex: 1 1 0; min-height: 0 })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 200 200"><div class=a rect="0 50.)html"
       u8R"html(25 99.5 99.5"></div><div rect="99.5 100 100.5 0" style='flex:1 0 1px'></div></di)html"
       u8R"html(v></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: row; width: 200px; align-items: center } .a )html"
      u8R"html({ flex: 1 1 0; min-height: 0 })html",
      {u8R"html(<div rect="0 0 800 99.5"><div class=g rect="0 0 200 99.5"><svg class=a rect="0 0)html"
       u8R"html( 99.5 99.5" viewBox='0 0 1 1'></svg><div rect="99.5 49.75 100.5 0" style='flex:1)html"
       u8R"html( 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; width: 200px; align-items: center } )html"
      u8R"html(.a { aspect-ratio: 1 / 1; max-height: 40px; padding: 5px })html",
      {u8R"html(<div rect="0 0 800 11"><div class=g rect="0 0 200 11"><div class=a rect="95 0 10)html"
       u8R"html( 10"></div><div rect="100 10 0 1" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: row; width: 200px; height: 200px; align-item)html"
      u8R"html(s: center } .a { max-height: 40px; padding: 5px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 200 200"><svg class=a rect="0 75 )html"
       u8R"html(50 50" viewBox='0 0 1 1'></svg><div rect="50 100 150 0" style='flex:1 0 1px'></d)html"
       u8R"html(iv></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: row; width: 200px; align-items: center } .a )html"
      u8R"html({ aspect-ratio: 1 / 1; max-height: 40px; padding: 5px })html",
      {u8R"html(<div rect="0 0 800 10"><div class=g rect="0 0 200 10"><div class=a rect="0 0 10 )html"
       u8R"html(10"></div><div rect="10 5 190 0" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: row; width: 200px; align-items: center } .a )html"
      u8R"html({ max-height: 40px; padding: 5px })html",
      {u8R"html(<div rect="0 0 800 50"><div class=g rect="0 0 200 50"><svg class=a rect="0 0 50 )html"
       u8R"html(50" viewBox='0 0 1 1'></svg><div rect="50 25 150 0" style='flex:1 0 1px'></div><)html"
       u8R"html(/div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; float: left } .a { min-height: 90px;)html"
      u8R"html( aspect-ratio: 1/1; padding: 5px })html",
      {u8R"html(<div rect="0 0 800 0"><div class=g rect="0 0 100 100"><div class=a rect="0 0 100)html"
       u8R"html( 100"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; width: 100px; height: 200px; align-i)html"
      u8R"html(tems: flex-start } .a { min-height: 100px; flex: 1 0 auto })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 100 200"><canvas class=a rect="0 )html"
       u8R"html(0 100 100" width=1 height=1></canvas><div rect="0 100 0 100" style='flex:1 0 1px)html"
       u8R"html('></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; width: 100px; align-items: flex-star)html"
      u8R"html(t } .a { min-height: 100px; flex: 1 0 auto })html",
      {u8R"html(<div rect="0 0 800 101"><div class=g rect="0 0 100 101"><canvas class=a rect="0 )html"
       u8R"html(0 100 100" width=1 height=1></canvas><div rect="0 100 0 1" style='flex:1 0 1px'>)html"
       u8R"html(</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; width: 100px; height: 200px; align-i)html"
      u8R"html(tems: flex-start } .a { min-height: 100px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 100 200"><canvas class=a rect="0 )html"
       u8R"html(0 100 100" width=1 height=1></canvas><div rect="0 100 0 100" style='flex:1 0 1px)html"
       u8R"html('></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; width: 100px; align-items: flex-star)html"
      u8R"html(t } .a { min-height: 100px })html",
      {u8R"html(<div rect="0 0 800 101"><div class=g rect="0 0 100 101"><canvas class=a rect="0 )html"
       u8R"html(0 100 100" width=1 height=1></canvas><div rect="0 100 0 1" style='flex:1 0 1px'>)html"
       u8R"html(</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; width: 100px; height: 200px; align-i)html"
      u8R"html(tems: flex-start } .a { flex: 1 0 auto })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 100 200"><canvas class=a rect="0 )html"
       u8R"html(0 100 100" width=1 height=1></canvas><div rect="0 100 0 100" style='flex:1 0 1px)html"
       u8R"html('></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; width: 100px; align-items: flex-star)html"
      u8R"html(t } .a { flex: 1 0 auto })html",
      {u8R"html(<div rect="0 0 800 2"><div class=g rect="0 0 100 2"><canvas class=a rect="0 0 1 )html"
       u8R"html(1" width=1 height=1></canvas><div rect="0 1 0 1" style='flex:1 0 1px'></div></di)html"
       u8R"html(v></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; width: 100px; height: 200px; align-i)html"
      u8R"html(tems: flex-start } .a { min-width: 50px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 100 200"><canvas class=a rect="0 )html"
       u8R"html(0 50 50" width=1 height=1></canvas><div rect="0 50 0 150" style='flex:1 0 1px'><)html"
       u8R"html(/div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; width: 100px; align-items: flex-star)html"
      u8R"html(t } .a { min-width: 50px })html",
      {u8R"html(<div rect="0 0 800 51"><div class=g rect="0 0 100 51"><canvas class=a rect="0 0 )html"
       u8R"html(50 50" width=1 height=1></canvas><div rect="0 50 0 1" style='flex:1 0 1px'></div)html"
       u8R"html(></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; width: 100px; height: 200px; align-i)html"
      u8R"html(tems: flex-start } .a { max-width: 20px; min-height: 30px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 100 200"><canvas class=a rect="0 )html"
       u8R"html(0 20 30" width=1 height=1></canvas><div rect="0 30 0 170" style='flex:1 0 1px'><)html"
       u8R"html(/div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; width: 100px; align-items: flex-star)html"
      u8R"html(t } .a { max-width: 20px; min-height: 30px })html",
      {u8R"html(<div rect="0 0 800 31"><div class=g rect="0 0 100 31"><canvas class=a rect="0 0 )html"
       u8R"html(20 30" width=1 height=1></canvas><div rect="0 30 0 1" style='flex:1 0 1px'></div)html"
       u8R"html(></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; width: 100px; height: 200px; align-i)html"
      u8R"html(tems: flex-start } .a { height: 60px; flex: 0 1 auto })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 100 200"><canvas class=a rect="0 )html"
       u8R"html(0 60 60" width=1 height=1></canvas><div rect="0 60 0 140" style='flex:1 0 1px'><)html"
       u8R"html(/div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; width: 100px; align-items: flex-star)html"
      u8R"html(t } .a { height: 60px; flex: 0 1 auto })html",
      {u8R"html(<div rect="0 0 800 61"><div class=g rect="0 0 100 61"><canvas class=a rect="0 0 )html"
       u8R"html(60 60" width=1 height=1></canvas><div rect="0 60 0 1" style='flex:1 0 1px'></div)html"
       u8R"html(></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; width: 100px; height: 200px; align-i)html"
      u8R"html(tems: stretch } .a { min-height: 100px; flex: 1 0 auto })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 100 200"><canvas class=a rect="0 )html"
       u8R"html(0 100 149.5" width=1 height=1></canvas><div rect="0 149.5 100 50.5" style='flex:)html"
       u8R"html(1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; width: 100px; align-items: stretch })html"
      u8R"html( .a { min-height: 100px; flex: 1 0 auto })html",
      {u8R"html(<div rect="0 0 800 101"><div class=g rect="0 0 100 101"><canvas class=a rect="0 )html"
       u8R"html(0 100 100" width=1 height=1></canvas><div rect="0 100 100 1" style='flex:1 0 1px)html"
       u8R"html('></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; width: 100px; height: 200px; align-i)html"
      u8R"html(tems: stretch } .a { min-height: 100px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 100 200"><canvas class=a rect="0 )html"
       u8R"html(0 100 100" width=1 height=1></canvas><div rect="0 100 100 100" style='flex:1 0 1)html"
       u8R"html(px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; width: 100px; align-items: stretch })html"
      u8R"html( .a { min-height: 100px })html",
      {u8R"html(<div rect="0 0 800 101"><div class=g rect="0 0 100 101"><canvas class=a rect="0 )html"
       u8R"html(0 100 100" width=1 height=1></canvas><div rect="0 100 100 1" style='flex:1 0 1px)html"
       u8R"html('></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; width: 100px; height: 200px; align-i)html"
      u8R"html(tems: stretch } .a { flex: 1 0 auto })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 100 200"><canvas class=a rect="0 )html"
       u8R"html(0 100 149.5" width=1 height=1></canvas><div rect="0 149.5 100 50.5" style='flex:)html"
       u8R"html(1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; width: 100px; align-items: stretch })html"
      u8R"html( .a { flex: 1 0 auto })html",
      {u8R"html(<div rect="0 0 800 101"><div class=g rect="0 0 100 101"><canvas class=a rect="0 )html"
       u8R"html(0 100 100" width=1 height=1></canvas><div rect="0 100 100 1" style='flex:1 0 1px)html"
       u8R"html('></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; width: 100px; height: 200px; align-i)html"
      u8R"html(tems: stretch } .a { min-width: 50px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 100 200"><canvas class=a rect="0 )html"
       u8R"html(0 100 100" width=1 height=1></canvas><div rect="0 100 100 100" style='flex:1 0 1)html"
       u8R"html(px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; width: 100px; align-items: stretch })html"
      u8R"html( .a { min-width: 50px })html",
      {u8R"html(<div rect="0 0 800 101"><div class=g rect="0 0 100 101"><canvas class=a rect="0 )html"
       u8R"html(0 100 100" width=1 height=1></canvas><div rect="0 100 100 1" style='flex:1 0 1px)html"
       u8R"html('></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; width: 100px; height: 200px; align-i)html"
      u8R"html(tems: stretch } .a { max-width: 20px; min-height: 30px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 100 200"><canvas class=a rect="0 )html"
       u8R"html(0 20 30" width=1 height=1></canvas><div rect="0 30 100 170" style='flex:1 0 1px')html"
       u8R"html(></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; width: 100px; align-items: stretch })html"
      u8R"html( .a { max-width: 20px; min-height: 30px })html",
      {u8R"html(<div rect="0 0 800 31"><div class=g rect="0 0 100 31"><canvas class=a rect="0 0 )html"
       u8R"html(20 30" width=1 height=1></canvas><div rect="0 30 100 1" style='flex:1 0 1px'></d)html"
       u8R"html(iv></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; width: 100px; height: 200px; align-i)html"
      u8R"html(tems: stretch } .a { height: 60px; flex: 0 1 auto })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 100 200"><canvas class=a rect="0 )html"
       u8R"html(0 100 60" width=1 height=1></canvas><div rect="0 60 100 140" style='flex:1 0 1px)html"
       u8R"html('></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; width: 100px; align-items: stretch })html"
      u8R"html( .a { height: 60px; flex: 0 1 auto })html",
      {u8R"html(<div rect="0 0 800 61"><div class=g rect="0 0 100 61"><canvas class=a rect="0 0 )html"
       u8R"html(100 60" width=1 height=1></canvas><div rect="0 60 100 1" style='flex:1 0 1px'></)html"
       u8R"html(div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; width: 100px; height: 200px; align-i)html"
      u8R"html(tems: center } .a { min-height: 100px; flex: 1 0 auto })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 100 200"><canvas class=a rect="0 )html"
       u8R"html(0 100 100" width=1 height=1></canvas><div rect="50 100 0 100" style='flex:1 0 1p)html"
       u8R"html(x'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; width: 100px; align-items: center } )html"
      u8R"html(.a { min-height: 100px; flex: 1 0 auto })html",
      {u8R"html(<div rect="0 0 800 101"><div class=g rect="0 0 100 101"><canvas class=a rect="0 )html"
       u8R"html(0 100 100" width=1 height=1></canvas><div rect="50 100 0 1" style='flex:1 0 1px')html"
       u8R"html(></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; width: 100px; height: 200px; align-i)html"
      u8R"html(tems: center } .a { min-height: 100px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 100 200"><canvas class=a rect="0 )html"
       u8R"html(0 100 100" width=1 height=1></canvas><div rect="50 100 0 100" style='flex:1 0 1p)html"
       u8R"html(x'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; width: 100px; align-items: center } )html"
      u8R"html(.a { min-height: 100px })html",
      {u8R"html(<div rect="0 0 800 101"><div class=g rect="0 0 100 101"><canvas class=a rect="0 )html"
       u8R"html(0 100 100" width=1 height=1></canvas><div rect="50 100 0 1" style='flex:1 0 1px')html"
       u8R"html(></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; width: 100px; height: 200px; align-i)html"
      u8R"html(tems: center } .a { flex: 1 0 auto })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 100 200"><canvas class=a rect="0 )html"
       u8R"html(0 100 100" width=1 height=1></canvas><div rect="50 100 0 100" style='flex:1 0 1p)html"
       u8R"html(x'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; width: 100px; align-items: center } )html"
      u8R"html(.a { flex: 1 0 auto })html",
      {u8R"html(<div rect="0 0 800 2"><div class=g rect="0 0 100 2"><canvas class=a rect="49.5 0)html"
       u8R"html( 1 1" width=1 height=1></canvas><div rect="50 1 0 1" style='flex:1 0 1px'></div>)html"
       u8R"html(</div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; width: 100px; height: 200px; align-i)html"
      u8R"html(tems: center } .a { min-width: 50px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 100 200"><canvas class=a rect="25)html"
       u8R"html( 0 50 50" width=1 height=1></canvas><div rect="50 50 0 150" style='flex:1 0 1px')html"
       u8R"html(></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; width: 100px; align-items: center } )html"
      u8R"html(.a { min-width: 50px })html",
      {u8R"html(<div rect="0 0 800 51"><div class=g rect="0 0 100 51"><canvas class=a rect="25 0)html"
       u8R"html( 50 50" width=1 height=1></canvas><div rect="50 50 0 1" style='flex:1 0 1px'></d)html"
       u8R"html(iv></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; width: 100px; height: 200px; align-i)html"
      u8R"html(tems: center } .a { max-width: 20px; min-height: 30px })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 100 200"><canvas class=a rect="40)html"
       u8R"html( 0 20 30" width=1 height=1></canvas><div rect="50 30 0 170" style='flex:1 0 1px')html"
       u8R"html(></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; width: 100px; align-items: center } )html"
      u8R"html(.a { max-width: 20px; min-height: 30px })html",
      {u8R"html(<div rect="0 0 800 31"><div class=g rect="0 0 100 31"><canvas class=a rect="40 0)html"
       u8R"html( 20 30" width=1 height=1></canvas><div rect="50 30 0 1" style='flex:1 0 1px'></d)html"
       u8R"html(iv></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; width: 100px; height: 200px; align-i)html"
      u8R"html(tems: center } .a { height: 60px; flex: 0 1 auto })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 100 200"><canvas class=a rect="20)html"
       u8R"html( 0 60 60" width=1 height=1></canvas><div rect="50 60 0 140" style='flex:1 0 1px')html"
       u8R"html(></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; width: 100px; align-items: center } )html"
      u8R"html(.a { height: 60px; flex: 0 1 auto })html",
      {u8R"html(<div rect="0 0 800 61"><div class=g rect="0 0 100 61"><canvas class=a rect="20 0)html"
       u8R"html( 60 60" width=1 height=1></canvas><div rect="50 60 0 1" style='flex:1 0 1px'></d)html"
       u8R"html(iv></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; float: left } .a { box-sizing: conte)html"
      u8R"html(nt-box; aspect-ratio: 1/1; min-height: 90px; padding: 5px 7px })html",
      {u8R"html(<div rect="0 0 800 0"><div class=g rect="0 0 104 100"><div class=a rect="0 0 104)html"
       u8R"html( 100"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; float: left } .a { box-sizing: conte)html"
      u8R"html(nt-box; aspect-ratio: 1/1; height: 90px; padding: 5px 7px })html",
      {u8R"html(<div rect="0 0 800 0"><div class=g rect="0 0 104 100"><div class=a rect="0 0 104)html"
       u8R"html( 100"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; float: left } .a { box-sizing: conte)html"
      u8R"html(nt-box; aspect-ratio: 1/1; max-height: 90px; width: 200px; padding: 5px 7px })html",
      {u8R"html(<div rect="0 0 800 0"><div class=g rect="0 0 214 100"><div class=a rect="0 0 214)html"
       u8R"html( 100"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; float: left } .a { box-sizing: conte)html"
      u8R"html(nt-box; aspect-ratio: 1/1; min-width: 90px; padding: 5px 7px })html",
      {u8R"html(<div rect="0 0 800 0"><div class=g rect="0 0 104 100"><div class=a rect="0 0 104)html"
       u8R"html( 100"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; float: left } .a { box-sizing: conte)html"
      u8R"html(nt-box; aspect-ratio: 2/1; min-height: 90px; padding: 5px 7px })html",
      {u8R"html(<div rect="0 0 800 0"><div class=g rect="0 0 194 100"><div class=a rect="0 0 194)html"
       u8R"html( 100"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; float: left } .a { box-sizing: conte)html"
      u8R"html(nt-box; aspect-ratio: 2/1; height: 90px; padding: 5px 7px })html",
      {u8R"html(<div rect="0 0 800 0"><div class=g rect="0 0 194 100"><div class=a rect="0 0 194)html"
       u8R"html( 100"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; float: left } .a { box-sizing: conte)html"
      u8R"html(nt-box; aspect-ratio: 2/1; max-height: 90px; width: 200px; padding: 5px 7px })html",
      {u8R"html(<div rect="0 0 800 0"><div class=g rect="0 0 214 100"><div class=a rect="0 0 214)html"
       u8R"html( 100"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; float: left } .a { box-sizing: conte)html"
      u8R"html(nt-box; aspect-ratio: 2/1; min-width: 90px; padding: 5px 7px })html",
      {u8R"html(<div rect="0 0 800 0"><div class=g rect="0 0 104 55"><div class=a rect="0 0 104 )html"
       u8R"html(55"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; float: left } .a { box-sizing: conte)html"
      u8R"html(nt-box; aspect-ratio: auto 1/1; min-height: 90px; padding: 5px 7px })html",
      {u8R"html(<div rect="0 0 800 0"><div class=g rect="0 0 104 100"><div class=a rect="0 0 104)html"
       u8R"html( 100"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; float: left } .a { box-sizing: conte)html"
      u8R"html(nt-box; aspect-ratio: auto 1/1; height: 90px; padding: 5px 7px })html",
      {u8R"html(<div rect="0 0 800 0"><div class=g rect="0 0 104 100"><div class=a rect="0 0 104)html"
       u8R"html( 100"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; float: left } .a { box-sizing: conte)html"
      u8R"html(nt-box; aspect-ratio: auto 1/1; max-height: 90px; width: 200px; padding: 5px 7px)html"
      u8R"html( })html",
      {u8R"html(<div rect="0 0 800 0"><div class=g rect="0 0 214 100"><div class=a rect="0 0 214)html"
       u8R"html( 100"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; float: left } .a { box-sizing: conte)html"
      u8R"html(nt-box; aspect-ratio: auto 1/1; min-width: 90px; padding: 5px 7px })html",
      {u8R"html(<div rect="0 0 800 0"><div class=g rect="0 0 104 100"><div class=a rect="0 0 104)html"
       u8R"html( 100"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; float: left } .a { box-sizing: borde)html"
      u8R"html(r-box; aspect-ratio: 1/1; min-height: 90px; padding: 5px 7px })html",
      {u8R"html(<div rect="0 0 800 0"><div class=g rect="0 0 90 90"><div class=a rect="0 0 90 90)html"
       u8R"html("></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; float: left } .a { box-sizing: borde)html"
      u8R"html(r-box; aspect-ratio: 1/1; height: 90px; padding: 5px 7px })html",
      {u8R"html(<div rect="0 0 800 0"><div class=g rect="0 0 90 90"><div class=a rect="0 0 90 90)html"
       u8R"html("></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; float: left } .a { box-sizing: borde)html"
      u8R"html(r-box; aspect-ratio: 1/1; max-height: 90px; width: 200px; padding: 5px 7px })html",
      {u8R"html(<div rect="0 0 800 0"><div class=g rect="0 0 200 90"><div class=a rect="0 0 200 )html"
       u8R"html(90"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; float: left } .a { box-sizing: borde)html"
      u8R"html(r-box; aspect-ratio: 1/1; min-width: 90px; padding: 5px 7px })html",
      {u8R"html(<div rect="0 0 800 0"><div class=g rect="0 0 90 90"><div class=a rect="0 0 90 90)html"
       u8R"html("></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; float: left } .a { box-sizing: borde)html"
      u8R"html(r-box; aspect-ratio: 2/1; min-height: 90px; padding: 5px 7px })html",
      {u8R"html(<div rect="0 0 800 0"><div class=g rect="0 0 180 90"><div class=a rect="0 0 180 )html"
       u8R"html(90"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; float: left } .a { box-sizing: borde)html"
      u8R"html(r-box; aspect-ratio: 2/1; height: 90px; padding: 5px 7px })html",
      {u8R"html(<div rect="0 0 800 0"><div class=g rect="0 0 180 90"><div class=a rect="0 0 180 )html"
       u8R"html(90"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; float: left } .a { box-sizing: borde)html"
      u8R"html(r-box; aspect-ratio: 2/1; max-height: 90px; width: 200px; padding: 5px 7px })html",
      {u8R"html(<div rect="0 0 800 0"><div class=g rect="0 0 200 90"><div class=a rect="0 0 200 )html"
       u8R"html(90"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; float: left } .a { box-sizing: borde)html"
      u8R"html(r-box; aspect-ratio: 2/1; min-width: 90px; padding: 5px 7px })html",
      {u8R"html(<div rect="0 0 800 0"><div class=g rect="0 0 90 45"><div class=a rect="0 0 90 45)html"
       u8R"html("></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; float: left } .a { box-sizing: borde)html"
      u8R"html(r-box; aspect-ratio: auto 1/1; min-height: 90px; padding: 5px 7px })html",
      {u8R"html(<div rect="0 0 800 0"><div class=g rect="0 0 94 90"><div class=a rect="0 0 94 90)html"
       u8R"html("></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; float: left } .a { box-sizing: borde)html"
      u8R"html(r-box; aspect-ratio: auto 1/1; height: 90px; padding: 5px 7px })html",
      {u8R"html(<div rect="0 0 800 0"><div class=g rect="0 0 94 90"><div class=a rect="0 0 94 90)html"
       u8R"html("></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; float: left } .a { box-sizing: borde)html"
      u8R"html(r-box; aspect-ratio: auto 1/1; max-height: 90px; width: 200px; padding: 5px 7px )html"
      u8R"html(})html",
      {u8R"html(<div rect="0 0 800 0"><div class=g rect="0 0 200 90"><div class=a rect="0 0 200 )html"
       u8R"html(90"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; float: left } .a { box-sizing: borde)html"
      u8R"html(r-box; aspect-ratio: auto 1/1; min-width: 90px; padding: 5px 7px })html",
      {u8R"html(<div rect="0 0 800 0"><div class=g rect="0 0 90 86"><div class=a rect="0 0 90 86)html"
       u8R"html("></div></div></div>)html"});
    // Its min height doesn't make its flex base size through its ratio, which it does in Chrome.
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; width: 200px; height: 200px; align-i)html"
      u8R"html(tems: flex-start } .a { aspect-ratio: 1 / 1; min-height: 100px; flex: 1 0 auto })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 200 200"><div class=a rect="0 0 1)html"
       u8R"html(00 100"></div><div rect="0 100 0 100" style='flex:1 0 1px'></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: flex; flex-direction: column; width: 200px; height: 200px; align-i)html"
      u8R"html(tems: center } .a { aspect-ratio: 1 / 1; min-height: 100px; flex: 1 0 auto })html",
      {u8R"html(<div rect="0 0 800 200"><div class=g rect="0 0 200 200"><div class=a rect="50 0 )html"
       u8R"html(100 100"></div><div rect="100 100 0 100" style='flex:1 0 1px'></div></div></div>)html"});
  }

  TEST_CASE("BlockLayout: percentage heights in flexed columns",
            "[Layout][BlockLayout][css-flexbox-1:definite-sizes]")
  {
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g {  } .b { flex: 1 0 0px; height:)html"
      u8R"html( 200px } .p { height: 50%; width: 100px } .f { height: 30px })html",
      {u8R"html(<div rect="0 0 800 30"><div class='c g' rect="0 0 800 30"><div class='c b' rect=)html"
       u8R"html("0 0 800 30"><div class=f rect="0 0 800 20"></div><div class=p rect="0 20 100 10)html"
       u8R"html("></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g {  } .b { flex: 1 0 0px; height:)html"
      u8R"html( 200px } .p { height: 50%; width: 100px })html",
      {u8R"html(<div rect="0 0 800 0"><div class='c g' rect="0 0 800 0"><div class='c b' rect="0)html"
       u8R"html( 0 800 0"><div class=p rect="0 0 100 0"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g {  } .b { flex: 1 0 0px; height:)html"
      u8R"html( 200px } .p { flex: 1 0 0px; width: 100px } .f { height: 30px })html",
      {u8R"html(<div rect="0 0 800 30"><div class='c g' rect="0 0 800 30"><div class='c b' rect=)html"
       u8R"html("0 0 800 30"><div class=f rect="0 0 800 30"></div><div class=p rect="0 30 100 0")html"
       u8R"html(></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g {  } .b { flex: 1 0 0px; height:)html"
      u8R"html( 200px } .p { flex: 1 0 0px; width: 100px })html",
      {u8R"html(<div rect="0 0 800 0"><div class='c g' rect="0 0 800 0"><div class='c b' rect="0)html"
       u8R"html( 0 800 0"><div class=p rect="0 0 100 0"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g {  } .b { flex: 1 0 0px; height:)html"
      u8R"html( 200px } .p { flex: 1; min-height: 0; width: 100px } .f { height: 30px })html",
      {u8R"html(<div rect="0 0 800 30"><div class='c g' rect="0 0 800 30"><div class='c b' rect=)html"
       u8R"html("0 0 800 30"><div class=f rect="0 0 800 30"></div><div class=p rect="0 30 100 0")html"
       u8R"html(></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g {  } .b { flex: 1 0 0px; height:)html"
      u8R"html( 200px } .p { flex: 1; min-height: 0; width: 100px })html",
      {u8R"html(<div rect="0 0 800 0"><div class='c g' rect="0 0 800 0"><div class='c b' rect="0)html"
       u8R"html( 0 800 0"><div class=p rect="0 0 100 0"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g {  } .b { flex: 1 0 0px; height:)html"
      u8R"html( 200px } .p { min-height: 50%; width: 100px } .f { height: 30px })html",
      {u8R"html(<div rect="0 0 800 30"><div class='c g' rect="0 0 800 30"><div class='c b' rect=)html"
       u8R"html("0 0 800 30"><div class=f rect="0 0 800 15"></div><div class=p rect="0 15 100 15)html"
       u8R"html("></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g {  } .b { flex: 1 0 0px; height:)html"
      u8R"html( 200px } .p { min-height: 50%; width: 100px })html",
      {u8R"html(<div rect="0 0 800 0"><div class='c g' rect="0 0 800 0"><div class='c b' rect="0)html"
       u8R"html( 0 800 0"><div class=p rect="0 0 100 0"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g {  } .b { flex: 0 0 auto } .p { )html"
      u8R"html(height: 50%; width: 100px } .f { height: 30px })html",
      {u8R"html(<div rect="0 0 800 30"><div class='c g' rect="0 0 800 30"><div class='c b' rect=)html"
       u8R"html("0 0 800 30"><div class=f rect="0 0 800 30"></div><div class=p rect="0 30 100 0")html"
       u8R"html(></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g {  } .b { flex: 0 0 auto } .p { )html"
      u8R"html(height: 50%; width: 100px })html",
      {u8R"html(<div rect="0 0 800 0"><div class='c g' rect="0 0 800 0"><div class='c b' rect="0)html"
       u8R"html( 0 800 0"><div class=p rect="0 0 100 0"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g {  } .b { flex: 0 0 auto } .p { )html"
      u8R"html(flex: 1 0 0px; width: 100px } .f { height: 30px })html",
      {u8R"html(<div rect="0 0 800 30"><div class='c g' rect="0 0 800 30"><div class='c b' rect=)html"
       u8R"html("0 0 800 30"><div class=f rect="0 0 800 30"></div><div class=p rect="0 30 100 0")html"
       u8R"html(></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g {  } .b { flex: 0 0 auto } .p { )html"
      u8R"html(flex: 1 0 0px; width: 100px })html",
      {u8R"html(<div rect="0 0 800 0"><div class='c g' rect="0 0 800 0"><div class='c b' rect="0)html"
       u8R"html( 0 800 0"><div class=p rect="0 0 100 0"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g {  } .b { flex: 0 0 auto } .p { )html"
      u8R"html(flex: 1; min-height: 0; width: 100px } .f { height: 30px })html",
      {u8R"html(<div rect="0 0 800 30"><div class='c g' rect="0 0 800 30"><div class='c b' rect=)html"
       u8R"html("0 0 800 30"><div class=f rect="0 0 800 30"></div><div class=p rect="0 30 100 0")html"
       u8R"html(></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g {  } .b { flex: 0 0 auto } .p { )html"
      u8R"html(flex: 1; min-height: 0; width: 100px })html",
      {u8R"html(<div rect="0 0 800 0"><div class='c g' rect="0 0 800 0"><div class='c b' rect="0)html"
       u8R"html( 0 800 0"><div class=p rect="0 0 100 0"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g {  } .b { flex: 0 0 auto } .p { )html"
      u8R"html(min-height: 50%; width: 100px } .f { height: 30px })html",
      {u8R"html(<div rect="0 0 800 30"><div class='c g' rect="0 0 800 30"><div class='c b' rect=)html"
       u8R"html("0 0 800 30"><div class=f rect="0 0 800 30"></div><div class=p rect="0 30 100 0")html"
       u8R"html(></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g {  } .b { flex: 0 0 auto } .p { )html"
      u8R"html(min-height: 50%; width: 100px })html",
      {u8R"html(<div rect="0 0 800 0"><div class='c g' rect="0 0 800 0"><div class='c b' rect="0)html"
       u8R"html( 0 800 0"><div class=p rect="0 0 100 0"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g {  } .b { flex: 1 } .p { height:)html"
      u8R"html( 50%; width: 100px } .f { height: 30px })html",
      {u8R"html(<div rect="0 0 800 30"><div class='c g' rect="0 0 800 30"><div class='c b' rect=)html"
       u8R"html("0 0 800 30"><div class=f rect="0 0 800 30"></div><div class=p rect="0 30 100 0")html"
       u8R"html(></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g {  } .b { flex: 1 } .p { height:)html"
      u8R"html( 50%; width: 100px })html",
      {u8R"html(<div rect="0 0 800 0"><div class='c g' rect="0 0 800 0"><div class='c b' rect="0)html"
       u8R"html( 0 800 0"><div class=p rect="0 0 100 0"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g {  } .b { flex: 1 } .p { flex: 1)html"
      u8R"html( 0 0px; width: 100px } .f { height: 30px })html",
      {u8R"html(<div rect="0 0 800 30"><div class='c g' rect="0 0 800 30"><div class='c b' rect=)html"
       u8R"html("0 0 800 30"><div class=f rect="0 0 800 30"></div><div class=p rect="0 30 100 0")html"
       u8R"html(></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g {  } .b { flex: 1 } .p { flex: 1)html"
      u8R"html( 0 0px; width: 100px })html",
      {u8R"html(<div rect="0 0 800 0"><div class='c g' rect="0 0 800 0"><div class='c b' rect="0)html"
       u8R"html( 0 800 0"><div class=p rect="0 0 100 0"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g {  } .b { flex: 1 } .p { flex: 1)html"
      u8R"html(; min-height: 0; width: 100px } .f { height: 30px })html",
      {u8R"html(<div rect="0 0 800 30"><div class='c g' rect="0 0 800 30"><div class='c b' rect=)html"
       u8R"html("0 0 800 30"><div class=f rect="0 0 800 30"></div><div class=p rect="0 30 100 0")html"
       u8R"html(></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g {  } .b { flex: 1 } .p { flex: 1)html"
      u8R"html(; min-height: 0; width: 100px })html",
      {u8R"html(<div rect="0 0 800 0"><div class='c g' rect="0 0 800 0"><div class='c b' rect="0)html"
       u8R"html( 0 800 0"><div class=p rect="0 0 100 0"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g {  } .b { flex: 1 } .p { min-hei)html"
      u8R"html(ght: 50%; width: 100px } .f { height: 30px })html",
      {u8R"html(<div rect="0 0 800 30"><div class='c g' rect="0 0 800 30"><div class='c b' rect=)html"
       u8R"html("0 0 800 30"><div class=f rect="0 0 800 30"></div><div class=p rect="0 30 100 0")html"
       u8R"html(></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g {  } .b { flex: 1 } .p { min-hei)html"
      u8R"html(ght: 50%; width: 100px })html",
      {u8R"html(<div rect="0 0 800 0"><div class='c g' rect="0 0 800 0"><div class='c b' rect="0)html"
       u8R"html( 0 800 0"><div class=p rect="0 0 100 0"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g {  } .b { height: 50px } .p { he)html"
      u8R"html(ight: 50%; width: 100px } .f { height: 30px })html",
      {u8R"html(<div rect="0 0 800 50"><div class='c g' rect="0 0 800 50"><div class='c b' rect=)html"
       u8R"html("0 0 800 50"><div class=f rect="0 0 800 27.265625"></div><div class=p rect="0 27)html"
       u8R"html(.265625 100 22.734375"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g {  } .b { height: 50px } .p { he)html"
      u8R"html(ight: 50%; width: 100px })html",
      {u8R"html(<div rect="0 0 800 50"><div class='c g' rect="0 0 800 50"><div class='c b' rect=)html"
       u8R"html("0 0 800 50"><div class=p rect="0 0 100 25"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g {  } .b { height: 50px } .p { fl)html"
      u8R"html(ex: 1 0 0px; width: 100px } .f { height: 30px })html",
      {u8R"html(<div rect="0 0 800 50"><div class='c g' rect="0 0 800 50"><div class='c b' rect=)html"
       u8R"html("0 0 800 50"><div class=f rect="0 0 800 30"></div><div class=p rect="0 30 100 20)html"
       u8R"html("></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g {  } .b { height: 50px } .p { fl)html"
      u8R"html(ex: 1 0 0px; width: 100px })html",
      {u8R"html(<div rect="0 0 800 50"><div class='c g' rect="0 0 800 50"><div class='c b' rect=)html"
       u8R"html("0 0 800 50"><div class=p rect="0 0 100 50"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g {  } .b { height: 50px } .p { fl)html"
      u8R"html(ex: 1; min-height: 0; width: 100px } .f { height: 30px })html",
      {u8R"html(<div rect="0 0 800 50"><div class='c g' rect="0 0 800 50"><div class='c b' rect=)html"
       u8R"html("0 0 800 50"><div class=f rect="0 0 800 30"></div><div class=p rect="0 30 100 20)html"
       u8R"html("></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g {  } .b { height: 50px } .p { fl)html"
      u8R"html(ex: 1; min-height: 0; width: 100px })html",
      {u8R"html(<div rect="0 0 800 50"><div class='c g' rect="0 0 800 50"><div class='c b' rect=)html"
       u8R"html("0 0 800 50"><div class=p rect="0 0 100 50"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g {  } .b { height: 50px } .p { mi)html"
      u8R"html(n-height: 50%; width: 100px } .f { height: 30px })html",
      {u8R"html(<div rect="0 0 800 50"><div class='c g' rect="0 0 800 50"><div class='c b' rect=)html"
       u8R"html("0 0 800 50"><div class=f rect="0 0 800 25"></div><div class=p rect="0 25 100 25)html"
       u8R"html("></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g {  } .b { height: 50px } .p { mi)html"
      u8R"html(n-height: 50%; width: 100px })html",
      {u8R"html(<div rect="0 0 800 50"><div class='c g' rect="0 0 800 50"><div class='c b' rect=)html"
       u8R"html("0 0 800 50"><div class=p rect="0 0 100 25"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g {  } .b { min-height: 60px } .p )html"
      u8R"html({ height: 50%; width: 100px } .f { height: 30px })html",
      {u8R"html(<div rect="0 0 800 60"><div class='c g' rect="0 0 800 60"><div class='c b' rect=)html"
       u8R"html("0 0 800 60"><div class=f rect="0 0 800 30"></div><div class=p rect="0 30 100 0")html"
       u8R"html(></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g {  } .b { min-height: 60px } .p )html"
      u8R"html({ height: 50%; width: 100px })html",
      {u8R"html(<div rect="0 0 800 60"><div class='c g' rect="0 0 800 60"><div class='c b' rect=)html"
       u8R"html("0 0 800 60"><div class=p rect="0 0 100 0"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g {  } .b { min-height: 60px } .p )html"
      u8R"html({ flex: 1 0 0px; width: 100px } .f { height: 30px })html",
      {u8R"html(<div rect="0 0 800 60"><div class='c g' rect="0 0 800 60"><div class='c b' rect=)html"
       u8R"html("0 0 800 60"><div class=f rect="0 0 800 30"></div><div class=p rect="0 30 100 30)html"
       u8R"html("></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g {  } .b { min-height: 60px } .p )html"
      u8R"html({ flex: 1 0 0px; width: 100px })html",
      {u8R"html(<div rect="0 0 800 60"><div class='c g' rect="0 0 800 60"><div class='c b' rect=)html"
       u8R"html("0 0 800 60"><div class=p rect="0 0 100 60"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g {  } .b { min-height: 60px } .p )html"
      u8R"html({ flex: 1; min-height: 0; width: 100px } .f { height: 30px })html",
      {u8R"html(<div rect="0 0 800 60"><div class='c g' rect="0 0 800 60"><div class='c b' rect=)html"
       u8R"html("0 0 800 60"><div class=f rect="0 0 800 30"></div><div class=p rect="0 30 100 30)html"
       u8R"html("></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g {  } .b { min-height: 60px } .p )html"
      u8R"html({ flex: 1; min-height: 0; width: 100px })html",
      {u8R"html(<div rect="0 0 800 60"><div class='c g' rect="0 0 800 60"><div class='c b' rect=)html"
       u8R"html("0 0 800 60"><div class=p rect="0 0 100 60"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g {  } .b { min-height: 60px } .p )html"
      u8R"html({ min-height: 50%; width: 100px } .f { height: 30px })html",
      {u8R"html(<div rect="0 0 800 60"><div class='c g' rect="0 0 800 60"><div class='c b' rect=)html"
       u8R"html("0 0 800 60"><div class=f rect="0 0 800 30"></div><div class=p rect="0 30 100 0")html"
       u8R"html(></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g {  } .b { min-height: 60px } .p )html"
      u8R"html({ min-height: 50%; width: 100px })html",
      {u8R"html(<div rect="0 0 800 60"><div class='c g' rect="0 0 800 60"><div class='c b' rect=)html"
       u8R"html("0 0 800 60"><div class=p rect="0 0 100 0"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { height: 100px } .b { flex: 1 0)html"
      u8R"html( 0px; height: 200px } .p { height: 50%; width: 100px } .f { height: 30px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 800 100"><div class=f rect="0 0 800 30"></div><div class=p rect="0 30 100)html"
       u8R"html( 50"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { height: 100px } .b { flex: 1 0)html"
      u8R"html( 0px; height: 200px } .p { height: 50%; width: 100px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 800 100"><div class=p rect="0 0 100 50"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { height: 100px } .b { flex: 1 0)html"
      u8R"html( 0px; height: 200px } .p { flex: 1 0 0px; width: 100px } .f { height: 30px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 800 100"><div class=f rect="0 0 800 30"></div><div class=p rect="0 30 100)html"
       u8R"html( 70"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { height: 100px } .b { flex: 1 0)html"
      u8R"html( 0px; height: 200px } .p { flex: 1 0 0px; width: 100px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 800 100"><div class=p rect="0 0 100 100"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { height: 100px } .b { flex: 1 0)html"
      u8R"html( 0px; height: 200px } .p { flex: 1; min-height: 0; width: 100px } .f { height: 3)html"
      u8R"html(0px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 800 100"><div class=f rect="0 0 800 30"></div><div class=p rect="0 30 100)html"
       u8R"html( 70"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { height: 100px } .b { flex: 1 0)html"
      u8R"html( 0px; height: 200px } .p { flex: 1; min-height: 0; width: 100px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 800 100"><div class=p rect="0 0 100 100"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { height: 100px } .b { flex: 1 0)html"
      u8R"html( 0px; height: 200px } .p { min-height: 50%; width: 100px } .f { height: 30px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 800 100"><div class=f rect="0 0 800 30"></div><div class=p rect="0 30 100)html"
       u8R"html( 50"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { height: 100px } .b { flex: 1 0)html"
      u8R"html( 0px; height: 200px } .p { min-height: 50%; width: 100px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 800 100"><div class=p rect="0 0 100 50"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { height: 100px } .b { flex: 0 0)html"
      u8R"html( auto } .p { height: 50%; width: 100px } .f { height: 30px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 800 30"><div class=f rect="0 0 800 20"></div><div class=p rect="0 20 100 )html"
       u8R"html(10"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { height: 100px } .b { flex: 0 0)html"
      u8R"html( auto } .p { height: 50%; width: 100px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 800 0"><div class=p rect="0 0 100 0"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { height: 100px } .b { flex: 0 0)html"
      u8R"html( auto } .p { flex: 1 0 0px; width: 100px } .f { height: 30px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 800 30"><div class=f rect="0 0 800 30"></div><div class=p rect="0 30 100 )html"
       u8R"html(0"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { height: 100px } .b { flex: 0 0)html"
      u8R"html( auto } .p { flex: 1 0 0px; width: 100px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 800 0"><div class=p rect="0 0 100 0"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { height: 100px } .b { flex: 0 0)html"
      u8R"html( auto } .p { flex: 1; min-height: 0; width: 100px } .f { height: 30px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 800 30"><div class=f rect="0 0 800 30"></div><div class=p rect="0 30 100 )html"
       u8R"html(0"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { height: 100px } .b { flex: 0 0)html"
      u8R"html( auto } .p { flex: 1; min-height: 0; width: 100px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 800 0"><div class=p rect="0 0 100 0"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { height: 100px } .b { flex: 0 0)html"
      u8R"html( auto } .p { min-height: 50%; width: 100px } .f { height: 30px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 800 30"><div class=f rect="0 0 800 15"></div><div class=p rect="0 15 100 )html"
       u8R"html(15"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { height: 100px } .b { flex: 0 0)html"
      u8R"html( auto } .p { min-height: 50%; width: 100px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 800 0"><div class=p rect="0 0 100 0"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { height: 100px } .b { flex: 1 })html"
      u8R"html( .p { height: 50%; width: 100px } .f { height: 30px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 800 100"><div class=f rect="0 0 800 30"></div><div class=p rect="0 30 100)html"
       u8R"html( 50"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { height: 100px } .b { flex: 1 })html"
      u8R"html( .p { height: 50%; width: 100px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 800 100"><div class=p rect="0 0 100 50"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { height: 100px } .b { flex: 1 })html"
      u8R"html( .p { flex: 1 0 0px; width: 100px } .f { height: 30px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 800 100"><div class=f rect="0 0 800 30"></div><div class=p rect="0 30 100)html"
       u8R"html( 70"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { height: 100px } .b { flex: 1 })html"
      u8R"html( .p { flex: 1 0 0px; width: 100px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 800 100"><div class=p rect="0 0 100 100"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { height: 100px } .b { flex: 1 })html"
      u8R"html( .p { flex: 1; min-height: 0; width: 100px } .f { height: 30px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 800 100"><div class=f rect="0 0 800 30"></div><div class=p rect="0 30 100)html"
       u8R"html( 70"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { height: 100px } .b { flex: 1 })html"
      u8R"html( .p { flex: 1; min-height: 0; width: 100px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 800 100"><div class=p rect="0 0 100 100"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { height: 100px } .b { flex: 1 })html"
      u8R"html( .p { min-height: 50%; width: 100px } .f { height: 30px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 800 100"><div class=f rect="0 0 800 30"></div><div class=p rect="0 30 100)html"
       u8R"html( 50"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { height: 100px } .b { flex: 1 })html"
      u8R"html( .p { min-height: 50%; width: 100px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 800 100"><div class=p rect="0 0 100 50"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { height: 100px } .b { height: 5)html"
      u8R"html(0px } .p { height: 50%; width: 100px } .f { height: 30px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 800 50"><div class=f rect="0 0 800 27.265625"></div><div class=p rect="0 )html"
       u8R"html(27.265625 100 22.734375"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { height: 100px } .b { height: 5)html"
      u8R"html(0px } .p { height: 50%; width: 100px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 800 50"><div class=p rect="0 0 100 25"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { height: 100px } .b { height: 5)html"
      u8R"html(0px } .p { flex: 1 0 0px; width: 100px } .f { height: 30px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 800 50"><div class=f rect="0 0 800 30"></div><div class=p rect="0 30 100 )html"
       u8R"html(20"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { height: 100px } .b { height: 5)html"
      u8R"html(0px } .p { flex: 1 0 0px; width: 100px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 800 50"><div class=p rect="0 0 100 50"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { height: 100px } .b { height: 5)html"
      u8R"html(0px } .p { flex: 1; min-height: 0; width: 100px } .f { height: 30px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 800 50"><div class=f rect="0 0 800 30"></div><div class=p rect="0 30 100 )html"
       u8R"html(20"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { height: 100px } .b { height: 5)html"
      u8R"html(0px } .p { flex: 1; min-height: 0; width: 100px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 800 50"><div class=p rect="0 0 100 50"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { height: 100px } .b { height: 5)html"
      u8R"html(0px } .p { min-height: 50%; width: 100px } .f { height: 30px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 800 50"><div class=f rect="0 0 800 25"></div><div class=p rect="0 25 100 )html"
       u8R"html(25"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { height: 100px } .b { height: 5)html"
      u8R"html(0px } .p { min-height: 50%; width: 100px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 800 50"><div class=p rect="0 0 100 25"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { height: 100px } .b { min-heigh)html"
      u8R"html(t: 60px } .p { height: 50%; width: 100px } .f { height: 30px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 800 60"><div class=f rect="0 0 800 30"></div><div class=p rect="0 30 100 )html"
       u8R"html(30"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { height: 100px } .b { min-heigh)html"
      u8R"html(t: 60px } .p { height: 50%; width: 100px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 800 60"><div class=p rect="0 0 100 30"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { height: 100px } .b { min-heigh)html"
      u8R"html(t: 60px } .p { flex: 1 0 0px; width: 100px } .f { height: 30px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 800 60"><div class=f rect="0 0 800 30"></div><div class=p rect="0 30 100 )html"
       u8R"html(30"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { height: 100px } .b { min-heigh)html"
      u8R"html(t: 60px } .p { flex: 1 0 0px; width: 100px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 800 60"><div class=p rect="0 0 100 60"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { height: 100px } .b { min-heigh)html"
      u8R"html(t: 60px } .p { flex: 1; min-height: 0; width: 100px } .f { height: 30px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 800 60"><div class=f rect="0 0 800 30"></div><div class=p rect="0 30 100 )html"
       u8R"html(30"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { height: 100px } .b { min-heigh)html"
      u8R"html(t: 60px } .p { flex: 1; min-height: 0; width: 100px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 800 60"><div class=p rect="0 0 100 60"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { height: 100px } .b { min-heigh)html"
      u8R"html(t: 60px } .p { min-height: 50%; width: 100px } .f { height: 30px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 800 60"><div class=f rect="0 0 800 30"></div><div class=p rect="0 30 100 )html"
       u8R"html(30"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { height: 100px } .b { min-heigh)html"
      u8R"html(t: 60px } .p { min-height: 50%; width: 100px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 800 60"><div class=p rect="0 0 100 30"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { min-height: 100px } .b { flex:)html"
      u8R"html( 1 0 0px; height: 200px } .p { height: 50%; width: 100px } .f { height: 30px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 800 100"><div class=f rect="0 0 800 30"></div><div class=p rect="0 30 100)html"
       u8R"html( 50"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { min-height: 100px } .b { flex:)html"
      u8R"html( 1 0 0px; height: 200px } .p { height: 50%; width: 100px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 800 100"><div class=p rect="0 0 100 50"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { min-height: 100px } .b { flex:)html"
      u8R"html( 1 0 0px; height: 200px } .p { flex: 1 0 0px; width: 100px } .f { height: 30px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 800 100"><div class=f rect="0 0 800 30"></div><div class=p rect="0 30 100)html"
       u8R"html( 70"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { min-height: 100px } .b { flex:)html"
      u8R"html( 1 0 0px; height: 200px } .p { flex: 1 0 0px; width: 100px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 800 100"><div class=p rect="0 0 100 100"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { min-height: 100px } .b { flex:)html"
      u8R"html( 1 0 0px; height: 200px } .p { flex: 1; min-height: 0; width: 100px } .f { heigh)html"
      u8R"html(t: 30px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 800 100"><div class=f rect="0 0 800 30"></div><div class=p rect="0 30 100)html"
       u8R"html( 70"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { min-height: 100px } .b { flex:)html"
      u8R"html( 1 0 0px; height: 200px } .p { flex: 1; min-height: 0; width: 100px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 800 100"><div class=p rect="0 0 100 100"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { min-height: 100px } .b { flex:)html"
      u8R"html( 1 0 0px; height: 200px } .p { min-height: 50%; width: 100px } .f { height: 30px)html"
      u8R"html( })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 800 100"><div class=f rect="0 0 800 30"></div><div class=p rect="0 30 100)html"
       u8R"html( 50"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { min-height: 100px } .b { flex:)html"
      u8R"html( 1 0 0px; height: 200px } .p { min-height: 50%; width: 100px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 800 100"><div class=p rect="0 0 100 50"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { min-height: 100px } .b { flex:)html"
      u8R"html( 0 0 auto } .p { height: 50%; width: 100px } .f { height: 30px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 800 30"><div class=f rect="0 0 800 30"></div><div class=p rect="0 30 100 )html"
       u8R"html(0"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { min-height: 100px } .b { flex:)html"
      u8R"html( 0 0 auto } .p { height: 50%; width: 100px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 800 0"><div class=p rect="0 0 100 0"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { min-height: 100px } .b { flex:)html"
      u8R"html( 0 0 auto } .p { flex: 1 0 0px; width: 100px } .f { height: 30px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 800 30"><div class=f rect="0 0 800 30"></div><div class=p rect="0 30 100 )html"
       u8R"html(0"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { min-height: 100px } .b { flex:)html"
      u8R"html( 0 0 auto } .p { flex: 1 0 0px; width: 100px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 800 0"><div class=p rect="0 0 100 0"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { min-height: 100px } .b { flex:)html"
      u8R"html( 0 0 auto } .p { flex: 1; min-height: 0; width: 100px } .f { height: 30px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 800 30"><div class=f rect="0 0 800 30"></div><div class=p rect="0 30 100 )html"
       u8R"html(0"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { min-height: 100px } .b { flex:)html"
      u8R"html( 0 0 auto } .p { flex: 1; min-height: 0; width: 100px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 800 0"><div class=p rect="0 0 100 0"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { min-height: 100px } .b { flex:)html"
      u8R"html( 0 0 auto } .p { min-height: 50%; width: 100px } .f { height: 30px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 800 30"><div class=f rect="0 0 800 30"></div><div class=p rect="0 30 100 )html"
       u8R"html(0"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { min-height: 100px } .b { flex:)html"
      u8R"html( 0 0 auto } .p { min-height: 50%; width: 100px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 800 0"><div class=p rect="0 0 100 0"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { min-height: 100px } .b { flex:)html"
      u8R"html( 1 } .p { height: 50%; width: 100px } .f { height: 30px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 800 100"><div class=f rect="0 0 800 30"></div><div class=p rect="0 30 100)html"
       u8R"html( 0"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { min-height: 100px } .b { flex:)html"
      u8R"html( 1 } .p { height: 50%; width: 100px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 800 100"><div class=p rect="0 0 100 0"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { min-height: 100px } .b { flex:)html"
      u8R"html( 1 } .p { flex: 1 0 0px; width: 100px } .f { height: 30px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 800 100"><div class=f rect="0 0 800 30"></div><div class=p rect="0 30 100)html"
       u8R"html( 70"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { min-height: 100px } .b { flex:)html"
      u8R"html( 1 } .p { flex: 1 0 0px; width: 100px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 800 100"><div class=p rect="0 0 100 100"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { min-height: 100px } .b { flex:)html"
      u8R"html( 1 } .p { flex: 1; min-height: 0; width: 100px } .f { height: 30px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 800 100"><div class=f rect="0 0 800 30"></div><div class=p rect="0 30 100)html"
       u8R"html( 70"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { min-height: 100px } .b { flex:)html"
      u8R"html( 1 } .p { flex: 1; min-height: 0; width: 100px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 800 100"><div class=p rect="0 0 100 100"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { min-height: 100px } .b { flex:)html"
      u8R"html( 1 } .p { min-height: 50%; width: 100px } .f { height: 30px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 800 100"><div class=f rect="0 0 800 30"></div><div class=p rect="0 30 100)html"
       u8R"html( 0"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { min-height: 100px } .b { flex:)html"
      u8R"html( 1 } .p { min-height: 50%; width: 100px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 800 100"><div class=p rect="0 0 100 0"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { min-height: 100px } .b { heigh)html"
      u8R"html(t: 50px } .p { height: 50%; width: 100px } .f { height: 30px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 800 50"><div class=f rect="0 0 800 27.265625"></div><div class=p rect="0 )html"
       u8R"html(27.265625 100 22.734375"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { min-height: 100px } .b { heigh)html"
      u8R"html(t: 50px } .p { height: 50%; width: 100px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 800 50"><div class=p rect="0 0 100 25"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { min-height: 100px } .b { heigh)html"
      u8R"html(t: 50px } .p { flex: 1 0 0px; width: 100px } .f { height: 30px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 800 50"><div class=f rect="0 0 800 30"></div><div class=p rect="0 30 100 )html"
       u8R"html(20"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { min-height: 100px } .b { heigh)html"
      u8R"html(t: 50px } .p { flex: 1 0 0px; width: 100px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 800 50"><div class=p rect="0 0 100 50"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { min-height: 100px } .b { heigh)html"
      u8R"html(t: 50px } .p { flex: 1; min-height: 0; width: 100px } .f { height: 30px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 800 50"><div class=f rect="0 0 800 30"></div><div class=p rect="0 30 100 )html"
       u8R"html(20"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { min-height: 100px } .b { heigh)html"
      u8R"html(t: 50px } .p { flex: 1; min-height: 0; width: 100px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 800 50"><div class=p rect="0 0 100 50"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { min-height: 100px } .b { heigh)html"
      u8R"html(t: 50px } .p { min-height: 50%; width: 100px } .f { height: 30px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 800 50"><div class=f rect="0 0 800 25"></div><div class=p rect="0 25 100 )html"
       u8R"html(25"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { min-height: 100px } .b { heigh)html"
      u8R"html(t: 50px } .p { min-height: 50%; width: 100px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 800 50"><div class=p rect="0 0 100 25"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { min-height: 100px } .b { min-h)html"
      u8R"html(eight: 60px } .p { height: 50%; width: 100px } .f { height: 30px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 800 60"><div class=f rect="0 0 800 30"></div><div class=p rect="0 30 100 )html"
       u8R"html(0"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { min-height: 100px } .b { min-h)html"
      u8R"html(eight: 60px } .p { height: 50%; width: 100px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 800 60"><div class=p rect="0 0 100 0"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { min-height: 100px } .b { min-h)html"
      u8R"html(eight: 60px } .p { flex: 1 0 0px; width: 100px } .f { height: 30px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 800 60"><div class=f rect="0 0 800 30"></div><div class=p rect="0 30 100 )html"
       u8R"html(30"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { min-height: 100px } .b { min-h)html"
      u8R"html(eight: 60px } .p { flex: 1 0 0px; width: 100px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 800 60"><div class=p rect="0 0 100 60"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { min-height: 100px } .b { min-h)html"
      u8R"html(eight: 60px } .p { flex: 1; min-height: 0; width: 100px } .f { height: 30px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 800 60"><div class=f rect="0 0 800 30"></div><div class=p rect="0 30 100 )html"
       u8R"html(30"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { min-height: 100px } .b { min-h)html"
      u8R"html(eight: 60px } .p { flex: 1; min-height: 0; width: 100px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 800 60"><div class=p rect="0 0 100 60"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { min-height: 100px } .b { min-h)html"
      u8R"html(eight: 60px } .p { min-height: 50%; width: 100px } .f { height: 30px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 800 60"><div class=f rect="0 0 800 30"></div><div class=p rect="0 30 100 )html"
       u8R"html(0"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { min-height: 100px } .b { min-h)html"
      u8R"html(eight: 60px } .p { min-height: 50%; width: 100px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 800 60"><div class=p rect="0 0 100 0"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { height: 100px; align-items: fl)html"
      u8R"html(ex-start } .b { flex: 1 0 0px; height: 200px } .p { height: 50%; width: 100px } )html"
      u8R"html(.f { height: 30px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 100 100"><div class=f rect="0 0 100 30"></div><div class=p rect="0 30 100)html"
       u8R"html( 50"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { height: 100px; align-items: fl)html"
      u8R"html(ex-start } .b { flex: 1 0 0px; height: 200px } .p { height: 50%; width: 100px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 100 100"><div class=p rect="0 0 100 50"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { height: 100px; align-items: fl)html"
      u8R"html(ex-start } .b { flex: 1 0 0px; height: 200px } .p { flex: 1 0 0px; width: 100px )html"
      u8R"html(} .f { height: 30px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 100 100"><div class=f rect="0 0 100 30"></div><div class=p rect="0 30 100)html"
       u8R"html( 70"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { height: 100px; align-items: fl)html"
      u8R"html(ex-start } .b { flex: 1 0 0px; height: 200px } .p { flex: 1 0 0px; width: 100px )html"
      u8R"html(})html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 100 100"><div class=p rect="0 0 100 100"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { height: 100px; align-items: fl)html"
      u8R"html(ex-start } .b { flex: 1 0 0px; height: 200px } .p { flex: 1; min-height: 0; widt)html"
      u8R"html(h: 100px } .f { height: 30px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 100 100"><div class=f rect="0 0 100 30"></div><div class=p rect="0 30 100)html"
       u8R"html( 70"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { height: 100px; align-items: fl)html"
      u8R"html(ex-start } .b { flex: 1 0 0px; height: 200px } .p { flex: 1; min-height: 0; widt)html"
      u8R"html(h: 100px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 100 100"><div class=p rect="0 0 100 100"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { height: 100px; align-items: fl)html"
      u8R"html(ex-start } .b { flex: 1 0 0px; height: 200px } .p { min-height: 50%; width: 100p)html"
      u8R"html(x } .f { height: 30px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 100 100"><div class=f rect="0 0 100 30"></div><div class=p rect="0 30 100)html"
       u8R"html( 50"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { height: 100px; align-items: fl)html"
      u8R"html(ex-start } .b { flex: 1 0 0px; height: 200px } .p { min-height: 50%; width: 100p)html"
      u8R"html(x })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 100 100"><div class=p rect="0 0 100 50"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { height: 100px; align-items: fl)html"
      u8R"html(ex-start } .b { flex: 0 0 auto } .p { height: 50%; width: 100px } .f { height: 3)html"
      u8R"html(0px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 100 30"><div class=f rect="0 0 100 20"></div><div class=p rect="0 20 100 )html"
       u8R"html(10"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { height: 100px; align-items: fl)html"
      u8R"html(ex-start } .b { flex: 0 0 auto } .p { height: 50%; width: 100px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 100 0"><div class=p rect="0 0 100 0"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { height: 100px; align-items: fl)html"
      u8R"html(ex-start } .b { flex: 0 0 auto } .p { flex: 1 0 0px; width: 100px } .f { height:)html"
      u8R"html( 30px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 100 30"><div class=f rect="0 0 100 30"></div><div class=p rect="0 30 100 )html"
       u8R"html(0"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { height: 100px; align-items: fl)html"
      u8R"html(ex-start } .b { flex: 0 0 auto } .p { flex: 1 0 0px; width: 100px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 100 0"><div class=p rect="0 0 100 0"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { height: 100px; align-items: fl)html"
      u8R"html(ex-start } .b { flex: 0 0 auto } .p { flex: 1; min-height: 0; width: 100px } .f )html"
      u8R"html({ height: 30px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 100 30"><div class=f rect="0 0 100 30"></div><div class=p rect="0 30 100 )html"
       u8R"html(0"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { height: 100px; align-items: fl)html"
      u8R"html(ex-start } .b { flex: 0 0 auto } .p { flex: 1; min-height: 0; width: 100px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 100 0"><div class=p rect="0 0 100 0"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { height: 100px; align-items: fl)html"
      u8R"html(ex-start } .b { flex: 0 0 auto } .p { min-height: 50%; width: 100px } .f { heigh)html"
      u8R"html(t: 30px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 100 30"><div class=f rect="0 0 100 15"></div><div class=p rect="0 15 100 )html"
       u8R"html(15"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { height: 100px; align-items: fl)html"
      u8R"html(ex-start } .b { flex: 0 0 auto } .p { min-height: 50%; width: 100px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 100 0"><div class=p rect="0 0 100 0"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { height: 100px; align-items: fl)html"
      u8R"html(ex-start } .b { flex: 1 } .p { height: 50%; width: 100px } .f { height: 30px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 100 100"><div class=f rect="0 0 100 30"></div><div class=p rect="0 30 100)html"
       u8R"html( 50"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { height: 100px; align-items: fl)html"
      u8R"html(ex-start } .b { flex: 1 } .p { height: 50%; width: 100px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 100 100"><div class=p rect="0 0 100 50"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { height: 100px; align-items: fl)html"
      u8R"html(ex-start } .b { flex: 1 } .p { flex: 1 0 0px; width: 100px } .f { height: 30px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 100 100"><div class=f rect="0 0 100 30"></div><div class=p rect="0 30 100)html"
       u8R"html( 70"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { height: 100px; align-items: fl)html"
      u8R"html(ex-start } .b { flex: 1 } .p { flex: 1 0 0px; width: 100px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 100 100"><div class=p rect="0 0 100 100"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { height: 100px; align-items: fl)html"
      u8R"html(ex-start } .b { flex: 1 } .p { flex: 1; min-height: 0; width: 100px } .f { heigh)html"
      u8R"html(t: 30px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 100 100"><div class=f rect="0 0 100 30"></div><div class=p rect="0 30 100)html"
       u8R"html( 70"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { height: 100px; align-items: fl)html"
      u8R"html(ex-start } .b { flex: 1 } .p { flex: 1; min-height: 0; width: 100px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 100 100"><div class=p rect="0 0 100 100"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { height: 100px; align-items: fl)html"
      u8R"html(ex-start } .b { flex: 1 } .p { min-height: 50%; width: 100px } .f { height: 30px)html"
      u8R"html( })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 100 100"><div class=f rect="0 0 100 30"></div><div class=p rect="0 30 100)html"
       u8R"html( 50"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { height: 100px; align-items: fl)html"
      u8R"html(ex-start } .b { flex: 1 } .p { min-height: 50%; width: 100px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 100 100"><div class=p rect="0 0 100 50"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { height: 100px; align-items: fl)html"
      u8R"html(ex-start } .b { height: 50px } .p { height: 50%; width: 100px } .f { height: 30p)html"
      u8R"html(x })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 100 50"><div class=f rect="0 0 100 27.265625"></div><div class=p rect="0 )html"
       u8R"html(27.265625 100 22.734375"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { height: 100px; align-items: fl)html"
      u8R"html(ex-start } .b { height: 50px } .p { height: 50%; width: 100px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 100 50"><div class=p rect="0 0 100 25"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { height: 100px; align-items: fl)html"
      u8R"html(ex-start } .b { height: 50px } .p { flex: 1 0 0px; width: 100px } .f { height: 3)html"
      u8R"html(0px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 100 50"><div class=f rect="0 0 100 30"></div><div class=p rect="0 30 100 )html"
       u8R"html(20"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { height: 100px; align-items: fl)html"
      u8R"html(ex-start } .b { height: 50px } .p { flex: 1 0 0px; width: 100px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 100 50"><div class=p rect="0 0 100 50"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { height: 100px; align-items: fl)html"
      u8R"html(ex-start } .b { height: 50px } .p { flex: 1; min-height: 0; width: 100px } .f { )html"
      u8R"html(height: 30px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 100 50"><div class=f rect="0 0 100 30"></div><div class=p rect="0 30 100 )html"
       u8R"html(20"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { height: 100px; align-items: fl)html"
      u8R"html(ex-start } .b { height: 50px } .p { flex: 1; min-height: 0; width: 100px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 100 50"><div class=p rect="0 0 100 50"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { height: 100px; align-items: fl)html"
      u8R"html(ex-start } .b { height: 50px } .p { min-height: 50%; width: 100px } .f { height:)html"
      u8R"html( 30px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 100 50"><div class=f rect="0 0 100 25"></div><div class=p rect="0 25 100 )html"
       u8R"html(25"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { height: 100px; align-items: fl)html"
      u8R"html(ex-start } .b { height: 50px } .p { min-height: 50%; width: 100px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 100 50"><div class=p rect="0 0 100 25"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { height: 100px; align-items: fl)html"
      u8R"html(ex-start } .b { min-height: 60px } .p { height: 50%; width: 100px } .f { height:)html"
      u8R"html( 30px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 100 60"><div class=f rect="0 0 100 30"></div><div class=p rect="0 30 100 )html"
       u8R"html(30"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { height: 100px; align-items: fl)html"
      u8R"html(ex-start } .b { min-height: 60px } .p { height: 50%; width: 100px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 100 60"><div class=p rect="0 0 100 30"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { height: 100px; align-items: fl)html"
      u8R"html(ex-start } .b { min-height: 60px } .p { flex: 1 0 0px; width: 100px } .f { heigh)html"
      u8R"html(t: 30px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 100 60"><div class=f rect="0 0 100 30"></div><div class=p rect="0 30 100 )html"
       u8R"html(30"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { height: 100px; align-items: fl)html"
      u8R"html(ex-start } .b { min-height: 60px } .p { flex: 1 0 0px; width: 100px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 100 60"><div class=p rect="0 0 100 60"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { height: 100px; align-items: fl)html"
      u8R"html(ex-start } .b { min-height: 60px } .p { flex: 1; min-height: 0; width: 100px } .)html"
      u8R"html(f { height: 30px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 100 60"><div class=f rect="0 0 100 30"></div><div class=p rect="0 30 100 )html"
       u8R"html(30"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { height: 100px; align-items: fl)html"
      u8R"html(ex-start } .b { min-height: 60px } .p { flex: 1; min-height: 0; width: 100px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 100 60"><div class=p rect="0 0 100 60"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { height: 100px; align-items: fl)html"
      u8R"html(ex-start } .b { min-height: 60px } .p { min-height: 50%; width: 100px } .f { hei)html"
      u8R"html(ght: 30px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 100 60"><div class=f rect="0 0 100 30"></div><div class=p rect="0 30 100 )html"
       u8R"html(30"></div></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { display: flex; flex-direction: column } .g { height: 100px; align-items: fl)html"
      u8R"html(ex-start } .b { min-height: 60px } .p { min-height: 50%; width: 100px })html",
      {u8R"html(<div rect="0 0 800 100"><div class='c g' rect="0 0 800 100"><div class='c b' rec)html"
       u8R"html(t="0 0 100 60"><div class=p rect="0 0 100 30"></div></div></div></div>)html"});
  }

  TEST_CASE("BlockLayout: the content sizes of orthogonal flex items",
            "[Layout][BlockLayout][css-flexbox-1:flex-basis-property]")
  {
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { display: flex; width: 400px } .a { fl)html"
      u8R"html(ex: none; flex-basis: max-content; width: 300px; writing-mode: vertical-lr } .b )html"
      u8R"html({ display: inline-block; width: 50px; height: 50px })html",
      {u8R"html(<div class=c rect="0 0 400 100"><div class=a rect="0 0 50 100"><div class=b></di)html"
       u8R"html(v><div class=b></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { display: flex; width: 400px } .a { fl)html"
      u8R"html(ex: none; flex-basis: content; width: 300px; writing-mode: vertical-lr } .b { di)html"
      u8R"html(splay: inline-block; width: 50px; height: 50px })html",
      {u8R"html(<div class=c rect="0 0 400 100"><div class=a rect="0 0 50 100"><div class=b></di)html"
       u8R"html(v><div class=b></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { display: flex; width: 400px } .a { fl)html"
      u8R"html(ex: none; flex-basis: min-content; width: 300px; writing-mode: vertical-lr } .b )html"
      u8R"html({ display: inline-block; width: 50px; height: 50px })html",
      {u8R"html(<div class=c rect="0 0 400 100"><div class=a rect="0 0 50 100"><div class=b></di)html"
       u8R"html(v><div class=b></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { display: flex; width: 400px } .a { fl)html"
      u8R"html(ex: none; flex-basis: fit-content; width: 300px; writing-mode: vertical-lr } .b )html"
      u8R"html({ display: inline-block; width: 50px; height: 50px })html",
      {u8R"html(<div class=c rect="0 0 400 100"><div class=a rect="0 0 50 100"><div class=b></di)html"
       u8R"html(v><div class=b></div></div></div>)html"});
  }

  TEST_CASE("BlockLayout: what follows a flex container is below its height, whatever overflows its columns",
            "[Layout][BlockLayout][css-flexbox-1:pagination]")
  {
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { columns: 3; column-gap: 0; column-fil)html"
      u8R"html(l: auto; width: 300px; height: 60px } .s { height: 30px } .f { display: flex; fl)html"
      u8R"html(ex-flow: wrap; align-items: start; height: 90px } .b { font-size: 20px })html",
      {u8R"html(<div class=c rect="0 0 300 60"><div class=f><canvas rect="0 0 50 75" width=50 he)html"
       u8R"html(ight=75></canvas><div class=b rect="50 0 20 20">b</div></div><div rect="100 15 1)html"
       u8R"html(00 5" style='height: 5px'></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { columns: 3; column-gap: 0; column-fil)html"
      u8R"html(l: auto; width: 300px; height: 60px } .s { height: 30px } .f { display: flex; fl)html"
      u8R"html(ex-flow: nowrap; align-items: start; height: 90px } .b { font-size: 20px })html",
      {u8R"html(<div class=c rect="0 0 300 60"><div class=f><div style='height: 75px; width: 50p)html"
       u8R"html(x; break-inside: avoid'></div><div class=b rect="50 0 20 20">b</div></div><div r)html"
       u8R"html(ect="100 30 100 5" style='height: 5px'></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { columns: 3; column-gap: 0; column-fil)html"
      u8R"html(l: auto; width: 300px; height: 60px } .s { height: 30px } .f { display: flex; fl)html"
      u8R"html(ex-flow: wrap; align-items: start;  } .b { font-size: 20px })html",
      {u8R"html(<div class=c rect="0 0 300 60"><div class=f rect="0 0 100 75"><canvas rect="0 0 )html"
       u8R"html(50 75" width=50 height=75></canvas><div class=b rect="50 0 20 20">b</div></div><)html"
       u8R"html(div rect="100 0 100 5" style='height: 5px'></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { columns: 3; column-gap: 0; column-fil)html"
      u8R"html(l: auto; width: 300px; height: 60px } .s { height: 30px } .f { display: flex; fl)html"
      u8R"html(ex-flow: nowrap; align-items: start;  } .b { font-size: 20px })html",
      {u8R"html(<div class=c rect="0 0 300 60"><div class=f><div style='height: 75px; width: 50p)html"
       u8R"html(x; break-inside: avoid'></div><div class=b rect="50 0 20 20">b</div></div><div r)html"
       u8R"html(ect="100 15 100 5" style='height: 5px'></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { columns: 3; column-gap: 0; column-fil)html"
      u8R"html(l: auto; width: 300px; height: 60px } .s { height: 30px } .f { display: flex; fl)html"
      u8R"html(ex-flow: wrap; align-items: start; height: 140px } .b { font-size: 20px })html",
      {u8R"html(<div class=c rect="0 0 300 60"><div class=f><canvas rect="0 0 50 75" width=50 he)html"
       u8R"html(ight=75></canvas><div class=b rect="50 0 20 20">b</div></div><div rect="200 5 10)html"
       u8R"html(0 5" style='height: 5px'></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { columns: 3; column-gap: 0; column-fil)html"
      u8R"html(l: auto; width: 300px; height: 60px } .s { height: 30px } .f { display: flex; fl)html"
      u8R"html(ex-flow: nowrap; align-items: start; height: 140px } .b { font-size: 20px })html",
      {u8R"html(<div class=c rect="0 0 300 60"><div class=f><div style='height: 75px; width: 50p)html"
       u8R"html(x; break-inside: avoid'></div><div class=b rect="50 0 20 20">b</div></div><div r)html"
       u8R"html(ect="200 20 100 5" style='height: 5px'></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { columns: 3; column-gap: 0; column-fil)html"
      u8R"html(l: auto; width: 300px; height: 60px } .s { height: 30px } .f { display: flex; fl)html"
      u8R"html(ex-flow: wrap; align-items: baseline; height: 90px } .b { font-size: 20px })html",
      {u8R"html(<div class=c rect="0 0 300 60"><div class=f><canvas rect="0 0 50 75" width=50 he)html"
       u8R"html(ight=75></canvas><div class=b rect="150 0 20 20">b</div></div><div rect="100 15 )html"
       u8R"html(100 5" style='height: 5px'></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { columns: 3; column-gap: 0; column-fil)html"
      u8R"html(l: auto; width: 300px; height: 60px } .s { height: 30px } .f { display: flex; fl)html"
      u8R"html(ex-flow: nowrap; align-items: baseline; height: 90px } .b { font-size: 20px })html",
      {u8R"html(<div class=c rect="0 0 300 60"><div class=f><div style='height: 75px; width: 50p)html"
       u8R"html(x; break-inside: avoid'></div><div class=b rect="150 0 20 20">b</div></div><div )html"
       u8R"html(rect="100 30 100 5" style='height: 5px'></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { columns: 3; column-gap: 0; column-fil)html"
      u8R"html(l: auto; width: 300px; height: 60px } .s { height: 30px } .f { display: flex; fl)html"
      u8R"html(ex-flow: wrap; align-items: baseline;  } .b { font-size: 20px })html",
      {u8R"html(<div class=c rect="0 0 300 60"><div class=f><canvas rect="0 0 50 75" width=50 he)html"
       u8R"html(ight=75></canvas><div class=b rect="150 0 20 20">b</div></div><div rect="100 20 )html"
       u8R"html(100 5" style='height: 5px'></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { columns: 3; column-gap: 0; column-fil)html"
      u8R"html(l: auto; width: 300px; height: 60px } .s { height: 30px } .f { display: flex; fl)html"
      u8R"html(ex-flow: nowrap; align-items: baseline;  } .b { font-size: 20px })html",
      {u8R"html(<div class=c rect="0 0 300 60"><div class=f><div style='height: 75px; width: 50p)html"
       u8R"html(x; break-inside: avoid'></div><div class=b rect="150 0 20 20">b</div></div><div )html"
       u8R"html(rect="100 20 100 5" style='height: 5px'></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { columns: 3; column-gap: 0; column-fil)html"
      u8R"html(l: auto; width: 300px; height: 60px } .s { height: 30px } .f { display: flex; fl)html"
      u8R"html(ex-flow: wrap; align-items: baseline; height: 140px } .b { font-size: 20px })html",
      {u8R"html(<div class=c rect="0 0 300 60"><div class=f><canvas rect="0 0 50 75" width=50 he)html"
       u8R"html(ight=75></canvas><div class=b rect="150 0 20 20">b</div></div><div rect="200 5 1)html"
       u8R"html(00 5" style='height: 5px'></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { columns: 3; column-gap: 0; column-fil)html"
      u8R"html(l: auto; width: 300px; height: 60px } .s { height: 30px } .f { display: flex; fl)html"
      u8R"html(ex-flow: nowrap; align-items: baseline; height: 140px } .b { font-size: 20px })html",
      {u8R"html(<div class=c rect="0 0 300 60"><div class=f><div style='height: 75px; width: 50p)html"
       u8R"html(x; break-inside: avoid'></div><div class=b rect="150 0 20 20">b</div></div><div )html"
       u8R"html(rect="200 20 100 5" style='height: 5px'></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { columns: 3; column-gap: 0; column-fil)html"
      u8R"html(l: auto; width: 300px; height: 60px } .s { height: 30px } .f { display: flex; fl)html"
      u8R"html(ex-flow: wrap; align-items: last baseline; height: 90px } .b { font-size: 20px })html",
      {u8R"html(<div class=c rect="0 0 300 60"><div class=f><canvas rect="100 0 50 75" width=50 )html"
       u8R"html(height=75></canvas><div class=b rect="150 10 20 20">b</div></div><div rect="100 )html"
       u8R"html(30 100 5" style='height: 5px'></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { columns: 3; column-gap: 0; column-fil)html"
      u8R"html(l: auto; width: 300px; height: 60px } .s { height: 30px } .f { display: flex; fl)html"
      u8R"html(ex-flow: nowrap; align-items: last baseline; height: 90px } .b { font-size: 20px)html"
      u8R"html( })html",
      {u8R"html(<div class=c rect="0 0 300 60"><div class=f><div style='height: 75px; width: 50p)html"
       u8R"html(x; break-inside: avoid'></div><div class=b rect="150 10 20 20">b</div></div><div)html"
       u8R"html( rect="100 30 100 5" style='height: 5px'></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { columns: 3; column-gap: 0; column-fil)html"
      u8R"html(l: auto; width: 300px; height: 60px } .s { height: 30px } .f { display: flex; fl)html"
      u8R"html(ex-flow: wrap; align-items: last baseline;  } .b { font-size: 20px })html",
      {u8R"html(<div class=c rect="0 0 300 60"><div class=f><canvas rect="0 0 50 75" width=50 he)html"
       u8R"html(ight=75></canvas><div class=b rect="150 0 20 20">b</div></div><div rect="100 20 )html"
       u8R"html(100 5" style='height: 5px'></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { columns: 3; column-gap: 0; column-fil)html"
      u8R"html(l: auto; width: 300px; height: 60px } .s { height: 30px } .f { display: flex; fl)html"
      u8R"html(ex-flow: nowrap; align-items: last baseline;  } .b { font-size: 20px })html",
      {u8R"html(<div class=c rect="0 0 300 60"><div class=f><div style='height: 75px; width: 50p)html"
       u8R"html(x; break-inside: avoid'></div><div class=b rect="150 0 20 20">b</div></div><div )html"
       u8R"html(rect="100 20 100 5" style='height: 5px'></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { columns: 3; column-gap: 0; column-fil)html"
      u8R"html(l: auto; width: 300px; height: 60px } .s { height: 30px } .f { display: flex; fl)html"
      u8R"html(ex-flow: wrap; align-items: last baseline; height: 140px } .b { font-size: 20px )html"
      u8R"html(})html",
      {u8R"html(<div class=c rect="0 0 300 60"><div class=f><canvas rect="200 0 50 75" width=50 )html"
       u8R"html(height=75></canvas><div class=b rect="250 0 20 20">b</div></div><div rect="200 2)html"
       u8R"html(0 100 5" style='height: 5px'></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { columns: 3; column-gap: 0; column-fil)html"
      u8R"html(l: auto; width: 300px; height: 60px } .s { height: 30px } .f { display: flex; fl)html"
      u8R"html(ex-flow: nowrap; align-items: last baseline; height: 140px } .b { font-size: 20p)html"
      u8R"html(x })html",
      {u8R"html(<div class=c rect="0 0 300 60"><div class=f><div style='height: 75px; width: 50p)html"
       u8R"html(x; break-inside: avoid'></div><div class=b rect="250 0 20 20">b</div></div><div )html"
       u8R"html(rect="200 20 100 5" style='height: 5px'></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { columns: 3; column-gap: 0; column-fil)html"
      u8R"html(l: auto; width: 300px; height: 60px } .s { height: 30px } .f { display: flex; fl)html"
      u8R"html(ex-flow: wrap; align-items: end; height: 90px } .b { font-size: 20px })html",
      {u8R"html(<div class=c rect="0 0 300 60"><div class=f><canvas rect="100 0 50 75" width=50 )html"
       u8R"html(height=75></canvas><div class=b rect="150 10 20 20">b</div></div><div rect="100 )html"
       u8R"html(30 100 5" style='height: 5px'></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { columns: 3; column-gap: 0; column-fil)html"
      u8R"html(l: auto; width: 300px; height: 60px } .s { height: 30px } .f { display: flex; fl)html"
      u8R"html(ex-flow: nowrap; align-items: end; height: 90px } .b { font-size: 20px })html",
      {u8R"html(<div class=c rect="0 0 300 60"><div class=f><div style='height: 75px; width: 50p)html"
       u8R"html(x; break-inside: avoid'></div><div class=b rect="150 10 20 20">b</div></div><div)html"
       u8R"html( rect="100 30 100 5" style='height: 5px'></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { columns: 3; column-gap: 0; column-fil)html"
      u8R"html(l: auto; width: 300px; height: 60px } .s { height: 30px } .f { display: flex; fl)html"
      u8R"html(ex-flow: wrap; align-items: end;  } .b { font-size: 20px })html",
      {u8R"html(<div class=c rect="0 0 300 60"><div class=f><canvas rect="0 0 50 75" width=50 he)html"
       u8R"html(ight=75></canvas><div class=b rect="150 0 20 20">b</div></div><div rect="100 20 )html"
       u8R"html(100 5" style='height: 5px'></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { columns: 3; column-gap: 0; column-fil)html"
      u8R"html(l: auto; width: 300px; height: 60px } .s { height: 30px } .f { display: flex; fl)html"
      u8R"html(ex-flow: nowrap; align-items: end;  } .b { font-size: 20px })html",
      {u8R"html(<div class=c rect="0 0 300 60"><div class=f><div style='height: 75px; width: 50p)html"
       u8R"html(x; break-inside: avoid'></div><div class=b rect="150 0 20 20">b</div></div><div )html"
       u8R"html(rect="100 20 100 5" style='height: 5px'></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { columns: 3; column-gap: 0; column-fil)html"
      u8R"html(l: auto; width: 300px; height: 60px } .s { height: 30px } .f { display: flex; fl)html"
      u8R"html(ex-flow: wrap; align-items: end; height: 140px } .b { font-size: 20px })html",
      {u8R"html(<div class=c rect="0 0 300 60"><div class=f><canvas rect="200 0 50 75" width=50 )html"
       u8R"html(height=75></canvas><div class=b rect="250 0 20 20">b</div></div><div rect="200 2)html"
       u8R"html(0 100 5" style='height: 5px'></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { columns: 3; column-gap: 0; column-fil)html"
      u8R"html(l: auto; width: 300px; height: 60px } .s { height: 30px } .f { display: flex; fl)html"
      u8R"html(ex-flow: nowrap; align-items: end; height: 140px } .b { font-size: 20px })html",
      {u8R"html(<div class=c rect="0 0 300 60"><div class=f><div style='height: 75px; width: 50p)html"
       u8R"html(x; break-inside: avoid'></div><div class=b rect="250 0 20 20">b</div></div><div )html"
       u8R"html(rect="200 20 100 5" style='height: 5px'></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { columns: 3; column-gap: 0; column-fil)html"
      u8R"html(l: auto; width: 300px; height: 60px } .s { height: 30px } .f { display: flex; fl)html"
      u8R"html(ex-flow: nowrap; align-items: stretch; height: 90px } .b { font-size: 20px })html",
      {u8R"html(<div class=c rect="0 0 300 60"><div class=f><div style='height: 75px; width: 50p)html"
       u8R"html(x; break-inside: avoid'></div><div class=b>b</div></div><div rect="100 30 100 5")html"
       u8R"html( style='height: 5px'></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { columns: 3; column-gap: 0; column-fil)html"
      u8R"html(l: auto; width: 300px; height: 60px } .s { height: 30px } .f { display: flex; fl)html"
      u8R"html(ex-flow: nowrap; align-items: stretch;  } .b { font-size: 20px })html",
      {u8R"html(<div class=c rect="0 0 300 60"><div class=f><div style='height: 75px; width: 50p)html"
       u8R"html(x; break-inside: avoid'></div><div class=b>b</div></div><div rect="100 15 100 5")html"
       u8R"html( style='height: 5px'></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { columns: 3; column-gap: 0; column-fil)html"
      u8R"html(l: auto; width: 300px; height: 60px } .s { height: 30px } .f { display: flex; fl)html"
      u8R"html(ex-flow: nowrap; align-items: stretch; height: 140px } .b { font-size: 20px })html",
      {u8R"html(<div class=c rect="0 0 300 60"><div class=f><div style='height: 75px; width: 50p)html"
       u8R"html(x; break-inside: avoid'></div><div class=b>b</div></div><div rect="200 20 100 5")html"
       u8R"html( style='height: 5px'></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { columns: 5; column-gap: 0; column-fil)html"
      u8R"html(l: auto; width: 500px; height: 60px } .f { display: flex; flex-flow: wrap; align)html"
      u8R"html(-items: end; height: 90px })html",
      {u8R"html(<div class=c rect="0 0 500 60"><div class=f><div style='height: 75px; width: 50p)html"
       u8R"html(x; break-inside: avoid'></div></div><div rect="100 30 100 5" style='height: 5px')html"
       u8R"html(></div></div>)html",
       u8R"html(<div class=c rect="0 0 500 60"><div class=f><div rect="100 20 50 40" style='heig)html"
       u8R"html(ht: 40px; width: 50px; margin-top: 80px; break-inside: avoid'></div></div><div r)html"
       u8R"html(ect="100 30 100 5" style='height: 5px'></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { columns: 5; column-gap: 0; column-fil)html"
      u8R"html(l: auto; width: 500px; height: 60px } .f { display: flex; flex-flow: nowrap; ali)html"
      u8R"html(gn-items: start; height: 90px })html",
      {u8R"html(<div class=c rect="0 0 500 60"><div class=f><div style='height: 75px; width: 50p)html"
       u8R"html(x; break-inside: avoid'></div></div><div rect="100 30 100 5" style='height: 5px')html"
       u8R"html(></div></div>)html",
       u8R"html(<div class=c rect="0 0 500 60"><div class=f><div rect="100 20 50 40" style='heig)html"
       u8R"html(ht: 40px; width: 50px; margin-top: 80px; break-inside: avoid'></div></div><div r)html"
       u8R"html(ect="100 30 100 5" style='height: 5px'></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { columns: 5; column-gap: 0; column-fil)html"
      u8R"html(l: auto; width: 500px; height: 60px } .f { display: flex; flex-flow: wrap; align)html"
      u8R"html(-items: start; height: 90px })html",
      {u8R"html(<div class=c rect="0 0 500 60"><div class=f><div style='height: 75px; width: 50p)html"
       u8R"html(x'></div></div><div rect="100 30 100 5" style='height: 5px'></div></div>)html",
       u8R"html(<div class=c rect="0 0 500 60"><div class=f><div style='width: 50px'><div style=)html"
       u8R"html('height: 30px'></div><div style='height: 75px; break-inside: avoid'></div></div>)html"
       u8R"html(</div><div rect="100 30 100 5" style='height: 5px'></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { columns: 5; column-gap: 0; column-fil)html"
      u8R"html(l: auto; width: 500px; height: 60px } .f { display: flex; flex-flow: nowrap; ali)html"
      u8R"html(gn-items: end; height: 90px })html",
      {u8R"html(<div class=c rect="0 0 500 60"><div class=f><div style='height: 75px; width: 50p)html"
       u8R"html(x; margin-top: 15px; break-inside: avoid'></div></div><div rect="100 30 100 5" s)html"
       u8R"html(tyle='height: 5px'></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { columns: 5; column-gap: 0; column-fil)html"
      u8R"html(l: auto; width: 500px; height: 60px } .f { display: flex; flex-flow: nowrap; ali)html"
      u8R"html(gn-items: end; height: 130px })html",
      {u8R"html(<div class=c rect="0 0 500 60"><div class=f><div style='height: 75px; width: 50p)html"
       u8R"html(x; break-inside: avoid'></div></div><div rect="200 10 100 5" style='height: 5px')html"
       u8R"html(></div></div>)html",
       u8R"html(<div class=c rect="0 0 500 60"><div class=f><div style='height: 40px; width: 50p)html"
       u8R"html(x; margin-top: 120px; break-inside: avoid'></div></div><div rect="200 10 100 5" )html"
       u8R"html(style='height: 5px'></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { columns: 5; column-gap: 0; column-fil)html"
      u8R"html(l: auto; width: 500px; height: 60px } .f { display: flex; flex-flow: wrap; align)html"
      u8R"html(-items: end; height: 130px })html",
      {u8R"html(<div class=c rect="0 0 500 60"><div class=f><div style='height: 75px; width: 50p)html"
       u8R"html(x'></div></div><div rect="200 10 100 5" style='height: 5px'></div></div>)html",
       u8R"html(<div class=c rect="0 0 500 60"><div class=f><div style='width: 50px'><div style=)html"
       u8R"html('height: 70px'></div><div style='height: 75px; break-inside: avoid'></div></div>)html"
       u8R"html(</div><div rect="200 10 100 5" style='height: 5px'></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { columns: 5; column-gap: 0; column-fil)html"
      u8R"html(l: auto; width: 500px; height: 60px } .f { display: flex; flex-flow: nowrap; ali)html"
      u8R"html(gn-items: start; height: 130px })html",
      {u8R"html(<div class=c rect="0 0 500 60"><div class=f><div style='height: 75px; width: 50p)html"
       u8R"html(x'></div></div><div rect="200 10 100 5" style='height: 5px'></div></div>)html",
       u8R"html(<div class=c rect="0 0 500 60"><div class=f><div style='width: 50px'><div style=)html"
       u8R"html('height: 70px'></div><div style='height: 75px; break-inside: avoid'></div></div>)html"
       u8R"html(</div><div rect="200 10 100 5" style='height: 5px'></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { columns: 5; column-gap: 0; column-fil)html"
      u8R"html(l: auto; width: 500px; height: 60px } .f { display: flex; flex-flow: wrap; align)html"
      u8R"html(-items: start; height: 130px })html",
      {u8R"html(<div class=c rect="0 0 500 60"><div class=f><div style='height: 75px; width: 50p)html"
       u8R"html(x; margin-top: 55px; break-inside: avoid'></div></div><div rect="200 10 100 5" s)html"
       u8R"html(tyle='height: 5px'></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { columns: 5; column-gap: 0; column-fil)html"
      u8R"html(l: auto; width: 500px; height: 60px } .f { display: flex; flex-flow: wrap; align)html"
      u8R"html(-items: start; height: 140px })html",
      {u8R"html(<div class=c rect="0 0 500 60"><div class=f><div style='height: 75px; width: 50p)html"
       u8R"html(x; break-inside: avoid'></div></div><div rect="200 20 100 5" style='height: 5px')html"
       u8R"html(></div></div>)html",
       u8R"html(<div class=c rect="0 0 500 60"><div class=f><div rect="200 10 50 40" style='heig)html"
       u8R"html(ht: 40px; width: 50px; margin-top: 130px; break-inside: avoid'></div></div><div )html"
       u8R"html(rect="200 20 100 5" style='height: 5px'></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { columns: 5; column-gap: 0; column-fil)html"
      u8R"html(l: auto; width: 500px; height: 60px } .f { display: flex; flex-flow: nowrap; ali)html"
      u8R"html(gn-items: end; height: 140px })html",
      {u8R"html(<div class=c rect="0 0 500 60"><div class=f><div style='height: 75px; width: 50p)html"
       u8R"html(x'></div></div><div rect="200 20 100 5" style='height: 5px'></div></div>)html",
       u8R"html(<div class=c rect="0 0 500 60"><div class=f><div style='width: 50px'><div style=)html"
       u8R"html('height: 80px'></div><div style='height: 75px; break-inside: avoid'></div></div>)html"
       u8R"html(</div><div rect="200 20 100 5" style='height: 5px'></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { columns: 5; column-gap: 0; column-fil)html"
      u8R"html(l: auto; width: 500px; height: 60px } .f { display: flex; flex-flow: wrap; align)html"
      u8R"html(-items: end; height: 140px })html",
      {u8R"html(<div class=c rect="0 0 500 60"><div class=f><div style='height: 75px; width: 50p)html"
       u8R"html(x; margin-top: 65px; break-inside: avoid'></div></div><div rect="200 20 100 5" s)html"
       u8R"html(tyle='height: 5px'></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { columns: 5; column-gap: 0; column-fil)html"
      u8R"html(l: auto; width: 500px; height: 60px } .f { display: flex; flex-flow: nowrap; ali)html"
      u8R"html(gn-items: start; height: 140px })html",
      {u8R"html(<div class=c rect="0 0 500 60"><div class=f><div style='height: 75px; width: 50p)html"
       u8R"html(x; margin-top: 65px; break-inside: avoid'></div></div><div rect="200 20 100 5" s)html"
       u8R"html(tyle='height: 5px'></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { columns: 5; column-gap: 0; column-fil)html"
      u8R"html(l: auto; width: 500px; height: 60px } .f { display: flex; flex-flow: wrap; align)html"
      u8R"html(-items: end; height: 170px })html",
      {u8R"html(<div class=c rect="0 0 500 60"><div class=f><div style='height: 75px; width: 50p)html"
       u8R"html(x; break-inside: avoid'></div></div><div rect="200 50 100 5" style='height: 5px')html"
       u8R"html(></div></div>)html",
       u8R"html(<div class=c rect="0 0 500 60"><div class=f><div style='height: 40px; width: 50p)html"
       u8R"html(x; margin-top: 160px; break-inside: avoid'></div></div><div rect="200 50 100 5" )html"
       u8R"html(style='height: 5px'></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { columns: 5; column-gap: 0; column-fil)html"
      u8R"html(l: auto; width: 500px; height: 60px } .f { display: flex; flex-flow: nowrap; ali)html"
      u8R"html(gn-items: start; height: 170px })html",
      {u8R"html(<div class=c rect="0 0 500 60"><div class=f><div style='height: 75px; width: 50p)html"
       u8R"html(x; break-inside: avoid'></div></div><div rect="200 50 100 5" style='height: 5px')html"
       u8R"html(></div></div>)html",
       u8R"html(<div class=c rect="0 0 500 60"><div class=f><div style='height: 40px; width: 50p)html"
       u8R"html(x; margin-top: 160px; break-inside: avoid'></div></div><div rect="200 50 100 5" )html"
       u8R"html(style='height: 5px'></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { columns: 5; column-gap: 0; column-fil)html"
      u8R"html(l: auto; width: 500px; height: 60px } .f { display: flex; flex-flow: wrap; align)html"
      u8R"html(-items: start; height: 170px })html",
      {u8R"html(<div class=c rect="0 0 500 60"><div class=f><div style='height: 75px; width: 50p)html"
       u8R"html(x'></div></div><div rect="200 50 100 5" style='height: 5px'></div></div>)html",
       u8R"html(<div class=c rect="0 0 500 60"><div class=f><div style='width: 50px'><div style=)html"
       u8R"html('height: 110px'></div><div style='height: 75px; break-inside: avoid'></div></div)html"
       u8R"html(></div><div rect="200 50 100 5" style='height: 5px'></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { columns: 5; column-gap: 0; column-fil)html"
      u8R"html(l: auto; width: 500px; height: 60px } .f { display: flex; flex-flow: nowrap; ali)html"
      u8R"html(gn-items: end; height: 170px })html",
      {u8R"html(<div class=c rect="0 0 500 60"><div class=f><div style='height: 75px; width: 50p)html"
       u8R"html(x; margin-top: 95px; break-inside: avoid'></div></div><div rect="200 50 100 5" s)html"
       u8R"html(tyle='height: 5px'></div></div>)html"});
  }
}
