#include "catch2/generators/catch_generators.hpp"
#include "Krystal.Booey.Tests/FragmentSceneTestUtils.hpp"
#include "Krystal.Web/CSS/HighlightApi/Highlight.hpp"
#include "Krystal.Web/CSS/HighlightApi/HighlightRegistry.hpp"
#include "Krystal.Web/DOM/Ranges/StaticRange.hpp"
#include "Krystal.Web/Editing/Selection/FrameSelection.hpp"
#include "Krystal.Web/FileApi/FileList.hpp"
#include "Krystal.Web/HTML/Elements/HTMLCanvasElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLInputElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLSelectElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLTextAreaElement.hpp"
#include "Krystal.Web/Page/FrameView.hpp"
#include "Krystal.Web/Platform/Scrolling/Scrollbar.hpp"

#include <algorithm>
#include <string>

namespace krys::boo::tests
{
  TEST_CASE("FragmentPainting: custom highlights over the rest of a first letter's text start after it",
            "[FragmentPainting][css-highlight-api-1:custom-highlight-pseudo]")
  {
    // The render tree highlights the rest of the text from the offsets into the whole of it, a letter late
    // (KNOWN-ISSUES.md); the fragment tree highlights from where the range starts, right after the letter.
    auto [painted, renderTree] = PaintFragmentsAndRenderTree(
      u8R"html(<!DOCTYPE html><style>body { font: 20px "Liberation Sans"; margin: 0 } p { margin: 0 } )html"
      u8R"html(p::first-letter { background-color: blue } ::highlight(mark) { background-color: lime }</style>)html"
      u8R"html(<p id=p>Xmmmm</p>)html",
      {},
      [](web::Document &document)
      {
        auto &text = *document.GetElementById(u8"p")->FirstChild();
        auto init = web::dom::StaticRangeInit::Create({ShareRef(text), 1}, {ShareRef(text), 3});
        REQUIRE_FALSE(init.HasException());
        document.GetHighlightRegistry().Set(
          u8"mark", web::Highlight::Create(
                      {Ref<web::dom::AbstractRange>(CreateRef<web::dom::StaticRange>(init.ReleaseValue()))}));
        document.UpdateHighlightPositions();
      });
    (void)renderTree;
    // Above the glyphs, the letter's background ends where the highlight's starts.
    constexpr uint32 row = 5u;
    auto colourAt = [&](uint32 x)
    {
      return painted.Pixels[row * painted.Width + x];
    };
    Maybe<uint32> lastBlue;
    Maybe<uint32> firstLime;
    for (uint32 x = 0u; x < painted.Width; ++x)
    {
      if (colourAt(x) == Array<uint8, 4> {0, 0, 255, 255})
      {
        lastBlue = x;
      }
      if (!firstLime && colourAt(x) == Array<uint8, 4> {0, 255, 0, 255})
      {
        firstLime = x;
      }
    }
    REQUIRE(lastBlue);
    REQUIRE(firstLime);
    CHECK(*firstLime == *lastBlue + 1u);
  }

  TEST_CASE("FragmentPainting: selected text matches the render tree's",
            "[FragmentPainting][css-pseudo-4:selectordef-selection]")
  {
    // In the theme's colours, across text boxes on a line, cut short by an ellipsis.
    CheckFragmentPaintingMatchesRenderTree(
      "selected text",
      u8R"html(<!DOCTYPE html><style>body { font: 13px "Liberation Sans"; margin: 6px } p { margin: 0; )html"
      u8R"html(width: 200px; overflow: hidden; text-overflow: ellipsis; white-space: nowrap }</style>)html"
      u8R"html(<p><span id=a>Selected text</span> runs across <b id=b>bold</b> boxes and on past the end</p>)html",
      {}, [](web::Document &document) { SelectForFragmentPainting(document, u8"a", 3, u8"b", 2); });

    // In `::selection`'s colours, shadow and stroke, its background inverted where it's the text's colour.
    CheckFragmentPaintingMatchesRenderTree(
      "selection styles",
      u8R"html(<!DOCTYPE html><style>body { font: 16px "Liberation Sans"; margin: 6px } )html"
      u8R"html(::selection { background-color: #06d6a0; color: white; text-shadow: 1px 1px navy; )html"
      u8R"html(text-emphasis-color: orange } s::selection { background-color: transparent; color: transparent } )html"
      u8R"html(::highlight(mark) { background-color: rgb(255 0 0 / 50%); color: navy } )html"
      u8R"html(b::selection { color: #06d6a0; stroke-color: red; stroke-width: 1px } )html"
      u8R"html(i::selection { color: rgb(0 0 255 / 50%); background-color: rgb(0 0 255 / 50%) } )html"
      u8R"html(u { text-emphasis: dot }</style>)html"
      u8R"html(<p><span id=a>Selected</span> <b>bold</b>, <i>italic</i> <s>gone</s> <u id=b>here</u></p>)html",
      {},
      [](web::Document &document)
      {
        // A highlight under the selection, over the same text, takes the selection's colour.
        auto &text = *document.GetElementById(u8"a")->FirstChild();
        auto init = web::dom::StaticRangeInit::Create({ShareRef(text), 2}, {ShareRef(text), 6});
        REQUIRE_FALSE(init.HasException());
        document.GetHighlightRegistry().Set(
          u8"mark", web::Highlight::Create(
                      {Ref<web::dom::AbstractRange>(CreateRef<web::dom::StaticRange>(init.ReleaseValue()))}));
        document.UpdateHighlightPositions();
        SelectForFragmentPainting(document, u8"a", 2, u8"b", 3);
      });

    // Text that can't be selected keeps its colours, and text clipping its background clips it to all its
    // glyphs, in a focused selection.
    CheckFragmentPaintingMatchesRenderTree(
      "unselectable text",
      u8R"html(<!DOCTYPE html><style>body { font: 13px "Liberation Sans"; margin: 6px }</style>)html"
      u8R"html(<p><span id=a>Selected</span> <span style="user-select: none">not selectable</span> )html"
      u8R"html(<span style="background: linear-gradient(90deg, navy, teal); background-clip: text; )html"
      u8R"html(color: transparent">clipped</span> )html"
      u8R"html(<span id=b>selected</span></p>)html",
      {},
      [](web::Document &document)
      {
        document.Selection().SetFocused(true);
        SelectForFragmentPainting(document, u8"a", 0, u8"b", 8);
      });
  }

  TEST_CASE("FragmentPainting: selected text in a form control takes the control's selection style",
            "[FragmentPainting][css-pseudo-4:selectordef-selection]")
  {
    auto selectIn = [](web::Document &document, bool isTextArea)
    {
      document.Selection().SetFocused(true);
      if (isTextArea)
      {
        auto &area = Downcast<web::HTMLTextAreaElement>(*document.GetElementById(u8"field"));
        area.Focus();
        area.SetSelectionRange(2, 14);
      }
      else
      {
        auto &input = Downcast<web::HTMLInputElement>(*document.GetElementById(u8"field"));
        input.Focus();
        (void)input.SetSelectionRange(2, 6);
      }
      document.Selection().UpdateAppearance();
    };
    constexpr auto style =
      u8R"html(<!DOCTYPE html><style>body { font: 16px "Liberation Sans"; margin: 6px } )html"
      u8R"html(#field { font: inherit; outline: none } )html"
      u8R"html(#field::selection { background-color: #06d6a0; color: navy }</style>)html";
    const auto input = utf8_string(style) + u8"<input id=field value='Selected text'>";
    const auto textArea = utf8_string(style) + u8"<textarea id=field>Two selected\nlines of text</textarea>";
    CheckFragmentPaintingMatchesRenderTree("selection in an input", input, {},
                                           [&](web::Document &document) { selectIn(document, false); });
    CheckFragmentPaintingMatchesRenderTree("selection in a textarea", textArea, {},
                                           [&](web::Document &document) { selectIn(document, true); });
    auto [painted, renderTree] =
      PaintFragmentsAndRenderTree(input, {}, [&](web::Document &document) { selectIn(document, false); });
    (void)renderTree;
    // The theme's selection is blue; this is green.
    CHECK(
      std::ranges::any_of(painted.Pixels, [](const Array<uint8, 4> &pixel)
                          { return pixel[0] < 80 && pixel[1] > 200 && pixel[2] > 140 && pixel[2] < 190; }));
  }

  TEST_CASE("FragmentPainting: a selection over a form control covers its text",
            "[FragmentPainting][css-pseudo-4:selectordef-selection]")
  {
    // From before it, in the same block or another, where its text isn't in the same tree.
    const auto from = GENERATE(values<const char8_t *>({u8"first", u8"around"}));
    CheckFragmentPaintingMatchesRenderTree(
      "selection over an input",
      u8R"html(<!DOCTYPE html><style>body { font: 16px "Liberation Sans"; margin: 6px }</style>)html"
      u8"<p id=first>first</p><p id=around><input value='a field'><button>press</button> text</p><p "
      u8"id=last>last</p>",
      {},
      [&](web::Document &document)
      {
        document.Selection().SetFocused(true);
        document.Selection().MoveTo(web::PositionInParentBeforeNode(document.GetElementById(from).get()),
                                    web::PositionInParentAfterNode(document.GetElementById(u8"last").get()),
                                    web::Affinity::Downstream);
        document.Selection().UpdateAppearance();
      });
  }

  TEST_CASE("FragmentPainting: a selection past a preserved line feed fills the rest of its line",
            "[FragmentPainting][css-pseudo-4:selectordef-selection]")
  {
    // From in one line to in another, over an empty one; from right before a line feed; and up to one.
    struct Selected
    {
      const char *Name;
      uint32 Start;
      uint32 End;
    };

    for (const auto &[name, start, end] :
         {Selected {"line feeds", 2, 15}, {"from a line feed", 5, 15}, {"to a line feed", 2, 5}})
    {
      CheckFragmentPaintingMatchesRenderTree(
        name,
        u8"<!DOCTYPE html><style>body { font: 16px 'Liberation Sans'; margin: 6px } "
        u8"pre { font: inherit; margin: 0 }</style><pre id=a>First\n\nThe third line\nand the last</pre>",
        {}, [&](web::Document &document) { SelectForFragmentPainting(document, u8"a", start, u8"a", end); });
    }
  }

  TEST_CASE("FragmentPainting: selection gaps match the render tree's",
            "[FragmentPainting][css-pseudo-4:selectordef-selection]")
  {
    // At the ends of its lines, between its blocks and down their sides, out to the body's content box.
    CheckFragmentPaintingMatchesRenderTree(
      "selection gaps",
      u8R"html(<!DOCTYPE html><style>body { font: 13px "Liberation Sans"; margin: 8px } p { margin: 10px 20px }</style>)html"
      u8R"html(<p id=a>The selection starts on this line and wraps over to the next one.</p>)html"
      u8R"html(<div><p>A whole paragraph inside a div.</p></div><p id=b>It ends here in the last one.</p>)html",
      {}, [](web::Document &document) { SelectForFragmentPainting(document, u8"a", 14, u8"b", 6); });

    // Not in columns or spanners, whose lines start their highlight at their tops after a column break.
    CheckFragmentPaintingMatchesRenderTree(
      "selection gaps in columns",
      u8R"html(<!DOCTYPE html><style>body { font: 13px "Liberation Sans"; margin: 8px } p { margin: 6px 4px } .m { width: 300px; columns: 3; column-rule: 2px solid #284 } #a { margin: 0 4px } .m div p { margin-top: 0; orphans: 1; widows: 1 }</style>)html"
      u8R"html(<div class=m><p id=a>The selection starts on this line and wraps over to the next ones in the columns.</p>)html"
      u8R"html(<div><p>A whole paragraph inside a div, over all of five.</p></div><h4 style="column-span: all; margin: 4px 0">Spanning</h4><p id=b>It ends here in the last one, after the spanner.</p><p>Not this.</p></div>)html",
      {}, [](web::Document &document) { SelectForFragmentPainting(document, u8"a", 14, u8"b", 6); });

    // Not over floats or positioned boxes, short of the floats beside lines, and past relatively offset
    // blocks; inline-blocks fill their own.
    CheckFragmentPaintingMatchesRenderTree(
      "selection gaps 2",
      u8R"html(<!DOCTYPE html><style>body { font: 13px "Liberation Sans"; margin: 8px; position: relative } )html"
      u8R"html(p { margin: 6px 0 } .f { float: left; width: 40px; height: 50px; background: #fd8 } )html"
      u8R"html(.r { float: right; width: 30px; height: 30px; background: #8df } )html"
      u8R"html(.a { position: absolute; left: 150px; top: 90px; width: 40px; height: 20px; background: #f8a }</style>)html"
      u8R"html(<p id=a><span class=f></span><span class=r></span>Text beside the floats, selected over )html"
      u8R"html(several lines of it so the gaps meet them.</p><div class=a></div>)html"
      u8R"html(<p style="position: relative; left: 20px">Moved over.</p>)html"
      u8R"html(<p>An <span style="display: inline-block; width: 60px">inline block with lines</span> in it.</p>)html"
      u8R"html(<p dir=rtl id=b>Right to left text ends it.</p>)html",
      {}, [](web::Document &document) { SelectForFragmentPainting(document, u8"a", 10, u8"b", 8); });

    // Over list items and their markers, images, flex items, table cells, clipped and transformed blocks,
    // line breaks, hidden text and text reordered by bidi.
    CheckFragmentPaintingMatchesRenderTree(
      "selection gaps 3",
      u8R"html(<!DOCTYPE html><style>body { font: 11px "Liberation Sans"; margin: 4px } p, ul { margin: 3px 0 }</style>)html"
      u8R"html(<ul><li id=a>First item</li><li>Second item</li></ul>)html"
      u8R"html(<img width=40 height=16 style="display: block; margin-left: 30px; background: #ccc">)html"
      u8R"html(<div style="display: flex; gap: 10px"><span>Flex</span><span>items</span></div>)html"
      u8R"html(<table><tr><td>A cell</td><td>another</td></tr></table>)html"
      u8R"html(<div style="overflow: hidden; height: 14px; width: 120px">Clipped block with more text</div>)html"
      u8R"html(<p>A line<br>break and <span style="visibility: hidden">hidden</span> text</p>)html"
      u8R"html(<p style="transform: translateX(6px)">Transformed</p>)html"
      u8R"html(<p id=b>End <bdo dir=rtl>bidi text</bdo> here</p>)html",
      {}, [](web::Document &document) { SelectForFragmentPainting(document, u8"a", 3, u8"b", 9); });

    // In vertical writing modes, from the right and from the left, beside a float.
    for (const auto *writingMode : {"vertical-rl", "vertical-lr"})
    {
      CheckFragmentPaintingMatchesRenderTree(
        std::string("selection gaps ") + writingMode,
        u8R"html(<!DOCTYPE html><style>html { writing-mode: )html"
          + utf8_string(reinterpret_cast<const char8_t *>(writingMode))
          + u8R"html( } body { font: 13px "Liberation Sans"; margin: 8px; height: 180px } p { margin: 10px 6px } )html"
            u8R"html(.f { float: left; width: 30px; height: 40px; background: #fd8 }</style>)html"
            u8R"html(<p id=a><span class=f></span>The selection starts on this line and wraps over to the next.</p>)html"
            u8R"html(<div><p>A whole paragraph.</p></div><p id=b>It ends here.</p>)html",
        {}, [](web::Document &document) { SelectForFragmentPainting(document, u8"a", 14, u8"b", 6); });
    }
  }

  TEST_CASE("FragmentPainting: a selected first letter and the rest of its text are selected",
            "[FragmentPainting][css-pseudo-4:selectordef-selection]")
  {
    // The render tree's first letter and the rest of its text can't be selection leaves unless they're
    // editable, so it fills a gap over them, tinting their glyphs (KNOWN-ISSUES.md); the fragment tree
    // selects them, in their own colour.
    auto [painted, renderTree] = PaintFragmentsAndRenderTree(
      u8R"html(<!DOCTYPE html><style>body { font: 12px "Liberation Sans"; margin: 0 } p { margin: 0 } )html"
      u8R"html(.l::first-letter { font-size: 24px }</style><p id=a>Start</p><p class=l>First letter</p>)html"
      u8R"html(<p id=b>End</p>)html",
      {}, [](web::Document &document) { SelectForFragmentPainting(document, u8"a", 2, u8"b", 2); });
    (void)renderTree;
    // The second paragraph's glyphs are black.
    auto black = false;
    for (uint32 y = 18u; y < 38u; ++y)
    {
      for (uint32 x = 0u; x < painted.Width; ++x)
      {
        black |= painted.Pixels[y * painted.Width + x] == Array<uint8, 4> {0, 0, 0, 255};
      }
    }
    CHECK(black);
  }

  TEST_CASE("FragmentPainting: a vertical selection root in a horizontal block fills its gaps once",
            "[FragmentPainting][css-pseudo-4:selectordef-selection]")
  {
    // The render tree fills parts of such a block's selection twice (KNOWN-ISSUES.md); the fragment tree
    // fills them once, as it fills a vertical document's.
    auto [painted, renderTree] = PaintFragmentsAndRenderTree(
      u8R"html(<!DOCTYPE html><style>body { font: 12px "Liberation Sans"; margin: 0 } div { margin: 0 }</style>)html"
      u8R"html(<div id=a>Start</div><div style="writing-mode: vertical-rl; height: 40px">Vertical</div>)html"
      u8R"html(<div id=b>End</div>)html",
      {}, [](web::Document &document) { SelectForFragmentPainting(document, u8"a", 2, u8"b", 2); });
    (void)renderTree;
    auto pixelAt = [&](uint32 x, uint32 y)
    {
      return painted.Pixels[y * painted.Width + x];
    };
    // Beside it, the body's gap is filled once; so are the block's rows between its glyphs.
    auto selection = pixelAt(200u, 30u);
    REQUIRE(selection != Array<uint8, 4> {255, 255, 255, 255});
    auto filledOnce = true;
    for (auto y : {37u, 53u})
    {
      for (uint32 x = 0u; x < 14u; ++x)
      {
        filledOnce &= pixelAt(x, y) == selection;
      }
    }
    CHECK(filledOnce);
  }

  TEST_CASE("FragmentPainting: a multi-column container's selection gaps stay out of the blocks after it",
            "[FragmentPainting][css-pseudo-4:selectordef-selection][css-multicol-1]")
  {
    // The render tree fills the gaps after a multi-column container from as far down as its flow thread
    // reaches, in one column, over the blocks after it (KNOWN-ISSUES.md); the fragment tree leaves it whole,
    // filling the gaps around it.
    auto [painted, renderTree] = PaintFragmentsAndRenderTree(
      u8R"html(<!DOCTYPE html><style>body { font: 13px "Liberation Sans"; margin: 8px } p { margin: 6px 4px } )html"
      u8R"html(.m { width: 300px; columns: 3; padding: 6px; border: 2px solid; orphans: 1; widows: 1 }</style>)html"
      u8R"html(<p id=a>The selection starts )html"
      u8R"html(before the columns.</p><div class=m><p>Text in the columns, all of it selected over a few lines.</p>)html"
      u8R"html(</div><p id=b>And ends after them.</p>)html",
      {}, [](web::Document &document) { SelectForFragmentPainting(document, u8"a", 14, u8"b", 6); });
    (void)renderTree;
    auto pixelAt = [&](uint32 x, uint32 y)
    {
      return painted.Pixels[y * painted.Width + x];
    };
    // Between it and the paragraph after it, the body's gap is filled; below that paragraph, nothing is.
    auto selection = pixelAt(200u, 78u);
    REQUIRE(selection != Array<uint8, 4> {255, 255, 255, 255});
    CHECK(pixelAt(12u, 115u) == Array<uint8, 4> {255, 255, 255, 255});
    CHECK(pixelAt(250u, 115u) == Array<uint8, 4> {255, 255, 255, 255});
  }

  TEST_CASE("FragmentPainting: a selection in the text after a first letter fills its lines' gaps",
            "[FragmentPainting][css-pseudo-4:selectordef-selection]")
  {
    // The render tree paints the selection there a letter late (KNOWN-ISSUES.md), so the fragment tree's
    // is checked on its own: the gap after its first line, which it starts on, is filled.
    auto [painted, renderTree] = PaintFragmentsAndRenderTree(
      u8R"html(<!DOCTYPE html><style>body { font: 12px "Liberation Sans"; margin: 6px } p { margin: 0 } )html"
      u8R"html(#a::first-letter { color: green }</style>)html"
      u8R"html(<p id=a style="width: 120px">Long text over three lines with a first letter before it.</p>)html",
      {}, [](web::Document &document) { SelectForFragmentPainting(document, u8"a", 10, u8"a", 40); });
    (void)renderTree;
    CHECK(painted.Pixels[12u * painted.Width + 135u] == Array<uint8, 4> {194, 218, 247, 255});
  }

  TEST_CASE("FragmentPainting: selection gaps in particular cases match the render tree's",
            "[FragmentPainting][css-pseudo-4:selectordef-selection]")
  {
    struct GapScene
    {
      const char *Name;
      const char8_t *Body;
      const char8_t *Start;
      uint32 StartOffset;
      const char8_t *End;
      uint32 EndOffset;
      bool InElements;
    };

    // Each scene's body, after a common style, and its selection.
    const GapScene scenes[] =
      {
        // Within one text node over three lines, whose middle one it covers.
        {"selection in one text",
         u8R"html(<p id=a style="width: 120px">One text node selected from its first line to its third, past the second.</p>)html",
         u8"a", 4, u8"a", 60, false},
        // From before an image to after another, the end in an element at a child offset.
        {"selection around images",
         u8R"html(<p id=a><img width=30 height=12 style="background: #ccc"> text <img width=30 height=12 style="background: #ccc"></p><p id=b>one <b>two</b> three</p>)html",
         u8"a", 0, u8"b", 2, true},
        // Starting before a line break.
        {"selection line breaks", u8R"html(<p id=a>Line<br><wbr>breaks</p><p id=b>End</p>)html", u8"a", 1,
         u8"b", 2, true},
        // Over an ellipsis, past where its text is cut short, and up to it but not past it.
        {"selection ellipsis",
         u8R"html(<style>.e { width: 100px; overflow: hidden; white-space: nowrap; text-overflow: ellipsis }</style><p id=a class=e style="line-height: 30px">Selected past where it's cut short</p><p id=b class=e>Selected up to where it's cut</p><p id=c>End</p>)html",
         u8"a", 2, u8"b", 4, false},
        {"selection ellipsis colours",
         u8R"html(<style>.e { width: 100px; overflow: hidden; white-space: nowrap; text-overflow: ellipsis }</style><style>.e::selection { background: rgb(0 128 0 / 50%) } .e { color: rgb(0 128 0 / 50%) }</style><p id=a class=e>Selected past where it's cut short</p><p id=c>End</p>)html",
         u8"a", 2, u8"c", 2, false},
        // Starting past where its text is cut short, and over a line running from the right whose rightmost
        // leaf
        // isn't cut short.
        {"selection ellipsis start",
         u8R"html(<style>.e { width: 100px; overflow: hidden; white-space: nowrap; text-overflow: ellipsis }</style><p id=a class=e>Selected past where it's cut short</p><p id=c>End</p>)html",
         u8"a", 25, u8"c", 2, false},
        {"selection ellipsis right to left",
         u8R"html(<style>.e { width: 100px; overflow: hidden; white-space: nowrap; text-overflow: ellipsis }</style><p id=a dir=rtl class=e>first <span>second third fourth</span></p><p id=c>End</p>)html",
         u8"a", 0, u8"c", 2, false},
        // Within a line running from the right, whose rightmost leaf isn't cut short, and over text running
        // the
        // other way, cut short at its start.
        {"selection ellipsis inside right to left",
         u8R"html(<style>.e { width: 100px; overflow: hidden; white-space: nowrap; text-overflow: ellipsis }</style><p dir=rtl class=e><span id=a>first</span> <span id=b>second third fourth</span></p><p>End</p>)html",
         u8"a", 1, u8"b", 19, false},
        {"selection ellipsis reversed text",
         u8R"html(<style>.e { width: 100px; overflow: hidden; white-space: nowrap; text-overflow: ellipsis }</style><p id=a dir=rtl class=e>second third fourth fifth sixth</p><p id=b dir=rtl class=e>second third fourth fifth sixth</p><p>End</p>)html",
         u8"a", 2, u8"b", 26, false},
        {"selection ellipsis reversed text end",
         u8R"html(<style>.e { width: 100px; overflow: hidden; white-space: nowrap; text-overflow: ellipsis }</style><p id=a dir=rtl class=e>second third fourth fifth sixth</p><p>End</p>)html",
         u8"a", 2, u8"a", 6, false},
        // Over right-to-left text ending a line, cut short at its start, its rightmost leaf not its last.
        {"selection ellipsis hebrew",
         u8R"html(<style>.e { width: 100px; overflow: hidden; white-space: nowrap; text-overflow: ellipsis }</style><p id=a class=e>abc אבג דהו <b>זחט טיכ למנ</b></p><p id=b>End</p>)html",
         u8"a", 6, u8"b", 2, false},
        {"selection ellipsis hebrew whole",
         u8R"html(<style>.e { width: 100px; overflow: hidden; white-space: nowrap; text-overflow: ellipsis }</style><p id=a class=e>אבג דהו זחט טיכ למנ סעפ צקר שת אבג דהו זחט טיכ למנ סעפ צקר שת</p><p id=b class=e>אבג דהו זחט טיכ למנ סעפ צקר שת</p><p id=c>End</p>)html",
         u8"a", 0, u8"c", 2, false},
        // On a second line, from the line before it, ending past where it's cut short.
        {"selection ellipsis second line",
         u8R"html(<style>.e { width: 100px; overflow: hidden; white-space: nowrap; text-overflow: ellipsis }</style><p id=a class=e style="line-height: 30px">First line<br><span id=b>Second line cut short here</span></p><p>After</p>)html",
         u8"a", 2, u8"b", 22, false},
        // Mixed directions, ending and starting out of visual order.
        {"selection mixed bidi",
         u8R"html(<p id=a>abc <span dir=rtl>ABC DEF</span> def</p><p dir=rtl id=b>ghi <span dir=ltr>GHI JKL</span> jkl</p>)html",
         u8"a", 2, u8"b", 6, false},
        // Unselectable and styled blocks, a generated block and boxes apart on a line.
        {"selection styled blocks",
         u8R"html(<style>.s::selection { background-color: #fd8 } .g::before { content: "Generated"; display: block } )html"
         u8R"html(.m { margin-left: 12px }</style><p id=a>Start <span class=m>apart</span> <span class=m style="visibility: hidden">hidden</span> <span class=m>end</span></p>)html"
         u8R"html(<div style="user-select: none"><p>Unselectable</p></div><div class=s><p>Styled</p>text</div><div class=g><p id=b>After generated</p></div>)html",
         u8"a", 2, u8"b", 5, false},
        // Selection roots: a float, a masked block, a block spanning columns, a flex and a grid container's
        // items (one clipping), and hidden blocks, one a selection root.
        {"selection roots",
         u8R"html(<style>div { margin: 2px 0 }</style><div id=a>Start</div><div style="float: left; width: 50px">A float with text</div>)html"
         u8R"html(<div style="mask-image: linear-gradient(transparent, black); padding: 4px 20px">Masked</div>)html"
         u8R"html(<div style="column-span: all">Spanning</div><div style="display: flex"><span style="overflow: hidden; padding: 0 10px; width: 80px; height: 30px">Flex</span><span>item</span></div>)html"
         u8R"html(<div style="display: grid; grid-template-columns: 1fr 1fr"><span>Grid</span><span>item</span></div>)html"
         u8R"html(<div style="visibility: hidden">Hidden <span style="visibility: visible">shown</span></div><div style="visibility: hidden; overflow: hidden; padding: 0 20px">Hidden root <span style="visibility: visible">shown</span></div><div id=b>End</div>)html",
         u8"a", 2, u8"b", 2, false},
        // Starting in an editable block, which is a selection root, and in a block that paints its own gaps.
        {"selection editable",
         u8R"html(<div contenteditable id=a style="padding: 6px 20px; width: 100px">Editable text over a few lines here</div><p>Between</p><div style="overflow: hidden; height: 30px"><p id=b>Clipped start</p><p>more</p></div><p id=c>End</p>)html",
         u8"a", 3, u8"c", 2, false},
        {"selection clipped start",
         u8R"html(<p>Before</p><div style="overflow: hidden; height: 30px; margin: 0 20px"><p id=a>Clipped start</p><p>more</p></div><p id=b>End</p>)html",
         u8"a", 3, u8"b", 2, false},
        {"selection clipped end",
         u8R"html(<p id=a>Start</p><div style="overflow: hidden; height: 30px; margin: 0 20px"><p>Clipped</p><p id=b>end</p></div><p>After</p>)html",
         u8"a", 2, u8"b", 2, false},
        // Beside a float with a margin inside a clipped block.
        {"selection clipped float",
         u8R"html(<p id=a>Start</p><div style="overflow: hidden; margin-left: 10px"><span style="float: left; width: 30px; height: 30px; margin-right: 10px; background: #8df"></span>)html"
         u8R"html(<p style="width: 160px">Text beside a float in a clipped block, over lines.</p></div><p id=b>End</p>)html",
         u8"a", 2, u8"b", 2, false},
        // List markers, outside and inside, and a block holding only a word break opportunity.
        {"selection list markers",
         u8R"html(<p id=a>Before</p><ul><li>One<li style="list-style-position: inside">Two</ul><ol style="list-style-position: inside"><li>Three</ol>)html"
         u8R"html(<div style="padding: 4px 0; background: #eee"><wbr></div><p id=b>After</p>)html",
         u8"a", 2, u8"b", 2, false},
        // Outside list markers in a clipped list's padding, which its gaps stop short of.
        {"selection clipped list",
         u8R"html(<p id=a>Before</p><ul style="overflow: hidden"><li>One<li>Two</ul><p id=b>After</p>)html",
         u8"a", 2, u8"b", 2, false},
        // Starting at the end of a line before a word break opportunity.
        {"selection word break",
         u8R"html(<p id=a style="width: 70px">aaaaaaaa<wbr>bbbbbbbb</p><p id=b>End</p>)html", u8"a", 8, u8"b",
         2, false},
        // Starting after an image ending a block, and ending before one starting a block.
        {"selection beside images",
         u8R"html(<p><img id=a width=30 height=12 style="background: #ccc"></p><p>Between</p><p><img id=b width=30 height=12 style="background: #ccc"></p>)html",
         u8"a", 1, u8"b", 0, true},
        // Ending in a table between its rows.
        {"selection table end",
         u8R"html(<p id=a>Start</p><table id=b><tr><td style="width: 80px">x</td></tr><tr><td style="width: 80px">y</td></tr></table><p>After</p>)html",
         u8"a", 2, u8"b", 1, true},
        // Ending in an element at a child offset past its first child, on a centred line.
        {"selection child offset",
         u8R"html(<p id=a>Start</p><p id=b style="text-align: center">one <b>two</b> three <i>four</i></p>)html",
         u8"a", 2, u8"b", 3, true},
        // Generated text on the line the selection starts on and inside it.
        {"selection generated text",
         u8R"html(<style>.g::after { content: " gen" }</style><p id=a style="text-align: center">Start<span class=g></span></p>)html"
         u8R"html(<p style="width: 150px">Middle line <span class=g></span> more text here to wrap over lines</p><p id=b>End</p>)html",
         u8"a", 2, u8"b", 2, false},
        // Ending before where it starts in visual order, on one line.
        {"selection end before start",
         u8R"html(<p dir=rtl style="text-align: left"><span id=a>one two</span> <span id=b>three four</span></p>)html",
         u8"a", 4, u8"b", 5, false},
        // A generated image inside it, and a generated block clipping one, which isn't a selection root.
        {"selection generated image",
         u8R"html(<style>#g::before { content: url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAABJRU5ErkJggg==) }</style>)html"
         u8R"html(<p><span id=a>Start</span> <span id=g></span> <span id=b>End</span></p>)html",
         u8"a", 2, u8"b", 1, false},
        {"selection generated root",
         u8R"html(<style>#g::before { content: url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAABJRU5ErkJggg==); display: block; overflow: hidden; padding: 0 20px }</style>)html"
         u8R"html(<p id=a>Start</p><div id=g>After</div><p id=b>End</p>)html",
         u8"a", 2, u8"b", 2, false},
        // Starting after an image and ending before one, a hidden one between.
        {"selection image ends",
         u8R"html(<p><img id=a width=30 height=12 style="background: #ccc"> text <img width=30 height=12 style="visibility: hidden; background: #ccc">)html"
         u8R"html( more <img id=b width=30 height=12 style="background: #ccc"></p>)html",
         u8"a", 1, u8"b", 0, true},
        // Beside a right float with a margin, short of its margin.
        {"selection right float",
         u8R"html(<p id=a><span style="float: right; width: 30px; height: 40px; margin-left: 20px; background: #8df"></span>)html"
         u8R"html(Text beside a right float, selected over lines so the gaps reach it.</p><p id=b>End</p>)html",
         u8"a", 0, u8"b", 2, true},
      };
    for (const auto &scene : scenes)
    {
      CheckFragmentPaintingMatchesRenderTree(
        scene.Name,
        u8R"html(<!DOCTYPE html><style>body { font: 12px "Liberation Sans"; margin: 6px } p { margin: 4px 0 }</style>)html"
          + utf8_string(scene.Body),
        {},
        [&](web::Document &document)
        {
          SelectForFragmentPainting(document, scene.Start, scene.StartOffset, scene.End, scene.EndOffset,
                                    scene.InElements);
        });
    }
  }

  TEST_CASE("FragmentPainting: text clipping its background keeps its glyphs under custom highlights",
            "[FragmentPainting][css-highlight-api-1:custom-highlight-pseudo]")
  {
    // The render tree's text clip draws the text in its highlights' styles, leaving highlighted glyphs out
    // of the clip (KNOWN-ISSUES.md); the fragment tree clips the background to all of them.
    auto [painted, renderTree] = PaintFragmentsAndRenderTree(
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } p { font: 40px "Liberation Sans"; margin: 0; )html"
      u8R"html(color: transparent; background: blue; background-clip: text } )html"
      u8R"html(::highlight(mark) { background-color: rgb(255 0 0 / 50%) }</style><p id=p>HHHH</p>)html",
      {},
      [](web::Document &document)
      {
        auto &text = *document.GetElementById(u8"p")->FirstChild();
        auto init = web::dom::StaticRangeInit::Create({ShareRef(text), 1}, {ShareRef(text), 3});
        REQUIRE_FALSE(init.HasException());
        document.GetHighlightRegistry().Set(
          u8"mark", web::Highlight::Create(
                      {Ref<web::dom::AbstractRange>(CreateRef<web::dom::StaticRange>(init.ReleaseValue()))}));
        document.UpdateHighlightPositions();
      });
    (void)renderTree;
    // Across the middle of the line, the highlight's half-transparent red is over the blue glyphs.
    constexpr uint32 row = 25u;
    auto hasHighlightedGlyph = false;
    for (uint32 x = 0u; x < painted.Width; ++x)
    {
      const auto &pixel = painted.Pixels[row * painted.Width + x];
      hasHighlightedGlyph |= pixel[0] > 100u && pixel[1] < 50u && pixel[2] > 100u;
    }
    CHECK(hasHighlightedGlyph);
  }

  TEST_CASE("FragmentPainting: custom highlights match the render tree's",
            "[FragmentPainting][css-highlight-api-1:custom-highlight-pseudo]")
  {
    // ::highlight() paints each registered highlight's ranges in its style, those of higher priority, or
    // registered later, over the others, across text boxes and lines.
    CheckFragmentPaintingMatchesRenderTree(
      "custom highlights",
      u8R"html(<!DOCTYPE html><title id=t>Title</title><style>body { font: 13px "Liberation Sans"; margin: 6px } )html"
      u8R"html(p { width: 280px; )html"
      u8R"html(margin: 0 0 6px } ::highlight(mark) { background-color: #ffd166; color: #073b4c } )html"
      u8R"html(::highlight(over) { background-color: rgb(239 71 111 / 50%); text-decoration: underline wavy } )html"
      u8R"html(::highlight(none) { color: green } ::highlight(bad), ::highlight(late) { background-color: red } )html"
      u8R"html(#k { font-size: 20px; color: transparent; background: linear-gradient(90deg, navy, teal); )html"
      u8R"html(background-clip: text }</style><p id=a style="line-height: 24px">Highlighted text, across <b id=b>bold</b> )html"
      u8R"html(boxes and on to the next line where it ends.</p><p id=c style="text-transform: uppercase">)html"
      u8R"html(capitals highlighted<span id=x hidden>hidden</span></p><p id=k>Clipped to its text</p>)html"
      u8R"html(<p id=m>small <span style="font-size: 22px">Big</span> text</p>)html",
      {},
      [](web::Document &document)
      {
        auto textOf = [&](const char8_t *id) -> web::Node &
        {
          return *document.GetElementById(utf8_string(id))->FirstChild();
        };
        auto range = [](web::Node &start, uint64 startOffset, web::Node &end, uint64 endOffset)
        {
          auto init =
            web::dom::StaticRangeInit::Create({ShareRef(start), startOffset}, {ShareRef(end), endOffset});
          REQUIRE_FALSE(init.HasException());
          return Ref<web::dom::AbstractRange>(CreateRef<web::dom::StaticRange>(init.ReleaseValue()));
        };
        auto &registry = document.GetHighlightRegistry();
        auto &a = textOf(u8"a");
        registry.Set(u8"mark", web::Highlight::Create({range(a, 6, *a.NextSibling()->NextSibling(), 18),
                                                       range(textOf(u8"c"), 2, textOf(u8"c"), 12),
                                                       range(textOf(u8"m"), 0, textOf(u8"m"), 4),
                                                       range(textOf(u8"k"), 3, textOf(u8"k"), 10)}));
        registry.Set(u8"over", web::Highlight::Create({range(textOf(u8"b"), 1, textOf(u8"b"), 3)}));
        // A static range past the end of its node is invalid, and one in hidden text, or text that isn't
        // rendered, paints nothing.
        registry.Set(u8"bad", web::Highlight::Create({range(textOf(u8"c"), 0, textOf(u8"c"), 99),
                                                      range(textOf(u8"x"), 1, textOf(u8"x"), 4),
                                                      range(textOf(u8"t"), 1, textOf(u8"t"), 4)}));
        document.UpdateHighlightPositions();
        // Nor does one whose positions haven't been worked out.
        registry.Set(u8"late", web::Highlight::Create({range(textOf(u8"c"), 0, textOf(u8"c"), 4)}));
      });

    // In vertical text, cut short by an ellipsis, over collapsed white space and hyphens, from the start of
    // an element, and by priority over one registered later.
    CheckFragmentPaintingMatchesRenderTree(
      "custom highlights 2",
      u8R"html(<!DOCTYPE html><style>body { font: 13px "Liberation Sans"; margin: 6px; display: flex; gap: 8px; )html"
      u8R"html(align-items: start } div { width: 110px } ::highlight(low) { background-color: #ffd166 } )html"
      u8R"html(::highlight(high) { background-color: #06d6a0; color: white; text-decoration: line-through } )html"
      u8R"html(#v, #l { writing-mode: vertical-rl; height: 120px; width: auto; line-height: 22px } #l { writing-mode: vertical-lr } )html"
      u8R"html(#e { overflow: hidden; text-overflow: ellipsis; white-space: nowrap }</style>)html"
      u8R"html(<div id=v>Vertical text highlighted over lines</div><div id=l>Vertical text highlighted over )html"
      u8R"html(lines</div><div><div id=e>Ellipsis cuts this highlight)html"
      u8R"html(</div><div id=w>Wide    spaces here</div><div id=h style="hyphens: manual; width: 50px">Extra&shy;ordinarily )html"
      u8R"html(long</div></div>)html",
      {},
      [](web::Document &document)
      {
        auto elementOf = [&](const char8_t *id) -> web::Node &
        {
          return *document.GetElementById(utf8_string(id));
        };
        auto range = [](web::Node &start, uint64 startOffset, web::Node &end, uint64 endOffset)
        {
          auto init =
            web::dom::StaticRangeInit::Create({ShareRef(start), startOffset}, {ShareRef(end), endOffset});
          REQUIRE_FALSE(init.HasException());
          return Ref<web::dom::AbstractRange>(CreateRef<web::dom::StaticRange>(init.ReleaseValue()));
        };
        auto &registry = document.GetHighlightRegistry();
        auto &v = *elementOf(u8"v").FirstChild();
        auto &l = *elementOf(u8"l").FirstChild();
        auto &e = *elementOf(u8"e").FirstChild();
        auto &w = *elementOf(u8"w").FirstChild();
        auto &h = *elementOf(u8"h").FirstChild();
        auto high = web::Highlight::Create({range(v, 9, v, 25), range(elementOf(u8"w"), 0, w, 6)});
        high->SetPriority(1);
        registry.Set(u8"high", high);
        registry.Set(u8"low",
                     web::Highlight::Create({range(v, 5, v, 30), range(l, 5, l, 30), range(e, 9, e, 28),
                                             range(w, 3, w, 12), range(h, 2, h, 9)}));
        document.UpdateHighlightPositions();
      });
  }

  TEST_CASE("FragmentPainting: a highlight's line decorations are as thick as it says",
            "[FragmentPainting][css-pseudo-4:highlight-pseudos]")
  {
    REQUIRE(AddSquareFont());
    auto actual =
      PaintFragmentsAndRenderTree(
        utf8_string(
          u8"<!DOCTYPE html><style>body{margin:0;font:20px/40px 'Ahem CFF';color:transparent;"
          u8"text-decoration-skip-ink:none}::highlight(h){text-decoration:underline 6px red}</style>"
          u8"<div id=a style='text-decoration:underline 2px blue'>XXX</div>"),
        {},
        [&](web::Document &document)
        {
          web::Node &text = *document.GetElementById(u8"a")->FirstChild();
          auto init = web::dom::StaticRangeInit::Create({ShareRef(text), 1}, {ShareRef(text), 2});
          REQUIRE_FALSE(init.HasException());
          document.GetHighlightRegistry().Set(
            u8"h", web::Highlight::Create(
                     {Ref<web::dom::AbstractRange>(CreateRef<web::dom::StaticRange>(init.ReleaseValue()))}));
          document.UpdateHighlightPositions();
        })
        .first;
    CheckSceneIs(
      "highlight-line-decorations", 0, actual,
      PaintSceneWithBoth(
        u8R"html(<style>body{margin:0;font:20px/40px 'Ahem CFF';color:transparent;text-decoration-skip-ink:none} div{width:240px}p{margin:0}b{position:absolute;display:block}</style><b style='left:0px;top:27px;width:60px;height:2px;background:blue'></b><b style='left:20px;top:27px;width:20px;height:6px;background:red'></b>)html")
        .second);
  }
}
