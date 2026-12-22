#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/CSS/ResolverTestUtils.hpp"
#include "Krystal.Web.Tests/Layout/LayoutTestUtils.hpp"
#include "Krystal.Web/Layout/FormattingContexts/Block/BlockLayout.hpp"
#include "Krystal.Web/Layout/Fragments/BoxFragment.hpp"
#include "Krystal.Web/Layout/LayoutTree/BoxTree.hpp"

namespace krys::web::layout::tests
{
  namespace
  {
    /// @brief Lays @p body out with both engines, and compares them.
    void CheckSVGLayoutMatchesRenderTree(utf8_stringview body) noexcept
    {
      INFO(reinterpret_cast<const char *>(utf8_string(body).c_str()));
      auto markup =
        utf8_string(u8"<!DOCTYPE html><style>body { font: 16px/20px 'Liberation Sans' }</style>");
      markup += body;
      css::tests::ResolverFixture fixture {krys::move(markup)};
      CheckDocumentLayoutMatchesRenderTree(*fixture.Document);
    }

    /// @brief The fragments of @p body in 10px Ahem, whose characters are 10px squares.
    KRYS_NODISCARD utf8_string SVGFragmentDump(utf8_stringview body) noexcept
    {
      css::tests::ResolverFixture fixture {AhemDocument(u8"", body)};
      (void)fixture.Document->UpdateLayout();
      auto tree = BoxTree::Build(*fixture.Document);
      return DumpFragmentTree(LayoutBoxTree(tree, LayoutSize(800_lu, 600_lu)), tree);
    }
  }

  TEST_CASE("SVGLayout: outermost svg boxes match the render tree",
            "[Layout][SVGLayout][css-images-3:default-sizing]")
  {
    SECTION("in blocks and lines")
    {
      CheckSVGLayoutMatchesRenderTree(u8R"html(<svg width=200 height=100 viewBox="0 0 100 50"></svg><svg></svg><svg width=20>)html"
u8R"html(</svg><svg height=20></svg>)html");
      CheckSVGLayoutMatchesRenderTree(u8R"html(a<svg viewBox="0 0 40 20" style="width:100px;border:2px solid;padding:3px"></s)html"
u8R"html(vg>b)html");
      CheckSVGLayoutMatchesRenderTree(u8R"html(<div style="width:300px"><svg viewBox="0 0 40 20" style="border:2px solid;marg)html"
u8R"html(in:5px"></svg></div>)html");
      CheckSVGLayoutMatchesRenderTree(u8R"html(<div style="width:300px"><svg viewBox="0 0 40 20" style="display:block;margin:)html"
u8R"html(0 10px"></svg></div>)html");
      CheckSVGLayoutMatchesRenderTree(u8R"html(<div style="width:300px"><svg width=50 viewBox="0 0 40 20" style="width:auto">)html"
u8R"html(</svg><svg height=50 viewBox="0 0 40 20" style="height:auto"></svg></div>)html");
      CheckSVGLayoutMatchesRenderTree(u8R"html(<div style="width:300px"><svg width=50 height=30 style="width:auto;height:auto)html"
u8R"html("></svg><svg width=50 height=30 style="width:auto;height:60px"></svg></div>)html");
      CheckSVGLayoutMatchesRenderTree(u8R"html(<div style="width:300px"><svg width="50%" height=30></svg><svg width="50%" vie)html"
u8R"html(wBox="0 0 10 10"></svg></div>)html");
      CheckSVGLayoutMatchesRenderTree(u8R"html(<div style="float:left"><svg viewBox="0 0 40 20"></svg></div><div style="float)html"
u8R"html(:left"><svg width="50%" viewBox="0 0 40 20"></svg></div>)html");
      CheckSVGLayoutMatchesRenderTree(u8R"html(<div style="float:left"><svg></svg></div><div style="float:left"><svg height=4)html"
u8R"html(0 viewBox="0 0 40 20"></svg></div>)html");
      CheckSVGLayoutMatchesRenderTree(u8R"html(<div style="width:300px"><svg viewBox="0 0 40 20" style="max-width:100px"></sv)html"
u8R"html(g><svg viewBox="0 0 40 20" style="max-height:30px"></svg></div>)html");
      CheckSVGLayoutMatchesRenderTree(u8R"html(<div style="width:300px"><svg style="aspect-ratio:3"></svg><svg viewBox="0 0 4)html"
u8R"html(0 20" style="aspect-ratio:3"></svg><svg viewBox="0 0 40 20" style="aspect-rati)html"
u8R"html(o:auto 3"></svg><svg style="aspect-ratio:auto 3"></svg></div>)html");
      CheckSVGLayoutMatchesRenderTree(u8R"html(<svg style="vertical-align:middle" width=20 height=20></svg>text<svg style="ve)html"
u8R"html(rtical-align:-5px;margin:3px 0 4px" width=20 height=20></svg>)html");
      CheckSVGLayoutMatchesRenderTree(u8R"html(<svg width=20 height=30 style="object-fit:contain;min-width:50px"></svg><svg v)html"
u8R"html(iewBox="0 0 40 20" style="min-width:500px;max-height:100px"></svg>)html");
      CheckSVGLayoutMatchesRenderTree(u8R"html(<div style="height:200px;width:300px"><svg height="50%" viewBox="0 0 40 20"></)html"
u8R"html(svg></div><div style="width:300px"><svg height="50%" viewBox="0 0 40 20"></svg)html"
u8R"html(></div>)html");
      CheckSVGLayoutMatchesRenderTree(u8R"html(<svg width=0 height=20></svg><svg width=20 height=0></svg><svg width=20 height)html"
u8R"html(=0 style="width:auto;height:auto"></svg><svg viewBox="0 0 0 10"></svg>)html");
      CheckSVGLayoutMatchesRenderTree(u8R"html(<div style="columns:2;width:300px;column-gap:0"><svg viewBox="0 0 40 20"></svg)html"
u8R"html(><svg viewBox="0 0 40 20"></svg></div>)html");
      CheckSVGLayoutMatchesRenderTree(u8R"html(<svg style="box-sizing:border-box;border:5px solid" width=50 viewBox="0 0 40 2)html"
u8R"html(0"></svg><svg style="box-sizing:border-box;border:5px solid;aspect-ratio:2;wid)html"
u8R"html(th:50px"></svg>)html");
    }

    SECTION("contained, positioned and in columns")
    {
      CheckSVGLayoutMatchesRenderTree(u8R"html(<svg style="contain:size"></svg><svg width=20 height=30 style="contain:size;wi)html"
u8R"html(dth:auto;height:auto"></svg><svg viewBox="0 0 40 20" style="contain:size;conta)html"
u8R"html(in-intrinsic-size:30px 40px"></svg>)html");
      CheckSVGLayoutMatchesRenderTree(u8R"html(<svg viewBox="0 0 40 20" style="contain:inline-size"></svg><svg style="contain)html"
u8R"html(:inline-size"></svg>)html");
      CheckSVGLayoutMatchesRenderTree(u8R"html(<div style="position:relative;width:300px;height:200px"><svg viewBox="0 0 40 2)html"
u8R"html(0" style="position:absolute;left:20px"></svg><svg style="position:absolute;top)html"
u8R"html(:0;bottom:0;right:4px"></svg></div>)html");
      CheckSVGLayoutMatchesRenderTree(u8R"html(<svg width=20 height=20><g/></svg><g></g><div><svg width="10em" height="2ex" s)html"
u8R"html(tyle="font-size:20px"></svg></div>)html");
    }

    SECTION("in flex containers")
    {
      CheckSVGLayoutMatchesRenderTree(u8R"html(<div style="display:flex;width:300px"><svg viewBox="0 0 40 20"></svg></div>)html");
      CheckSVGLayoutMatchesRenderTree(u8R"html(<div style="display:flex;width:300px"><svg viewBox="0 0 40 20"></svg><p>text</)html"
u8R"html(div>)html");
      CheckSVGLayoutMatchesRenderTree(u8R"html(<div style="display:flex;width:300px;height:100px"><svg viewBox="0 0 40 20"></)html"
u8R"html(svg><svg></svg></div>)html");
      CheckSVGLayoutMatchesRenderTree(u8R"html(<div style="display:flex;width:300px"><svg width=50 height=20></svg><svg width)html"
u8R"html(=50 height=20 style="flex:1"></svg></div>)html");
      CheckSVGLayoutMatchesRenderTree(u8R"html(<div style="display:flex;width:300px;align-items:center"><svg viewBox="0 0 40 )html"
u8R"html(20" style="width:50px"></svg><svg viewBox="0 0 40 20" style="height:50px"></sv)html"
u8R"html(g></div>)html");
      CheckSVGLayoutMatchesRenderTree(u8R"html(<div style="display:flex;flex-direction:column;width:300px"><svg viewBox="0 0 )html"
u8R"html(40 20"></svg><svg></svg><svg height=10></svg></div>)html");
      CheckSVGLayoutMatchesRenderTree(u8R"html(<div style="writing-mode:vertical-lr;height:300px;display:flex"><svg viewBox=")html"
u8R"html(0 0 40 20"></svg><svg width=20 height=50></svg></div>)html");
      CheckSVGLayoutMatchesRenderTree(u8R"html(<div style="display:flex;width:100px"><svg width=80 height=20></svg><svg width)html"
u8R"html(=80 height=20></svg></div>)html");
      CheckSVGLayoutMatchesRenderTree(u8R"html(<div style="display:flex;width:100px"><svg height=20></svg><svg style="min-wid)html"
u8R"html(th:0" height=20></svg></div>)html");
      CheckSVGLayoutMatchesRenderTree(u8R"html(<div style="display:flex;width:100px"><svg viewBox="0 0 40 20"></svg><svg view)html"
u8R"html(Box="0 0 40 20"></svg></div>)html");
      CheckSVGLayoutMatchesRenderTree(u8R"html(<div style="display:flex;width:300px"><svg viewBox="0 0 40 20" style="margin:3)html"
u8R"html(px;border:2px solid"></svg></div>)html");
      CheckSVGLayoutMatchesRenderTree(u8R"html(<div style="display:flex;width:300px;align-items:start"><svg viewBox="0 0 40 2)html"
u8R"html(0"></svg><svg></svg></div>)html");
      CheckSVGLayoutMatchesRenderTree(u8R"html(<div style="display:flex;width:300px;flex-wrap:wrap"><svg viewBox="0 0 40 20">)html"
u8R"html(</svg><svg></svg><svg height=20 viewBox="0 0 40 20" style="height:auto"></svg>)html"
u8R"html(</div>)html");
      CheckSVGLayoutMatchesRenderTree(u8R"html(<div style="display:flex;float:left"><svg viewBox="0 0 40 20"></svg>x</div>)html");
      CheckSVGLayoutMatchesRenderTree(u8R"html(<div style="display:flex;width:300px;align-items:center"><svg viewBox="0 0 40 )html"
u8R"html(20" style="flex:1"></svg><svg viewBox="0 0 40 20" style="flex:2"></svg></div>)html");
      CheckSVGLayoutMatchesRenderTree(u8R"html(<div style="display:flex;flex-direction:column;width:300px;height:100px"><svg )html"
u8R"html(viewBox="0 0 40 20"></svg><svg viewBox="0 0 40 20"></svg></div>)html");
      CheckSVGLayoutMatchesRenderTree(u8R"html(<div style="writing-mode:vertical-rl;height:300px"><svg viewBox="0 0 40 20"></)html"
u8R"html(svg><svg height=50 viewBox="0 0 40 20" style="height:auto"></svg></div>)html");
    }

    SECTION("in grids and tables")
    {
      CheckSVGLayoutMatchesRenderTree(u8R"html(<div style="display:grid;width:300px"><svg viewBox="0 0 40 20" style="justify-)html"
u8R"html(self:center"></svg></div>)html");
      CheckSVGLayoutMatchesRenderTree(u8R"html(<table><tr><td><svg viewBox="0 0 40 20"></svg><td><svg width="100%" height="10)html"
u8R"html(0%"></svg><td>x</table>)html");
      CheckSVGLayoutMatchesRenderTree(u8R"html(<table style="width:300px"><tr><td><svg viewBox="0 0 40 20"></svg><td>x</table)html"
u8R"html(>)html");
      CheckSVGLayoutMatchesRenderTree(u8R"html(<div style="display:grid;grid-template-columns:auto auto;width:300px"><svg></s)html"
u8R"html(vg><svg width=20 height=20></svg></div>)html");
    }

    SECTION("displays")
    {
      CheckSVGLayoutMatchesRenderTree(u8R"html(<svg style="display:flex" width=20 height=20></svg><svg style="display:inline-)html"
u8R"html(flex" width=20 height=20></svg><svg style="display:grid" width=20 height=20></)html"
u8R"html(svg><svg style="display:table" width=20 height=20></svg><svg style="display:in)html"
u8R"html(line-block" width=20 height=20></svg>)html");
      CheckSVGLayoutMatchesRenderTree(u8R"html(x<svg style="display:contents" width=20 height=20></svg>y<svg style="display:n)html"
u8R"html(one" width=20 height=20></svg>z<svg style="float:left" width=20 height=20></sv)html"
u8R"html(g><svg systemLanguage=xx width=20 height=20></svg>)html");
      CheckSVGLayoutMatchesRenderTree(u8R"html(<img style="display:flex" alt=x><img style="display:grid" alt=y><img style="di)html"
u8R"html(splay:table" alt=z>)html");
    }

    SECTION("vertical writing modes")
    {
      CheckSVGLayoutMatchesRenderTree(u8R"html(<div style="writing-mode:vertical-rl;height:300px">a<svg width=20 height=50></)html"
u8R"html(svg><svg viewBox="0 0 40 20"></svg><svg></svg><svg width=20 height=50 style="w)html"
u8R"html(idth:auto;height:auto"></svg></div>)html");
    }

    SECTION("zoomed")
    {
      CheckSVGLayoutMatchesRenderTree(u8R"html(<div style="zoom:2"><svg width=20 height=30></svg><svg viewBox="0 0 40 20"></s)html"
u8R"html(vg></div>)html");
      CheckSVGLayoutMatchesRenderTree(u8R"html(<div style="zoom:2"><svg></svg></div>)html");
    }
  }

  TEST_CASE("SVGLayout: where the render tree is wrong", "[Layout][SVGLayout]")
  {
    SECTION("an svg with only a ratio is as wide as its grid area")
    {
      CHECK(SVGFragmentDump(u8R"html(<div style="display:grid;grid-template-columns:100px 1fr;width:300px"><svg vie)html"
u8R"html(wBox="0 0 40 20"></svg></div>)html") == u8R"((initial containing block) at (0,0) size 800x600
  html at (0,0) size 800x50
    body at (0,0) size 800x50
      div at (0,0) size 300x50
        svg at (0,0) size 100x50
)");
    }

    SECTION("a replaced table part is inline")
    {
      CHECK(SVGFragmentDump(u8R"html(x<svg style="display:table-cell" width=20 height=20></svg><img style="display:)html"
u8R"html(table-row" alt=y>)html") == u8R"((initial containing block) at (0,0) size 800x600
  html at (0,0) size 800x22
    body at (0,0) size 800x22
      line at (0,0) size 800x22
        "x" at (0,12) size 10x10
        svg at (10,0) size 20x20
        img at (30,6) size 14x14
      svg at (10,0) size 20x20
      img at (30,6) size 14x14
)");
    }

    SECTION("a minimum height doesn't replace a natural width")
    {
      CHECK(SVGFragmentDump(u8R"html(<svg viewBox="0 0 40 20" style="display:block;min-height:50px"></svg>)html") == u8R"((initial containing block) at (0,0) size 800x600
  html at (0,0) size 800x400
    body at (0,0) size 800x400
      svg at (0,0) size 800x400
)");
    }
  }
}
