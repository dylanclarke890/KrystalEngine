#include "catch2/catch_test_macros.hpp"
#include "catch2/generators/catch_generators.hpp"
#include "Krystal.Web.Tests/BoxLayout/BlockLayoutTestUtils.hpp"
#include "Krystal.Web.Tests/BoxLayout/LayoutTestUtils.hpp"
#include "Krystal.Web.Tests/Loader/NavigationTestUtils.hpp"
#include "Krystal.Web/BoxLayout/LayoutBoxTree.hpp"
#include "Krystal.Web/HTML/Elements/HTMLImageElement.hpp"
#include "Krystal.Web/Loader/Cache/CachedImage.hpp"

namespace krys::web::layout::tests
{
  TEST_CASE("BlockLayout: what keyword widths make a shrink-to-fit container",
            "[Layout][BlockLayout][css-sizing-3:intrinsic-contribution]")
  {
    // A keyword's is the content's own width, as a minimum or maximum too, whatever the box's width;
    // `stretch` asks for nothing but fills what others make it.
    using Case = Pair<utf8_string, utf8_string>;
    auto [content, expected] = GENERATE(
      values<Case>({{u8"<div style='width: min-content'>aa a</div>", u8"20x20"},
                    {u8"<div style='width: max-content'>aa a</div>", u8"40x10"},
                    {u8"<div style='width: fit-content'>aa a</div>", u8"40x10"},
                    {u8"<div style='width: 10px; min-width: max-content'>aa a</div>", u8"40x10"},
                    {u8"<div style='width: 10px; min-width: min-content'>aa a</div>", u8"20x20"},
                    {u8"<div style='width: 10px; min-width: fit-content'>aa a</div>", u8"40x10"},
                    {u8"<div style='width: 90px; max-width: max-content'>aa a</div>", u8"40x10"},
                    {u8"<div style='width: 90px; max-width: min-content'>aa a</div>", u8"20x20"},
                    {u8"<div style='width: 10px; min-width: stretch'>a</div><div>aaa</div>", u8"30x20"},
                    {u8"<div style='width: 50px; max-width: stretch'>a</div>", u8"50x10"}}));
    CAPTURE(content);
    ResolverFixture fixture {
      AhemDocument(u8"#a { float: left }", u8"<section id=a>" + content + u8"</section>")};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);
    auto dump = DumpFragmentTree(LayoutBoxTree(tree, BlockLayoutViewportSize), tree);
    INFO(reinterpret_cast<const char *>(dump.c_str()));
    CHECK(dump.contains(u8"section#a at (0,0) size " + expected + u8"\n"));
  }

  TEST_CASE("BlockLayout: list items in style containment match the render tree",
            "[Layout][BlockLayout][css-contain-2]")
  {
    // Style containment scopes a list's numbering: items inside it start their own list.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"li { list-style-position: inside }",
      u8R"html(<ol start=9><li id=a1>x</li><div style="contain: style"><li id=a2>x</li><li id=a3>x</li></div><li id=a4>x</li>)html"
      u8R"html(</ol><ol start=9><li id=b1>x</li><div style="contain: content"><div><li id=b2>x</li></div></div></ol>)html"));
  }

  TEST_CASE("BlockLayout: images with min and max sizes match the render tree",
            "[Layout][BlockLayout][css-sizing-4:aspect-ratio-size-transfers]")
  {
    // With an auto width and height, each axis's min and max carry to the other through the 8x8 image's
    // ratio, and each axis is clamped on its own, so the ratio may not survive.
    LoaderFixture loader;
    loader.Strategy.Resources[u8"file:///image.png"] = Span<const uint8>(BlockLayoutTestPNG);
    PageInFrameFixture fixture(
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } section { width: 300px } img { display: block; )html"
      u8R"html(margin-bottom: 4px }</style><section><img id=natural src="file:///image.png" style="max-width: 4px">)html"
      u8R"html(<img src="file:///image.png" style="max-height: 4px"><img src="file:///image.png" style="min-width: 20px">)html"
      u8R"html(<img src="file:///image.png" style="min-height: 12px">)html"
      u8R"html(<img src="file:///image.png" style="max-width: 6px; max-height: 2px">)html"
      u8R"html(<img src="file:///image.png" style="min-width: 16px; max-height: 10px">)html"
      u8R"html(<img src="file:///image.png" style="max-width: 4px; min-height: 10px">)html"
      u8R"html(<img src="file:///image.png" style="min-height: 14px; padding: 3px; box-sizing: border-box">)html"
      u8R"html(<img src="file:///image.png" style="max-width: 50%; min-height: 20px"></section>)html",
      SizeI(800, 600));
    (void)fixture.Document->UpdateLayout();
    RunNetworkingTasks();
    (void)fixture.Document->UpdateLayout();
    auto *cachedImage = Downcast<HTMLImageElement>(fixture.ById(u8"natural")).GetCachedImage();
    REQUIRE(cachedImage);
    REQUIRE(cachedImage->HasImage());

    auto tree = BoxTree::Build(*fixture.Document);
    CheckFragmentsMatchRenderTree(LayoutBoxTree(tree, BlockLayoutViewportSize), LayoutPoint {}, tree);
  }

  TEST_CASE("BlockLayout: aspect ratios match the render tree",
            "[Layout][BlockLayout][css-sizing-4:aspect-ratio]")
  {
    // An auto height comes from the width through the ratio (its content may make it taller, unless a min
    // height or overflow says otherwise); an auto width from a definite height; and min and max sizes carry
    // through the ratio from the other axis.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { width: 200px; margin-bottom: 10px } div { aspect-ratio: 2 }",
      u8R"html(<section><div id=a></div><div id=b style="width: 60px; padding: 3px 5px; border: 2px solid"></div><div id=c style="width: 50px; box-sizing: border-box; padding: 5px"></div></section>)html"
      u8R"html(<section><div id=d style="width: 40px">xx xx xx xx xx xx</div><div id=e style="width: 40px; min-height: 0">xx xx xx xx xx xx</div><div id=f style="width: 40px; overflow: hidden">xx xx xx</div></section>)html"
      u8R"html(<section><div id=g style="height: 30px"></div><div id=h style="height: 30px">xxxxxxxx</div><div id=i style="height: 30px; max-width: 40px"></div><div id=j style="aspect-ratio: auto 1 / 2; width: 20px; padding: 2px"></div></section>)html"
      u8R"html(<section><div id=k style="max-height: 50px"></div><div id=l style="min-height: 120px; width: 50px"></div><div id=m style="max-width: 100px; min-height: 20px"></div></section>)html"
      u8R"html(<section><div id=n style="width: 100px"><div id=o style="height: 50%; aspect-ratio: auto"></div></div><div id=p style="float: left; height: 20px"></div><div id=q style="float: left; max-height: 10px">x</div></section>)html"
      u8R"html(<section><span id=r style="display: inline-block; height: 16px">x</span><span id=s style="display: inline-block; aspect-ratio: 1; width: 25px"></span></section>)html"
      u8R"html(<section><div id=t style="min-height: 120px"></div><div id=u style="max-height: 20px"></div></section>)html"
      u8R"html(<section><div id=v style="float: left"><div id=w style="height: 20px; aspect-ratio: 3"></div></div>)html"
      u8R"html(<div id=x style="float: left; clear: left"><div id=y style="max-height: 10px; aspect-ratio: 2">xxxxxxxx</div></div>)html"
      u8R"html(<div id=z style="float: left; clear: left"><div id=z1 style="min-height: 30px; aspect-ratio: 2"></div></div></section>)html"));
  }

  TEST_CASE("BlockLayout: images with aspect ratios match the render tree",
            "[Layout][BlockLayout][css-sizing-4:aspect-ratio]")
  {
    // `aspect-ratio` replaces an image's natural ratio, or with `auto` gives it one only when it has none;
    // with `box-sizing: border-box`, a ratio alone is of its border box.
    LoaderFixture loader;
    loader.Strategy.Resources[u8"file:///image.png"] = Span<const uint8>(BlockLayoutTestPNG);
    PageInFrameFixture fixture(
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } section { width: 200px; margin-bottom: 10px })html"
      u8R"html( img { display: block }</style><section>)html"
      u8R"html(<img id=b src="file:///image.png" style="aspect-ratio: 2; width: 40px">)html"
      u8R"html(<img id=c src="file:///image.png" style="aspect-ratio: 1 / 2; height: 30px"><img id=d src="file:///image.png" style="aspect-ratio: auto 3; width: 30px">)html"
      u8R"html(<img id=e src="file:///image.png" style="aspect-ratio: 2; width: 40px; padding: 4px; box-sizing: border-box">)html"
      u8R"html(<img id=f src="file:///image.png" style="aspect-ratio: auto 2; width: 40px; padding: 4px; box-sizing: border-box">)html"
      u8R"html(<img id=g style="aspect-ratio: 2; width: 40px; border: 1px solid"></section>)html",
      SizeI(800, 600));
    (void)fixture.Document->UpdateLayout();
    RunNetworkingTasks();
    (void)fixture.Document->UpdateLayout();
    auto *cachedImage = Downcast<HTMLImageElement>(fixture.ById(u8"b")).GetCachedImage();
    REQUIRE(cachedImage);
    REQUIRE(cachedImage->HasImage());

    auto tree = BoxTree::Build(*fixture.Document);
    CheckFragmentsMatchRenderTree(LayoutBoxTree(tree, BlockLayoutViewportSize), LayoutPoint {}, tree);
  }

  TEST_CASE("BlockLayout: absolutely positioned boxes with aspect ratios match the render tree",
            "[Layout][BlockLayout][css-sizing-4:aspect-ratio]")
  {
    // An auto width comes from a specified height, or from top and bottom unless left and right are set too;
    // otherwise an auto height comes from the width, even between top and bottom.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { position: relative; width: 200px; height: 100px; margin-bottom: 10px } div { position: "
      u8"absolute; aspect-ratio: 2 }",
      u8R"html(<section><div id=a style="height: 20px"></div><div id=b style="top: 10px; bottom: 50px; left: 5px"></div><div id=c style="top: 10px; bottom: 50px; left: 5px; right: 5px"></div></section>)html"
      u8R"html(<section><div id=d style="width: 40px; top: 30px"></div><div id=e style="left: 0; right: 100px"></div><div id=f style="height: 10px">xxxxxxxx</div><div id=g style="top: 0; max-height: 15px">x</div></section>)html"));
  }

  TEST_CASE("BlockLayout: intrinsic sizing keywords match the render tree",
            "[Layout][BlockLayout][css-sizing-3:sizing-values]")
  {
    // `min-content`, `max-content` and `fit-content` widths, and min and max widths, size a block by its
    // content, in flow, floated, and in an inline block's intrinsic widths.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { width: 100px; border: 1px solid; margin-bottom: 10px } div { border: 2px solid; padding: "
      u8"1px }",
      u8R"html(<section><div id=a style="width: min-content">xx xxx x</div><div id=b style="width: max-content">xx xxx x</div><div id=c style="width: fit-content">xx xxx x</div><div id=d style="width: fit-content">xxxx xxxx xxxx</div></section>)html"
      u8R"html(<section><div id=e style="min-width: max-content; width: 10px">xx xxx</div><div id=f style="max-width: min-content">xx xxx x</div><div id=g style="min-width: min-content; width: 0">xxx xx</div><div id=h style="max-width: fit-content">xx x</div></section>)html"
      u8R"html(<section><div id=i style="float: left; width: min-content">xx xxx x</div><span id=j style="display: inline-block"><div id=k style="width: max-content">xx xxx</div><div id=l style="max-width: min-content">xxxx xx</div></span></section>)html"
      u8R"html(<section><span id=m style="display: inline-block"><div id=n style="min-width: max-content">xx xxx</div></span><div id=o style="width: stretch; margin: 0 5px"></div></section>)html"
      u8R"html(<section style="width: 20px"><span id=p style="display: inline-block"><div id=q style="width: max-content">xx xxx</div></span><span id=r style="display: inline-block"><div id=s style="min-width: max-content">xx xxx</div></span></section>)html"));
    // In a flex container, keyword widths are the items' hypothetical sizes, and keyword flex bases too.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { display: flex; width: 200px; border: 1px solid; margin-bottom: 10px } div { border: 2px "
      u8"solid }",
      u8R"html(<section><div id=a style="width: min-content">xx xxx x</div><div id=b style="width: max-content">xx xxx</div><div id=c style="flex-basis: min-content">xx xxx</div></section>)html"
      u8R"html(<section><div id=d style="flex-basis: max-content">xx xxx</div><div id=e style="flex-basis: fit-content; flex-grow: 1">xx xxx</div><div id=f style="max-width: min-content; flex-grow: 1">xx xxx</div></section>)html"
      u8R"html(<section style="flex-direction: column"><div id=g style="width: min-content">xx xxx x</div><div id=h style="width: fit-content">xx xxx x</div><div id=i style="width: max-content; align-self: flex-start">xx</div></section>)html"));
  }

  TEST_CASE("BlockLayout: size containment matches the render tree", "[Layout][BlockLayout][css-contain-2]")
  {
    // A size-contained box is sized as if it were empty, or as its contain-intrinsic-size says, its
    // content still laid out in it.
    constexpr auto style =
      u8R"html(<!DOCTYPE html><style>body { font: 16px/20px "Liberation Sans" }</style>)html";
    SECTION("blocks")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=a style="contain: size; border: 1px solid">text<div style="height: 40px"></div></div><div id=b style="contain: size; contain-intrinsic-size: 100px 30px; padding: 4px">text</div><div id=c style="contain: size; min-height: 10px; height: 25px">x</div>after)html");
    }
    SECTION("shrink to fit")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=a style="float: left; contain: size; border: 1px solid">wide text here</div><div id=b style="float: left; contain: size; contain-intrinsic-size: 60px 20px">wide text here</div><div id=c style="float: left; contain: inline-size; border: 1px solid">wide text here</div><div id=d style="float: left; contain: inline-size; contain-intrinsic-width: 50px">wide text here</div><span id=e style="display: inline-block; contain: size">ib</span><div id=f style="width: max-content; contain: size; contain-intrinsic-size: 70px 10px">t</div>)html");
    }
    SECTION("columns")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=a style="float: left; contain: size; columns: 3; column-width: 40px">text</div><div id=b style="float: left; contain: size; columns: 2; contain-intrinsic-size: 90px 30px">text</div>)html");
    }
    SECTION("flex")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=a style="display: flex; contain: size; border: 1px solid"><div style="height: 30px">item</div></div><div id=b style="display: inline-flex; contain: size; contain-intrinsic-size: 80px 25px"><div>item</div></div><div id=c style="display: flex"><div id=d style="contain: size">contained item</div><div>other</div></div>)html");
    }
    SECTION("grid")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=a style="display: grid; contain: size; border: 1px solid"><div style="height: 30px">item</div></div><div id=b style="display: inline-grid; contain: size; contain-intrinsic-size: 80px 25px"><div>item</div></div><div id=c style="display: grid; contain: size; grid-template-rows: 20px auto"><div>a</div><div>b</div></div>)html");
    }
    SECTION("grid tracks")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=a style="display: inline-grid; contain: size; grid-template-columns: repeat(auto-fit, 30px); contain-intrinsic-size: 100px 40px"><div>a</div></div><div id=b style="display: grid; contain: size; grid-template-rows: 1fr 2fr; contain-intrinsic-size: auto 60px"><div>a</div><div>b</div></div><div id=c style="display: inline-grid; contain: inline-size; grid-template-columns: auto 1fr"><div>wide item text</div><div>b</div></div><div id=d style="float: left; display: grid; contain: size; grid-template-columns: repeat(auto-fill, minmax(20px, 1fr))"><div>x</div></div>)html");
    }
    SECTION("empty grids")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=a style="display: inline-grid; contain: size; grid-template-columns: repeat(auto-fit, 30px)"><div>a</div></div><div id=b style="display: grid; contain: size; grid-template-rows: repeat(auto-fit, 20px)"><div>a</div></div><div id=c style="display: inline-grid; contain: size; grid-template-columns: 1fr 2fr"><div>first item</div><div>second</div></div><div id=d style="display: inline-grid; contain: size; contain-intrinsic-size: 100px 20px; grid-template-columns: 30px 30px; column-gap: 15px"><div>a</div><div>b</div></div>)html");
    }
    SECTION("replaced without a ratio")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<img id=a style="contain: size; width: 100px" src="data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOw1hAL8BAJ0BAAAAAElFTkSuQmCC"><img id=c style="contain: size; contain-intrinsic-size: 40px 20px; width: 100px" src="data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOw1hAL8BAJ0BAAAAAElFTkSuQmCC"><img id=b style="contain: inline-size; height: 40px" src="data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOw1hAL8BAJ0BAAAAAElFTkSuQmCC">)html");
    }
    SECTION("replaced and tables")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<img id=a style="contain: size" src="data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOw1hAL8BAJ0BAAAAAElFTkSuQmCC"><img id=b style="contain: size; contain-intrinsic-size: 30px 20px" src="data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOw1hAL8BAJ0BAAAAAElFTkSuQmCC"><table id=c style="contain: size; border: 1px solid"><tr><td>cell</td></tr></table>)html");
    }
    SECTION("vertical")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=a style="writing-mode: vertical-rl; contain: size; contain-intrinsic-size: 30px 60px; float: left">vertical</div><div id=b style="writing-mode: vertical-rl; contain: inline-size; float: left">vertical text</div>)html");
    }
  }

  TEST_CASE("BlockLayout: a size-contained grid sizes its rows in its content height",
            "[Layout][BlockLayout][css-contain-2]")
  {
    // Its rows are sized again in the height its containment gives its content, 40px. (The render tree
    // sizes them in that height with its border and padding added, 46px; KNOWN-ISSUES.md.)
    ResolverFixture fixture {
      u8R"html(<!DOCTYPE html><style>body { margin: 0; font: 16px/20px "Liberation Sans" }</style>)html"
      u8R"html(<div style="display: grid; contain: size; contain-intrinsic-size: auto 40px; padding: 3px">)html"
      u8R"html(<div>a</div></div>)html"};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);
    CHECK(DumpFragmentTree(LayoutBoxTree(tree, BlockLayoutViewportSize), tree)
          == u8"(initial containing block) at (0,0) size 800x600\n"
             u8"  html at (0,0) size 800x46\n"
             u8"    body at (0,0) size 800x46\n"
             u8"      div at (0,0) size 800x46\n"
             u8"        div at (3,3) size 794x40\n"
             u8"          line at (0,0) size 794x20\n"
             u8"            \"a\" at (0,1) size 8.890625x17\n");
  }

  TEST_CASE("BlockLayout: inline-blocks with layout containment have no baseline",
            "[Layout][BlockLayout][css-contain-2]")
  {
    CheckBlockLayoutMatchesRenderTree(
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
      u8R"html(span { display: inline-block; margin: 3px }</style>x <span id=a style="contain)html"
      u8R"html(: layout">in<br>side</span> x <span id=b><div style="contain: layout">in</div>)html"
      u8R"html(</span> x <span id=c><div>one</div><div style="contain: layout">two</div></spa)html"
      u8R"html(n> x<br>x <input id=d style="contain: layout"> x <textarea id=e style="contain)html"
      u8R"html(: layout"></textarea> x <span id=f style="contain: layout"><input type=button )html"
      u8R"html(value=B></span> x)html");
  }

  TEST_CASE("BlockLayout: a skipped box takes its last remembered size",
            "[Layout][BlockLayout][css-contain-2]")
  {
    // While its content is skipped, `contain-intrinsic-size: auto` sizes it as it was last laid out, as
    // the render tree does.
    web::tests::NavigationFixture fixture(
      u8R"html(<style>body { margin: 0 }</style><div id=box )html"
      u8R"html(style="contain-intrinsic-size: auto 300px"><div style="height: 120px">)html"
      u8R"html(</div></div>)html");
    auto &box = fixture.ById(u8"box");
    fixture.Frame->UpdateRendering();
    REQUIRE(box.LastRememberedLogicalHeight() == LayoutUnit(120));
    REQUIRE_FALSE(
      box.SetAttribute(u8"style", u8"contain-intrinsic-size: auto 300px; content-visibility: hidden")
        .HasException());
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);
    CHECK(DumpFragmentTree(LayoutBoxTree(tree, BlockLayoutViewportSize), tree)
          == u8"(initial containing block) at (0,0) size 800x600\n"
             u8"  html at (0,0) size 800x120\n"
             u8"    body at (0,0) size 800x120\n"
             u8"      div#box at (0,0) size 800x120\n");
  }

  TEST_CASE("BlockLayout: content visibility matches the render tree", "[Layout][BlockLayout][css-contain-2]")
  {
    // A box whose content is skipped lays out none of it, sized as its size containment sizes it.
    constexpr auto style =
      u8R"html(<!DOCTYPE html><style>body { font: 16px/20px "Liberation Sans" }</style>)html";
    SECTION("hidden")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=a style="content-visibility: hidden; border: 2px solid; padding: 3px">Skipped <b>content</b><div style="height: 50px"></div></div><div id=b style="content-visibility: hidden; contain-intrinsic-size: 120px 40px; width: max-content">x</div><div id=c style="content-visibility: hidden; float: left; contain-intrinsic-size: 30px 20px"><p>float</p></div><span id=d style="display: inline-block; content-visibility: hidden; contain-intrinsic-size: 25px 15px; border: 1px solid">i</span> after)html");
    }
    SECTION("hidden positioned")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=a style="content-visibility: hidden; height: 60px; border: 1px solid"><div style="position: absolute; top: 0; width: 20px; height: 20px"></div><div style="position: relative; height: 10px"></div></div><div id=b style="position: relative; content-visibility: hidden; height: 30px"><span style="position: absolute; top: 5px">abs</span></div>)html");
    }
    SECTION("hidden flex and grid")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=a style="display: flex; content-visibility: hidden; contain-intrinsic-size: auto 30px"><div>item</div></div><div id=b style="display: grid; content-visibility: hidden"><div>item</div></div><table id=c style="content-visibility: hidden"><tr><td>cell</td></tr></table>)html");
    }
    SECTION("visible and auto")
    {
      CheckBlockLayoutMatchesRenderTree(
        utf8_string(style)
        + u8R"html(<div id=a style="content-visibility: visible">shown</div><div id=b style="content-visibility: auto; contain-intrinsic-size: auto 30px">near the top, so shown</div>)html");
    }
  }

  TEST_CASE("BlockLayout: heights that are their content's",
            "[Layout][BlockLayout][css-sizing-3:sizing-values]")
  {
    // As heights, `min-content` and so on act as auto; as minimum and maximum ones, they're the content's
    // height, or a ratio's from the width, percentages in the content staying those of the specified height.
    CheckBlockLayoutScenes(
      u8".a { width: 50px; background: red } .b { height: 20px }",
      {u8R"html(<div class=a style="height: min-content"><div class=b></div></div>)html"});
    CheckBlockLayoutScenes(
      u8".a { width: 50px } .b { height: 20px }",
      {u8R"html(<div class=a style="height: 50px; max-height: min-content"><div class=b></div></div>)html",
       u8R"html(<div class=a style="height: 50px; max-height: fit-content; padding: 3px; box-sizing: )html"
       u8R"html(border-box"><div class=b></div></div>)html",
       u8R"html(<div class=a style="height: 100px; max-height: fit-content; padding: 3px; border: )html"
       u8R"html(1px solid"><div class=b></div></div>)html",
       u8R"html(<div class=a style="height: 10px; min-height: fit-content; padding: 3px; box-sizing: )html"
       u8R"html(border-box"><div class=b></div></div>)html"});
    CheckBlockLayoutScenes(
      u8".a { width: 50px } .b { height: 50% }",
      {u8R"html(<div class=a style="height: 60px; max-height: min-content"><div class=b></div></div>)html"});
    CheckBlockLayoutScenes(
      u8".a { width: 60px }",
      {u8R"html(<div class=a style="height: min-content; aspect-ratio: 2"></div>)html"
       u8R"html(<div class=a style="height: fit-content; aspect-ratio: 2"><div style="height: 50px">)html"
       u8R"html(</div></div>)html"});
    CheckBlockLayoutScenes(
      u8R"html(fieldset { width: 50px; margin: 0; padding: 0; border: 2px solid } legend { padding: )html"
      u8R"html(0 } .b { height: 20px })html",
      {u8R"html(<fieldset><legend>aa</legend><div class=b></div></fieldset>)html",
       u8R"html(<fieldset style="height: min-content"><legend>aa</legend><div class=b></div>)html"
       u8R"html(</fieldset>)html",
       u8R"html(<fieldset style="height: 100px; max-height: min-content"><legend>aa</legend>)html"
       u8R"html(<div class=b></div></fieldset>)html",
       u8R"html(<fieldset style="height: 100px"><legend>aa</legend><div class=b></div></fieldset>)html"});
    CheckBlockLayoutScenes(
      u8".a { float: left; width: 50px } .b { height: 20px }",
      {u8R"html(<div class=a style="height: 50px; max-height: max-content"><div class=b></div></div>)html"});
    CheckBlockLayoutRects(
      u8".a { width: 50px } .b { height: 20px }",
      {u8R"html(<div class=a rect="0 0 50 20" style="height: 10px; min-height: min-content">)html"
       u8R"html(<div class=b></div></div><div rect="0 20 800 0"></div>)html",
       u8R"html(<div class=a rect="0 0 50 20" style="max-height: 5px; min-height: max-content">)html"
       u8R"html(<div class=b></div></div>)html",
       u8R"html(<div rect="0 0 56 26" class=a style="height: 10px; min-height: max-content; padding: )html"
       u8R"html(3px"><div rect="3 3 50 20" class=b></div></div>)html"});
    CheckBlockLayoutRects(
      u8".a { width: 50px } .b { height: 50% }",
      {u8R"html(<div class=a rect="0 0 50 35" style="height: 10px; min-height: max-content">)html"
       u8R"html(<div class=b rect="0 0 50 5"></div><div style="height: 30px"></div></div>)html"});
    CheckBlockLayoutRects(
      u8".a { width: 50px }",
      {u8R"html(<div class=a rect="0 0 50 20" style="height: 5px; min-height: min-content">aaa bbb)html"
       u8R"html(</div>)html"});
    CheckBlockLayoutRects(
      u8".a { width: 60px }",
      {u8R"html(<div class=a rect="0 0 60 30" style="height: 5px; min-height: min-content; )html"
       u8R"html(aspect-ratio: 2">a</div><div class=a rect="0 30 60 30" style="height: 80px; )html"
       u8R"html(max-height: min-content; aspect-ratio: 2"><div style="height: 50px"></div></div>)html"});
    CheckBlockLayoutRects(
      u8".b { height: 20px }",
      {u8R"html(<fieldset rect="0 0 54 32" style="width: 50px; margin: 0; padding: 0; border: 2px )html"
       u8R"html(solid; height: 5px; min-height: min-content">)html"
       u8R"html(<legend rect="2 0 20 10" style="padding: 0">aa</legend>)html"
       u8R"html(<div class=b rect="2 10 50 20"></div></fieldset>)html"});
    CheckBlockLayoutRects(
      u8R"html(fieldset { width: 50px; margin: 0; padding: 0; border: 2px solid } legend { padding: )html"
      u8R"html(0 } .b { height: 20px })html",
      {u8R"html(<fieldset rect="0 0 54 32" style="height: 5px; min-height: min-content"><legend>aa)html"
       u8R"html(</legend><div class=b></div></fieldset>)html",
       u8R"html(<div style="height: 80px"><fieldset rect="0 0 54 80" style="height: stretch">)html"
       u8R"html(<legend>aa</legend><div class=b></div></fieldset></div>)html"});
    CheckBlockLayoutRects(
      u8".a { display: inline-block; width: 50px } .b { height: 20px }",
      {u8R"html(<div rect="0 0 50 20" class=a style="height: 10px; min-height: max-content">)html"
       u8R"html(<div rect="0 0 50 20" class=b></div></div>)html"});
    CheckBlockLayoutRects(
      u8".a { width: 50px; font: 10px Ahem }",
      {u8R"html(<div rect="0 0 50 20" class=a style="height: 5px; min-height: max-content">aaa bbb)html"
       u8R"html(</div>)html"});
    // A flex or grid container's are what its items come to in an auto height, which it then lays them out
    // in.
    CheckBlockLayoutScenes(
      u8".i { width: 50px; height: 20px }",
      {u8R"html(<div style="display: flex; flex-direction: column; width: 60px; height: 100px; )html"
       u8R"html(max-height: max-content"><div class=i></div><div style="flex: 1"></div></div>)html"});
    CheckBlockLayoutRects(
      u8".i { width: 50px; height: 20px }",
      {u8R"html(<div rect="0 0 800 20" style="display: flex; height: 5px; min-height: min-content">)html"
       u8R"html(<div class=i></div><div rect="50 0 10 20" style="width: 10px"></div></div>)html",
       u8R"html(<div rect="0 0 60 20" style="display: flex; width: 60px; overflow: auto; height: )html"
       u8R"html(5px; min-height: min-content"><div class=i></div></div>)html"});
    CheckBlockLayoutRects(
      u8".i { width: 50px }",
      {u8R"html(<div rect="0 0 60 30" style="display: grid; width: 60px; grid-template-rows: 30px; )html"
       u8R"html(height: 0; min-height: max-content"><div class=i rect="0 0 50 30"></div></div>)html"
       u8R"html(<div rect="0 30 60 30" style="display: grid; width: 60px; grid-template-rows: 30px; )html"
       u8R"html(height: 50px; max-height: max-content"><div class=i rect="0 30 50 30"></div></div>)html"});
    CheckBlockLayoutRects(
      u8".a { width: 50px } .b { height: 20px }",
      {u8R"html(<div rect="0 0 50 20" class=a style="display: flex; height: 10px; min-height: )html"
       u8R"html(max-content"><div rect="0 0 0 20" class=b></div></div>)html",
       u8R"html(<div rect="0 0 50 20" class=a style="display: grid; height: 10px; min-height: )html"
       u8R"html(max-content"><div rect="0 0 50 20" class=b></div></div>)html"});
    // A table's aren't, as it's never lower than its rows.
    CheckBlockLayoutScenes(
      u8"td { padding: 0 } table { border-spacing: 0 }",
      {u8R"html(<table style="height: min-content"><tr><td><div style="width: 10px; height: 20px">)html"
       u8R"html(</div></table>)html",
       u8R"html(<table style="height: 10px; min-height: max-content"><tr><td>)html"
       u8R"html(<div style="width: 10px; height: 20px"></div></table>)html"});
  }

  TEST_CASE("BlockLayout: heights that fill their container",
            "[Layout][BlockLayout][css-sizing-4:sizing-values]")
  {
    // `stretch` fills the containing block if that has a definite height, less the box's margins, but for
    // those that collapse with the containing block's; otherwise it's auto, or no limit.
    CheckBlockLayoutScenes(
      u8".a { width: 50px; border: 60px solid }",
      {u8R"html(<div style="height: 100px"><div class=a style="height: stretch"></div></div>)html"});
    CheckBlockLayoutRects(
      u8".c { height: 100px } .a { width: 50px } .b { height: 20px }",
      {u8R"html(<div class=c><div class=a rect="0 0 50 100" style="height: stretch"><div class=b>)html"
       u8R"html(</div></div></div>)html",
       u8R"html(<div class=c><div class=a rect="0 5 58 100" style="height: stretch; margin: 5px 0 )html"
       u8R"html(10px; padding: 3px; border: 1px solid"><div class=b></div></div></div>)html",
       u8R"html(<div class=c style="border-top: 1px solid">)html"
       u8R"html(<div class=a rect="0 6 50 95" style="height: stretch; margin: 5px 0 10px">)html"
       u8R"html(<div class=b></div></div></div>)html",
       u8R"html(<div class=c style="padding-bottom: 1px"><div class=a rect="0 5 50 90" )html"
       u8R"html(style="height: stretch; margin: 5px 0 10px"><div class=b></div></div></div>)html",
       u8R"html(<div class=c style="display: flow-root"><div class=a rect="0 5 50 85" style="height: )html"
       u8R"html(stretch; margin: 5px 0 10px"><div class=b></div></div></div>)html",
       u8R"html(<div class=c><div class=a rect="0 5 50 85" style="float: left; height: stretch; )html"
       u8R"html(margin: 5px 0 10px"><div class=b></div></div></div>)html",
       u8R"html(<div class=c><div class=a rect="0 5 50 85" style="display: inline-block; height: )html"
       u8R"html(stretch; margin: 5px 0 10px"><div class=b></div></div></div>)html",
       u8R"html(<div class=c><div class=a rect="0 0 50 100" style="min-height: stretch">)html"
       u8R"html(<div class=b></div></div></div><div class=c>)html"
       u8R"html(<div class=a rect="0 100 50 100" style="height: 150px; max-height: stretch">)html"
       u8R"html(<div class=b></div></div></div>)html"});
    CheckBlockLayoutRects(u8".c { height: 100px } .a { width: 50px } .b { height: 50% }",
                          {u8R"html(<div class=c><div class=a rect="0 0 50 100" style="height: stretch">)html"
                           u8R"html(<div class=b rect="0 0 50 50"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8".a { width: 50px } .b { height: 20px }",
      {u8R"html(<div><div class=a rect="0 0 50 20" style="height: stretch"><div class=b></div></div>)html"
       u8R"html(</div><div><div class=a rect="0 20 50 5" style="height: 5px; min-height: stretch">)html"
       u8R"html(<div class=b></div></div></div><div><div class=a rect="0 25 50 30" style="height: )html"
       u8R"html(30px; max-height: stretch"><div class=b></div></div></div>)html",
       u8R"html(<div rect="0 0 800 100" style="height: 100px">)html"
       u8R"html(<div rect="0 0 50 100" class=a style="display: flex; height: stretch">)html"
       u8R"html(<div rect="0 0 0 20" class=b></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8".c { height: 100px } .a { width: 50px }",
      {u8R"html(<div class=c>text<div class=a rect="0 10 50 100" style="height: stretch"></div>)html"
       u8R"html(</div>)html"});
    CheckBlockLayoutRects(
      u8"td { padding: 0 } table { border-spacing: 0 }",
      {u8R"html(<div rect="0 0 800 100" style="height: 100px">)html"
       u8R"html(<table rect="0 0 10 100" style="height: stretch"><tr><td rect="0 0 10 100">)html"
       u8R"html(<div rect="0 40 10 20" style="width: 10px; height: 20px"></div></table></div>)html"});
    // In a perpendicular writing mode, a width or height in either axis fills it.
    CheckBlockLayoutRects(
      u8".c { width: 100px; height: 80px } .v { writing-mode: vertical-rl }",
      {u8R"html(<div class=c style="border-top: 1px solid">)html"
       u8R"html(<div class=v rect="7 6 87 75" style="width: stretch; height: stretch; margin: 5px )html"
       u8R"html(6px 10px 7px"></div></div>)html",
       u8R"html(<div class="c v" style="border-right: 1px solid">)html"
       u8R"html(<div rect="7 5 87 65" style="width: stretch; margin: 5px 6px 10px 7px"></div></div>)html"});
  }

  TEST_CASE("BlockLayout: margins below content of another height",
            "[Layout][BlockLayout][css-sizing-4:aspect-ratio-margin-collapse]")
  {
    // The last children's bottom margins collapse with the box's if its height is its content's, and are
    // dropped if anything else makes it another one, or a ratio gives it one.
    CheckBlockLayoutRects(
      u8".c { width: 50px } .b { height: 20px; margin-bottom: 10px }",
      {u8R"html(<div class=c style="min-height: 40px"><div class=b></div></div>)html"
       u8R"html(<div class=c rect="0 40 50 10">a</div><div class=c style="max-height: 10px">)html"
       u8R"html(<div class=b></div></div><div class=c rect="0 60 50 10">a</div>)html"
       u8R"html(<div class=c style="min-height: 20px"><div class=b></div></div>)html"
       u8R"html(<div class=c rect="0 100 50 10">a</div>)html",
       u8R"html(<div class=c style="height: 50%"><div class=b></div></div>)html"
       u8R"html(<div class=c rect="0 30 50 10">a</div><div class=c style="height: min-content">)html"
       u8R"html(<div class=b></div></div><div class=c rect="0 70 50 10">a</div>)html"
       u8R"html(<div class=c style="height: stretch"><div class=b></div></div>)html"
       u8R"html(<div class=c rect="0 110 50 10">a</div><div class=c style="height: 20px">)html"
       u8R"html(<div class=b></div></div><div class=c rect="0 140 50 10">a</div>)html",
       u8R"html(<div class=c style="aspect-ratio: 5 / 2"><div class=b></div></div>)html"
       u8R"html(<div class=c rect="0 20 50 10">a</div><div rect="0 30 50 20" class=c style="height: )html"
       u8R"html(0; min-height: min-content"><div class=b></div></div>)html"
       u8R"html(<div class=c rect="0 50 50 10">a</div>)html"});
  }

  TEST_CASE("BlockLayout: flex items sized by keywords",
            "[Layout][BlockLayout][css-sizing-4:sizing-values][css-flexbox-1]")
  {
    // Across a row, `stretch` is of the container if that's definite, and otherwise of the line.
    CheckBlockLayoutScenes(
      u8".a { width: 50px } .b { height: 20px }",
      {u8R"html(<div style="display: flex; height: 100px"><div class=a style="height: min-content">)html"
       u8R"html(<div class=b></div></div></div>)html",
       u8R"html(<div style="display: flex; height: 100px">)html"
       u8R"html(<div class=a style="height: 90px; max-height: max-content"><div class=b></div></div>)html"
       u8R"html(</div>)html",
       u8R"html(<div style="display: flex; height: 100px">)html"
       u8R"html(<div class=a style="max-height: max-content"><div class=b></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8".f { display: flex } .b { width: 10px; height: 20px }",
      {u8R"html(<div class=f style="height: 100px"><div rect="5 5 10 90" style="height: stretch; )html"
       u8R"html(margin: 5px"><div class=b></div></div><div rect="20 0 10 100" style="align-self: )html"
       u8R"html(center; min-height: stretch"><div class=b></div></div>)html"
       u8R"html(<div rect="30 0 10 100" style="height: 150px; max-height: stretch"><div class=b>)html"
       u8R"html(</div></div></div>)html",
       u8R"html(<div class=f rect="0 0 800 60"><div rect="0 0 10 60" style="height: stretch; )html"
       u8R"html(align-self: start"><div class=b></div></div>)html"
       u8R"html(<div rect="10 0 10 60" style="height: 5px; min-height: stretch"><div class=b></div>)html"
       u8R"html(</div><div rect="20 0 10 60" style="height: 60px; max-height: stretch"><div class=b>)html"
       u8R"html(</div></div><div rect="30 0 10 40" style="width: 10px; height: 40px"></div></div>)html"});
    CheckBlockLayoutRects(
      u8".f { display: flex; flex-wrap: wrap; width: 50px } .b { width: 30px; height: 20px }",
      {u8R"html(<div class=f rect="0 0 50 100" style="height: 100px; align-content: start">)html"
       u8R"html(<div rect="0 0 30 100" style="height: stretch"><div class=b></div></div>)html"
       u8R"html(<div rect="0 100 30 40" style="width: 30px; height: 40px"></div></div>)html"});
    CheckBlockLayoutRects(
      u8".f { display: flex; flex-wrap: wrap; width: 50px } .b { width: 20px; height: 20px }",
      {u8R"html(<div class=f rect="0 0 50 60"><div rect="0 0 20 40" style="height: stretch">)html"
       u8R"html(<div class=b></div></div><div rect="20 0 20 40" style="width: 20px; height: 40px">)html"
       u8R"html(</div><div rect="0 40 20 20" style="height: stretch"><div class=b></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8".f { display: flex; height: 100px } .b { width: 10px; height: 20px }",
      {u8R"html(<div class=f><div rect="0 0 10 20" style="max-height: min-content"><div class=b>)html"
       u8R"html(</div></div><div rect="10 0 10 20" style="align-self: start; height: 5px; )html"
       u8R"html(min-height: max-content"><div class=b></div></div>)html"
       u8R"html(<div rect="20 0 10 20" style="height: fit-content"><div class=b></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8".f { display: flex; align-items: baseline } .b { width: 10px; height: 20px }",
      {u8R"html(<div class=f rect="0 0 800 42"><div rect="0 32 10 42" style="height: stretch">a)html"
       u8R"html(</div><div rect="10 0 10 40" style="width: 10px; height: 40px"></div></div>)html"});
    CheckBlockLayoutRects(
      u8".a { width: 50px } .b { height: 20px }",
      {u8R"html(<div rect="0 0 800 100" style="display: flex; height: 100px">)html"
       u8R"html(<div rect="0 0 50 20" class=a style="height: 10px; min-height: max-content">)html"
       u8R"html(<div rect="0 0 50 20" class=b></div></div></div>)html",
       u8R"html(<div rect="0 0 800 100" style="display: flex; height: 100px">)html"
       u8R"html(<div rect="5 5 50 90" class=a style="height: stretch; margin: 5px">)html"
       u8R"html(<div rect="5 5 50 20" class=b></div></div></div>)html"});
    // Down a column, it's of the container's height, if it has one.
    CheckBlockLayoutScenes(
      u8".f { display: flex; flex-direction: column; width: 60px } .b { height: 20px }",
      {u8R"html(<div class=f style="height: 100px"><div style="flex: 1; max-height: min-content">)html"
       u8R"html(<div class=b></div></div><div style="flex: 0 1 0px; min-height: max-content">)html"
       u8R"html(<div class=b></div></div><div style="flex: 1"></div></div>)html"});
    CheckBlockLayoutScenes(
      u8R"html(.f { display: flex; flex-flow: column wrap; height: 50px } .b { width: 20px; height: )html"
      u8R"html(20px })html",
      {u8R"html(<div class=f style="width: 100px; align-content: start"><div style="width: stretch">)html"
       u8R"html(<div class=b></div></div></div><div class=f style="width: min-content; )html"
       u8R"html(align-content: start"><div style="width: stretch"><div class=b></div></div>)html"
       u8R"html(<div style="width: 40px; height: 20px"></div></div>)html"});
    CheckBlockLayoutScenes(
      u8".f { display: flex; width: 100px } .b { width: 20px; height: 20px }",
      {u8R"html(<div class=f><div style="flex-basis: content; width: 50px"><div class=b></div></div>)html"
       u8R"html(<div style="flex-basis: stretch; flex-shrink: 0"><div class=b></div></div></div>)html"});
    CheckBlockLayoutScenes(
      u8".a { width: 50px } .b { height: 20px }",
      {u8R"html(<div style="display: flex; flex-direction: column; height: 100px">)html"
       u8R"html(<div class=a style="flex: 0 0 min-content; height: 50px"><div class=b></div></div>)html"
       u8R"html(</div>)html",
       u8R"html(<div style="display: flex; flex-direction: column; height: 100px">)html"
       u8R"html(<div class=a style="flex-shrink: 0; height: max-content"><div class=b></div></div>)html"
       u8R"html(</div>)html",
       u8R"html(<div style="display: flex; flex-direction: column; height: 100px">)html"
       u8R"html(<div class=a style="flex: 1; max-height: min-content"><div class=b></div></div>)html"
       u8R"html(</div>)html",
       u8R"html(<div style="display: flex; flex-direction: column; height: 100px">)html"
       u8R"html(<div class=a style="flex: 0 0 10px; min-height: max-content"><div class=b></div>)html"
       u8R"html(</div></div>)html"});
    CheckBlockLayoutRects(
      u8".f { display: flex; flex-direction: column; width: 60px } .b { height: 20px }",
      {u8R"html(<div class=f style="height: 100px"><div rect="5 5 50 90" style="flex: none; height: )html"
       u8R"html(stretch; margin: 5px"><div class=b></div></div></div><div class=f>)html"
       u8R"html(<div rect="0 100 60 20" style="height: stretch"><div class=b></div></div></div>)html",
       u8R"html(<div class=f style="height: 100px"><div rect="0 0 60 100" style="flex-basis: )html"
       u8R"html(stretch; flex-shrink: 0"><div class=b></div></div></div>)html"
       u8R"html(<div class=f style="height: 100px"><div rect="0 100 60 20" style="flex-basis: )html"
       u8R"html(content; height: 50px"><div class=b></div></div>)html"
       u8R"html(<div rect="0 120 60 20" style="flex-basis: min-content; height: 50px"><div class=b>)html"
       u8R"html(</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8".a { width: 50px } .b { height: 20px }",
      {u8R"html(<div rect="0 0 800 100" style="display: flex; flex-direction: column; height: )html"
       u8R"html(100px"><div rect="0 0 50 100" class=a style="flex: none; height: stretch">)html"
       u8R"html(<div rect="0 0 50 20" class=b></div></div></div>)html"});
    // A flex base size leaves out the item's minimum and maximum.
    CheckBlockLayoutScenes(
      u8".x { width: 40px; height: 20px }",
      {u8R"html(<div style="display: flex; width: 100px"><div class=x style="min-width: )html"
       u8R"html(min-content">aaaa a</div><div class=x style="width: 10px; min-width: max-content">aa )html"
       u8R"html(a</div></div>)html"});
    CheckBlockLayoutRects(
      u8".f { display: flex; flex-direction: column; width: 50px; height: 200px }",
      {u8R"html(<div class=f><div rect="0 0 50 100" style="flex: 1 1 auto; min-height: 50px">a</div>)html"
       u8R"html(<div rect="0 100 50 100" style="flex: 1 1 auto">a</div></div>)html"});
    CheckBlockLayoutRects(
      u8".f { display: flex; width: 200px }",
      {u8R"html(<div class=f><div rect="0 0 100 10" style="flex: 1 1 auto; min-width: 50px">a</div>)html"
       u8R"html(<div rect="100 0 100 10" style="flex: 1 1 auto">a</div></div>)html"});
    CheckBlockLayoutRects(
      u8"img { background: red }",
      {u8R"html(<div rect="0 0 800 200" style="display: flex; flex-direction: column; height: )html"
       u8R"html(200px"><div rect="0 0 800 100" style="flex: 1 1 auto; min-height: 50px">x</div>)html"
       u8R"html(<div rect="0 100 800 100" style="flex: 1 1 auto">y</div></div>)html"});
  }

  TEST_CASE("BlockLayout: grid items sized by keywords",
            "[Layout][BlockLayout][css-sizing-4:sizing-values][css-grid-2]")
  {
    // They're of the item's grid area, or its content.
    CheckBlockLayoutScenes(
      u8R"html(.g { display: grid; width: 80px; grid-template-rows: minmax(0, 1fr) } .b { width: )html"
      u8R"html(10px; height: 20px })html",
      {u8R"html(<div class=g><div style="min-height: max-content"><div class=b></div></div></div>)html"});
    CheckBlockLayoutScenes(
      u8".a { width: 50px } .b { height: 20px }",
      {u8R"html(<div style="display: grid; grid-template-rows: 100px">)html"
       u8R"html(<div class=a style="height: min-content"><div class=b></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8".g { display: grid; grid-template: 100px / 80px } .b { width: 10px; height: 20px }",
      {u8R"html(<div class=g><div rect="5 5 70 90" style="height: stretch; margin: 5px">)html"
       u8R"html(<div class=b></div></div></div><div class=g>)html"
       u8R"html(<div rect="0 100 80 20" style="max-height: max-content"><div class=b></div></div>)html"
       u8R"html(</div><div class=g><div rect="0 200 80 20" style="min-height: max-content; )html"
       u8R"html(max-height: 5px"><div class=b></div></div></div>)html",
       u8R"html(<div class=g><div rect="0 0 10 100" style="max-width: max-content"><div class=b>)html"
       u8R"html(</div></div></div><div class=g><div rect="0 100 80 100" style="justify-self: start; )html"
       u8R"html(min-width: stretch"><div class=b></div></div></div><div class=g>)html"
       u8R"html(<div rect="0 240 80 20" style="align-self: center; height: 5px; min-height: )html"
       u8R"html(min-content"><div class=b></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8".g { display: grid; width: 80px } .b { width: 10px; height: 20px }",
      {u8R"html(<div class=g rect="0 0 80 30" style="grid-template-rows: minmax(auto, 30px)">)html"
       u8R"html(<div rect="0 0 80 20" style="height: 5px; min-height: min-content"><div class=b>)html"
       u8R"html(</div></div></div><div class=g rect="0 30 80 20">)html"
       u8R"html(<div rect="0 30 80 20" style="height: stretch"><div class=b></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8".a { width: 50px } .b { height: 20px }",
      {u8R"html(<div rect="0 0 800 100" style="display: grid; grid-template-rows: 100px">)html"
       u8R"html(<div rect="0 0 50 20" class=a style="height: 10px; min-height: max-content">)html"
       u8R"html(<div rect="0 0 50 20" class=b></div></div></div>)html",
       u8R"html(<div rect="0 0 800 100" style="display: grid; grid-template-rows: 100px">)html"
       u8R"html(<div rect="0 0 50 20" class=a style="max-height: max-content">)html"
       u8R"html(<div rect="0 0 50 20" class=b></div></div></div>)html",
       u8R"html(<div rect="0 0 800 100" style="display: grid; grid-template-rows: 100px">)html"
       u8R"html(<div rect="5 5 50 90" class=a style="height: stretch; margin: 5px">)html"
       u8R"html(<div rect="5 5 50 20" class=b></div></div></div>)html",
       u8R"html(<div rect="0 0 800 20" style="display: grid">)html"
       u8R"html(<div rect="0 0 50 20" class=a style="height: 10px; min-height: max-content">)html"
       u8R"html(<div rect="0 0 50 20" class=b></div></div></div>)html"});
  }

  TEST_CASE("BlockLayout: tables sized by keywords",
            "[Layout][BlockLayout][css-sizing-3:sizing-values][css-tables-3]")
  {
    // A table's width may be its content's, and it's never narrower than the narrowest that is.
    CheckBlockLayoutScenes(
      u8R"html(.i { display: inline-block; width: 20px; height: 10px } table, .t { border-spacing: )html"
      u8R"html(0 } td { padding: 0 })html",
      {u8R"html(<table style="width: min-content"><tr><td><b class=i></b> <b class=i></b></table>)html"
       u8R"html(<table style="width: max-content"><tr><td><b class=i></b> <b class=i></b></table>)html"
       u8R"html(<table style="width: fit-content"><tr><td><b class=i></b> <b class=i></b></table>)html"});
    CheckBlockLayoutScenes(
      u8"table { border-spacing: 0 } td { padding: 0 }",
      {u8R"html(<div style="width: 100px"><table style="width: min-content"><td>aa bb</table>)html"
       u8R"html(<table style="width: max-content"><td>aa bb cc dd ee</table>)html"
       u8R"html(<table style="width: fit-content"><td>aa bb cc dd ee</table>)html"
       u8R"html(<table style="width: stretch"><td>aa</table></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.i { display: inline-block; width: 20px; height: 10px } table, .t { border-spacing: )html"
      u8R"html(0 } td { padding: 0 })html",
      {u8R"html(<table rect="0 0 50 12" style="width: 200px; max-width: max-content"><tr><td>)html"
       u8R"html(<b class=i></b> <b class=i></b></table><table rect="0 12 50 12" style="width: 10px; )html"
       u8R"html(min-width: max-content"><tr><td><b class=i></b> <b class=i></b></table>)html"
       u8R"html(<table rect="0 24 20 24" style="width: 0"><tr><td><b class=i></b> <b class=i></b>)html"
       u8R"html(</table>)html",
       u8R"html(<div style="width: 200px"><table rect="0 0 200 12" style="width: stretch"><tr><td>)html"
       u8R"html(<b class=i></b></table><table rect="0 12 100 12" style="width: 300px; max-width: )html"
       u8R"html(50%"><tr><td><b class=i></b></table></div>)html"});
    CheckBlockLayoutRects(
      u8".i { display: inline-block; width: 20px; height: 10px } .t { display: table }",
      {u8R"html(<div rect="0 0 44 14" style="float: left">)html"
       u8R"html(<div class=t rect="0 0 44 14" style="border: 5px solid; padding: 2px; width: 30px">)html"
       u8R"html(</div></div><div rect="0 0 30 24" style="width: min-content">)html"
       u8R"html(<div class=t rect="0 14 30 10" style="border: 5px solid; box-sizing: border-box; )html"
       u8R"html(width: 30px"></div></div>)html"});
    CheckBlockLayoutRects(
      u8"table { border-spacing: 0 } td { padding: 0 }",
      {u8R"html(<div rect="0 0 100 50" style="width: 100px">)html"
       u8R"html(<table rect="0 0 20 20" style="width: 0"><td rect="0 0 20 20">aa bb</table>)html"
       u8R"html(<table rect="0 20 20 20" style="width: 200px; max-width: min-content">)html"
       u8R"html(<td rect="0 20 20 20">aa bb</table><table rect="0 40 50 10" style="min-width: )html"
       u8R"html(max-content; width: 10px"><td rect="0 40 50 10">aa bb</table></div>)html",
       u8R"html(<div rect="0 0 100 10" style="float: left">)html"
       u8R"html(<table rect="0 0 100 10" style="min-width: 100px"><td rect="0 0 100 10">a</table>)html"
       u8R"html(</div><div rect="100 0 30 20" style="float: left">)html"
       u8R"html(<table rect="100 0 30 20" style="max-width: 30px"><td rect="100 0 30 20">a a a a)html"
       u8R"html(</table></div><div rect="130 0 60 20" style="float: left">)html"
       u8R"html(<div rect="130 0 60 20" style="display: table; width: 50px; border: 5px solid">a)html"
       u8R"html(</div></div>)html"});
    // A percentage maximum height of an indefinite height is none, and a table's ratio sizes it as a block's
    // does.
    CheckBlockLayoutRects(
      u8".t { display: table; width: 20px }",
      {u8R"html(<div class=t rect="0 0 20 10" style="height: 10px; max-height: 50%"></div>)html"
       u8R"html(<div class=t rect="0 10 20 10" style="aspect-ratio: 2"></div>)html"
       u8R"html(<div class=t rect="0 20 60 30" style="aspect-ratio: 2; width: auto; height: 30px">)html"
       u8R"html(</div>)html"});
    CheckBlockLayoutRects(
      u8"table { border-spacing: 0 } td { padding: 0 }",
      {u8R"html(<table rect="0 0 10 100" style="height: 100px; max-height: 50%">)html"
       u8R"html(<td rect="0 0 10 100">a</table><div rect="0 100 800 50" style="height: 50px">)html"
       u8R"html(<table rect="0 100 10 25" style="height: 100px; max-height: 50%">)html"
       u8R"html(<td rect="0 100 10 25">a</table></div>)html"});
  }

  TEST_CASE("BlockLayout: absolutely positioned boxes sized by keywords",
            "[Layout][BlockLayout][css-sizing-4:sizing-values][css-position-3:abspos-auto-size]")
  {
    // `stretch` fills the space between its insets, or from its static position to its containing block's
    // end; its content's sizes leave auto margins what's left over.
    CheckBlockLayoutScenes(
      u8R"html(.c { position: relative; width: 100px; height: 60px } .a { position: absolute; left: )html"
      u8R"html(10px; top: 5px } .b { width: 20px; height: 10px })html",
      {u8R"html(<div class=c><div class=a style="right: 0; bottom: 0; height: min-content; margin: )html"
       u8R"html(auto; width: max-content"><div class=b></div></div></div><div class=c>)html"
       u8R"html(<div class=a style="right: 0; bottom: 0; max-height: min-content"><div class=b>)html"
       u8R"html(</div></div></div><div class=c><div class=a style="height: 2px; min-height: )html"
       u8R"html(max-content; width: 30px; min-width: 50%"><div class=b></div></div></div>)html"});
    CheckBlockLayoutScenes(
      u8R"html(.c { position: relative; width: 100px; height: 100px } .a { position: absolute } .b )html"
      u8R"html({ height: 20px; width: 30px })html",
      {u8R"html(<div class=c><div class=a style="left: 0; right: 0; width: max-content">)html"
       u8R"html(<div class=b></div></div></div>)html",
       u8R"html(<div class=c><div class=a style="left: 0; right: 0; width: fit-content; margin: )html"
       u8R"html(auto"><div class=b></div></div></div>)html",
       u8R"html(<div class=c><div class=a style="top: 0; bottom: 0; height: fit-content; margin: )html"
       u8R"html(auto"><div class=b></div></div></div>)html",
       u8R"html(<div class=c><div class=a style="top: 0; bottom: 0; max-height: fit-content">)html"
       u8R"html(<div class=b></div></div></div>)html",
       u8R"html(<div class=c><div class=a style="top: 0; bottom: 90px; min-height: max-content">)html"
       u8R"html(<div class=b></div></div></div>)html",
       u8R"html(<div class=c><div class=a style="top: 5px; height: 10px; min-height: max-content">)html"
       u8R"html(<div class=b></div></div></div>)html"});
    CheckBlockLayoutScenes(
      u8R"html(.c { position: relative; width: 100px; height: 100px } .a { position: absolute; )html"
      u8R"html(font: 10px Ahem })html",
      {u8R"html(<div class=c><div class=a style="left: 0; right: 0; width: min-content">aaa bbbb)html"
       u8R"html(</div></div>)html",
       u8R"html(<div class=c><div class=a style="left: 0; right: 0; width: fit-content; padding: )html"
       u8R"html(5px">aaaaa bbbbb</div></div>)html",
       u8R"html(<div class=c><div class=a style="left: 10px; width: 10px; min-width: )html"
       u8R"html(max-content">aaa bbbb</div></div>)html",
       u8R"html(<div class=c><div class=a style="left: 10px; right: 0; max-width: min-content">aaa )html"
       u8R"html(bbbb</div></div>)html",
       u8R"html(<div class=c><div class=a style="left: 10px; width: stretch">aaa</div></div>)html",
       u8R"html(<div class=c><div style="height: 10px; margin-left: 20px; position: static">)html"
       u8R"html(<div class=a style="width: stretch; margin: 0 5px">aaa</div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { position: relative; width: 100px; height: 60px } .a { position: absolute; left: )html"
      u8R"html(10px; top: 5px } .b { width: 20px; height: 10px })html",
      {u8R"html(<div class=c><div class=a rect="12 7 56 36" style="width: stretch; height: stretch; )html"
       u8R"html(right: 30px; bottom: 15px; margin: 2px"><div class=b></div></div></div><div class=c>)html"
       u8R"html(<div class=a rect="10 65 90 55" style="width: 200px; max-width: stretch; min-height: )html"
       u8R"html(stretch"><div class=b></div></div></div><div class=c>)html"
       u8R"html(<div class=a rect="3 123 94 54" style="left: auto; top: auto; margin: 3px; width: )html"
       u8R"html(stretch; height: stretch"></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { position: relative; width: 100px; height: 100px } .a { position: absolute } .b )html"
      u8R"html({ height: 20px; width: 30px })html",
      {u8R"html(<div rect="0 0 100 100" class=c><div rect="5 10 30 85" class=a style="top: 5px; )html"
       u8R"html(height: stretch; margin: 5px"><div rect="5 10 30 20" class=b></div></div></div>)html",
       u8R"html(<div rect="0 0 100 100" class=c><div rect="0 0 100 10" style="height: 10px"></div>)html"
       u8R"html(<div rect="5 15 30 80" class=a style="height: stretch; margin: 5px">)html"
       u8R"html(<div rect="5 15 30 20" class=b></div></div></div>)html"});
  }

  TEST_CASE("BlockLayout: replaced boxes sized by keywords",
            "[Layout][BlockLayout][css-sizing-4:sizing-values]")
  {
    // They're of its natural size, or through its ratio.
    CheckBlockLayoutScenes(
      u8"svg { display: block }",
      {u8R"html(<svg width=40 height=20 style="height: min-content"></svg>)html",
       u8R"html(<svg width=40 height=20 style="height: 10px; min-height: max-content"></svg>)html",
       u8R"html(<div style="width: 100px"><svg width=40 height=20 style="width: stretch; height: )html"
       u8R"html(auto"></svg></div>)html",
       u8R"html(<div style="width: 100px"><svg width=40 height=20 style="width: 10px; min-width: )html"
       u8R"html(max-content; height: auto"></svg></div>)html"});
    CheckBlockLayoutRects(
      u8"svg { display: block }",
      {u8R"html(<svg rect="0 0 100 50" width=40 height=20 style="width: min-content; height: 50px">)html"
       u8R"html(</svg>)html",
       u8R"html(<div rect="0 0 800 100" style="height: 100px">)html"
       u8R"html(<svg rect="0 0 40 100" width=40 height=20 style="height: stretch"></svg></div>)html",
       u8R"html(<div rect="0 0 800 100" style="height: 100px">)html"
       u8R"html(<svg rect="0 0 200 100" viewBox="0 0 40 20" style="height: stretch; width: auto">)html"
       u8R"html(</svg></div>)html"});
  }

  TEST_CASE("BlockLayout: replaced boxes' sizes",
            "[Layout][BlockLayout][css-sizing-3:intrinsic-sizes][CSS2:visudet:inline-replaced-width]")
  {
    // A canvas has a natural size and ratio, which its specified size, its limits and `aspect-ratio` go
    // through.
    CheckBlockLayoutScenes(
      u8"canvas { display: block }",
      {u8R"html(<canvas width=40 height=20></canvas><canvas width=40 height=20 style="width: 100px">)html"
       u8R"html(</canvas><canvas width=40 height=20 style="height: 100px"></canvas>)html"
       u8R"html(<canvas width=40 height=20 style="width: 10px; height: 100px"></canvas><canvas>)html"
       u8R"html(</canvas>)html",
       u8R"html(<canvas width=40 height=20 style="max-width: 20px"></canvas>)html"
       u8R"html(<canvas width=40 height=20 style="min-height: 40px"></canvas>)html"
       u8R"html(<canvas width=40 height=20 style="max-width: 20px; min-height: 40px"></canvas>)html"
       u8R"html(<canvas width=40 height=20 style="min-width: 60px; max-height: 10px"></canvas>)html"
       u8R"html(<canvas width=40 height=20 style="min-width: 60px; min-height: 100px"></canvas>)html"
       u8R"html(<canvas width=40 height=20 style="max-width: 30px; max-height: 5px"></canvas>)html"});
    CheckBlockLayoutScenes(
      u8"canvas { display: block; aspect-ratio: auto }",
      {u8R"html(<canvas width=0 height=20 style="width: 50px"></canvas>)html"
       u8R"html(<canvas width=40 height=0 style="height: 50px"></canvas>)html"
       u8R"html(<canvas width=40 height=20 style="contain: size"></canvas>)html"
       u8R"html(<canvas width=40 height=20 style="contain: size; contain-intrinsic-size: 30px 50px; )html"
       u8R"html(width: 60px"></canvas>)html"});
    CheckBlockLayoutRects(
      u8"canvas { display: block }",
      {u8R"html(<canvas width=40 height=20 rect="0 0 100 100" style="width: 100px; aspect-ratio: 1">)html"
       u8R"html(</canvas><canvas width=40 height=20 rect="0 100 40 40" style="aspect-ratio: 1">)html"
       u8R"html(</canvas><canvas width=40 height=20 rect="0 140 100 50" style="aspect-ratio: auto 1; )html"
       u8R"html(height: 50px"></canvas><canvas width=40 height=20 rect="0 190 60 60" )html"
       u8R"html(style="aspect-ratio: 1; box-sizing: border-box; border: 5px solid; width: 60px">)html"
       u8R"html(</canvas>)html"});
    // Keywords are of its content's size, through its ratio if the other axis has a definite size, or of what
    // it fills.
    CheckBlockLayoutRects(
      u8"canvas { display: block }",
      {u8R"html(<canvas width=40 height=20 rect="0 0 200 100" style="width: min-content; height: )html"
       u8R"html(100px"></canvas><canvas width=40 height=20 rect="0 100 100 50" style="width: 100px; )html"
       u8R"html(height: max-content"></canvas><canvas width=40 height=20 rect="0 150 100 50" )html"
       u8R"html(style="width: 100px; height: 100px; max-height: min-content"></canvas>)html"
       u8R"html(<canvas width=40 height=20 rect="0 200 200 100" style="width: 10px; height: 100px; )html"
       u8R"html(min-width: max-content"></canvas><canvas width=40 height=20 rect="0 300 40 20" )html"
       u8R"html(style="width: fit-content; height: fit-content"></canvas>)html",
       u8R"html(<div style="width: 100px; height: 80px"><canvas width=40 height=20 rect="0 0 100 50" )html"
       u8R"html(style="width: stretch"></canvas><canvas width=40 height=20 rect="0 50 160 80" )html"
       u8R"html(style="height: stretch"></canvas><canvas width=40 height=20 rect="0 130 100 50" )html"
       u8R"html(style="min-width: stretch"></canvas><canvas width=40 height=20 rect="0 180 100 50" )html"
       u8R"html(style="width: 300px; max-width: stretch"></canvas>)html"
       u8R"html(<canvas width=40 height=20 rect="0 230 50 40" style="width: 50%; height: 50%">)html"
       u8R"html(</canvas></div>)html"});
    // In flex and grid containers, and absolutely positioned.
    CheckBlockLayoutRects(
      u8"canvas { display: block }",
      {u8R"html(<div style="display: flex; width: 200px; height: 80px">)html"
       u8R"html(<canvas width=40 height=20 rect="0 0 160 80"></canvas>)html"
       u8R"html(<canvas width=40 height=20 rect="160 0 40 20" style="align-self: start"></canvas>)html"
       u8R"html(<canvas width=40 height=20 rect="200 0 40 20" style="flex: 1; align-self: start">)html"
       u8R"html(</canvas></div><div style="display: grid; grid: 80px / 100px">)html"
       u8R"html(<canvas width=40 height=20 rect="0 80 40 20"></canvas></div>)html"
       u8R"html(<div style="display: grid; grid: 80px / 100px; place-items: stretch">)html"
       u8R"html(<canvas width=40 height=20 rect="0 160 160 80" style="align-self: stretch; )html"
       u8R"html(justify-self: start"></canvas></div>)html"});
    CheckBlockLayoutRects(
      u8"canvas { position: absolute }",
      {u8R"html(<div style="position: relative; width: 100px; height: 80px">)html"
       u8R"html(<canvas width=40 height=20 rect="10 10 40 20" style="left: 10px; right: 10px; top: )html"
       u8R"html(10px; bottom: 10px"></canvas><canvas width=40 height=20 rect="30 30 40 20" )html"
       u8R"html(style="inset: 0; margin: auto"></canvas><canvas width=40 height=20 rect="10 10 80 )html"
       u8R"html(40" style="inset: 10px; width: stretch"></canvas>)html"
       u8R"html(<canvas width=40 height=20 rect="10 10 120 60" style="inset: 10px; height: stretch">)html"
       u8R"html(</canvas><canvas width=40 height=20 rect="50 55 50 25" style="right: 0; bottom: 0; )html"
       u8R"html(width: 50%"></canvas></div>)html"});
    // On a line, and shrunk to fit.
    CheckBlockLayoutScenes(
      u8"",
      {u8R"html(<span><canvas width=40 height=20 style="border: 1px solid; padding: 2px; margin: )html"
       u8R"html(3px"></canvas></span>aa<canvas width=40 height=20 style="float: right"></canvas>)html"
       u8R"html(<div style="writing-mode: vertical-rl"><canvas width=40 height=20></canvas></div>)html"});
    CheckBlockLayoutScenes(
      u8"canvas { max-width: 100% }",
      {u8R"html(<div style="float: left"><canvas width=60 height=30></canvas></div>)html"
       u8R"html(<div style="width: 30px; clear: both"><canvas width=60 height=30></canvas></div>)html"
       u8R"html(<div style="width: min-content"><canvas width=60 height=30 style="width: 100%">)html"
       u8R"html(</canvas></div>)html"});
  }

  TEST_CASE("BlockLayout: widths that come from a definite height",
            "[Layout][BlockLayout][css-sizing-3:percentage-sizing]")
  {
    // What shrinks to fit is as wide as its content comes to in its height, if that's definite before layout.
    constexpr auto style = u8"body { line-height: 0 } td { padding: 0 } table { border-spacing: 0 }";
    auto scene = [](utf8_stringview container, utf8_stringview content)
    {
      auto cut = container.find(u8'@');
      return utf8_string(container.substr(0, cut)) + utf8_string(content)
             + utf8_string(container.substr(cut + 1));
    };
    constexpr utf8_stringview containers[] = {
      u8R"html(<div id=c style="height: 50px; width: max-content">@</div>)html",
      u8R"html(<div id=c style="float: left; height: 50px">@</div>)html",
      u8R"html(<div id=c style="float: left; height: 50px"><div id=e style="height: 80%">@</div></div>)html",
      u8R"html(<div id=c style="float: left; height: 50px"><div id=e style="float: left; height: 50%">@</div></div>)html",
      u8R"html(<div id=c style="float: left; height: 50px"><div id=e style="display: inline-block; height: 50%">@</div></div>)html",
      u8R"html(<div id=c style="float: left; height: 50px; min-height: 60px">@</div>)html",
      u8R"html(<div id=c style="float: left; height: 50px; max-height: 40px">@</div>)html",
      u8R"html(<div id=c style="float: left; height: 50px; padding: 5px; box-sizing: border-box">@</div>)html",
      u8R"html(<div id=c style="float: left; height: 48px; column-width: 20px">@</div>)html",
      u8R"html(<div id=c style="height: 50px; width: max-content; writing-mode: vertical-rl">@</div>)html",
      u8R"html(<div style="height: 100px"><div id=c style="height: 50%; width: max-content">@</div></div>)html",
      u8R"html(<div style="display: flex; height: 50px"><div id=c style="height: 50%">@</div></div>)html",
      u8R"html(<div style="display: grid; grid-template: 50px / max-content">@</div>)html",
      u8R"html(<div style="position: relative; height: 80px"><div id=c style="position: absolute; top: 10px; bottom: 20px">@</div></div>)html",
      u8R"html(<div style="position: relative; height: 80px"><div id=c style="position: absolute; height: 50%">@</div></div>)html",
      u8R"html(<div id=c style="height: 50px; display: table-cell">@</div>)html",
      // Heights that aren't.
      u8R"html(<div id=c style="float: left; height: 50px"><div id=e>@</div></div>)html",
      u8R"html(<div id=c style="float: left; min-height: 50px">@</div>)html",
      u8R"html(<div id=c style="float: left; max-height: 50px">@</div>)html",
      u8R"html(<div style="display: flex; height: 50px"><div id=c style="align-self: start">@</div></div>)html",
    };
    constexpr utf8_stringview contents[] = {
      u8R"html(<svg id=d viewBox="0 0 200 100" style="width: auto; height: 100%"></svg>)html",
      u8R"html(<svg id=d viewBox="0 0 200 100" style="width: auto; height: 100%; display: block"></svg>)html",
      u8R"html(<svg id=d viewBox="0 0 200 100" width=200 height=100 style="width: auto; max-height: 50%"></svg>)html",
      u8R"html(<svg id=d viewBox="0 0 200 100" width=200 height=100 style="width: auto; min-height: 150%"></svg>)html",
      u8R"html(<div id=d style="height: 100%; aspect-ratio: 2"></div>)html",
    };
    for (auto container : containers)
    {
      for (auto content : contents)
      {
        // Too tall for a column, it's cut in two by the old engine ("ColumnLayout: columns are as high as
        // they need to be").
        if (container.contains(u8"column-width") && content.contains(u8"min-height"))
        {
          continue;
        }
        CheckBlockLayoutScenes(style, {scene(container, content)});
      }
    }
    // The render tree leaves out some that are only definite once a flex or grid container has sized its
    // items.
    CheckBlockLayoutScenes(
      u8"body { line-height: 0 } td { padding: 0 } table { border-spacing: 0 }",
      {u8R"html(<div style="display: flex; flex-direction: column; height: 50px; align-items: )html"
       u8R"html(start"><div id=c style="flex: 1 0 auto; min-height: 0">)html"
       u8R"html(<svg id=d viewBox="0 0 200 100" style="width: auto; height: 100%; display: block">)html"
       u8R"html(</svg></div></div>)html",
       u8R"html(<div style="display: flex; flex-direction: column; height: 50px; align-items: )html"
       u8R"html(start"><div id=c style="flex: 1 0 auto; min-height: 0">)html"
       u8R"html(<div id=d style="height: 100%; aspect-ratio: 2"></div></div></div>)html",
       u8R"html(<div style="display: grid; grid-template: 50px / max-content">)html"
       u8R"html(<div id=c style="height: 30px"><svg id=d viewBox="0 0 200 100" style="width: auto; )html"
       u8R"html(height: 100%"></svg></div></div>)html",
       u8R"html(<div style="display: grid; grid-template: 50px / max-content">)html"
       u8R"html(<div id=c style="height: 30px"><svg id=d viewBox="0 0 200 100" style="width: auto; )html"
       u8R"html(height: 100%; display: block"></svg></div></div>)html",
       u8R"html(<div style="display: grid; grid-template: 50px / max-content">)html"
       u8R"html(<div id=c style="height: 30px"><svg id=d viewBox="0 0 200 100" width=200 height=100 )html"
       u8R"html(style="width: auto; min-height: 150%"></svg></div></div>)html",
       u8R"html(<div style="display: grid; grid-template: 50px / max-content">)html"
       u8R"html(<div id=c style="height: 30px"><div id=d style="height: 100%; aspect-ratio: 2">)html"
       u8R"html(</div></div></div>)html",
       u8R"html(<div style="display: flex; height: 50px; flex-wrap: wrap"><div id=c>)html"
       u8R"html(<svg id=d viewBox="0 0 200 100" style="width: auto; height: 100%; display: block">)html"
       u8R"html(</svg></div></div>)html",
       u8R"html(<div style="display: flex; height: 50px; flex-wrap: wrap"><div id=c>)html"
       u8R"html(<div id=d style="height: 100%; aspect-ratio: 2"></div></div></div>)html",
       u8R"html(<div style="display: grid; height: 50px; justify-items: start"><div id=c>)html"
       u8R"html(<svg id=d viewBox="0 0 200 100" style="width: auto; height: 100%; display: block">)html"
       u8R"html(</svg></div></div>)html",
       u8R"html(<div style="display: grid; height: 50px; justify-items: start"><div id=c>)html"
       u8R"html(<div id=d style="height: 100%; aspect-ratio: 2"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8"body { line-height: 0 } td { padding: 0 } table { border-spacing: 0 }",
      {u8R"html(<div style="display: flex; flex-direction: column; height: 50px; align-items: )html"
       u8R"html(start"><div id=c rect="0 0 100 50" style="flex: 1 0 auto; min-height: 0">)html"
       u8R"html(<svg id=d rect="0 0 100 50" viewBox="0 0 200 100" style="width: auto; height: 100%">)html"
       u8R"html(</svg></div></div>)html",
       u8R"html(<div style="display: flex; flex-direction: column; height: 50px; align-items: )html"
       u8R"html(start"><div id=c rect="0 0 100 100" style="flex: 1 0 auto; min-height: 0">)html"
       u8R"html(<svg id=d rect="0 0 100 50" viewBox="0 0 200 100" width=200 height=100 style="width: )html"
       u8R"html(auto; max-height: 50%"></svg></div></div>)html",
       u8R"html(<div style="display: flex; flex-direction: column; height: 50px; align-items: )html"
       u8R"html(start"><div id=c rect="0 0 300 100" style="flex: 1 0 auto; min-height: 0">)html"
       u8R"html(<svg id=d rect="0 0 300 150" viewBox="0 0 200 100" width=200 height=100 )html"
       u8R"html(style="width: auto; min-height: 150%"></svg></div></div>)html",
       u8R"html(<div style="display: grid; grid-template: 50px / max-content">)html"
       u8R"html(<div id=c rect="0 0 30 30" style="height: 30px">)html"
       u8R"html(<svg id=d rect="0 0 30 15" viewBox="0 0 200 100" width=200 height=100 style="width: )html"
       u8R"html(auto; max-height: 50%"></svg></div></div>)html",
       u8R"html(<div style="display: flex; height: 50px; flex-wrap: wrap"><div id=c rect="0 0 0 50">)html"
       u8R"html(<svg id=d rect="0 0 100 50" viewBox="0 0 200 100" style="width: auto; height: 100%">)html"
       u8R"html(</svg></div></div>)html",
       u8R"html(<div style="display: flex; height: 50px; flex-wrap: wrap">)html"
       u8R"html(<div id=c rect="0 0 200 100"><svg id=d rect="0 0 100 50" viewBox="0 0 200 100" )html"
       u8R"html(width=200 height=100 style="width: auto; max-height: 50%"></svg></div></div>)html",
       u8R"html(<div style="display: flex; height: 50px; flex-wrap: wrap">)html"
       u8R"html(<div id=c rect="0 0 200 100"><svg id=d rect="0 0 300 150" viewBox="0 0 200 100" )html"
       u8R"html(width=200 height=100 style="width: auto; min-height: 150%"></svg></div></div>)html",
       u8R"html(<div style="display: grid; height: 50px; justify-items: start">)html"
       u8R"html(<div id=c rect="0 0 100 50"><svg id=d rect="0 0 100 50" viewBox="0 0 200 100" )html"
       u8R"html(style="width: auto; height: 100%"></svg></div></div>)html",
       u8R"html(<div style="display: grid; height: 50px; justify-items: start">)html"
       u8R"html(<div id=c rect="0 0 100 100"><svg id=d rect="0 0 100 50" viewBox="0 0 200 100" )html"
       u8R"html(width=200 height=100 style="width: auto; max-height: 50%"></svg></div></div>)html",
       u8R"html(<div style="display: grid; height: 50px; justify-items: start">)html"
       u8R"html(<div id=c rect="0 0 300 100"><svg id=d rect="0 0 300 150" viewBox="0 0 200 100" )html"
       u8R"html(width=200 height=100 style="width: auto; min-height: 150%"></svg></div></div>)html",
       u8R"html(<div style="display: flex; flex-direction: column; height: 50px; align-items: )html"
       u8R"html(start"><div id=c rect="0 0 50 25" style="height: 50%">)html"
       u8R"html(<svg id=d rect="0 0 50 25" viewBox="0 0 200 100" width=200 height=100 style="width: )html"
       u8R"html(auto; height: 100%"></svg></div></div>)html",
       u8R"html(<table><tr><td id=c rect="0 0 200 100" style="height: 50px">)html"
       u8R"html(<div id=e rect="0 25 200 50" style="height: 50%">)html"
       u8R"html(<svg id=d rect="0 25 100 50" viewBox="0 0 200 100" width=200 height=100 )html"
       u8R"html(style="width: auto; height: 100%"></svg></div></table>)html",
       u8R"html(<div style="display: flex; height: 50px"><div id=c rect="0 0 100 50">)html"
       u8R"html(<svg id=d rect="0 0 100 50" viewBox="0 0 200 100" width=200 height=100 )html"
       u8R"html(style="display: block; width: auto; height: 100%"></svg></div></div>)html",
       u8R"html(<div style="display: flex; height: 50px"><div id=c rect="5 5 70 40" style="margin: )html"
       u8R"html(5px; padding: 5px"><svg id=d rect="10 10 60 30" viewBox="0 0 200 100" width=200 )html"
       u8R"html(height=100 style="display: block; width: auto; height: 100%"></svg></div></div>)html",
       u8R"html(<div style="display: grid; grid-template-rows: 50px; justify-items: start">)html"
       u8R"html(<div id=c rect="0 0 100 50"><svg id=d rect="0 0 100 50" viewBox="0 0 200 100" )html"
       u8R"html(width=200 height=100 style="display: block; width: auto; height: 100%"></svg></div>)html"
       u8R"html(</div>)html",
       u8R"html(<div style="display: grid; grid-template: 50px / max-content">)html"
       u8R"html(<div id=c rect="0 0 100 50"><svg id=d rect="0 0 100 50" viewBox="0 0 200 100" )html"
       u8R"html(width=200 height=100 style="display: block; width: auto; height: 100%"></svg></div>)html"
       u8R"html(</div>)html",
       u8R"html(<table><tr><td id=c rect="0 0 200 100" style="height: 50px">)html"
       u8R"html(<div id=e rect="0 25 200 50" style="height: 50%">)html"
       u8R"html(<svg id=d rect="0 25 100 50" viewBox="0 0 200 100" width=200 height=100 )html"
       u8R"html(style="display: block; width: auto; height: 100%"></svg></div></table>)html",
       u8R"html(<div style="display: flex; height: 50px"><div id=c rect="0 0 100 50">)html"
       u8R"html(<div id=d rect="0 0 100 50" style="height: 100%; aspect-ratio: 2"></div></div></div>)html",
       u8R"html(<div style="display: flex; height: 50px"><div id=c rect="5 5 70 40" style="margin: )html"
       u8R"html(5px; padding: 5px"><div id=d rect="10 10 60 30" style="height: 100%; aspect-ratio: )html"
       u8R"html(2"></div></div></div>)html",
       u8R"html(<div style="display: grid; grid-template-rows: 50px; justify-items: start">)html"
       u8R"html(<div id=c rect="0 0 100 50"><div id=d rect="0 0 100 50" style="height: 100%; )html"
       u8R"html(aspect-ratio: 2"></div></div></div>)html",
       u8R"html(<div style="display: grid; grid-template: 50px / max-content">)html"
       u8R"html(<div id=c rect="0 0 100 50"><div id=d rect="0 0 100 50" style="height: 100%; )html"
       u8R"html(aspect-ratio: 2"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8"body { line-height: 0 } td { padding: 0 }",
      {u8R"html(<div id=c rect="0 0 150 50" style="height: 50px; display: flex; width: max-content">)html"
       u8R"html(<svg id=d rect="0 0 150 75" width=200 height=100 viewBox="0 0 200 100" style="width: )html"
       u8R"html(auto; height: auto; min-height: 150%"></svg></div>)html"});
    // Vertical text wraps in it.
    CheckBlockLayoutScenes(
      u8"body { line-height: 0 } td { padding: 0 } table { border-spacing: 0 }",
      {u8R"html(<div style="display: grid; grid-template: 50px / max-content">)html"
       u8R"html(<div id=d style="writing-mode: vertical-rl; font: 10px Ahem">aa aa aa</div></div>)html",
       u8R"html(<div id=c style="float: left; height: 50px; column-width: 20px">)html"
       u8R"html(<div id=d style="writing-mode: vertical-rl; font: 10px Ahem">aa aa aa</div></div>)html"});
    CheckBlockLayoutRects(
      u8"body { line-height: 0 } td { padding: 0 } table { border-spacing: 0 }",
      {u8R"html(<div id=c rect="0 0 20 50" style="float: left; height: 50px">)html"
       u8R"html(<div id=d rect="0 0 20 50" style="writing-mode: vertical-rl; font: 10px Ahem">aa aa )html"
       u8R"html(aa</div></div>)html",
       u8R"html(<div id=c rect="0 0 20 50" style="float: left; height: 50px"><span>)html"
       u8R"html(<div id=d rect="0 0 20 50" style="writing-mode: vertical-rl; font: 10px Ahem">aa aa )html"
       u8R"html(aa</div></span></div>)html",
       u8R"html(<div id=c rect="0 0 30 50" style="float: left; height: 50px">)html"
       u8R"html(<div id=e rect="0 0 30 40" style="height: 80%">)html"
       u8R"html(<div id=d rect="0 0 30 40" style="writing-mode: vertical-rl; font: 10px Ahem">aa aa )html"
       u8R"html(aa</div></div></div>)html",
       u8R"html(<div id=c rect="0 0 10 50" style="float: left; height: 50px">)html"
       u8R"html(<div id=e rect="0 0 10 80"><div id=d rect="0 0 10 80" style="writing-mode: )html"
       u8R"html(vertical-rl; font: 10px Ahem">aa aa aa</div></div></div>)html",
       u8R"html(<div id=c rect="0 0 30 50" style="float: left; height: 50px">)html"
       u8R"html(<div id=e rect="0 0 30 25" style="float: left; height: 50%">)html"
       u8R"html(<div id=d rect="0 0 30 25" style="writing-mode: vertical-rl; font: 10px Ahem">aa aa )html"
       u8R"html(aa</div></div></div>)html",
       u8R"html(<div id=c rect="0 0 30 50" style="float: left; height: 50px">)html"
       u8R"html(<div id=e rect="0 0 30 25" style="display: inline-block; height: 50%">)html"
       u8R"html(<div id=d rect="0 0 30 25" style="writing-mode: vertical-rl; font: 10px Ahem">aa aa )html"
       u8R"html(aa</div></div></div>)html",
       u8R"html(<div id=c rect="0 0 10 80" style="float: left; min-height: 50px">)html"
       u8R"html(<div id=d rect="0 0 10 80" style="writing-mode: vertical-rl; font: 10px Ahem">aa aa )html"
       u8R"html(aa</div></div>)html",
       u8R"html(<div id=c rect="0 0 20 50" style="float: left; max-height: 50px">)html"
       u8R"html(<div id=d rect="0 0 20 50" style="writing-mode: vertical-rl; font: 10px Ahem">aa aa )html"
       u8R"html(aa</div></div>)html",
       u8R"html(<div id=c rect="0 0 20 60" style="float: left; height: 50px; min-height: 60px">)html"
       u8R"html(<div id=d rect="0 0 20 60" style="writing-mode: vertical-rl; font: 10px Ahem">aa aa )html"
       u8R"html(aa</div></div>)html",
       u8R"html(<div style="display: flex; height: 50px"><div id=c rect="0 0 20 50">)html"
       u8R"html(<div id=d rect="0 0 20 50" style="writing-mode: vertical-rl; font: 10px Ahem">aa aa )html"
       u8R"html(aa</div></div></div>)html",
       u8R"html(<div style="display: flex; height: 50px"><div id=c rect="0 0 10 80" )html"
       u8R"html(style="align-self: start"><div id=d rect="0 0 10 80" style="writing-mode: )html"
       u8R"html(vertical-rl; font: 10px Ahem">aa aa aa</div></div></div>)html",
       u8R"html(<div style="display: flex; height: 50px"><div id=c rect="5 5 40 40" style="margin: )html"
       u8R"html(5px; padding: 5px"><div id=d rect="10 10 30 30" style="writing-mode: vertical-rl; )html"
       u8R"html(font: 10px Ahem">aa aa aa</div></div></div>)html",
       u8R"html(<div style="display: flex; height: 50px"><div id=c rect="0 0 30 25" style="height: )html"
       u8R"html(50%"><div id=d rect="0 0 30 25" style="writing-mode: vertical-rl; font: 10px )html"
       u8R"html(Ahem">aa aa aa</div></div></div>)html",
       u8R"html(<div style="display: flex; height: 50px; flex-wrap: wrap">)html"
       u8R"html(<div id=c rect="0 0 10 80"><div id=d rect="0 0 10 80" style="writing-mode: )html"
       u8R"html(vertical-rl; font: 10px Ahem">aa aa aa</div></div></div>)html",
       u8R"html(<div style="display: flex; height: 50px; float: left" id=f rect="0 0 20 50">)html"
       u8R"html(<div id=c rect="0 0 20 50"><div id=d rect="0 0 20 50" style="writing-mode: )html"
       u8R"html(vertical-rl; font: 10px Ahem">aa aa aa</div></div></div>)html",
       u8R"html(<div style="display: flex; flex-direction: column; height: 50px; align-items: )html"
       u8R"html(start"><div id=c rect="0 0 10 80" style="flex: 1">)html"
       u8R"html(<div id=d rect="0 0 10 80" style="writing-mode: vertical-rl; font: 10px Ahem">aa aa )html"
       u8R"html(aa</div></div></div>)html",
       u8R"html(<div style="display: flex; flex-direction: column; height: 50px; align-items: )html"
       u8R"html(start"><div id=c rect="0 0 30 25" style="height: 50%">)html"
       u8R"html(<div id=d rect="0 0 30 25" style="writing-mode: vertical-rl; font: 10px Ahem">aa aa )html"
       u8R"html(aa</div></div></div>)html",
       u8R"html(<div style="display: flex; flex-direction: column; height: 50px; float: left" id=f )html"
       u8R"html(rect="0 0 30 50"><div id=c rect="0 0 30 25" style="height: 50%">)html"
       u8R"html(<div id=d rect="0 0 30 25" style="writing-mode: vertical-rl; font: 10px Ahem">aa aa )html"
       u8R"html(aa</div></div></div>)html",
       u8R"html(<div style="display: grid; height: 50px; justify-items: start">)html"
       u8R"html(<div id=c rect="0 0 10 80"><div id=d rect="0 0 10 80" style="writing-mode: )html"
       u8R"html(vertical-rl; font: 10px Ahem">aa aa aa</div></div></div>)html",
       u8R"html(<div style="display: grid; grid-template-rows: 50px; justify-items: start">)html"
       u8R"html(<div id=c rect="0 0 20 50"><div id=d rect="0 0 20 50" style="writing-mode: )html"
       u8R"html(vertical-rl; font: 10px Ahem">aa aa aa</div></div></div>)html",
       u8R"html(<div style="display: grid; grid-template: 50px / max-content">)html"
       u8R"html(<div id=c rect="0 0 20 50"><div id=d rect="0 0 20 50" style="writing-mode: )html"
       u8R"html(vertical-rl; font: 10px Ahem">aa aa aa</div></div></div>)html",
       u8R"html(<div style="display: grid; grid-template: 50px / max-content">)html"
       u8R"html(<div id=c rect="0 0 30 25" style="height: 50%">)html"
       u8R"html(<div id=d rect="0 0 30 25" style="writing-mode: vertical-rl; font: 10px Ahem">aa aa )html"
       u8R"html(aa</div></div></div>)html",
       u8R"html(<div style="display: grid; grid-template: 50px / max-content">)html"
       u8R"html(<div id=c rect="0 0 30 30" style="height: 30px">)html"
       u8R"html(<div id=d rect="0 0 30 30" style="writing-mode: vertical-rl; font: 10px Ahem">aa aa )html"
       u8R"html(aa</div></div></div>)html",
       u8R"html(<div style="display: grid; grid-template: 50px / max-content; float: left" id=f )html"
       u8R"html(rect="0 0 30 50"><div id=c rect="0 0 30 30" style="height: 30px">)html"
       u8R"html(<div id=d rect="0 0 30 30" style="writing-mode: vertical-rl; font: 10px Ahem">aa aa )html"
       u8R"html(aa</div></div></div>)html",
       u8R"html(<div style="position: relative; height: 80px">)html"
       u8R"html(<div id=c rect="0 10 20 50" style="position: absolute; top: 10px; bottom: 20px">)html"
       u8R"html(<div id=d rect="0 10 20 50" style="writing-mode: vertical-rl; font: 10px Ahem">aa aa )html"
       u8R"html(aa</div></div></div>)html",
       u8R"html(<div style="position: relative; height: 80px">)html"
       u8R"html(<div id=c rect="0 0 30 40" style="position: absolute; height: 50%">)html"
       u8R"html(<div id=d rect="0 0 30 40" style="writing-mode: vertical-rl; font: 10px Ahem">aa aa )html"
       u8R"html(aa</div></div></div>)html",
       u8R"html(<div style="position: relative; height: 80px">)html"
       u8R"html(<div id=c rect="10 0 30 40" style="position: absolute; height: 50%; left: 10px">)html"
       u8R"html(<span><div id=d rect="10 0 30 40" style="writing-mode: vertical-rl; font: 10px )html"
       u8R"html(Ahem">aa aa aa</div></span></div></div>)html",
       u8R"html(<table><tr><td id=c rect="0 0 10 80" style="height: 50px">)html"
       u8R"html(<div id=d rect="0 0 10 80" style="writing-mode: vertical-rl; font: 10px Ahem">aa aa )html"
       u8R"html(aa</div><td id=e rect="10 0 10 80">x</table>)html",
       u8R"html(<table style="height: 50px"><tr><td id=c rect="0 0 10 80">)html"
       u8R"html(<div id=d rect="0 0 10 80" style="writing-mode: vertical-rl; font: 10px Ahem">aa aa )html"
       u8R"html(aa</div><td id=e rect="10 0 10 80">x</table>)html",
       u8R"html(<table><tr><td id=c rect="0 0 10 80" style="height: 50px">)html"
       u8R"html(<div id=e rect="0 20 10 40" style="height: 50%">)html"
       u8R"html(<div id=d rect="0 20 30 40" style="writing-mode: vertical-rl; font: 10px Ahem">aa aa )html"
       u8R"html(aa</div></div></table>)html"});
  }

  TEST_CASE("BlockLayout: floats separated by white space",
            "[Layout][BlockLayout][css-sizing-3:intrinsic-sizes]")
  {
    // In what shrinks to fit, floats sit side by side, with the lines' content between them; at its
    // narrowest, nothing goes beside anything.
    CheckBlockLayoutScenes(
      u8".w { float: left; width: 50px; height: 10px }",
      {u8R"html(<div style="width: 200px"><div id=o style="float: left"><div class=w></div> )html"
       u8R"html(<div class=w></div> <div class=w></div></div></div>)html",
       u8R"html(<div style="width: 200px"><div id=o style="float: left"><div id=i><div class=w>)html"
       u8R"html(</div> <div class=w></div> <div class=w></div></div></div></div>)html",
       u8R"html(<div style="width: 200px"><div id=o style="float: left"><div id=i><div class=w>)html"
       u8R"html(</div><div class=w></div><div class=w></div></div></div></div>)html",
       u8R"html(<div style="width: 200px"><div id=o style="float: left"><div id=i>a<div class=w>)html"
       u8R"html(</div> <div class=w></div> <div class=w></div></div></div></div>)html",
       u8R"html(<div id=o style="width: max-content"><div class=w></div> <div class=w></div> )html"
       u8R"html(<div class=w></div></div>)html",
       u8R"html(<div id=o style="width: max-content"><div class=w></div><div class=w></div>)html"
       u8R"html(<div class=w></div>a</div>)html",
       u8R"html(<div id=o style="width: max-content">a<div class=w></div><div class=w></div>)html"
       u8R"html(<div class=w></div></div>)html",
       u8R"html(<div id=o style="width: max-content"><div class=w style="height: 0"></div> )html"
       u8R"html(<div class=w style="height: 0"></div></div>)html",
       u8R"html(<div id=o style="width: min-content">aa<div class=w></div> bb <div class=w></div>)html"
       u8R"html(</div>)html",
       u8R"html(<div id=o style="width: min-content"><div class=w></div>aa bbbbbbb</div>)html",
       u8R"html(<div id=o style="width: max-content"><div class=w></div>aa<br><div class=w>)html"
       u8R"html(</div>bb cc</div>)html",
       u8R"html(<div id=o style="width: max-content"><div class=w style="margin-left: -10px">)html"
       u8R"html(</div>aa <div class=w style="margin-right: -5px"></div>bb cc</div>)html",
       u8R"html(<div style="width: 100px"><div style="float: left; height: 20px"><div><div class=w>)html"
       u8R"html(</div> <div class=w></div> <div class=w></div></div></div></div>)html",
       u8R"html(<div style="width: 100px"><div style="float: left; height: 20px">)html"
       u8R"html(<div style="max-width: fit-content"><div class=w></div> <div class=w></div> )html"
       u8R"html(<div class=w></div></div></div></div>)html",
       u8R"html(<div style="width: 100px"><div style="float: left; height: 20px">)html"
       u8R"html(<div style="max-width: max-content"><div class=w></div> <div class=w></div> )html"
       u8R"html(<div class=w></div></div></div></div>)html",
       u8R"html(<div style="width: 100px"><div style="float: left; height: 20px">)html"
       u8R"html(<div style="max-width: max-content"><div class=w></div><div class=w></div>)html"
       u8R"html(<div class=w></div></div></div></div>)html"});
    CheckBlockLayoutScenes(
      u8R"html(.l { float: left; width: 50px; height: 10px } .r { float: right; width: 30px; )html"
      u8R"html(height: 10px })html",
      {u8R"html(<div style="width: 200px"><div id=o style="float: left"><div class=l></div> )html"
       u8R"html(<div class=r></div></div></div>)html",
       u8R"html(<div style="width: 60px"><div id=o style="float: left"><div class=l></div> )html"
       u8R"html(<div class=r></div></div></div>)html",
       u8R"html(<div style="width: 60px"><div id=o style="float: left"><div class=l></div>)html"
       u8R"html(<div class=r></div></div></div>)html",
       u8R"html(<div style="width: 200px"><div id=o style="float: left"><div class=l></div> )html"
       u8R"html(<div class=r></div> <div class=r></div> aa bb</div></div>)html",
       u8R"html(<div style="width: 60px"><div id=o style="float: left"><div class=l></div> )html"
       u8R"html(<div class=r></div> <div class=r></div> aa bb</div></div>)html",
       u8R"html(<div style="width: 200px"><div id=o dir=rtl style="float: left"><div class=l></div> )html"
       u8R"html(<div class=r></div> <div class=r></div> aa bb</div></div>)html",
       u8R"html(<div style="width: 200px"><div id=o style="float: left; padding: 0 5px 0 7px; )html"
       u8R"html(border-left: 3px solid"><div class=l></div> <div class=r></div> aa<br>bb )html"
       u8R"html(<div class=r></div></div></div>)html",
       u8R"html(<div style="width: 200px"><div id=o style="width: min-content"><div class=l></div> )html"
       u8R"html(<div class=r></div></div><div id=p style="width: max-content"><div class=l></div> )html"
       u8R"html(<div class=r></div> <div class=l></div></div></div>)html"});
    CheckBlockLayoutScenes(
      u8".w { float: right; width: 50px; height: 10px }",
      {u8R"html(<div id=o style="width: max-content"><div class=w></div> <div class=w></div> )html"
       u8R"html(<div class=w></div></div>)html"});
    CheckBlockLayoutRects(
      u8".w { float: left; width: 50px; height: 10px }",
      {u8R"html(<div style="width: 200px"><div id=o rect="0 0 150 20" style="float: left"><p></p>)html"
       u8R"html(<div id=i rect="0 10 150 0"><span></span><div class=w></div> <div class=w></div> )html"
       u8R"html(<div class=w></div></div></div></div>)html"});
  }

  TEST_CASE("BlockLayout: boxes with a ratio in flex containers",
            "[Layout][BlockLayout][css-sizing-4:aspect-ratio][css-flexbox-1]")
  {
    // A flex container's items are laid out in its ratio's height, which it then grows past for them, if its
    // minimum height is automatic.
    CheckBlockLayoutScenes(
      u8".f { display: flex; aspect-ratio: 2 } .b { width: 20px; height: 10px }",
      {u8R"html(<div class=f style="width: 100px"><div><div class=b></div></div></div>)html"
       u8R"html(<div class=f style="width: 100px; flex-wrap: wrap; align-content: stretch"><div>)html"
       u8R"html(<div class=b></div></div></div><div class=f style="width: 100px">)html"
       u8R"html(<div style="height: 80px"></div></div><div class=f style="width: 100px; min-height: )html"
       u8R"html(0"><div style="height: 80px"></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.f { display: flex; flex-direction: column; aspect-ratio: 2 } .b { width: 20px; )html"
      u8R"html(height: 10px })html",
      {u8R"html(<div class=f rect="0 0 100 50" style="width: 100px">)html"
       u8R"html(<div rect="0 0 100 50" style="flex: 1"><div class=b></div></div></div>)html"
       u8R"html(<div class=f rect="0 50 100 50" style="width: 100px">)html"
       u8R"html(<div rect="0 50 100 50" style="height: 80px"></div></div>)html"
       u8R"html(<div class=f rect="0 100 100 50" style="width: 100px; min-height: 0">)html"
       u8R"html(<div rect="0 100 100 50" style="height: 80px"></div></div>)html"
       u8R"html(<div class=f rect="0 150 100 50" style="width: 100px; min-height: 0">)html"
       u8R"html(<div rect="0 150 100 50" style="flex: 1; min-height: 0"><div style="height: 80px">)html"
       u8R"html(</div></div></div>)html"});
    // An item's ratio takes its size across from that along, or the other way round where that's definite;
    // its automatic minimum is at least the ratio's.
    CheckBlockLayoutRects(
      u8".f { display: flex; flex-direction: column } .r { aspect-ratio: 1 }",
      {u8R"html(<div class=f style="width: 60px"><div class=r rect="0 0 60 60"></div></div>)html"
       u8R"html(<div class=f style="width: 60px; align-items: start">)html"
       u8R"html(<div class=r rect="0 60 40 40" style="width: 40px"></div></div>)html"
       u8R"html(<div class=f style="width: 60px"><div class=r rect="0 100 60 80">)html"
       u8R"html(<div style="height: 80px"></div></div></div><div class=f style="width: 60px">)html"
       u8R"html(<div class=r rect="0 180 60 60" style="min-height: 0"><div style="height: 80px">)html"
       u8R"html(</div></div></div>)html",
       u8R"html(<div class=f style="width: 60px; height: 30px"><div class=r rect="0 0 60 60"></div>)html"
       u8R"html(</div><div class=f style="width: 60px; height: 30px">)html"
       u8R"html(<div class=r rect="0 30 60 30" style="min-height: 0"></div></div>)html"
       u8R"html(<div class=f style="width: 60px; height: 100px">)html"
       u8R"html(<div class=r rect="0 60 60 100" style="flex: 1"></div></div>)html"
       u8R"html(<div class=f style="width: 60px; height: 100px; align-items: start">)html"
       u8R"html(<div class=r rect="0 160 100 100" style="flex: 1"></div></div>)html"});
    CheckBlockLayoutRects(
      u8".f { display: flex; height: 60px } .r { aspect-ratio: 1 }",
      {u8R"html(<div class=f><div class=r rect="0 0 60 60"></div>)html"
       u8R"html(<div class=r rect="60 0 30 30" style="align-self: start; height: 30px"></div></div>)html"
       u8R"html(<div class=f style="width: 50px"><div class=r rect="0 60 60 60"></div></div>)html"
       u8R"html(<div class=f style="width: 50px"><div class=r rect="0 120 50 60" style="min-width: )html"
       u8R"html(0"></div></div><div class=f style="width: 200px">)html"
       u8R"html(<div class=r rect="0 180 200 200" style="flex: 1; align-self: start"></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.f { display: flex; width: 100px; height: 100px } .r { aspect-ratio: 1; max-height: )html"
      u8R"html(40px })html",
      {u8R"html(<div class=f><div class=r rect="0 0 40 40"></div></div><div class=f>)html"
       u8R"html(<div class=r rect="0 100 20 20" style="align-self: start">)html"
       u8R"html(<div style="width: 20px; height: 20px"></div></div></div>)html"
       u8R"html(<div class=f style="flex-direction: column"><div class=r rect="0 200 100 40"></div>)html"
       u8R"html(</div>)html"});
  }

  TEST_CASE("BlockLayout: boxes with a ratio in grids",
            "[Layout][BlockLayout][css-sizing-4:aspect-ratio][css-grid-2]")
  {
    // A definite or stretched height gives an item its width through the ratio, unless it's stretched across.
    CheckBlockLayoutScenes(
      u8".g { display: grid; grid: 80px / 100px } .r { aspect-ratio: 1 }",
      {u8R"html(<div class=g><div class=r></div></div><div class=g>)html"
       u8R"html(<div class=r style="height: 30px"></div></div><div class=g>)html"
       u8R"html(<div class=r style="width: 30px"></div></div><div class=g>)html"
       u8R"html(<div class=r style="justify-self: stretch"></div></div><div class=g>)html"
       u8R"html(<div class=r style="align-self: stretch; justify-self: start"></div></div>)html"
       u8R"html(<div class=g><div class=r style="align-self: start; justify-self: start">)html"
       u8R"html(<div style="width: 20px; height: 5px"></div></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.g { display: grid; width: 100px; grid-template-columns: auto } .r { aspect-ratio: 2 )html"
      u8R"html(})html",
      {u8R"html(<div class=g rect="0 0 100 50"><div class=r rect="0 0 100 50"></div></div>)html"
       u8R"html(<div class=g rect="0 50 100 30"><div class=r rect="0 50 60 30" style="height: 30px">)html"
       u8R"html(</div></div><div class=g rect="0 80 100 70"><div class=r rect="0 80 100 70">)html"
       u8R"html(<div style="height: 70px"></div></div></div><div class=g rect="0 150 100 50">)html"
       u8R"html(<div class=r rect="0 150 100 50" style="min-height: 0"><div style="height: 70px">)html"
       u8R"html(</div></div></div>)html"});
    // A grid with a ratio stretches its rows to its height.
    CheckBlockLayoutScenes(
      u8".g { display: grid; aspect-ratio: 2; width: 100px }",
      {u8R"html(<div class=g><div></div></div><div class=g style="grid-template-rows: 1fr 1fr"><div>)html"
       u8R"html(</div><div></div></div><div class=g><div style="height: 80px"></div></div>)html"
       u8R"html(<div class=g style="min-height: 0"><div style="height: 80px"></div></div>)html"});
  }

  TEST_CASE("BlockLayout: sizes limited through a ratio",
            "[Layout][BlockLayout][css-sizing-4:aspect-ratio-size-transfers]")
  {
    // Limits carry over to the other axis, below its own, and an automatic minimum goes above a maximum that
    // did.
    CheckBlockLayoutScenes(
      u8".r { aspect-ratio: 2; width: 100px }",
      {u8R"html(<div class=r style="max-height: 30px"></div><div class=r style="max-height: 30px">)html"
       u8R"html(<div style="height: 40px"></div></div><div class=r style="min-height: 70px"></div>)html"
       u8R"html(<div class=r style="width: auto; max-width: 80px"></div>)html"
       u8R"html(<div class=r style="width: auto; max-height: 20px"></div>)html"
       u8R"html(<div class=r style="width: auto; max-height: 20px"><div style="height: 40px"></div>)html"
       u8R"html(</div>)html"});
    CheckBlockLayoutScenes(
      u8".r { aspect-ratio: 2; float: left; clear: left }",
      {u8R"html(<div class=r style="height: 30px"></div><div class=r style="height: 30px; max-width: )html"
       u8R"html(40px"></div><div class=r style="min-height: 30px"></div>)html"
       u8R"html(<div class=r style="min-height: 30px; max-width: 40px"></div>)html"
       u8R"html(<div class=r style="max-height: 5px"><div style="width: 50px"></div></div>)html"
       u8R"html(<div class=r style="height: 10px"><div style="width: 50px"></div></div>)html"
       u8R"html(<div class=r style="height: 10px; min-width: 0"><div style="width: 50px"></div>)html"
       u8R"html(</div>)html"});
  }

  TEST_CASE("BlockLayout: percentages of items that shrink to fit",
            "[Layout][BlockLayout][css-sizing-3:percentage-sizing]")
  {
    // A maximum in percentages of a size that depends on it is no limit while that's measured.
    CheckBlockLayoutScenes(
      u8"body { margin: 0 }",
      {u8R"html(<div style="inline-size: min-content"><svg width=100 height=100 style="writing-mode: )html"
       u8R"html(vertical-rl; block-size: 100%"></svg></div>)html",
       u8R"html(<div style="display: flex; width: 100px; height: 100px">)html"
       u8R"html(<div id=o style="position: relative; min-width: 100%">)html"
       u8R"html(<div id=f style="position: absolute; display: flex; inset: 0"><div id=w>)html"
       u8R"html(<svg id=d viewBox="0 0 1 1" style="position: relative; max-width: 100%; max-height: )html"
       u8R"html(100%; contain: size; contain-intrinsic-size: 60px 60px; aspect-ratio: 1/1"></svg>)html"
       u8R"html(</div></div></div></div>)html",
       u8R"html(<div style="display: inline-block"><input type=range style="margin: 2px; height: )html"
       u8R"html(50%; min-height: min-content"></div><div style="display: inline-block">)html"
       u8R"html(<input type=range style="margin: 2px; max-height: 50%; min-height: min-content">)html"
       u8R"html(</div>)html",
       u8R"html(<div style="display: inline-block"><input type=range style="margin: 2px; height: )html"
       u8R"html(50%; min-height: auto"></div><div style="display: inline-block">)html"
       u8R"html(<input type=range style="margin: 2px; max-height: 50%; min-height: auto"></div>)html",
       u8R"html(<div style="display: flex; width: 100px; height: 100px"><div id=w>)html"
       u8R"html(<svg id=d viewBox="0 0 1 1" style="max-width: 100%; max-height: 100%; contain: size; )html"
       u8R"html(contain-intrinsic-size: 60px 60px; aspect-ratio: 1/1"></svg></div></div>)html",
       u8R"html(<div style="display: flex; width: 100px; height: 100px"><div id=w>)html"
       u8R"html(<svg id=d viewBox="0 0 1 1" style="contain: size; contain-intrinsic-size: 60px 60px; )html"
       u8R"html(aspect-ratio: 1/1"></svg></div></div>)html",
       u8R"html(<div style="display: flex; width: 100px; height: 100px"><div id=w>)html"
       u8R"html(<svg id=d viewBox="0 0 1 1" style="max-width: 100%; contain: size; )html"
       u8R"html(contain-intrinsic-size: 60px 60px"></svg></div></div>)html",
       u8R"html(<div style="float: left"><svg id=d viewBox="0 0 1 1" style="max-width: 100%; )html"
       u8R"html(contain: size; contain-intrinsic-size: 60px 60px"></svg></div>)html",
       u8R"html(<div style="float: left"><canvas id=d width=60 height=60 style="max-width: 100%">)html"
       u8R"html(</canvas></div>)html",
       u8R"html(<div style="display: flex; width: 100px; height: 100px"><div id=w>)html"
       u8R"html(<canvas id=d width=60 height=60 style="max-width: 100%"></canvas></div></div>)html",
       u8R"html(<div style="display: flex; width: 100px"><div id=w>)html"
       u8R"html(<canvas id=d width=60 height=60 style="max-width: 100%"></canvas></div></div>)html"});
    CheckBlockLayoutScenes(
      u8"body { margin: 0 } canvas { vertical-align: top }",
      {u8R"html(<div style="display: flex; flex-direction: column; width: 100px; height: 100px; )html"
       u8R"html(align-items: center"><div id=i style="max-height: 100%">)html"
       u8R"html(<canvas id=d width=200 height=200 style="max-height: 100%"></canvas></div></div>)html"});
    CheckBlockLayoutRects(
      u8"body { margin: 0 }",
      {u8R"html(<div style="display: flex; flex-direction: column; width: 100px; height: 100px; )html"
       u8R"html(align-items: center"><div id=i rect="-50 0 200 100" style="max-height: 100%">)html"
       u8R"html(<svg id=d rect="-50 0 200 100" width=200 height=200 style="max-height: 100%"></svg>)html"
       u8R"html(</div></div>)html",
       u8R"html(<div rect="0 0 200 202" style="inline-size: min-content">)html"
       u8R"html(<svg rect="0 0 100 200" width=200 height=200 style="writing-mode: vertical-rl; )html"
       u8R"html(max-block-size: 50%"></svg></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(#c { position: relative; width: 100px; height: 100px; display: flex } #c > div { )html"
      u8R"html(flex-grow: 1 } #i { display: flex; justify-content: center } span { display: )html"
      u8R"html(inline-block; inline-size: 50px; block-size: 10px })html",
      {u8R"html(<div id=c rect="0 0 100 100"><div id=i rect="10 10 40 100" style="margin: 10px; )html"
       u8R"html(height: 100px"><div id=a rect="-15 0 110 100" style="position: absolute; top: 0; )html"
       u8R"html(height: 100px"><span></span> <span></span></div></div><div style="height: 100px">)html"
       u8R"html(</div></div>)html"});
  }

  TEST_CASE("BlockLayout: a box with paint containment establishes a formatting context",
            "[BlockLayout][css-contain-2:containment-paint]")
  {
    CheckBlockLayoutScenes(
      u8R"html(.p { contain: paint } p { margin: 9px 0 } i { float: left; width: 50px; height: 40px )html"
      u8R"html(})html",
      {u8R"html(<div class=p id=a><p id=b>a</p></div><div class=p id=c><i></i></div><i></i>)html"
       u8R"html(<div class=p id=d>a</div>)html"});
  }

  TEST_CASE("BlockLayout: size query containers establish formatting contexts",
            "[BlockLayout][css-conditional-5:container-type]")
  {
    CheckBlockLayoutScenes(
      u8R"html(.p { container-type: inline-size } .z { container-type: size; height: 30px } p { )html"
      u8R"html(margin: 9px 0 } i { float: left; width: 50px; height: 40px })html",
      {u8R"html(<div class=p id=a><p id=b>a</p></div><div class=p id=c><i></i></div><i></i>)html"
       u8R"html(<div class=p id=d>a</div>)html",
       u8R"html(<div class=z id=a><p id=b>a</p></div><div class=z id=c><i></i></div><p id=e>b</p><i></i>)html"
       u8R"html(<div class=z id=d>a</div>)html"});
  }

  TEST_CASE("BlockLayout: size containment leaves out what boxes hold",
            "[BlockLayout][css-contain-2:containment-size]")
  {
    // A fieldset's legend too, on whose line it doesn't stand.
    CheckBlockLayoutScenes(
      u8"fieldset { contain: size; margin: 0 }",
      {u8R"html(<fieldset id=a style="border:0;padding:0"><legend>legend</legend>ab</fieldset>)html"
       u8R"html(<fieldset id=b style="min-height:9px"><legend>legend</legend>ab</fieldset>)html"
       u8R"html(<fieldset id=c style="overflow:scroll"><legend>legend</legend>ab</fieldset>)html"});
    CheckBlockLayoutRects(
      u8"fieldset { contain: size; display: inline-block; margin: 0; padding: 4px }",
      {u8R"html(<div id=a rect="0 0 800 10">ab<fieldset id=b rect="20 8 0 0" )html"
       u8R"html(style="border:0;padding:0"><legend>legend</legend></fieldset>)html"
       u8R"html(<span id=c rect="20 0 20 10">ab</span></div><div id=d rect="0 10 800 14">ab)html"
       u8R"html(<fieldset id=e rect="20 10 12 12"><legend>legend</legend></fieldset>)html"
       u8R"html(<span id=f rect="32 14 20 10">ab</span></div><div id=g rect="0 24 800 72">ab)html"
       u8R"html(<fieldset id=h rect="20 24 62 72" style="width:50px;height:60px"><legend>legend)html"
       u8R"html(</legend>ab</fieldset><span id=i rect="82 38 20 10">ab</span></div>)html"});
    // But not from what scrolls into view, with the padding below it.
    CheckBlockLayoutScenes(
      u8R"html(.s { contain: size; overflow: auto; width: 100px; height: 100px; padding-bottom: )html"
      u8R"html(50px })html",
      {u8R"html(<div class=s><div id=a style="height:120px"></div></div><div class=s>)html"
       u8R"html(<div id=b style="height:90px"></div></div><div class=s style="display:flex">)html"
       u8R"html(<div id=c style="height:120px;flex:1"></div></div>)html"});
    CheckBlockLayoutScenes(
      u8R"html(textarea { contain: size; width: 50px; height: 50px; padding: 0 0 30px; line-height: )html"
      u8R"html(20px })html",
      {u8R"html(<textarea id=a></textarea>)html"});
  }

  TEST_CASE("BlockLayout: controls with size containment keep the sizes that aren't their content's",
            "[Layout][BlockLayout][css-contain-2:containment-size]")
  {
    // A text control's come from its columns and rows, a range's from its style and a file input's from its
    // text, but explicit ones count for them all.
    CheckBlockLayoutRects(
      u8"input, textarea { font: 10px Ahem; vertical-align: top } div * { contain: size }",
      {u8R"html(<div><textarea id=a rect="0 0 227 26"></textarea><input id=b rect="227 0 207 16">)html"
       u8R"html(</div><div><input type=range id=c rect="2 28 129 0">)html"
       u8R"html(<input type=file id=d rect="133 26 340 0"></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(input, textarea { font: 10px Ahem; vertical-align: top } div * { contain: )html"
      u8R"html(inline-size })html",
      {u8R"html(<div><textarea id=a rect="0 0 227 26"></textarea><input id=b rect="227 0 207 16">)html"
       u8R"html(</div><div><input type=range id=c rect="2 28 129 20">)html"
       u8R"html(<input type=file id=d rect="133 26 340 19"></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(input, textarea { font: 10px Ahem; vertical-align: top } div * { contain: size; )html"
      u8R"html(contain-intrinsic-size: 30px 40px })html",
      {u8R"html(<div><textarea id=a rect="0 0 36 46"></textarea><input id=b rect="36 0 36 46"></div>)html"
       u8R"html(<div><input type=range id=c rect="2 48 30 40">)html"
       u8R"html(<input type=file id=d rect="34 46 30 40"></div>)html"});
  }
}
