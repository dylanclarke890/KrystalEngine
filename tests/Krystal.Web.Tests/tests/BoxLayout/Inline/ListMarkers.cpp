#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/BoxLayout/BlockLayoutTestUtils.hpp"
#include "Krystal.Web.Tests/BoxLayout/LayoutTestUtils.hpp"
#include "Krystal.Web.Tests/Editing/EditorTestUtils.hpp"
#include "Krystal.Web.Tests/Loader/SVGImageFiles.hpp"
#include "Krystal.Web/BoxLayout/LayoutBoxTree.hpp"
#include "Krystal.Web/Rendering/Layers/RenderLayer.hpp"

namespace krys::web::layout::tests
{
  TEST_CASE("BlockLayout: generated counters match the render tree",
            "[Layout][BlockLayout][css-lists-3:counters]")
  {
    // Counters are reset, incremented and set through the document, nesting where they're reset again, and
    // shown by counter() and counters(); list items count list-item.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"body { counter-reset: s 7 } h2 { counter-increment: s 3; counter-reset: sub } h3 { "
      u8"counter-increment: sub }"
      u8"h2::before { content: counter(s) '. ' } h3::before { content: counter(s) '.' counter(sub, "
      u8"upper-roman) ' ' }"
      u8".set { counter-set: s 100 } ol { counter-reset: n } li { counter-increment: n }"
      u8"li::after { content: ' ' counters(n, '.') ' ' counter(list-item) } .missing::after { content: "
      u8"counter(none) }",
      u8R"html(<h2>a</h2><h3>b</h3><h3>c</h3><h2 class=set>d</h2><h3>e</h3>)html"
      u8R"html(<ol><li id=l1>x</li><li id=l2>y<ol><li id=l3>z</li><li id=l4>w</li></ol></li><li id=l5>v</li></ol><ol reversed><li id=l6>r</li><li id=l7>q</li></ol>)html"
      u8R"html(<p class=missing>m</p>)html"));
    // Style containment scopes them: inside, they start afresh, and their changes stay there.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"body { counter-reset: c 8 } p { counter-increment: c } p::before { content: counter(c) ' ' }"
      u8".contain { contain: style }",
      u8R"html(<p>a</p><div class=contain><p>b</p><p>c</p></div><p>d</p><div class=contain style="counter-reset: c 98">)html"
      u8R"html(<p>e</p></div><p>f</p>)html"));
  }

  TEST_CASE("BlockLayout: list image markers match the render tree", "[Layout][BlockLayout][css-lists]")
  {
    // A list-style-image replaces the bullet, as large as the image, inside or outside the line; one that
    // fails to load leaves the bullet.
    LoaderFixture loader;
    loader.Strategy.Resources[u8"file:///image.png"] = Span<const uint8>(BlockLayoutTestPNG);
    PageInFrameFixture fixture(
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } ul { list-style-image: url(file:///image.png); )html"
      u8R"html(margin: 0 0 4px 40px }</style><ul><li id=a1>x</li><li id=a2 style="list-style-position: inside">xx</li>)html"
      u8R"html(<li id=a3 style="list-style-image: none">x</li></ul><ul style="list-style-type: none"><li id=b1>x</li></ul>)html"
      u8R"html(<ul style="list-style-image: url(file:///missing.png)"><li id=c1>x</li></ul>)html",
      SizeI(800, 600));
    (void)fixture.Document->UpdateLayout();
    RunNetworkingTasks();
    (void)fixture.Document->UpdateLayout();

    auto tree = BoxTree::Build(*fixture.Document);
    CheckFragmentsMatchRenderTree(LayoutBoxTree(tree, BlockLayoutViewportSize), LayoutPoint {}, tree);
  }

  TEST_CASE("BlockLayout: SVG image markers", "[Layout][BlockLayout][css-lists-3:image-markers]")
  {
    // A bullet, 9px square here, is their default size.
    LoaderFixture loader;
    web::tests::AddSVGImageFiles(loader.Strategy);
    auto check = [&](utf8_string markup, const List<utf8_string> &sizes, bool matchesRenderTree)
    {
      PageInFrameFixture fixture(krys::move(markup), SizeI(800, 600));
      (void)fixture.Document->UpdateLayout();
      RunNetworkingTasks();
      (void)fixture.Document->UpdateLayout();
      auto tree = BoxTree::Build(*fixture.Document);
      auto fragments = LayoutBoxTree(tree, BlockLayoutViewportSize);
      List<utf8_string> markers;
      auto collect = [&](this auto &self, const BoxFragment &fragment) -> void
      {
        for (const auto &line : fragment.Lines)
        {
          for (const auto &item : line.Items)
          {
            if (item.GeneratingBox && item.GeneratingBox->IsListMarkerBox())
            {
              markers.push_back(BlockLayoutRectText({{}, item.Rect.Size()}));
            }
          }
        }
        for (const auto &child : fragment.Children)
        {
          self(child);
        }
      };
      collect(fragments);
      CHECK(markers == sizes);
      if (matchesRenderTree)
      {
        CheckFragmentsMatchRenderTree(fragments, LayoutPoint {}, tree);
      }
    };
    check(u8R"html(<style>body{margin:0;font:20px/30px 'Liberation Sans'}ul{margin:0 0 4px )html"
          u8R"html(340px}</style><ul><li style="list-style-image:url(file:///both.svg)">x</li>)html"
          u8R"html(<li style="list-style-image:url(file:///width.svg)">x</li>)html"
          u8R"html(<li style="list-style-image:url(file:///height.svg)">x</li>)html"
          u8R"html(<li style="list-style-image:url(file:///widthRatio.svg)">x</li>)html"
          u8R"html(<li style="list-style-image:url(file:///none.svg)">x</li>)html"
          u8R"html(<li style="list-style-image:url(file:///both.svg);)html"
          u8R"html(list-style-position:inside">x</li><li style="list-style-image:url(file:///width.sv)html"
          u8R"html(g);list-style-position:inside">x</li><li style="list-style-image:url(file:///heigh)html"
          u8R"html(t.svg);list-style-position:inside">x</li><li style="list-style-image:url(file:///w)html"
          u8R"html(idthRatio.svg);list-style-position:inside">x</li>)html"
          u8R"html(<li style="list-style-image:url(file:///none.svg);)html"
          u8R"html(list-style-position:inside">x</li></ul>)html",
          {u8"(0,0) 100x100", u8"(0,0) 100x9", u8"(0,0) 9x40", u8"(0,0) 100x50", u8"(0,0) 9x9",
           u8"(0,0) 100x100", u8"(0,0) 100x9", u8"(0,0) 9x40", u8"(0,0) 100x50", u8"(0,0) 9x9"},
          true);
    // The render tree rounds them, and ignores the URL's view.
    check(u8R"html(<style>body{margin:0;font:20px/30px 'Liberation Sans'}ul{margin:0 0 4px )html"
          u8R"html(340px}</style><ul><li style="list-style-image:url(file:///ratio.svg)">x</li>)html"
          u8R"html(<li style="list-style-image:url(file:///views.svg#v)">x</li></ul>)html",
          {u8"(0,0) 9x4.5", u8"(0,0) 9x9"}, false);
  }

  TEST_CASE("BlockLayout: list items and their markers match the render tree",
            "[Layout][BlockLayout][css-lists-3:marker-pseudo]")
  {
    // Outside markers hang before the item's content edge, in its first line wherever that is; inside ones
    // start the line. Items are numbered in their list, from its start, by their values.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"ul, ol { margin: 0 0 5px }",
      u8R"html(<ul><li>xx</li><li style="padding-left: 3px; border-left: 2px solid">xx xx</li></ul>)html"
      u8R"html(<ol><li>a</li><li>b</li><li value=9>c</li><li>d</li></ol>)html"
      u8R"html(<ol start=3 reversed style="list-style-type: upper-roman"><li>a</li><li>b</li></ol>)html"
      u8R"html(<ul style="list-style-position: inside"><li>xx</li><li style="list-style-type: square">yy</li>)html"
      u8R"html(<li style="list-style-type: circle"><div>zz</div></li></ul>)html"
      u8R"html(<ul><li><div style="margin-left: 6px"><p style="margin: 0">nested</p></div></li><li></li>)html"
      u8R"html(<li><div></div><div>after</div></li><li style="list-style-type: '- '">dash</li>)html"
      u8R"html(<li style="list-style-type: none">none</li><li style="line-height: 30px">tall</li></ul>)html"));
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"ul, ol { margin: 0 0 5px }",
      u8R"html(<ul><li>outer<ul><li>inner</li></ul></li></ul>)html"
      u8R"html(<ol><li><div style="height: 10px"></div></li><li style="float: left">f</li></ol>)html"));
    // A nested list's first line holds the markers of the items it starts in, each placed from its own
    // item's content edge as if it had a line of its own.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"ul, ol { margin: 0 0 5px }",
      u8R"html(<ul><li><ul><li>two</li></ul></li></ul>)html"
      u8R"html(<ol><li><ol style="padding-left: 30px; border-left: 3px solid"><li style="padding-left: 4px">)html"
      u8R"html(<ul style="margin-left: 6px"><li>three</li></ul></li></ol></li></ol>)html"
      u8R"html(<section style="padding-left: 50px"><div style="float: left; width: 20px; height: 30px"></div>)html"
      u8R"html(<ul style="padding-left: 10px"><li><ul style="padding-left: 10px"><li>float</li></ul></li></ul></section>)html"));
  }

  TEST_CASE("BlockLayout: elements that generate no box don't change counters",
            "[Layout][BlockLayout][css-lists-3:counters-without-boxes]")
  {
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 20px/20px 'Liberation Sans' } .r { float: left } .r::bef)html"
      u8R"html(ore { content: counter(x) } .q { display: contents })html",
      {u8R"html(<div style="counter-reset: x 6"><span class=q rect="" style="counter-reset: x 66)html"
       u8R"html(666"></span><div class=r rect="0 0 11.125 20"></div></div>)html",
       u8R"html(<div style="counter-reset: x 6"><span class=q rect="" style="counter-set: x 6666)html"
       u8R"html(6"></span><div class=r rect="0 0 11.125 20"></div></div>)html",
       u8R"html(<div style="counter-reset: x 6"><span class=q rect="" style="counter-increment: )html"
       u8R"html(x 66666"></span><div class=r rect="0 0 11.125 20"></div></div>)html",
       u8R"html(<div style="counter-reset: x 6"><span class=q rect="" style="counter-reset: x 66)html"
       u8R"html(666"><div class=r rect="0 0 11.125 20"></div></span></div>)html",
       u8R"html(<div style="counter-reset: x 6"><span class=q rect="" style="counter-reset: y 1")html"
       u8R"html(><b style="counter-increment: x 66666"></b></span><div class=r rect="0 0 55.625 )html"
       u8R"html(20"></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 20px/20px 'Liberation Sans' } .r { float: left } .r::bef)html"
      u8R"html(ore { content: counter(x) } .q { display: none })html",
      {u8R"html(<div style="counter-reset: x 6"><span class=q rect="" style="counter-reset: x 66)html"
       u8R"html(666"></span><div class=r rect="0 0 11.125 20"></div></div>)html",
       u8R"html(<div style="counter-reset: x 6"><span class=q rect="" style="counter-set: x 6666)html"
       u8R"html(6"></span><div class=r rect="0 0 11.125 20"></div></div>)html",
       u8R"html(<div style="counter-reset: x 6"><span class=q rect="" style="counter-increment: )html"
       u8R"html(x 66666"></span><div class=r rect="0 0 11.125 20"></div></div>)html",
       u8R"html(<div style="counter-reset: x 6"><span class=q rect="" style="counter-reset: x 66)html"
       u8R"html(666"><div class=r rect=""></div></span></div>)html",
       u8R"html(<div style="counter-reset: x 6"><span class=q rect="" style="counter-reset: y 1")html"
       u8R"html(><b style="counter-increment: x 66666"></b></span><div class=r rect="0 0 11.125 )html"
       u8R"html(20"></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 20px/20px 'Liberation Sans' } .r { float: left } .r::bef)html"
      u8R"html(ore { content: counter(x) } .q { display: block })html",
      {u8R"html(<div style="counter-reset: x 6"><span class=q rect="0 0 800 0" style="counter-se)html"
       u8R"html(t: x 66666"></span><div class=r rect="0 0 55.625 20"></div></div>)html",
       u8R"html(<div style="counter-reset: x 6"><span class=q rect="0 0 800 0" style="counter-in)html"
       u8R"html(crement: x 66666"></span><div class=r rect="0 0 55.625 20"></div></div>)html",
       u8R"html(<div style="counter-reset: x 6"><span class=q rect="0 0 800 0" style="counter-re)html"
       u8R"html(set: x 66666"><div class=r rect="0 0 55.625 20"></div></span></div>)html",
       u8R"html(<div style="counter-reset: x 6"><span class=q rect="0 0 800 0" style="counter-re)html"
       u8R"html(set: y 1"><b style="counter-increment: x 66666"></b></span><div class=r rect="0 )html"
       u8R"html(0 55.625 20"></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 20px/20px 'Liberation Sans' } .r { float: left } .r::bef)html"
      u8R"html(ore { content: counter(x) } .q { display: inline })html",
      {u8R"html(<div style="counter-reset: x 6"><span class=q rect="55.625 0 0 0" style="counter)html"
       u8R"html(-set: x 66666"></span><div class=r rect="0 0 55.625 20"></div></div>)html",
       u8R"html(<div style="counter-reset: x 6"><span class=q rect="55.625 0 0 0" style="counter)html"
       u8R"html(-increment: x 66666"></span><div class=r rect="0 0 55.625 20"></div></div>)html",
       u8R"html(<div style="counter-reset: x 6"><span class=q rect="55.625 0 0 0" style="counter)html"
       u8R"html(-reset: x 66666"><div class=r rect="0 0 55.625 20"></div></span></div>)html",
       u8R"html(<div style="counter-reset: x 6"><span class=q rect="55.625 0 0 0" style="counter)html"
       u8R"html(-reset: y 1"><b style="counter-increment: x 66666"></b></span><div class=r rect=)html"
       u8R"html("0 0 55.625 20"></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 20px/20px 'Liberation Sans' } .r { float: left } .r::bef)html"
      u8R"html(ore { content: counter(x) } .q::before { content: ""; display: contents; counter)html"
      u8R"html(-increment: x 66666 })html",
      {u8R"html(<div style="counter-reset: x 6"><span class=q rect="11.125 0 0 0"></span><div cl)html"
       u8R"html(ass=r rect="0 0 11.125 20"></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 20px/20px 'Liberation Sans' } .r { float: left } .r::bef)html"
      u8R"html(ore { content: counter(x) } li { display: contents })html",
      {u8R"html(<ol start=99999><li></li></ol><ol start=99999 style="counter-reset: x 1; margin:)html"
       u8R"html( 0"><li></li><li style="display: list-item"><div class=r rect="40 20 11.125 20">)html"
       u8R"html(</div></ol>)html"});
  }

  TEST_CASE("BlockLayout: a counter that the previous sibling resets goes on after it",
            "[Layout][BlockLayout][css-lists-3:inheriting-counters]")
  {
    // Chrome keeps the parent's.
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 20px/20px 'Liberation Sans' } .r { float: left } .r::bef)html"
      u8R"html(ore { content: counter(x) } .q { display: block })html",
      {u8R"html(<div style="counter-reset: x 6"><span class=q rect="0 0 800 0" style="counter-re)html"
       u8R"html(set: x 66666"></span><div class=r rect="0 0 55.625 20"></div></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 20px/20px 'Liberation Sans' } .r { float: left } .r::bef)html"
      u8R"html(ore { content: counter(x) } .q { display: inline })html",
      {u8R"html(<div style="counter-reset: x 6"><span class=q rect="55.625 0 0 0" style="counter)html"
       u8R"html(-reset: x 66666"></span><div class=r rect="0 0 55.625 20"></div></div>)html"});
  }

  TEST_CASE("BlockLayout: markers of `::before` and `::after` list items",
            "[Layout][BlockLayout][css-lists-3:marker-pseudo]")
  {
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 20px/20px 'Liberation Sans' } .r { float: left } ol { ma)html"
      u8R"html(rgin: 0; list-style-position: inside; float: left } li::before { content: "b"; d)html"
      u8R"html(isplay: list-item })html",
      {u8R"html(<ol class=r rect="0 0 73.359375 120"><li rect="40 0 33.359375 60">foo<li rect="4)html"
       u8R"html(0 60 33.359375 60">bar</ol>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 20px/20px 'Liberation Sans' } .r { float: left } ol { ma)html"
      u8R"html(rgin: 0; list-style-position: inside; float: left } li { display: block } li::be)html"
      u8R"html(fore { content: "b"; display: list-item; font-size: 30px })html",
      {u8R"html(<ol class=r rect="0 0 106.71875 80" start=9><li rect="40 0 66.71875 40">foo<li r)html"
       u8R"html(ect="40 40 66.71875 40">bar</ol>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 20px/20px 'Liberation Sans' } .r { float: left } ul { ma)html"
      u8R"html(rgin: 0; list-style-position: inside; float: left } li { display: block } li::af)html"
      u8R"html(ter { content: "b"; display: list-item; list-style-type: "xyzzy" })html",
      {u8R"html(<ul class=r rect="0 0 101.125 80"><li rect="40 0 61.125 40">foo<li rect="40 40 6)html"
       u8R"html(1.125 40">bar</ul>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 20px/20px 'Liberation Sans' } .r { float: left } ol { ma)html"
      u8R"html(rgin: 0; list-style: "a" inside; float: left; white-space: nowrap } li { display)html"
      u8R"html(: block } li::before { content: counter(list-item); display: list-item })html",
      {u8R"html(<ol class=r rect="0 0 95.609375 80" start=9998><li rect="40 0 55.609375 40">foo<)html"
       u8R"html(li rect="40 40 55.609375 40">bar</ol>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 20px/20px 'Liberation Sans' } .r { float: left } ol { ma)html"
      u8R"html(rgin: 0; list-style-position: outside; float: left } li::before { content: "b"; )html"
      u8R"html(display: list-item })html",
      {u8R"html(<ol class=r rect="0 0 68.90625 80"><li rect="40 0 28.90625 40">foo<li rect="40 4)html"
       u8R"html(0 28.90625 40">bar</ol>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 20px/20px 'Liberation Sans' } .r { float: left } ol { ma)html"
      u8R"html(rgin: 0; list-style-position: outside; float: left } li { display: block } li::b)html"
      u8R"html(efore { content: "b"; display: list-item; font-size: 30px })html",
      {u8R"html(<ol class=r rect="0 0 68.90625 80" start=9><li rect="40 0 28.90625 40">foo<li re)html"
       u8R"html(ct="40 40 28.90625 40">bar</ol>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 20px/20px 'Liberation Sans' } .r { float: left } ul { ma)html"
      u8R"html(rgin: 0; list-style-position: outside; float: left } li { display: block } li::a)html"
      u8R"html(fter { content: "b"; display: list-item; list-style-type: "xyzzy" })html",
      {u8R"html(<ul class=r rect="0 0 68.90625 80"><li rect="40 0 28.90625 40">foo<li rect="40 4)html"
       u8R"html(0 28.90625 40">bar</ul>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 20px/20px 'Liberation Sans' } .r { float: left } ol { ma)html"
      u8R"html(rgin: 0; list-style: "a" outside; float: left; white-space: nowrap } li { displa)html"
      u8R"html(y: block } li::before { content: counter(list-item); display: list-item })html",
      {u8R"html(<ol class=r rect="0 0 84.5 80" start=9998><li rect="40 0 44.5 40">foo<li rect="4)html"
       u8R"html(0 40 44.5 40">bar</ol>)html"});
  }

  TEST_CASE("BlockLayout: markers of list items that hold only floats or positioned boxes",
            "[Layout][BlockLayout][css-lists-3:list-style-position-property]")
  {
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 20px/20px 'Liberation Sans' } ol { margin: 0 } ol { list)html"
      u8R"html(-style-position: inside })html",
      {u8R"html(<ol rect="0 0 800 20"><li rect="40 0 760 20"><i rect="40 0 10 20" style="float: )html"
       u8R"html(left">x</i></li></ol>)html",
       u8R"html(<ol rect="0 0 800 20"><li rect="40 0 760 20"><div rect="40 0 10 20" style="float)html"
       u8R"html(: left">x</div></li></ol>)html",
       u8R"html(<ol rect="0 0 800 20"><li rect="40 0 760 20"><div rect="40 20 10 20" style="posi)html"
       u8R"html(tion: absolute">x</div></li></ol>)html",
       u8R"html(<ol rect="0 0 800 40"><li rect="40 0 760 40"><div rect="40 0 10 20" style="float)html"
       u8R"html(: left">x</div><div rect="40 20 760 20">y</div></li></ol>)html",
       u8R"html(<ol rect="0 0 800 20"><li rect="40 0 760 20"></li></ol>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 20px/20px 'Liberation Sans' } ol { margin: 0 } ol { list)html"
      u8R"html(-style-position: outside })html",
      {u8R"html(<ol rect="0 0 800 20"><li rect="40 0 760 20"><i rect="40 0 10 20" style="float: )html"
       u8R"html(left">x</i></li></ol>)html",
       u8R"html(<ol rect="0 0 800 20"><li rect="40 0 760 20"><div rect="40 0 10 20" style="float)html"
       u8R"html(: left">x</div></li></ol>)html",
       u8R"html(<ol rect="0 0 800 20"><li rect="40 0 760 20"><div rect="40 0 10 20" style="posit)html"
       u8R"html(ion: absolute">x</div></li></ol>)html",
       u8R"html(<ol rect="0 0 800 20"><li rect="40 0 760 20"><i rect="40 0 10 20" style="positio)html"
       u8R"html(n: absolute">x</i></li></ol>)html",
       u8R"html(<ol rect="0 0 800 20"><li rect="40 0 760 20"><div rect="40 0 10 20" style="float)html"
       u8R"html(: left">x</div><div rect="40 0 760 20">y</div></li></ol>)html",
       u8R"html(<ol rect="0 0 800 20"><li rect="40 0 760 20"></li></ol>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 20px/20px 'Liberation Sans' } ol { margin: 0 } ol { list)html"
      u8R"html(-style-position: inside; direction: ltr })html",
      {u8R"html(<ol rect="0 0 800 20"><li rect="40 0 760 20"><div rect="40 20 10 20" style="posi)html"
       u8R"html(tion: absolute">x</div>text</li></ol>)html",
       u8R"html(<ol rect="0 0 800 20"><li rect="40 0 760 20">text<div rect="40 20 10 20" style=")html"
       u8R"html(position: absolute">x</div></li></ol>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 20px/20px 'Liberation Sans' } ol { margin: 0 } ol { list)html"
      u8R"html(-style-position: outside; direction: ltr })html",
      {u8R"html(<ol rect="0 0 800 20"><li rect="40 0 760 20"><div rect="40 0 10 20" style="posit)html"
       u8R"html(ion: absolute">x</div>text</li></ol>)html",
       u8R"html(<ol rect="0 0 800 20"><li rect="40 0 760 20">text<div rect="40 20 10 20" style=")html"
       u8R"html(position: absolute">x</div></li></ol>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 20px/20px 'Liberation Sans' } ol { margin: 0 } ol { list)html"
      u8R"html(-style-position: inside; direction: rtl })html",
      {u8R"html(<ol rect="0 0 800 20"><li rect="0 0 760 20"><div rect="750 20 10 20" style="posi)html"
       u8R"html(tion: absolute">x</div>text</li></ol>)html",
       u8R"html(<ol rect="0 0 800 20"><li rect="0 0 760 20">text<div rect="750 20 10 20" style=")html"
       u8R"html(position: absolute">x</div></li></ol>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 20px/20px 'Liberation Sans' } ol { margin: 0 } ol { list)html"
      u8R"html(-style-position: outside; direction: rtl })html",
      {u8R"html(<ol rect="0 0 800 20"><li rect="0 0 760 20"><div rect="750 0 10 20" style="posit)html"
       u8R"html(ion: absolute">x</div>text</li></ol>)html",
       u8R"html(<ol rect="0 0 800 20"><li rect="0 0 760 20">text<div rect="750 20 10 20" style=")html"
       u8R"html(position: absolute">x</div></li></ol>)html"});
  }

  TEST_CASE("BlockLayout: more markers, `align` attributes and heights of form controls",
            "[Layout][BlockLayout][css-lists-3:marker-pseudo]")
  {
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { width: 100px; direction: ltr } .b { w)html"
      u8R"html(idth: 50px; height: 5px; margin: 0 0 0 auto })html",
      {u8R"html(<div class=c rect="0 0 100 5" align=left><div class=b rect="50 0 50 5"></div></d)html"
       u8R"html(iv>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .c { width: 100px; direction: ltr } .b { w)html"
      u8R"html(idth: 50px; height: 5px; margin: 0 auto 0 0 })html",
      {u8R"html(<div class=c rect="0 0 100 5" align=center><div class=b rect="0 0 50 5"></div></)html"
       u8R"html(div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .t { height: 14px; width: 100px } .i { dis)html"
      u8R"html(play: block; font: 10px/1 Ahem; box-sizing: border-box; width: 50px; border: 0; )html"
      u8R"html(padding: 0; margin: 0; min-height: min-content; height: 50% })html",
      {u8R"html(<div class=t rect="0 0 100 14"><div class=i rect="0 0 50 10">a</div></div>)html",
       u8R"html(<div class=t rect="0 0 100 14"><fieldset class=i rect="0 0 50 7">a</fieldset></d)html"
       u8R"html(iv>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 10px/1 Ahem } .t { height: 14px; width: 100px } .i { dis)html"
      u8R"html(play: block; font: 10px/1 Ahem; box-sizing: border-box; width: 50px; border: 0; )html"
      u8R"html(padding: 0; margin: 0; min-height: min-content; max-height: 50% })html",
      {u8R"html(<div class=t rect="0 0 100 14"><fieldset class=i rect="0 0 50 7">a</fieldset></d)html"
       u8R"html(iv>)html"});
  }
}
