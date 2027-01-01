#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/BoxLayout/BlockLayoutTestUtils.hpp"
#include "Krystal.Web.Tests/BoxLayout/LayoutTestUtils.hpp"
#include "Krystal.Web.Tests/Loader/SVGImageFiles.hpp"
#include "Krystal.Web/BoxLayout/LayoutBoxTree.hpp"
#include "Krystal.Web/HTML/Elements/HTMLImageElement.hpp"
#include "Krystal.Web/Loader/Cache/CachedImage.hpp"
#include "Krystal.Web/Rendering/GeneratedContent/RenderListMarker.hpp"

namespace krys::web::layout::tests
{
  TEST_CASE("BlockLayout: generated content matches the render tree", "[Layout][BlockLayout][css-content-3]")
  {
    // ::before and ::after generate boxes before and after their host's content, showing their content.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"#a::before { content: 'xx ' } #a::after { content: ' yyy'; font-size: 20px }"
      u8"#b::before { content: 'block'; display: block; border: 2px solid } #b::after { content: ''; "
      u8"display: block; height: 7px }"
      u8"#c::before { content: 'float'; float: right } #d::after { content: 'abs'; position: absolute; top: "
      u8"0; right: 0 }"
      u8"#e::before { content: 'cap'; text-transform: uppercase; display: inline-block; padding: 3px }"
      u8"#f::before { content: none } #f::after { content: 'x'; display: none } #g::before { content: 'c'; "
      u8"display: contents }"
      u8"#h::before { content: 'cell'; display: table-cell } #i::before { content: 'm' }",
      u8R"html(<p id=a>text</p><div id=b>inner</div><p id=c>c</p><p id=d style="position: relative">d</p>)html"
      u8R"html(<p id=e>e</p><p id=f>f</p><p id=g>g</p><div id=h style="display: table">t</div>)html"
      u8R"html(<ul><li id=i>item</li></ul><p><span id=a2 style="font-size: 20px">s <span id=a>t</span></span></p>)html"));
  }

  TEST_CASE("BlockLayout: generated images match the render tree", "[Layout][BlockLayout][css-images-3]")
  {
    // An image with no natural size, such as a gradient, as a list marker is as large as a bullet.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"ul { list-style-image: linear-gradient(red, blue) }",
      u8R"html(<ul><li id=c1>z</li><li id=c2 style="list-style-position: inside">w</li></ul>)html"));

    // As content, it takes the default object size, where the render tree stretches it to fill the view.
    ResolverFixture fixture {
      AhemDocument(u8"p::before { content: linear-gradient(red, blue) }", u8"<p>x</p>")};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);
    auto fragments = LayoutBoxTree(tree, BlockLayoutViewportSize);
    auto imageSizes = List<LayoutSize> {};
    auto find = [&](this auto &self, const BoxFragment &fragment) -> void
    {
      if (fragment.GeneratingBox->IsImage())
      {
        imageSizes.push_back(fragment.BorderBoxRect.Size());
      }
      for (const auto &child : fragment.Children)
      {
        self(child);
      }
    };
    find(fragments);
    REQUIRE(imageSizes.size() == 1);
    CHECK(imageSizes[0] == LayoutSize(300, 150));
  }

  TEST_CASE("BlockLayout: generated quotes match the render tree",
            "[Layout][BlockLayout][css-content-3:quotes]")
  {
    // Quotes nest through the document, each level taking its pair from quotes; a close quote outside any
    // shows nothing.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"q::before { content: open-quote } q::after { content: close-quote } .n::before { content: "
      u8"no-open-quote }"
      u8".c::after { content: close-quote } .a { quotes: auto }",
      u8R"html(<p style="quotes: 'a' 'b' 'cc' 'ddd'">x <q>y <q>z <q>w</q></q></q> <span class=c>v</span></p>)html"
      u8R"html(<p><q>s</q> <span class=n>t <q>u</q></span> <span class=c>v</span></p><p class=a><q>auto</q></p>)html"));
  }

  TEST_CASE("BlockLayout: images match the render tree",
            "[Layout][BlockLayout][css2:inline-replaced-width][css2:inline-replaced-height]")
  {
    // An image takes its natural size, or keeps its aspect ratio when given one dimension; on a line it sits
    // on the baseline by its bottom margin edge.
    LoaderFixture loader;
    loader.Strategy.Resources[u8"file:///image.png"] = Span<const uint8>(BlockLayoutTestPNG);
    PageInFrameFixture fixture(
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } section { position: relative; width: 200px; )html"
      u8R"html(margin-bottom: 10px }</style>)html"
      u8R"html(<section>xx <img id=natural src="file:///image.png"> yy</section>)html"
      u8R"html(<section>xx <img src="file:///image.png" style="width: 40px"> <img src="file:///image.png" )html"
      u8R"html(style="height: 24px"> <img src="file:///image.png" style="width: 30px; height: 10px"></section>)html"
      u8R"html(<section><img src="file:///image.png" style="display: block; width: 25%; margin: 0 auto; )html"
      u8R"html(border: 2px solid; padding: 3px"></section>)html"
      u8R"html(<section>x <img src="file:///image.png" style="height: 17.5px; margin-bottom: 0.25px"> y</section>)html"
      u8R"html(<section><img src="file:///image.png" style="float: right; width: 20px; margin: 4px">)html"
      u8R"html(xx xx xx xx xx xx xx xx xx xx xx xx xx xx xx</section>)html"
      u8R"html(<section>xx <img src="file:///image.png" style="width: 50px; max-width: 16px"></section>)html"
      u8R"html(<section style="display: flow-root"><div style="float: left; width: 50px; height: 20px"></div>)html"
      u8R"html(<img src="file:///image.png" style="display: block; width: 60px"></section>)html"
      u8R"html(<section>x <img srcset="file:///image.png 2x"> <img srcset="file:///image.png 0.5x"> y</section>)html"
      u8R"html(<section style="height: 40px"><img src="file:///image.png" style="position: absolute; )html"
      u8R"html(right: 5px; bottom: 5px; height: 20px"></section>)html",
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

  TEST_CASE(
    "BlockLayout: SVG images",
    "[Layout][BlockLayout][css2:inline-replaced-width][css2:inline-replaced-height][svg:SizingSVGInCSS]")
  {
    // Checks the border boxes of the elements in @p body, showing SVGImageFiles.hpp's images, that have a
    // `rect` attribute.
    auto check = [](utf8_stringview body)
    {
      CAPTURE(utf8_string(body));
      LoaderFixture loader;
      web::tests::AddSVGImageFiles(loader.Strategy);
      auto markup = utf8_string(
        u8"<style>body { margin: 0 } .z { height: 0 } .z img { display: block } .w { display: table } "
        u8"b { display: block; line-height: 0 } .both::before { content: url(file:///both.svg); display: "
        u8"block } "
        u8".width::before { content: url(file:///width.svg); display: block } "
        u8".height::before { content: url(file:///height.svg); display: block } "
        u8".widthRatio::before { content: url(file:///widthRatio.svg); display: block }</style>");
      markup += body;
      PageInFrameFixture fixture(krys::move(markup), SizeI(800, 600));
      (void)fixture.Document->UpdateLayout();
      RunNetworkingTasks();
      auto count = 0;
      for (const auto &[element, rect] : BlockLayoutElementRects(*fixture.Document))
      {
        if (auto expected = element->GetAttribute(u8"rect"))
        {
          CAPTURE(element->GetAttribute(u8"src").value_or(DOMString {}));
          CHECK(DOMString(rect) == *expected);
          ++count;
        }
      }
      CHECK(count > 0);
    };

    SECTION("natural sizes")
    {
      // As Chrome's. Only one with nothing but a ratio stretches.
      check(u8R"html(<div class=z><img rect="0 0 800 400" src="file:///ratio.svg" style=""></div>)html"
            u8R"html(<div class=z><img rect="0 0 100 100" src="file:///both.svg" style=""></div>)html"
            u8R"html(<div class=z><img rect="0 0 100 150" src="file:///width.svg" style=""></div>)html"
            u8R"html(<div class=z><img rect="0 0 300 40" src="file:///height.svg" style=""></div>)html"
            u8R"html(<div class=z><img rect="0 0 100 50" src="file:///widthRatio.svg" style="">)html"
            u8R"html(</div><div class=z><img rect="0 0 300 150" src="file:///none.svg" style="">)html"
            u8R"html(</div>)html");
      check(u8R"html(<div class=z><img rect="0 0 80 40" src="file:///ratio.svg" style="width:80px">)html"
            u8R"html(</div><div class=z><img rect="0 0 80 80" src="file:///both.svg" )html"
            u8R"html(style="width:80px"></div><div class=z><img rect="0 0 80 150" )html"
            u8R"html(src="file:///width.svg" style="width:80px"></div><div class=z>)html"
            u8R"html(<img rect="0 0 80 40" src="file:///height.svg" style="width:80px"></div>)html"
            u8R"html(<div class=z><img rect="0 0 80 40" src="file:///widthRatio.svg" )html"
            u8R"html(style="width:80px"></div><div class=z><img rect="0 0 80 150" )html"
            u8R"html(src="file:///none.svg" style="width:80px"></div>)html");
      check(u8R"html(<div class=z><img rect="0 0 80 40" src="file:///ratio.svg" style="height:40px">)html"
            u8R"html(</div><div class=z><img rect="0 0 40 40" src="file:///both.svg" )html"
            u8R"html(style="height:40px"></div><div class=z><img rect="0 0 100 40" )html"
            u8R"html(src="file:///width.svg" style="height:40px"></div><div class=z>)html"
            u8R"html(<img rect="0 0 300 40" src="file:///height.svg" style="height:40px"></div>)html"
            u8R"html(<div class=z><img rect="0 0 80 40" src="file:///widthRatio.svg" )html"
            u8R"html(style="height:40px"></div><div class=z><img rect="0 0 300 40" )html"
            u8R"html(src="file:///none.svg" style="height:40px"></div>)html");
      check(u8R"html(<div class=z><img rect="0 0 0 40" src="file:///empty.svg" style=""></div>)html"
            u8R"html(<div class=z><img rect="0 0 50 50" srcset="file:///both.svg 2x"></div>)html"
            u8R"html(<div class=z><img rect="0 0 150 75" srcset="file:///width.svg 2x" )html"
            u8R"html(style="max-height:75px;width:150px"></div>)html");
    }

    SECTION("minimum and maximum sizes")
    {
      check(u8R"html(<div style="width:200px"><div class=z><img rect="0 0 120 120" )html"
            u8R"html(src="file:///both.svg" style="min-height:120px"></div><div class=z>)html"
            u8R"html(<img rect="0 0 240 120" src="file:///widthRatio.svg" style="min-height:120px">)html"
            u8R"html(</div><div class=z><img rect="0 0 100 150" src="file:///width.svg" )html"
            u8R"html(style="min-height:120px"></div><div class=z><img rect="0 0 300 120" )html"
            u8R"html(src="file:///height.svg" style="min-height:120px"></div><div class=z>)html"
            u8R"html(<img rect="0 0 240 120" src="file:///ratio.svg" style="min-height:120px"></div>)html"
            u8R"html(<div class=z><img rect="0 0 300 150" src="file:///none.svg" )html"
            u8R"html(style="min-height:120px"></div></div>)html");
      check(u8R"html(<div style="width:200px"><div class=z><img rect="0 0 20 20" )html"
            u8R"html(src="file:///both.svg" style="max-height:20px"></div><div class=z>)html"
            u8R"html(<img rect="0 0 40 20" src="file:///widthRatio.svg" style="max-height:20px">)html"
            u8R"html(</div><div class=z><img rect="0 0 100 20" src="file:///width.svg" )html"
            u8R"html(style="max-height:20px"></div><div class=z><img rect="0 0 300 20" )html"
            u8R"html(src="file:///height.svg" style="max-height:20px"></div><div class=z>)html"
            u8R"html(<img rect="0 0 40 20" src="file:///ratio.svg" style="max-height:20px"></div>)html"
            u8R"html(<div class=z><img rect="0 0 300 20" src="file:///none.svg" )html"
            u8R"html(style="max-height:20px"></div></div>)html");
      check(u8R"html(<div style="width:200px"><div class=z><img rect="0 0 140 140" )html"
            u8R"html(src="file:///both.svg" style="min-width:140px"></div><div class=z>)html"
            u8R"html(<img rect="0 0 140 70" src="file:///widthRatio.svg" style="min-width:140px">)html"
            u8R"html(</div><div class=z><img rect="0 0 140 150" src="file:///width.svg" )html"
            u8R"html(style="min-width:140px"></div><div class=z><img rect="0 0 300 40" )html"
            u8R"html(src="file:///height.svg" style="min-width:140px"></div><div class=z>)html"
            u8R"html(<img rect="0 0 200 100" src="file:///ratio.svg" style="min-width:140px"></div>)html"
            u8R"html(<div class=z><img rect="0 0 300 150" src="file:///none.svg" )html"
            u8R"html(style="min-width:140px"></div></div>)html");
      check(u8R"html(<div style="width:200px"><div class=z><img rect="0 0 30 30" )html"
            u8R"html(src="file:///both.svg" style="max-width:30px"></div><div class=z>)html"
            u8R"html(<img rect="0 0 30 15" src="file:///widthRatio.svg" style="max-width:30px">)html"
            u8R"html(</div><div class=z><img rect="0 0 30 150" src="file:///width.svg" )html"
            u8R"html(style="max-width:30px"></div><div class=z><img rect="0 0 30 40" )html"
            u8R"html(src="file:///height.svg" style="max-width:30px"></div><div class=z>)html"
            u8R"html(<img rect="0 0 30 15" src="file:///ratio.svg" style="max-width:30px"></div>)html"
            u8R"html(<div class=z><img rect="0 0 30 150" src="file:///none.svg" )html"
            u8R"html(style="max-width:30px"></div></div>)html");
    }

    SECTION("generated ones")
    {
      check(u8R"html(<div class=w rect="0 0 100 100"><b class="both"></b></div>)html"
            u8R"html(<div class=w rect="0 100 100 150"><b class="width"></b></div>)html"
            u8R"html(<div class=w rect="0 250 300 40"><b class="height"></b></div>)html"
            u8R"html(<div class=w rect="0 290 100 50"><b class="widthRatio"></b></div>)html");
    }
  }

  TEST_CASE("BlockLayout: missing images match the render tree", "[Layout][BlockLayout][html:images]")
  {
    // An image that failed to load is as large as its alternative text or the broken image icon, with some
    // padding; an inline one with an empty alt takes no space.
    LoaderFixture loader;
    PageInFrameFixture fixture(
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } section { width: 300px; margin-bottom: 10px }</style>)html"
      u8R"html(<section>a <img id=a src="file:///missing.png" alt="Alt text"> b</section>)html"
      u8R"html(<section>a <img id=b src="file:///missing.png"> b</section>)html"
      u8R"html(<section>a <img id=c src="file:///missing.png" alt=""> b</section>)html"
      u8R"html(<section>a <img id=d alt="no source"> b</section>)html"
      u8R"html(<section>a <img id=e src="file:///missing.png" alt="sized" style="width: 50px"> b</section>)html"
      u8R"html(<section><img id=f src="file:///missing.png" alt="" style="display: block"></section>)html",
      SizeI(800, 600));
    (void)fixture.Document->UpdateLayout();
    RunNetworkingTasks();
    (void)fixture.Document->UpdateLayout();
    auto *cachedImage = Downcast<HTMLImageElement>(fixture.ById(u8"b")).GetCachedImage();
    REQUIRE(cachedImage);
    REQUIRE(cachedImage->ErrorOccurred());

    auto tree = BoxTree::Build(*fixture.Document);
    CheckFragmentsMatchRenderTree(LayoutBoxTree(tree, BlockLayoutViewportSize), LayoutPoint {}, tree);
  }

  TEST_CASE("BlockLayout: absolutely positioned replaced boxes with only a ratio",
            "[Layout][BlockLayout][CSS2:visudet:abs-replaced-width]")
  {
    // One fills the space it has, between its insets or from its static position, and is as high as its ratio
    // makes it.
    CheckBlockLayoutRects(
      u8".c { position: relative; width: 300px; height: 200px } svg { position: absolute }",
      {u8R"html(<div class=c><svg viewBox="0 0 40 20" rect="20 0 280 140" style="left: 20px"></svg>)html"
       u8R"html(</div><div class=c><svg viewBox="0 0 40 20" rect="20 200 240 120" style="left: 20px; )html"
       u8R"html(right: 40px"></svg></div><div class=c><svg viewBox="0 0 40 20" rect="0 420 100 50" )html"
       u8R"html(style="top: 20px; height: 50px"></svg></div><div class=c>)html"
       u8R"html(<svg rect="20 600 300 150" style="left: 20px"></svg></div>)html"});
  }
}
