#include "Krystal.Booey.Tests/RepaintFixture.hpp"
#include "Krystal.Booey.Tests/ViewTestUtils.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/Graphics/DisplayLists/DisplayListRecorder.hpp"
#include "Krystal.Web/Layout/FormattingContexts/Block/BlockLayout.hpp"
#include "Krystal.Web/Layout/LayoutTree/BoxTree.hpp"
#include "Krystal.Web/Layout/LayoutTree/LayoutBox.hpp"
#include "Krystal.Web/Page/FrameView.hpp"
#include "Krystal.Web/Painting/FragmentPainter.hpp"
#include <filesystem>
#include <string>

namespace krys::boo::tests
{
  namespace
  {
    /// @brief Paints @p html with the render tree and with the fragment tree, and checks they match.
    void CheckFragmentPaintingMatchesRenderTree(const std::string &name, utf8_string html)
    {
      static const auto fonts = View::AddFontDirectory(std::filesystem::path {KRYS_BOOEY_TESTS_FONTS_DIR});
      (void)fonts;
      constexpr uint32 width = 300u;
      constexpr uint32 height = 200u;
      RepaintFixture fixture(width, height);
      View view({static_cast<int32>(width), static_cast<int32>(height)});
      view.LoadHTML(krys::move(html));
      WaitForLoad(view);
      auto expected = fixture.Repainted(view);

      auto tree = web::layout::BoxTree::Build(view.Document());
      auto fragments =
        web::layout::LayoutBoxTree(tree, web::LayoutSize(web::LayoutUnit(static_cast<int32>(width)),
                                                         web::LayoutUnit(static_cast<int32>(height))));
      web::DisplayListRecorder recorder(SizeF(static_cast<float>(width), static_cast<float>(height)));
      // The view shows its base background behind the canvas.
      recorder.FillRect(RectF(0, 0, static_cast<float>(width), static_cast<float>(height)),
                        view.Document().View()->BaseBackgroundColor());
      web::painting::PaintFragmentTree(fragments, recorder);
      auto actual = fixture.Replayed(view, *recorder.TakeDisplayList());

      auto comparison = CompareImages(actual, expected, 2u);
      INFO(name << ": largest difference " << comparison.LargestDifference << ", " << comparison.PixelsOver
                << " pixels over 2");
      if (comparison.PixelsOver > 0u)
      {
        (void)SavePng(GoldenOutputDirectory() / ("fragments." + name + ".fragments.png"), actual);
        (void)SavePng(GoldenOutputDirectory() / ("fragments." + name + ".render-tree.png"), expected);
      }
      CHECK(comparison.PixelsOver == 0u);
    }
  }

  TEST_CASE("FragmentPainting: backgrounds and borders match the render tree's", "[FragmentPainting]")
  {
    CheckFragmentPaintingMatchesRenderTree(
      "blocks",
      u8R"html(<!DOCTYPE html><style>html { background: #def } div { margin: 6px; height: 20px }</style>)html"
      u8R"html(<div style="background: orange"></div>)html"
      u8R"html(<div style="background: teal; border: 4px solid navy; padding: 5px">)html"
      u8R"html(<div style="background: rgb(255 255 255 / 50%); height: 8px"></div></div>)html"
      u8R"html(<div style="border-style: solid; border-width: 2px 6px 10px 3px; )html"
      u8R"html(border-color: red green blue purple; width: 120px"></div>)html"
      u8R"html(<div style="border-top: 5px solid; color: maroon; width: 50%"></div>)html");

    // The body's background paints the canvas when the root has none.
    CheckFragmentPaintingMatchesRenderTree(
      "body-background", u8R"html(<!DOCTYPE html><body style="background: pink; margin: 20px">)html"
                         u8R"html(<div style="height: 30px; background: white"></div></body>)html");
  }

  TEST_CASE("FragmentPainting: border styles match the render tree's", "[FragmentPainting]")
  {
    // Each side paints in its style, joined at the corners, following the border radii; inline boxes leave
    // the sides out where they continue on another line, and collapsed borders paint each style too.
    CheckFragmentPaintingMatchesRenderTree(
      "border-styles",
      u8R"html(<!DOCTYPE html><style>body { font: 14px "Liberation Sans"; margin: 8px } div { display: inline-block; )html"
      u8R"html(width: 40px; height: 16px; margin: 2px; border: 6px navy; color: teal }</style>)html"
      u8R"html(<div style="border-style: dotted"></div><div style="border-style: dashed"></div>)html"
      u8R"html(<div style="border-style: double"></div><div style="border-style: groove"></div>)html"
      u8R"html(<div style="border-style: ridge"></div><div style="border-style: inset"></div>)html"
      u8R"html(<div style="border-style: outset"></div><div style="border-style: solid dashed double dotted; )html"
      u8R"html(border-color: red green blue orange"></div><div style="border: 4px solid; border-radius: 10px"></div>)html"
      u8R"html(<div style="border: 5px dashed rgb(255 0 0 / 50%); border-radius: 6px 12px"></div>)html"
      u8R"html(<p style="width: 180px; margin: 4px 0">Some <span style="border: 3px dotted purple">inline text )html"
      u8R"html(that wraps</span> <span style="border: 4px double">x</span></p>)html"
      u8R"html(<table style="border-collapse: collapse"><tr><td style="border: 4px dashed red">a</td>)html"
      u8R"html(<td style="border: 6px double blue">b</td><td style="border: 4px groove green">c</td>)html"
      u8R"html(<td style="border: 3px dotted">d</td><td style="border: 4px inset orange">e</td></tr></table>)html");
  }

  TEST_CASE("FragmentPainting: text and inline boxes match the render tree's", "[FragmentPainting]")
  {
    CheckFragmentPaintingMatchesRenderTree(
      "text",
      u8R"html(<!DOCTYPE html><style>body { font: 14px "Liberation Sans" } p { margin: 4px }</style>)html"
      u8R"html(<p>Plain text that wraps across more than one line in this narrow view.</p>)html"
      u8R"html(<p style="color: green; text-align: center; line-height: 24px">Centred, green and spaced.</p>)html"
      u8R"html(<p>Some <span style="background: yellow; border: 2px solid red; padding: 0 4px">inline )html"
      u8R"html(boxes that wrap over the end of the line</span> and <b style="color: blue">bold</b> text.</p>)html"
      u8R"html(<div style="background: #333; color: white; padding: 6px; border: 3px solid gold">)html"
      u8R"html(Text in a <span style="font-size: 20px">box</span>.</div>)html");
  }

  TEST_CASE("FragmentPainting: floats match the render tree's", "[FragmentPainting]")
  {
    // The floats paint over the following blocks' backgrounds, and under the text around them.
    CheckFragmentPaintingMatchesRenderTree(
      "floats",
      u8R"html(<!DOCTYPE html><style>body { font: 14px "Liberation Sans"; margin: 8px })html"
      u8R"html(.l { float: left; background: orange; border: 2px solid brown; padding: 4px; margin: 0 6px 4px 0 })html"
      u8R"html(.r { float: right; width: 60px; height: 50px; background: rgb(0 128 255 / 60%) }</style>)html"
      u8R"html(<div class=l>Left float</div><div class=r></div>)html"
      u8R"html(<p style="background: #eee; margin: 0">Text that wraps around the floats on both sides of it, )html"
      u8R"html(and carries on under them.</p>)html"
      u8R"html(<div style="clear: both; background: pink; border: 1px solid">Cleared <span style="float: right; )html"
      u8R"html(color: white; background: green">inline float</span>block.</div>)html");
  }

  TEST_CASE("FragmentPainting: inline-blocks match the render tree's", "[FragmentPainting]")
  {
    // Each inline-block paints whole where its line puts it, over the text before it and under the text
    // after.
    CheckFragmentPaintingMatchesRenderTree(
      "inline-blocks",
      u8R"html(<!DOCTYPE html><style>body { font: 14px "Liberation Sans"; margin: 8px })html"
      u8R"html(.ib { display: inline-block; background: orange; border: 2px solid brown; padding: 3px }</style>)html"
      u8R"html(<p style="background: #eee">Text with <span class=ib>an inline<br>block</span> on its baseline, )html"
      u8R"html(<span class=ib style="width: 60px; height: 30px; background: teal; overflow: hidden"></span> and )html"
      u8R"html(<span class=ib style="margin-left: -20px; background: rgb(0 0 255 / 50%)">over<span )html"
      u8R"html(style="float: right; background: pink">float</span></span> the rest.</p>)html");
  }

  TEST_CASE("FragmentPainting: images match the render tree's", "[FragmentPainting]")
  {
    // Images paint into their content boxes, at their natural size or scaled, after the floats.
    CheckFragmentPaintingMatchesRenderTree(
      "images",
      u8R"html(<!DOCTYPE html><style>body { font: 14px "Liberation Sans"; margin: 8px })html"
      u8R"html(img { background: yellow }</style>)html"
      u8R"html(<p>An <img src="data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAABJRU5ErkJggg=="> image )html"
      u8R"html(and <img style="width: 32px; border: 3px solid navy; padding: 2px" )html"
      u8R"html(src="data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAABJRU5ErkJggg=="> a scaled one.</p>)html"
      u8R"html(<img style="display: block; width: 64px; height: 24px; margin: 0 auto" )html"
      u8R"html(src="data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAABJRU5ErkJggg==">)html");
    // object-fit sizes the image in the content box and object-position places it there, clipped to it;
    // image-rendering picks its interpolation.
    CheckFragmentPaintingMatchesRenderTree(
      "object-fit",
      u8R"html(<!DOCTYPE html><style>body { margin: 8px } img { width: 48px; height: 24px; margin: 2px; )html"
      u8R"html(background: yellow; border: 1px solid }</style>)html"
      u8R"html(<img style="object-fit: fill" src="data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAABJRU5ErkJggg==">)html"
      u8R"html(<img style="object-fit: contain" src="data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAABJRU5ErkJggg==">)html"
      u8R"html(<img style="object-fit: cover" src="data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAABJRU5ErkJggg==">)html"
      u8R"html(<img style="object-fit: none" src="data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAABJRU5ErkJggg==">)html"
      u8R"html(<img style="object-fit: scale-down" src="data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAABJRU5ErkJggg==">)html"
      u8R"html(<img style="object-fit: contain; object-position: 0 0" src="data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAABJRU5ErkJggg==">)html"
      u8R"html(<img style="object-fit: cover; object-position: 100% 20%" src="data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAABJRU5ErkJggg==">)html"
      u8R"html(<img style="object-fit: none; object-position: -3px 5px" src="data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAABJRU5ErkJggg==">)html"
      u8R"html(<img style="object-fit: fill; image-rendering: pixelated" src="data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAABJRU5ErkJggg==">)html");
    CheckFragmentPaintingMatchesRenderTree(
      "generated-content",
      u8R"html(<!DOCTYPE html><style>body { font: 14px "Liberation Sans"; margin: 8px } p::before { content: "Before "; )html"
      u8R"html(color: #a33 } p::after { content: " " url("data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAABJRU5ErkJggg==") " after"; )html"
      u8R"html(background: #ffd } div::before { content: "Block"; display: block; border: 2px solid #357 }</style>)html"
      u8R"html(<p>Paragraph</p><div>Division</div>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "missing-images",
      u8R"html(<!DOCTYPE html><style>body { font: 14px "Liberation Sans"; margin: 8px }</style>)html"
      u8R"html(<p>Alt <img src="data:image/png;base64,AAAA" alt="Alternative"> broken )html"
      u8R"html(<img src="data:image/png;base64,AAAA"> empty <img src="data:image/png;base64,AAAA" alt=""> end</p>)html"
      u8R"html(<p><img src="data:image/png;base64,AAAA" style="width: 60px; height: 40px; border: 2px solid navy"> )html"
      u8R"html(<img src="data:image/png;base64,AAAA" alt="Too long to fit" style="width: 40px"></p>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "list-image-markers",
      u8R"html(<!DOCTYPE html><style>body { font: 14px "Liberation Sans"; margin: 8px } ul { list-style-image: )html"
      u8R"html(url("data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAABJRU5ErkJggg==") })html"
      u8R"html(</style><ul><li>Outside</li><li style="list-style-position: inside">Inside</li></ul>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "list-gradient-markers",
      u8R"html(<!DOCTYPE html><style>body { font: 40px "Liberation Sans"; margin: 8px } ul { list-style-image: )html"
      u8R"html(linear-gradient(red, currentcolor); color: blue }</style><ul><li>Outside</li>)html"
      u8R"html(<li style="list-style-position: inside">Inside</li></ul>)html");
  }

  TEST_CASE("FragmentPainting: blocks inside inline boxes match the render tree's", "[FragmentPainting]")
  {
    // The inline box's pieces around a block are painted on the lines before and after it.
    CheckFragmentPaintingMatchesRenderTree(
      "blocks-in-inline-boxes",
      u8R"html(<!DOCTYPE html><style>body { font: 14px "Liberation Sans"; margin: 8px } span { border: 2px solid red; )html"
      u8R"html(background: yellow; padding: 0 4px } div { background: lightblue; border: 1px solid; margin: 3px 0 } p { margin: 0 })html"
      u8R"html(</style><p>Before <span>start <em style="color: green">em <div>Block one</div> after</em> more)html"
      u8R"html(<div>Block two</div></span> end</p><p><span><div>Alone</div></span></p>)html");
  }

  TEST_CASE("FragmentPainting: list markers match the render tree's", "[FragmentPainting]")
  {
    // A nested list's first line holds its items' markers and those of the items it starts in.
    CheckFragmentPaintingMatchesRenderTree(
      "nested-list-markers",
      u8R"html(<!DOCTYPE html><style>body { font: 14px "Liberation Sans"; margin: 8px } ul, ol { margin: 4px 0 })html"
      u8R"html(</style><ol><li><ul><li><ol type=a><li>three markers</li></ol></li></ul></li><li>next</li></ol>)html");

    // Bullets are drawn as shapes, and other markers as text, before the items' content.
    CheckFragmentPaintingMatchesRenderTree(
      "lists",
      u8R"html(<!DOCTYPE html><style>body { font: 14px "Liberation Sans"; margin: 8px } ul, ol { margin: 4px 0 })html"
      u8R"html(</style><ul><li>Disc</li><li style="list-style-type: circle; color: blue">Circle</li>)html"
      u8R"html(<li style="list-style-type: square; color: green">Square</li></ul>)html"
      u8R"html(<ol start=9><li>Nine</li><li style="list-style-type: lower-alpha">Letter</li></ol>)html"
      u8R"html(<ul style="list-style-position: inside; background: #eee"><li>Inside</li>)html"
      u8R"html(<li style="list-style-type: '92  '">Arrow</li></ul>)html");
  }

  TEST_CASE("FragmentPainting: tables match the render tree's", "[FragmentPainting]")
  {
    // A table's and its cells' backgrounds and borders, with the spacing between the cells, and their
    // content aligned in them.
    CheckFragmentPaintingMatchesRenderTree(
      "tables",
      u8R"html(<!DOCTYPE html><style>body { font: 14px "Liberation Sans"; margin: 8px } td { border: 1px solid })html"
      u8R"html(</style><table style="border: 3px solid navy; background: #eef; border-spacing: 4px">)html"
      u8R"html(<thead><tr><td style="background: #fc8">Head</td><td style="background: #8cf">Second</td></tr>)html"
      u8R"html(</thead><tr style="height: 40px"><td style="vertical-align: top">Top</td>)html"
      u8R"html(<td style="border-color: green">Middle<br>two</td></tr>)html"
      u8R"html(<tr><td style="vertical-align: bottom; height: 30px">Bottom</td><td></td></tr></table>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "table-spans",
      u8R"html(<!DOCTYPE html><style>body { font: 14px "Liberation Sans"; margin: 8px } td { border: 1px solid })html"
      u8R"html(</style><table><tr><td rowspan=2 style="background: #fc8">Tall<br>cell<br>here</td>)html"
      u8R"html(<td colspan=2 style="background: #8cf">Wide cell</td></tr><tr><td>A</td><td>B</td></tr>)html"
      u8R"html(<tr><td colspan=3 style="text-align: center">All three</td></tr></table>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "table-collapsed-borders",
      u8R"html(<!DOCTYPE html><style>body { font: 14px "Liberation Sans"; margin: 8px })html"
      u8R"html(table { border-collapse: collapse; border: 4px solid navy } td { border: 1px solid gray; padding: 3px })html"
      u8R"html(</style><table><tr style="background: #eef"><td style="border-right: 5px solid red">One</td>)html"
      u8R"html(<td style="background: #fc8">Two</td><td>Three</td></tr><tr><td colspan=2 style="border-top: 3px solid green">)html"
      u8R"html(Wide</td><td style="border-style: hidden">Hidden</td></tr></table>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "table-backgrounds",
      u8R"html(<!DOCTYPE html><style>body { font: 14px "Liberation Sans"; margin: 8px } td { border: 1px solid })html"
      u8R"html(</style><p>Before <table style="display: inline-table; background: #eee"><tr><td>Inline</td></tr></table> after</p>)html"
      u8R"html(<table style="border: 2px solid; background: #ddf"><caption style="background: #ffc">Caption</caption>)html"
      u8R"html(<colgroup style="background: #fcc"><col><col style="background: #cfc"></colgroup>)html"
      u8R"html(<tbody style="background: #ccf"><tr><td>One</td><td>Two</td><td>Three</td></tr>)html"
      u8R"html(<tr style="background: #fcf"><td>Four</td><td style="background: #fff">Five</td><td>Six</td></tr></tbody>)html"
      u8R"html(<caption style="caption-side: bottom">Below</caption></table>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "text-transform",
      u8R"html(<!DOCTYPE html><style>body { font: 14px "Liberation Sans"; margin: 8px }</style>)html"
      u8R"html(<p style="text-transform: uppercase">upper <span>case</span></p><p style="text-transform: capitalize">)html"
      u8R"html(each word be<b>gins</b> big</p><p style="text-transform: lowercase">QUIET Please</p>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "table-right-to-left",
      u8R"html(<!DOCTYPE html><style>body { font: 14px "Liberation Sans"; margin: 8px } table { direction: rtl; )html"
      u8R"html(margin-bottom: 6px } td { border: 1px solid #357; padding: 3px }</style><table><col style="background: #fc8">)html"
      u8R"html(<tr><td>One</td><td colspan=2>Two wide</td></tr><tr><td>A</td><td>B</td><td>C</td></tr></table>)html"
      u8R"html(<table style="border-collapse: collapse; border: 4px solid #a33"><tr><td style="border-right: 6px solid #3a3">)html"
      u8R"html(Start</td><td style="border-left: 5px solid #33a">Middle</td><td>End</td></tr></table>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "table-visibility",
      u8R"html(<!DOCTYPE html><style>body { font: 14px "Liberation Sans"; margin: 8px } td { border: 2px solid #357; )html"
      u8R"html(background: #fc8 } table { margin-bottom: 6px }</style><table><tr><td>One</td><td>Two</td></tr>)html"
      u8R"html(<tr style="visibility: collapse; background: #8cf"><td>Gone</td><td>Too</td></tr><tr><td>Three</td>)html"
      u8R"html(<td style="visibility: hidden">Hidden</td></tr></table>)html"
      u8R"html(<table style="border-collapse: collapse"><tr><td>A</td><td style="visibility: hidden">B</td><td>C</td></tr></table>)html"
      u8R"html(<div style="visibility: hidden; border: 3px solid red; background: pink">Hidden <span )html"
      u8R"html(style="visibility: visible; border: 1px solid">shown</span> <img style="width: 10px; height: 10px; )html"
      u8R"html(background: blue"></div><ul style="visibility: hidden"><li>item</li></ul>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "table-empty-cells",
      u8R"html(<!DOCTYPE html><style>body { font: 14px "Liberation Sans"; margin: 8px } td { border: 2px solid #357; )html"
      u8R"html(background: #fc8; width: 40px; height: 20px } table { empty-cells: hide; margin-bottom: 6px })html"
      u8R"html(</style><table><tr style="background: #8cf"><td>A</td><td></td><td> </td><td><span></span></td></tr></table>)html"
      u8R"html(<table style="border-collapse: collapse"><tr><td>A</td><td></td></tr></table>)html"
      u8R"html(<table style="empty-cells: show"><tr><td></td><td>B</td></tr></table>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "table-fixed-layout",
      u8R"html(<!DOCTYPE html><style>body { font: 14px "Liberation Sans"; margin: 8px } td { border: 1px solid })html"
      u8R"html(</style><table style="table-layout: fixed; width: 260px; background: #eef"><col style="width: 60px">)html"
      u8R"html(<tr><td style="background: #fc8">A long first cell</td><td style="width: 30%">Second</td><td>Third</td></tr>)html"
      u8R"html(<tr><td colspan=2>Wide</td><td style="background: #8cf">Last</td></tr></table>)html");
  }

  TEST_CASE("FragmentPainting: boxes in positioned inline boxes match the render tree's",
            "[FragmentPainting]")
  {
    // A positioned inline box contains the absolutely positioned boxes in it, across its lines.
    CheckFragmentPaintingMatchesRenderTree(
      "positioned-inline",
      u8R"html(<!DOCTYPE html><style>body { font: 14px "Liberation Sans"; margin: 8px; width: 160px } span { )html"
      u8R"html(position: relative; background: yellow; border: 2px solid } b { position: absolute; )html"
      u8R"html(background: rgb(0 128 0 / 60%) }</style><p><span>Across two lines of the text)html"
      u8R"html(<b style="left: 0; right: 0; top: 0; bottom: 0"></b></span></p>)html"
      u8R"html(<p>More <span style="left: 10px">inline<b style="right: -20px; top: 5px; width: 30px; height: 20px">)html"
      u8R"html(</b></span></p>)html");
  }

  TEST_CASE("FragmentPainting: sticky boxes match the render tree's", "[FragmentPainting]")
  {
    // Sticky boxes move into the viewport, or their scroll container, and paint over the boxes after them.
    // (The render tree measures a sticky inline box in whole pixels, so this one starts at one.)
    CheckFragmentPaintingMatchesRenderTree(
      "sticky",
      u8R"html(<!DOCTYPE html><style>body { font: 14px "Liberation Sans"; margin: 8px } section { width: 200px; )html"
      u8R"html(height: 70px; margin-bottom: 4px; background: #eee } .s { position: sticky; height: 20px; )html"
      u8R"html(background: rgb(0 128 255 / 70%) }</style>)html"
      u8R"html(<section><div class=s style="top: 30px">Sticky</div><div style="background: orange; height: 30px">)html"
      u8R"html(After</div></section><section style="overflow: hidden; padding: 4px; height: 40px">)html"
      u8R"html(<div class=s style="top: 10px; left: 30px; width: 100px">Scroller</div></section>)html"
      u8R"html(<p style="margin: 0"><span style="position: sticky; left: 150px; background: yellow">inline</span> xx</p>)html");
  }

  TEST_CASE("FragmentPainting: positioned boxes match the render tree's", "[FragmentPainting]")
  {
    // Positioned boxes paint over the block flow in tree order, unless their z-indices say otherwise: a
    // negative one goes under the blocks, and a box establishing a stacking context keeps its children in it.
    CheckFragmentPaintingMatchesRenderTree(
      "positioned",
      u8R"html(<!DOCTYPE html><style>body { font: 14px "Liberation Sans"; margin: 8px } div { width: 80px; height: 40px })html"
      u8R"html(.a { position: absolute }</style>)html"
      u8R"html(<div style="background: #ccc; position: relative; left: 20px; top: 10px; border: 2px solid">Relative)html"
      u8R"html(<div class=a style="right: -50px; bottom: -30px; background: rgb(255 0 0 / 70%)"></div></div>)html"
      u8R"html(<div style="background: orange; height: 60px">In flow</div>)html"
      u8R"html(<div class=a style="left: 60px; top: 70px; background: blue; z-index: 2"></div>)html"
      u8R"html(<div class=a style="left: 150px; top: 60px; background: green; z-index: 1">)html"
      u8R"html(<div class=a style="left: 20px; top: 20px; background: purple; z-index: 5"></div></div>)html"
      u8R"html(<div class=a style="left: 4px; top: 100px; width: 200px; background: teal; z-index: -1"></div>)html"
      u8R"html(<div style="position: fixed; right: 0; bottom: 0; width: auto; height: auto; padding: 4px; )html"
      u8R"html(background: yellow; border: 1px solid">Fixed</div>)html");
  }
}
