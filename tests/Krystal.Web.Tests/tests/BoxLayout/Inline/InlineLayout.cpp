#include "catch2/catch_test_macros.hpp"
#include "catch2/generators/catch_generators.hpp"
#include "Krystal.Web.Tests/BoxLayout/BlockLayoutTestUtils.hpp"
#include "Krystal.Web.Tests/BoxLayout/LayoutTestUtils.hpp"
#include "Krystal.Web/BoxLayout/LayoutBoxTree.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutElementBox.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutInitialContainingBlock.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutInlineTextBox.hpp"
#include "Krystal.Web/HTML/Forms/ShadowControlParts/TextControlInnerElements.hpp"
#include "Krystal.Web/Rendering/FormControls/RenderMenuList.hpp"
#include "Krystal.Web/Rendering/Layers/RenderLayer.hpp"
#include "Krystal.Web/Rendering/RenderText.hpp"

namespace krys::web::layout::tests
{
  TEST_CASE("BlockLayout: blocks inside inline boxes match the render tree",
            "[Layout][BlockLayout][css-display-3]")
  {
    // A block inside an inline box splits it around the block, which goes between the lines before and after.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"span { border: 2px solid; padding: 0 3px; margin: 0 4px } div { height: 10px; margin: 5px 0 }",
      u8"<section>a <span id=s>b <em id=i>c<div id=d1>d</div>e</em> f<div id=d2></div></span> g</section>"));
    // Their margins collapse with each other's, and one may come first or last; a float shrinks to fit them.
    CheckBlockLayoutMatchesRenderTree(
      AhemDocument(u8"div { height: 10px; margin: 8px 0 } .m { margin: 3px 2px 12px }",
                   u8"<section><span id=s><div id=d1></div><div id=d2 class=m>x</div><i><b><div "
                   u8"id=d3></div></b></i></span></section>"
                   u8"<section style='float: left'>a<span id=s2>bb<div id=d4 style='height: auto'>ccc "
                   u8"ddd</div></span></section>"));
  }

  TEST_CASE("BlockLayout: transformed text matches the render tree",
            "[Layout][BlockLayout][css-text:text-transform]")
  {
    // Each text box shows its text as the render tree's renderer does once text-transform applies,
    // capitalizing words across inline boxes but not after blocks or line breaks.
    ResolverFixture fixture {
      u8R"html(<!DOCTYPE html><body><p style="text-transform: uppercase">one <span>two</span></p>)html"
      u8R"html(<p style="text-transform: capitalize">alpha be<span>ta</span> <b>gamma</b><br>delta)html"
      u8R"html(<span style="float: left">x</span>y<img>z</p><p style="text-transform: lowercase">MIXED Case</p>)html"
      u8R"html(<div style="text-transform: capitalize">ab<div>cd</div>ef <span style="text-transform: none">gh</span>)html"
      u8R"html( ij</div><p style="text-transform: full-width">wide 12</p>)html"};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);
    auto checked = 0;
    auto check = [&](this auto &self, const Box &box) -> void
    {
      if (auto *text = DynamicDowncast<InlineTextBox>(box))
      {
        if (auto *renderer = DynamicDowncast<RenderText>(tree.GeneratingNode(box)->Renderer()))
        {
          INFO("text " << Catch::Detail::stringify(Downcast<web::Text>(*tree.GeneratingNode(box)).Data()));
          CHECK(text->Content() == renderer->Text());
          ++checked;
        }
        return;
      }
      if (auto *element = DynamicDowncast<ElementBox>(box))
      {
        for (auto *child = element->FirstChild(); child; child = child->NextSibling())
        {
          self(*child);
        }
      }
    };
    check(tree.Root());
    CHECK(checked >= 16);
  }

  TEST_CASE("BlockLayout: lines of text", "[Layout][BlockLayout]")
  {
    ResolverFixture fixture {
      AhemDocument(u8"", u8R"html(<div id=a style="width: 50px">xx xxx xxxx</div>)html")};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);

    CHECK(DumpFragmentTree(LayoutBoxTree(tree, BlockLayoutViewportSize), tree)
          == u8"(initial containing block) at (0,0) size 800x600\n"
             u8"  html at (0,0) size 800x30\n"
             u8"    body at (0,0) size 800x30\n"
             u8"      div#a at (0,0) size 50x30\n"
             u8"        line at (0,0) size 50x10\n"
             u8"          \"xx\" at (0,0) size 20x10\n"
             u8"        line at (0,10) size 50x10\n"
             u8"          \"xxx\" at (0,10) size 30x10\n"
             u8"        line at (0,20) size 50x10\n"
             u8"          \"xxxx\" at (0,20) size 40x10\n");
  }

  TEST_CASE("BlockLayout: text matches the render tree", "[Layout][BlockLayout]")
  {
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"p { width: 95px } .c { text-align: center } .r { text-align: right }",
      u8R"html(<p>xxx xx xxxx x xxxxx xx</p><p class=c>xxx xx xxxx x xxxxx xx</p><p class=r>xx xxxxx x</p>)html"
      u8R"html(<div style="line-height: 30px; padding: 3px; border: 2px solid">xx<br>xx<br><br>x</div>)html"
      u8R"html(<div style="white-space: pre">a  b
 c</div>)html"
      u8R"html(<div>x<span style="font-size: 20px">x</span>x <span style="font-size: 5px">xx</span></div>)html"));
  }

  TEST_CASE("BlockLayout: text spacing and indentation match the render tree", "[Layout][BlockLayout]")
  {
    CAPTURE(1);
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"p { width: 95px }",
      u8R"html(<p style="text-indent: 15px">xxx xx xxxx x xxxxx</p><p style="text-indent: 20%">xx xx xx xx</p>)html"
      u8R"html(<p style="text-indent: -10px; padding-left: 10px">xx xxx xxx</p>)html"
      u8R"html(<p style="text-indent: 10px each-line">xx<br>xx xx xx xx</p>)html"
      u8R"html(<p style="text-indent: 10px hanging">xx xxx xxx xx</p>)html"
      u8R"html(<p style="direction: rtl; text-indent: 12px">xx xxx xxx</p>)html"));
    CAPTURE(2);
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"p { width: 95px }",
      u8R"html(<p style="letter-spacing: 3px">xx xxx xxxx</p><p style="word-spacing: 7px">xx xxx xx x</p>)html"
      u8R"html(<p style="letter-spacing: -1px">xxx xxx xxxx</p><p style="word-spacing: 50%">x xx xxx</p>)html"
      u8R"html(<p><span style="letter-spacing: 4px">xx</span>xx <span style="word-spacing: 5px">x x</span></p>)html"));
    CAPTURE(3);
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"p { width: 95px }",
      u8R"html(<p style="text-align: justify">xx x xxx xx xxx x xx xxxx</p>)html"
      u8R"html(<p style="text-align: justify; text-align-last: justify">xx x xxx xx x</p>)html"
      u8R"html(<p style="text-align: justify; text-justify: inter-character">xx x xxx xx xxx x</p>)html"
      u8R"html(<p style="text-align: start; text-align-last: end">xx x xxx xx xxx</p>)html"
      u8R"html(<p style="text-align: justify">xx <span style="padding: 0 3px">x xx</span> xxx xx x</p>)html"));
    CAPTURE(4);
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"p { width: 55px }",
      u8R"html(<p style="word-break: break-all">xxxxxxxxxxxx xx</p><p style="overflow-wrap: anywhere">xxxxxxxxx xx</p>)html"
      u8R"html(<p style="overflow-wrap: break-word">xxxxxxxxx xx</p><p style="word-break: keep-all">xx-xx xx</p>)html"
      u8R"html(<p style="line-break: anywhere">xxxxxxxx x</p><div style="width: min-content; overflow-wrap: anywhere">)html"
      u8R"html(xxxxxx</div><div style="width: min-content; word-break: break-all">xx xxx</div>)html"));
    CAPTURE(5);
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"p { width: 75px }",
      u8R"html(<p style="hyphens: manual">xxx&shy;xxx&shy;xxx xx</p><p style="hyphens: none">xxx&shy;xxx&shy;xxx</p>)html"
      u8R"html(<p style="hyphens: manual; hyphenate-character: '=='">xxx&shy;xxxxx&shy;xx</p>)html"));
    CAPTURE(6);
    CheckBlockLayoutMatchesRenderTree(
      AhemDocument(u8"div { white-space: pre }",
                   u8"<div>x\tx\txx\tx</div><div style=\"tab-size: 3\">x\tx\txx</div><div style=\"tab-size: "
                   u8"25px\">x\txx\tx</div>"
                   u8"<div style=\"white-space: pre-wrap; width: 45px\">xx  xx   xx    x</div>"
                   u8"<div style=\"white-space: pre-line; width: 45px\">xx  xx\nxx    x</div>"
                   u8"<div style=\"white-space: break-spaces; width: 45px\">xx  xx   xx    x</div>"
                   u8"<div style=\"white-space: nowrap; width: 25px\">xx xx xx</div>"
                   u8"<div style=\"white-space-collapse: preserve-breaks\">xx  xx\nxx</div>"
                   u8"<div style=\"white-space: preserve-spaces; width: 45px\">xx  xx \n\t xx  \n  x</div>"
                   u8"<div style=\"white-space: preserve-spaces nowrap; width: 45px\">\txx\nxx  x</div>"));
    CAPTURE(7);
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"",
      u8R"html(<p>xx <span style="unicode-bidi: bidi-override; direction: rtl">abc de</span> xx</p>)html"
      u8R"html(<p>xx <span style="unicode-bidi: isolate; direction: rtl">ab c</span> x <bdo dir=rtl>xy z</bdo></p>)html"
      u8R"html(<p dir=rtl>xx <span style="unicode-bidi: embed; direction: ltr">ab c</span> x</p>)html"
      u8R"html(<p style="unicode-bidi: plaintext">xx yy</p><p dir=auto>xx</p>)html"
      u8R"html(<p>ab <span style="unicode-bidi: isolate-override; direction: rtl">cd ef</span></p>)html"));
    CAPTURE(8);
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"p { width: 95px }",
      u8R"html(<p style="text-transform: uppercase; letter-spacing: 2px">xx xx</p>)html"
      u8R"html(<p style="font-size: 13px; line-height: 1.7">xx xx xx xx xx xx</p>)html"
      u8R"html(<p style="line-height: 5px">xx <span style="font-size: 20px">x</span> xx</p>)html"
      u8R"html(<p>x<span style="vertical-align: super">x</span><span style="vertical-align: sub">x</span>)html"
      u8R"html(<span style="vertical-align: 5px">x</span><span style="vertical-align: text-top; font-size: 5px">x</span>)html"
      u8R"html(<span style="vertical-align: text-bottom; font-size: 5px">x</span><span style="vertical-align: middle; )html"
      u8R"html(font-size: 5px">x</span><span style="vertical-align: -30%">x</span></p>)html"
      u8R"html(<p style="word-spacing: 3px; text-align: center">x x</p><p style="text-align: match-parent">x</p>)html"));
  }

  TEST_CASE("BlockLayout: line breaks and word break opportunities match the render tree",
            "[Layout][BlockLayout]")
  {
    // `<wbr>` lets a line break inside a word; `<br>` and `<wbr>` in flow stay inline.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"p { width: 55px }",
      u8R"html(<p>xxxx<wbr>xxxx<wbr>xx</p><p style="white-space: nowrap">xx<wbr>xx</p><p><span>xxx<wbr></span>xxxxx</p><p>xxxx<br style="display: block; float: left">xx<wbr style="clear: both; display: block">xxxxxx</p>)html"
      u8R"html(<div style="width: 300px"><div style="float: left; width: 10px; height: 35px"></div>xx<br )html"
      u8R"html(style="float: left">xx<wbr style="clear: both">xx<br style="clear: both">xx</div>)html"));
  }

  TEST_CASE("BlockLayout: first lines match the render tree", "[Layout][BlockLayout]")
  {
    CAPTURE(1);
    CheckBlockLayoutMatchesRenderTree(
      AhemDocument(u8"p { width: 95px } p::first-line { font-size: 20px; letter-spacing: 2px } "
                   u8".w::first-line { word-spacing: 9px }",
                   u8R"html(<p>xx xxx xx xxxx x xx</p><p class=w>x <span id=s>xx x</span> xx x xx</p>)html"
                   u8R"html(<p>xx<br>xx xx</p><p class=w>x <span>xx x</span> xx x xx</p>)html"));
    CAPTURE(2);
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"div::first-line { font-size: 15px; line-height: 30px }",
      u8R"html(<div>xx <div>yy yy</div> zz</div><div><div><p>nested xx</p></div>after</div>)html"
      u8R"html(<div style="width: 60px">xx <span style="font-size: 30px">x</span> xx xx</div><ul><li>xx xx</li></ul>)html"
      u8R"html(<div style="display: inline-block">xx<br>xx</div><div><span style="display: inline-block">ib</span> x</div>)html"));
  }

  TEST_CASE("BlockLayout: first letters match the render tree", "[Layout][BlockLayout]")
  {
    CAPTURE(1);
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"p { width: 95px } p::first-letter { font-size: 20px; padding: 2px; margin-right: 3px } .u { "
      u8"text-transform: uppercase } .u::first-letter { text-transform: none } .r::first-letter { position: "
      u8"relative; left: 9px }",
      u8R"html(<p>xx xxx xx xxxx</p><p>"(x)" xx xx</p><p><span id=s>xx</span> xx</p><p>x</p>)html"
      u8R"html(<p> <em>xxx</em></p><div><p>nested xx</p></div><p><img style="width: 5px; height: 5px">xx</p>)html"
      u8R"html(<p class=u>ab cd</p><p class=r>xx xx</p><p><span style="display: inline-block">ib</span> xx</p>)html"));
    CAPTURE(2);
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"p { width: 95px } p::first-letter { float: left; font-size: 30px; line-height: 1 }"
      u8" .t::first-letter { text-transform: uppercase } .c { text-transform: capitalize }"
      u8" li::first-letter { color: red; font-size: 15px } .g::first-line { font-size: 15px }",
      u8R"html(<p>xx xxx xx xxxx xx xxx</p><p class=t>ab cd</p><p class="c">ab cd</p><ul><li>xx xx</li><li style="list-style-position: inside">xx</li></ul><p dir=rtl>xx xxx xx</p><p class=g>xx xxx xx xxxx</p>)html"));
    CAPTURE(4);
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"p { width: 95px; line-height: 12px } .a::first-letter { initial-letter: 2 } .b::first-letter { "
      u8"initial-letter: 3 2 } .c::first-letter { initial-letter: 2 1 }",
      u8R"html(<p class=a>xx xxx xx xxxx xx xxx</p><p class=b>xx xxx xx xxxx xx xxx xx</p>)html"
      u8R"html(<p class=c>xx xxx xx xxxx xx</p><p class=a dir=rtl>xx xxx xx xxxx</p>)html"));
    CAPTURE(3);
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"div::first-letter { font-size: 25px; padding-left: 3px } div::before { content: 'yy ' }",
      u8R"html(<div>xx xx</div><div style="display: inline-block">ib xx</div>)html"
      u8R"html(<div style="display: flex">flex</div><table><tr><td><div>cell</div></td></tr></table>)html"
      u8R"html(<div><div style="display: flex">x</div>after</div>)html"));
    // A block with a first letter of its own takes it, rather than its container.
    CAPTURE(5);
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"div::first-letter { font-size: 25px; padding-left: 3px }", u8"<div><div>inner</div>outer</div>"));
  }

  TEST_CASE("BlockLayout: text wrapping and hanging punctuation match the render tree",
            "[Layout][BlockLayout]")
  {
    // Balanced, pretty and stable wrapping, the white space longhands, hanging punctuation, emphasis marks,
    // decoration offsets and text box edges.
    CAPTURE(1);
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"p { width: 95px }",
      u8R"html(<p style="text-wrap: balance">xx xxx xx xxxx xx xxx xx x</p><p style="text-wrap: pretty">xx xxx xx xxxx xx xxx xx x</p>)html"
      u8R"html(<p style="text-wrap: stable">xx xxx xx xxxx xx</p><p style="text-wrap-mode: nowrap">xx xxx xx xxxx</p>)html"
      u8R"html(<p style="white-space-collapse: preserve; text-wrap-mode: wrap">xx  xxx  xx  xxxx</p>)html"
      u8R"html(<p style="white-space-collapse: preserve-spaces">xx  xxx
xx</p><p style="white-space-collapse: break-spaces">xx  xxx   xx    xxxx</p>)html"));
    CAPTURE(2);
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"p { width: 95px }",
      u8R"html(<p style="hanging-punctuation: first">"xx xxx xx xxxx"</p><p style="hanging-punctuation: last">"xx xxx xx xxxx."</p>)html"
      u8R"html(<p style="hanging-punctuation: allow-end; text-align: right">xx xxx, xx xxx, xx.</p>)html"
      u8R"html(<p style="hanging-punctuation: force-end">xx xxx. xx xxx. xx.</p>)html"));
    CAPTURE(3);
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"p { width: 95px }",
      u8R"html(<p style="text-emphasis: filled circle">xx xxx xx</p><p style="text-emphasis: open dot; text-emphasis-position: under right">xx xxx xx</p>)html"
      u8R"html(<p style="text-decoration: underline; text-underline-offset: 6px; text-decoration-thickness: 4px">xx xxx</p>)html"
      u8R"html(<p style="text-decoration: underline; text-underline-position: under">xx xxx</p>)html"
      u8R"html(<p style="text-spacing-trim: trim-start">xx xxx</p><p style="text-autospace: no-autospace">xx xxx</p>)html"
      u8R"html(<p style="text-indent: 5px; text-align: justify; text-justify: inter-word">xx xxx xx xxxx xx</p>)html"
      u8R"html(<p style="line-height: 25px; text-box-edge: cap alphabetic">xx xxx</p>)html"));
  }

  TEST_CASE("BlockLayout: text overflow matches the render tree", "[Layout][BlockLayout]")
  {
    // Text cut off where it overflows its line, for an ellipsis or a string of its own.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"p { width: 55px; overflow: hidden; white-space: nowrap; text-overflow: ellipsis }",
      u8R"html(<p>xx xxx xx xxxx</p><p>xx <span id=s style="padding: 2px">xxx xx</span> xxxx</p><p dir=rtl>xx xxx xx xxxx</p>)html"
      u8R"html(<p style="text-overflow: '--'">xx xxx xx xxxx</p><p>xxx</p>)html"));
  }

  TEST_CASE("BlockLayout: text box trimming matches the render tree", "[Layout][BlockLayout][css-inline-3]")
  {
    // A block's first and last formatted lines are trimmed to their text's edges, through the blocks they're
    // in, unless border or padding comes between, but not inside inline blocks; trimming the last line inside
    // a block lays its container out again.
    CAPTURE(1);
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"p { width: 55px; line-height: 30px; margin: 0 } .s { text-box-trim: trim-start } .e { "
      u8"text-box-trim: trim-end } .b { text-box: trim-both cap alphabetic }",
      u8R"html(<p class=s>xx xxx xx</p><p class=e>xx xxx xx</p><p class=b>xx xxx xx</p>)html"
      u8R"html(<div class=b style="line-height: 30px"><p>xx xxx</p><p>xx xxx</p></div><div class=s style="line-height: 30px; width: 55px">xx <span style="display: inline-block">ib xx</span></div>)html"
      u8R"html(<p class=b style="text-box-edge: ex">xx</p><p style="text-box: trim-both text">xx</p>)html"));
    CAPTURE(2);
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"div { width: 55px; line-height: 30px } p { margin: 0 } .b { text-box: trim-both cap alphabetic }",
      u8R"html(<div class=b><p style="padding-top: 3px">xx</p><p style="border-bottom: 2px solid">xx</p></div>)html"
      u8R"html(<div class=b><p></p><div><p>xx xxx</p></div><p>xx</p><div></div></div>)html"
      u8R"html(<div class=b>xx <span><div>block</div></span> yy</div>)html"
      u8R"html(<div class=b><p>xx</p><p>xx <span style="float: left; width: 10px; height: 25px"></span>xx</p></div>)html"
      u8R"html(<div class=b><span style="display: inline-block">ib<br>ib</span></div>)html"
      u8R"html(<div class=b><div class=b>xx</div><p>yy</p></div><div class=b style="padding-top: 2px">xx</div>)html"
      u8R"html(<div style="text-box-trim: trim-start"><div style="text-box-trim: trim-end">xx<br>xx</div></div>)html"
      u8R"html(<div style="text-box-trim: trim-end"><p>xx</p><p style="text-box-trim: trim-start">xx<br>xx</p></div>)html"));
    CAPTURE(3);
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"div { height: 60px; line-height: 30px; text-box: trim-both cap alphabetic } p { margin: 0 }",
      u8R"html(<div style="writing-mode: vertical-rl">xx xxx</div><div style="writing-mode: vertical-lr">xx xxx</div>)html"
      u8R"html(<div style="writing-mode: sideways-lr">xx xxx</div><div style="writing-mode: vertical-rl"><p>xx</p><p>yy</p></div>)html"
      u8R"html(<p style="text-box: trim-both ideographic; line-height: 30px">xx</p><p style="text-box: trim-both cap; line-height: 30px">xx</p>)html"));
  }

  TEST_CASE("BlockLayout: text box trimming keeps the first line trimmed when a block ends the last",
            "[Layout][BlockLayout][css-inline-3]")
  {
    // The first line's start and the end of the block on the last line are trimmed; the render tree, laying
    // the block out again for the last line, leaves the first untrimmed (see KNOWN-ISSUES.md).
    ResolverFixture fixture {
      AhemDocument(u8"div { width: 55px; line-height: 30px } .b { text-box: trim-both cap alphabetic }",
                   u8R"html(<div class=b>xx<span><div>block</div></span></div>)html")};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);

    CHECK(DumpFragmentTree(LayoutBoxTree(tree, BlockLayoutViewportSize), tree)
          == u8"(initial containing block) at (0,0) size 800x600\n"
             u8"  html at (0,0) size 800x38\n"
             u8"    body at (0,0) size 800x38\n"
             u8"      div at (0,0) size 55x38\n"
             u8"        line at (0,0) size 55x20\n"
             u8"          \"xx\" at (0,0) size 20x10\n"
             u8"          span at (20,0) size 0x10\n"
             u8"        line at (0,20) size 55x18\n"
             u8"          span at (0,20) size 55x18\n"
             u8"        line at (0,38) size 55x0\n"
             u8"          span at (0,38) size 0x0\n"
             u8"        div at (0,20) size 55x18\n"
             u8"          line at (0,0) size 55x18\n"
             u8"            \"block\" at (0,10) size 50x10\n");
  }

  TEST_CASE("BlockLayout: inline boxes match the render tree", "[Layout][BlockLayout]")
  {
    CheckBlockLayoutMatchesRenderTree(
      AhemDocument(u8"span { padding: 0 5px; border: 2px solid; margin: 0 3px }",
                   u8R"html(<div>aa <span id=a>bb cc</span> dd</div>)html"
                   u8R"html(<div style="width: 60px">aa <span id=b>bb cc dd ee</span> ff</div>)html"
                   u8R"html(<div>x<span id=c><span id=d style="padding: 4px">yy</span></span>z</div>)html"
                   u8R"html(<div>x<span id=e style="padding: 10%"></span></div>)html"));
  }

  TEST_CASE("BlockLayout: inline-blocks match the render tree",
            "[Layout][BlockLayout][css2:inlineblock-width]")
  {
    // An inline-block shrinks to fit and sits on its line by its last line's baseline, or its bottom margin
    // edge if it has no line or its overflow isn't visible.
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"section { width: 150px; margin-bottom: 10px } .ib { display: inline-block; border: 1px solid; "
      u8"padding: 2px }",
      u8R"html(<section>xx <span class=ib>yy yy</span> zz</section>)html"
      u8R"html(<section>xx <span class=ib style="width: 40px; height: 30px; margin: 3px auto 5px"></span> zz</section>)html"
      u8R"html(<section>x <span class=ib>yy<br>yy yy</span> z <span class=ib style="font-size: 20px">w</span></section>)html"
      u8R"html(<section>xx <span class=ib style="overflow: hidden">yy<br>yy</span> zz</section>)html"
      u8R"html(<section>xx <span class=ib><div>aa</div><div style="margin-bottom: 4px">bb</div></span> zz</section>)html"
      u8R"html(<section>xx <span class=ib><div style="height: 12px; overflow: hidden; margin-bottom: 2px"></div></span></section>)html"
      u8R"html(<section>xxxx xxxx <span class=ib style="width: 100px">yy</span> <span id=s>zz</span></section>)html"
      u8R"html(<section><div style="float: left"><span class=ib>yyy</span> <span class=ib>yy yy</span></div></section>)html"
      u8R"html(<section>xx <span class=ib>yy <b style="float: right; width: 15px">f</b>yy</span></section>)html"));
  }

  TEST_CASE("BlockLayout: an inline-block takes its baseline from a scrolling fieldset in it",
            "[Layout][BlockLayout][html:the-fieldset-and-legend-elements][html-fieldsets]")
  {
    // The render tree doesn't, if the fieldset has a vertical scrollbar (KNOWN-ISSUES.md).
    ResolverFixture fixture {
      u8R"html(<!DOCTYPE html><style>body { margin: 0; font: 16px/20px "Liberation Sans" } fi)html"
      u8R"html(eldset, legend { margin: 0; padding: 0; border: 0 }</style>x<div style="displa)html"
      u8R"html(y: inline-block"><fieldset style="overflow: scroll">y</fieldset></div>)html"};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);
    auto dump = DumpFragmentTree(LayoutBoxTree(tree, BlockLayoutViewportSize), tree);
    INFO(reinterpret_cast<const char *>(dump.c_str()));
    CHECK(dump.find(u8"\"x\" at (0,1) size") != utf8_string::npos);
  }

  TEST_CASE("BlockLayout: containing blocks of inline boxes over several lines",
            "[Layout][BlockLayout][CSS2:visudet:containing-block-details]")
  {
    // They go from the inline box's start on its first line to its end on its last one, in its own direction.
    CheckBlockLayoutScenes(
      u8R"html(.c { width: 40px; height: 30px } span { position: relative } .a { position: )html"
      u8R"html(absolute; width: 5px; height: 5px })html",
      {u8R"html(<div class=c>a<span>bb cc dd<b class=a style="top: 0; left: 0"></b>)html"
       u8R"html(<b class=a style="bottom: 0; right: 0"></b>)html"
       u8R"html(<b class=a style="width: 50%; height: 100%; left: 0; top: 0"></b></span></div>)html"
       u8R"html(<div class=c dir=rtl>a<span>bb cc dd<b class=a style="top: 0; right: 0"></b>)html"
       u8R"html(<b class=a style="bottom: 0; left: 0"></b></span></div>)html"});
    CheckBlockLayoutScenes(
      u8R"html(.c { width: 30px; height: 40px; writing-mode: vertical-lr } span { position: )html"
      u8R"html(relative } .a { position: absolute; width: 5px; height: 5px })html",
      {u8R"html(<div class=c>a<span>bb cc dd<b class=a style="top: 0; left: 0"></b>)html"
       u8R"html(<b class=a style="bottom: 0; right: 0"></b></span></div><div class=c dir=rtl>a)html"
       u8R"html(<span>bb cc dd<b class=a style="bottom: 0; left: 0"></b>)html"
       u8R"html(<b class=a style="top: 0; right: 0"></b></span></div>)html"});
    CheckBlockLayoutScenes(
      u8R"html(.c { width: 30px; height: 40px; writing-mode: vertical-rl } span { position: )html"
      u8R"html(relative } .a { position: absolute; width: 5px; height: 5px })html",
      {u8R"html(<div class=c>a<span>bb cc dd<b class=a style="top: 0; right: 0"></b>)html"
       u8R"html(<b class=a style="bottom: 0; left: 0"></b></span></div><div class=c dir=rtl>a)html"
       u8R"html(<span>bb cc dd<b class=a style="bottom: 0; right: 0"></b>)html"
       u8R"html(<b class=a style="top: 0; left: 0"></b></span></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.c { width: 30px; height: 40px; writing-mode: sideways-lr } span { position: )html"
      u8R"html(relative } .a { position: absolute; width: 5px; height: 5px })html",
      {u8R"html(<div class=c>a<span>bb cc dd<b class=a rect="0 25 5 5" style="bottom: 0; left: 0">)html"
       u8R"html(</b><b class=a rect="25 20 5 5" style="top: 0; right: 0"></b></span></div>)html"});
  }

  TEST_CASE("BlockLayout: blocks in inline boxes are laid out as blocks",
            "[Layout][BlockLayout][CSS2:visuren:anonymous-block-level]")
  {
    // With the lines around them, they're laid out as if the inline box weren't there: floats, clearance,
    // margins, positions and all.
    constexpr auto style = utf8_stringview {
      u8R"css(i { font-style: normal } .f { float: left; width: 50px; height: 30px } .r { float: right; width: 50px; )css"
      u8R"css(height: 30px } .a { position: absolute; width: 5px; height: 5px })css"};
    auto container = GENERATE(
      as<utf8_string> {}, u8R"html(<div>@</div>)html", u8R"html(<div style="padding: 3px 0">@</div>)html",
      u8R"html(<div style="margin: 7px 0 4px">@</div>zz)html",
      u8R"html(<div dir=rtl style="margin-trim: block-start block-end">@</div>zz)html");
    auto content = GENERATE(
      as<utf8_string> {},
      u8R"html(<i>aa</i><div class=f></div><div style="clear: left"><i>bb</i></div><i>cc</i>)html",
      u8R"html(<i>aa</i><div class=f></div><div style="overflow: hidden"><i>bb</i></div><i>cc</i>)html",
      u8R"html(<i>aa</i><div class=f></div><div style="overflow: hidden; width: 780px"><i>bb</i>)html"
      u8R"html(</div><i>cc</i>)html",
      u8R"html(<i>aa</i><div class=f></div><div style="display: table; width: 100%"><i>bb</i></div>)html"
      u8R"html(<i>cc</i>)html",
      u8R"html(<div style="margin-top: 20px"></div><div style="margin-top: 100px"></div><i>text</i>)html",
      u8R"html(<i>aa</i><div style="margin: 10px 0 20px"></div><i>bb</i>)html",
      u8R"html(<i>aa</i><div style="margin: 10px 0 20px"></div><div style="margin: 15px 0 5px"><i>x)html"
      u8R"html(</i></div><i>bb</i>)html",
      u8R"html(<div style="margin: -10px 0 20px"></div><div style="margin: 15px 0 5px"><i>x</i>)html"
      u8R"html(</div><i>bb</i>)html",
      u8R"html(<div style="margin: 10px 0"></div>)html",
      u8R"html(<div style="margin: 10px 0"></div><div class=f></div>)html",
      u8R"html(<i>aa</i><div class=f></div><div style="clear: left; margin: 5px 0"></div><i>cc</i>)html",
      u8R"html(<i>aa</i><div class=f></div><div style="clear: left; margin: 50px 0"><i>bb</i></div>)html"
      u8R"html(<i>cc</i>)html",
      u8R"html(<i>aa</i><div class=f></div><div style="margin: 5px 0"><i>bb</i></div><i>cc</i>)html",
      u8R"html(<i>aa</i><div style="margin: 5px 0"><div class=f></div><i>bb</i></div><i>cc</i>)html",
      u8R"html(<div style="margin: 5px 0"><div class=f></div></div><i>cc</i>)html",
      u8R"html(<i>aa</i><div style="margin: 10px 0"></div><div class=f></div><i>bb</i>)html",
      u8R"html(<div style="margin: 10px 0"><i>x</i></div><div class=f></div><i>bb</i>)html",
      u8R"html(<div style="margin: 10px 0"><i>x</i></div><div class=f></div>)html"
      u8R"html(<div style="margin: 20px 0"><i>bb</i></div>)html",
      u8R"html(<div style="margin: 10px 0"><i>x</i></div><div class=a></div><i>bb</i>)html",
      u8R"html(<div style="margin: 10px 0"><i>x</i></div><div class=a></div>)html"
      u8R"html(<div style="margin: 20px 0"><i>bb</i></div>)html",
      u8R"html(<div style="margin: 10px 0"></div><div class=a></div><div style="margin: 20px 0">)html"
      u8R"html(<i>bb</i></div>)html",
      u8R"html(<div class=f></div><div style="margin: 10px 0; overflow: hidden; width: 780px"><i>x)html"
      u8R"html(</i></div><i>bb</i>)html",
      u8R"html(<div class=f></div><div class=r></div><div style="margin: 10px 0; overflow: hidden">)html"
      u8R"html(<i>x</i></div><i>bb</i>)html",
      u8R"html(<div style="margin: 10px 0"><i>x</i></div>)html",
      u8R"html(<i>aa</i><div style="margin: 10px 0"><i>x</i></div>)html",
      u8R"html(<div style="margin: 10px 0"><div style="margin: 20px 0"></div></div><i>aa</i>)html",
      u8R"html(<div style="margin: 10px 0; padding: 1px"><div style="margin: 20px 0"></div></div>)html"
      u8R"html(<i>aa</i>)html",
      u8R"html(<i>aa</i><div style="margin: 10px 0 -5px"><i>x</i></div><i>aa</i>)html",
      u8R"html(<i>aa</i><div style="margin: -5px 0 -5px"><i>x</i></div><i>aa</i>)html",
      u8R"html(<i>aa</i><div style="margin: 0 auto; width: 100px"><i>x</i></div><i>aa</i>)html",
      u8R"html(<i>aa</i><div style="width: 50%; aspect-ratio: 2; max-height: min-content"><i>x</i>)html"
      u8R"html(</div><i>aa</i>)html");
    auto cut = container.find(u8'@');
    auto rects = [&](utf8_stringview start, utf8_stringview end)
    {
      auto body = container.substr(0, cut) + utf8_string(start) + content + utf8_string(end)
                  + container.substr(cut + 1);
      ResolverFixture fixture {BlockLayoutScene(style, body, NoQuirksDoctype)};
      List<utf8_string> rects;
      for (const auto &[element, rect] : BlockLayoutElementRects(*fixture.Document))
      {
        if (!element->HasAttribute(u8"inline"))
        {
          rects.push_back(rect);
        }
      }
      return rects;
    };
    CAPTURE(container, content);
    CHECK(rects(u8"<span inline>", u8"</span>") == rects(u8"", u8""));
  }

  TEST_CASE("BlockLayout: blocks in inline boxes match the render tree",
            "[Layout][BlockLayout][CSS2:visuren:anonymous-block-level]")
  {
    // Beside and below floats, their margins collapsing with each other's and their container's.
    CheckBlockLayoutScenes(
      u8"",
      {u8R"html(<div id=c><span>aa<div id=f style="float: left; width: 50px; height: 30px"></div>)html"
       u8R"html(<div id=b style="clear: left">bb</div>cc</span></div>)html",
       u8R"html(<div id=c><span>aa<div id=f style="float: left; width: 50px; height: 30px"></div>)html"
       u8R"html(<div id=b style="overflow: hidden">bb</div>cc</span></div>)html",
       u8R"html(<div id=c><span>aa<div id=f style="float: left; width: 50px; height: 30px"></div>)html"
       u8R"html(<div id=b style="overflow: hidden; width: 780px">bb</div>cc</span></div>)html",
       u8R"html(<div id=c><span>aa<div id=f style="float: left; width: 50px; height: 30px"></div>)html"
       u8R"html(<div id=b style="display: table; width: 100%">bb</div>cc</span></div>)html",
       u8R"html(<div id=c><span><div id=a style="margin-top: 20px"></div>)html"
       u8R"html(<div id=b style="margin-top: 100px"></div>text</span></div>)html",
       u8R"html(<div id=c style="padding-top: 1px"><span><div id=a style="margin-top: 20px"></div>)html"
       u8R"html(<div id=b style="margin-top: 100px"></div>text</span></div>)html",
       u8R"html(<div id=c><span>aa<div id=a style="margin: 10px 0 20px"></div>bb</span></div>)html",
       u8R"html(<div id=c><span>aa<div id=a style="margin: 10px 0 20px"></div>)html"
       u8R"html(<div id=b style="margin: 15px 0 5px">x</div>bb</span></div>)html",
       u8R"html(<div id=c><span><div id=a style="margin: -10px 0 20px"></div>)html"
       u8R"html(<div id=b style="margin: 15px 0 5px">x</div>bb</span></div>)html",
       u8R"html(<div id=p><div id=c><span><div id=a style="margin: 10px 0"></div></span></div>)html"
       u8R"html(</div>tt)html",
       u8R"html(<div id=p><div id=c><span><div id=a style="margin: 10px 0"></div>)html"
       u8R"html(<div id=f style="float: left; width: 50px; height: 30px"></div></span></div></div>tt)html",
       u8R"html(<div id=c><span>aa<div id=f style="float: left; width: 50px; height: 30px"></div>)html"
       u8R"html(<div id=b style="clear: left; margin: 5px 0"></div>cc</span></div>)html",
       u8R"html(<div id=c><span>aa<div id=f style="float: left; width: 50px; height: 30px"></div>)html"
       u8R"html(<div id=b style="clear: left; margin: 50px 0">bb</div>cc</span></div>)html",
       u8R"html(<div id=c><span>aa<div id=b style="margin: 5px 0">)html"
       u8R"html(<div id=f style="float: left; width: 50px; height: 30px"></div>bb</div>cc</span>)html"
       u8R"html(</div>)html",
       u8R"html(<div id=c><span><div id=b style="margin: 5px 0">)html"
       u8R"html(<div id=f style="float: left; width: 50px; height: 30px"></div></div>cc</span></div>)html"});
    CheckBlockLayoutScenes(
      u8"body { margin: 0 }",
      {u8R"html(text <div id=o style="display: inline-block; width: 100px">content<span>)html"
       u8R"html(<div id=d style="border: 3px solid; height: 20px"></div></span></div>)html",
       u8R"html(<span id=s style="border: 5px solid blue; border-left: none; border-right: none; )html"
       u8R"html(padding-right: 10px"><span id=b style="display: block">x</span></span>)html",
       u8R"html(<div style="width: 100px"><span dir=rtl><span id=b style="display: block; height: )html"
       u8R"html(20px; width: 80px; margin: 10px; border: 5px solid"></span></span></div>)html",
       u8R"html(<div><span><div id=a style="margin-top: 20px"></div>)html"
       u8R"html(<div id=b style="margin-top: 100px"></div>text</span></div>)html",
       u8R"html(<div style="border: 1px solid"><span><div id=a style="margin-top: 20px"></div>)html"
       u8R"html(<div id=b style="margin-top: 100px"></div>text</span></div>)html",
       u8R"html(<div><div id=a style="margin-top: 20px"></div><div id=b style="margin-top: 100px">)html"
       u8R"html(</div>text</div>)html"});
    CheckBlockLayoutScenes(
      u8"body { margin: 0; direction: rtl }",
      {u8R"html(<span id=s style="border: 5px solid blue; border-left: none; border-right: none; )html"
       u8R"html(padding-right: 10px"><span id=b style="display: block">x</span></span>)html",
       u8R"html(<span id=s style="border: 5px solid blue; border-left: none; border-right: none; )html"
       u8R"html(padding-left: 10px"><span id=b style="display: block">x</span></span>)html"});
    CheckBlockLayoutRects(
      u8"",
      {u8R"html(<div id=c rect="0 0 800 40"><span>aa<div id=f rect="0 0 50 30" style="float: left; )html"
       u8R"html(width: 50px; height: 30px"></div><div id=b rect="0 15 800 10" style="margin: 5px )html"
       u8R"html(0">bb</div>cc</span></div>)html"});
    CheckBlockLayoutRects(
      u8"body { margin: 0 }",
      {u8R"html(<div dir=rtl style="width: 100px"><span dir=ltr>)html"
       u8R"html(<span id=b rect="0 10 90 30" style="display: block; height: 20px; width: 80px; )html"
       u8R"html(margin: 10px; border: 5px solid"></span></span></div>)html"});
    // In columns, where lines pushed into the next one take the blocks after them along.
    CheckBlockLayoutScenes(
      u8".m { width: 300px; columns: 3; column-gap: 0 }",
      {u8R"html(<div id=n class=m><span id=c>Text <div id=d class=b style="height: 45px"></div>)html"
       u8R"html(<div id=e class=b style="height: 45px"></div>after)html"
       u8R"html(<div id=f class=b style="height: 45px"></div></span></div>)html",
       u8R"html(<div id=n class=m>Text <div id=d class=b style="height: 45px"></div>)html"
       u8R"html(<div id=e class=b style="height: 45px"></div>after)html"
       u8R"html(<div id=f class=b style="height: 45px"></div></div>)html"});
    CheckBlockLayoutScenes(
      u8".m { width: 300px; columns: 3; column-gap: 0; height: 52px; column-fill: auto }",
      {u8R"html(<div id=n class=m>Text <div id=d class=b style="height: 45px"></div>)html"
       u8R"html(<div id=e class=b style="height: 45px"></div>after)html"
       u8R"html(<div id=f class=b style="height: 45px"></div></div>)html"});
    CheckBlockLayoutScenes(
      u8R"html(.m { width: 300px; columns: 3; column-gap: 0; height: 52px; column-fill: auto; )html"
      u8R"html(orphans: 1; widows: 1 })html",
      {u8R"html(<div id=n class=m>a<br>a<br>a<br>a<br>a<br>a<div id=f class=b style="height: 20px">)html"
       u8R"html(</div>zz</div>)html",
       u8R"html(<div id=n class=m>a<br>a<br>a<br>a<br>a<br>a<div id=f class=b style="height: 35px">x)html"
       u8R"html(<br>x<br>x</div>zz</div>)html"});
  }

  TEST_CASE("BlockLayout: first formatted lines", "[BlockLayout][css-pseudo-4:first-text-line]")
  {
    // The first block in the flow has its ancestors' first line, past floats and positioned boxes, whatever
    // formatting context it establishes.
    CheckBlockLayoutScenes(
      u8".l::first-line { font-size: 26px }",
      {u8R"html(<div class=l><i style="float:right">f</i><div id=a><span id=b>Text</span></div>)html"
       u8R"html(<div id=c><span id=d>Text</span></div></div>)html",
       u8R"html(<div class=l><i style="position:absolute">f</i><div id=a><div><span id=b>Text</span>)html"
       u8R"html(</div></div></div>)html",
       u8R"html(<div class=l><div style="overflow:hidden"><span id=b>Text</span></div></div>)html"
       u8R"html(<div class=l><div style="display:flow-root"><span id=c>Text</span></div></div>)html"
       u8R"html(<div class=l><div style="contain:paint"><span id=d>Text</span></div></div>)html",
       u8R"html(<div class=l><div style="columns:2"><span id=b>Text</span></div></div><div class=l>)html"
       u8R"html(<span style="display:contents"><div><span id=c>Text</span></div></span></div>)html"});
    // Nothing after something else in the flow does: text, inline and atomic inline-level boxes, tables, flex
    // and grid containers, empty blocks and inline boxes, or a block it's nested in that does.
    CheckBlockLayoutScenes(
      u8".l::first-line { font-size: 26px }",
      {u8R"html(<div class=l>ab<div><span id=b>Text</span></div></div><div class=l><i id=c>ab</i>)html"
       u8R"html(<div><span id=d>Text</span></div></div><div class=l><img width=10 height=10><div>)html"
       u8R"html(<span id=e>Text</span></div></div>)html",
       u8R"html(<div class=l><i style="display:inline-block">ab</i><div><span id=b>Text</span></div>)html"
       u8R"html(</div><div class=l><table><tr><td><span id=c>ab</span></table><div><span id=d>Text)html"
       u8R"html(</span></div></div>)html",
       u8R"html(<div class=l><div style="display:flex"><span id=b>ab</span></div><div>)html"
       u8R"html(<span id=c>Text</span></div></div><div class=l><div style="display:grid">)html"
       u8R"html(<span id=d>ab</span></div><div><span id=e>Text</span></div></div>)html",
       u8R"html(<div class=l><div></div><div><span id=b>Text</span></div></div><div class=l><i></i>)html"
       u8R"html(<div><span id=c>Text</span></div></div><div class=l><br><div><span id=d>Text</span>)html"
       u8R"html(</div></div>)html",
       u8R"html(<div class=l><div><span id=b>Text</span></div><div><div><span id=c>Text</span></div>)html"
       u8R"html(</div></div><div class=l><span style="display:contents">ab</span><div>)html"
       u8R"html(<span id=d>Text</span></div></div>)html",
       u8R"html(<div class=l style="display:list-item;list-style:inside '-'"><div><span id=b>Text)html"
       u8R"html(</span></div></div><div class=l style="display:list-item;list-style:inside none">)html"
       u8R"html(<div><span id=c>Text</span></div></div>)html",
       u8R"html(<span class=l style="display:inline-block" id=a>Text</span><div class=l>)html"
       u8R"html(<span style="display:inline-block" id=b>Text</span></div>)html"
       u8R"html(<div class=l style="display:flex"><span id=c>Text</span></div>)html"});
    CheckBlockLayoutScenes(
      u8".l::first-line { font-size: 26px } .b::before { content: 'ab' }",
      {u8R"html(<div class="l b"><div><span id=b>Text</span></div></div><div class=l><div class=b>)html"
       u8R"html(<p><span id=c>Text</span></p></div></div>)html"});
    CheckBlockLayoutRects(
      u8".l::first-line { font-size: 26px } .a::after { content: 'Text'; display: block }",
      {u8R"html(<div class="l a" id=a rect="0 0 800 36">Text</div>)html"
       u8R"html(<div class="l a" id=b rect="0 36 800 26"></div>)html"});
  }

  TEST_CASE("BlockLayout: boxes on first lines inherit from them",
            "[BlockLayout][css-pseudo-4:first-line-inheritance]")
  {
    // Through elements with display: contents, rubies and their bases, and the quotes and text of generated
    // content; and an inline box or one with display: contents whose own ::first-line can't apply.
    CheckBlockLayoutScenes(
      u8".l::first-line { font-size: 26px }",
      {u8R"html(<div class=l><span style="display:contents">Text <b id=a>Text</b></span> )html"
       u8R"html(<span id=b>Text</span></div>)html"});
    CheckBlockLayoutScenes(
      u8"*::first-line { font-size: 26px }",
      {u8R"html(<div><i id=a>Text</i> <span style="display:contents"><i id=b>Text</i></span></div>)html"});
    CheckBlockLayoutRects(
      u8".l::first-line { font-size: 26px }",
      {u8R"html(<div class=l><span style="display:contents;font-size:10px">Text )html"
       u8R"html(<b id=a rect="50 13 40 10">Text</b></span> <span id=b rect="116 0 104 26">Text)html"
       u8R"html(</span></div><div class=l><span style="display:contents;word-spacing:9px">)html"
       u8R"html(<b id=c rect="0 26 87 26">a b</b> a <i id=d rect="183 26 26 26">b</i></span></div>)html",
       u8R"html(<div class=l><ruby id=a rect="0 5 104 26">Text<rt id=b rect="0 0 104 5">a</rt>)html"
       u8R"html(</ruby> <span id=c rect="130 5 104 26">Text</span></div><div class=l><ruby>)html"
       u8R"html(<rb id=d rect="0 36 104 26">Text</rb><rt>a</rt></ruby></div><div>a )html"
       u8R"html(<ruby id=e rect="20 67 40 10">Text<rt>a</rt></ruby></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.l::first-line { font-size: 26px } .q::before { content: open-quote } .q::after { )html"
      u8R"html(content: close-quote 'ab' })html",
      {u8R"html(<div class=l><span class=q id=a rect="0 0 208 26">Text</span></div><div class="l q">)html"
       u8R"html(<span id=b rect="26 26 104 26">Text</span></div>)html"});
    // A list marker keeps its style, on the line's baseline.
    CheckBlockLayoutScenes(
      u8".l::first-line { font-size: 26px }",
      {u8R"html(<div class=l style="display:list-item;list-style:inside decimal"><span id=a>Text)html"
       u8R"html(</span><i id=b style="display:inline-block;width:9px;height:9px"></i></div>)html"
       u8R"html(<div id=c>Text</div>)html"});
    // Nested ones, from the outermost in.
    CheckBlockLayoutScenes(
      u8".o::first-line { font-size: 26px } .i::first-line { font-size: 2em }",
      {u8R"html(<div class=o><div class=i><span id=a>Text</span></div></div><div class=o><div>ab)html"
       u8R"html(</div><div class=i><span id=b>Text</span></div></div>)html"});
    CheckBlockLayoutScenes(
      u8R"html(.o::first-line { letter-spacing: 3px } .m::first-line { word-spacing: 9px } )html"
      u8R"html(.i::first-line { font-size: 26px })html",
      {u8R"html(<div class=o><div class=m><div class=i><span id=a>a b</span></div><div>)html"
       u8R"html(<span id=b>a b</span></div></div></div><div class=m><div><div class=i><span id=c>a b)html"
       u8R"html(</span></div></div></div>)html"});
  }

  TEST_CASE("BlockLayout: where a first letter is found",
            "[BlockLayout][css-pseudo-4:first-letter-application]")
  {
    // Past empty inline boxes and white space, and what isn't in the flow; and past an inside list marker,
    // even to the next block.
    CheckBlockLayoutScenes(
      u8".f::first-letter { font-size: 30px }",
      {u8R"html(<div class=f><div style="overflow:hidden"><span id=a>Text</span></div></div>)html"
       u8R"html(<div class=f><div style="display:flow-root"><span id=b>Text</span></div></div>)html"
       u8R"html(<div class=f><span style="display:contents"></span><b id=c>Text</b></div>)html"});
    CheckBlockLayoutRects(
      u8".f::first-letter { font-size: 30px }",
      {u8R"html(<div class=f><span></span><span id=a rect="0 16 60 10">Text</span></div>)html"
       u8R"html(<div class=f><b><i></i></b> <i id=b rect="0 46 60 10">Text</i></div><div class=f>)html"
       u8R"html(<i> </i><span id=c rect="0 76 60 10">Text</span></div>)html",
       u8R"html(<div class=f><i style="float:right">f</i><div><span id=a rect="0 16 60 10">Text)html"
       u8R"html(</span></div></div><div class=f><b></b><i style="position:absolute">f</i>)html"
       u8R"html(<span id=b rect="0 46 60 10">Text</span></div>)html",
       u8R"html(<div class=f style="display:list-item;list-style:inside '-'">)html"
       u8R"html(<span id=a rect="10 16 60 10">Text</span></div>)html"
       u8R"html(<div class=f style="display:list-item;list-style:inside '-'"><div>)html"
       u8R"html(<span id=b rect="0 56 60 10">Text</span></div></div>)html"
       u8R"html(<div class=f style="display:list-item;list-style:inside '-'"><b></b>)html"
       u8R"html(<span id=c rect="10 86 60 10">Text</span></div>)html",
       u8R"html(<div class=f><ruby><span id=a rect="0 21 60 10">Text</span><rt>a</rt></ruby></div>)html"
       u8R"html(<div class=f><ruby><rb></rb><rt>a</rt></ruby><span id=b rect="5 51 60 10">Text)html"
       u8R"html(</span></div><div class=f><b><ruby><rb id=c rect="0 86 60 10">Text</rb><rt>a</rt>)html"
       u8R"html(</ruby></b></div>)html"});
    // But not past an empty block, or an empty inline box or a marker on a line before it, a line break, an
    // image or a box that isn't a block container.
    CheckBlockLayoutScenes(
      u8".f::first-letter { font-size: 30px }",
      {u8R"html(<div class=f><div></div><span id=a>Text</span></div><div class=f><div></div><div>)html"
       u8R"html(<span id=b>Text</span></div></div><div class=f><b></b><div><span id=c>Text</span>)html"
       u8R"html(</div></div>)html",
       u8R"html(<div class=f><br><span id=a>Text</span></div><div class=f><b><br></b><span id=b>Text)html"
       u8R"html(</span></div><div class=f><wbr><span id=c>Text</span></div><div class=f>)html"
       u8R"html(<img width=9 height=9><span id=d>Text</span></div>)html",
       u8R"html(<div class=f><i style="display:inline-block"></i><span id=a>Text</span></div>)html"
       u8R"html(<div class=f><div style="display:flex"><span id=b>a</span></div><span id=c>Text)html"
       u8R"html(</span></div><div class=f><table><tr><td><span id=d>a</span></table><span id=e>Text)html"
       u8R"html(</span></div>)html",
       u8R"html(<div class=f><div class=f></div><span id=a>Text</span></div><div class=f>)html"
       u8R"html(<div class=f><span id=b>ab</span></div><span id=c>Text</span></div>)html"});
    CheckBlockLayoutRects(
      u8".f::first-letter { font-size: 30px }",
      {u8R"html(<div class=f style="display:list-item;list-style:inside '-'"><div></div><div>)html"
       u8R"html(<span id=a rect="0 10 40 10">Text</span></div></div>)html"
       u8R"html(<div class=f style="display:list-item;list-style:inside '-'"><b></b><div>)html"
       u8R"html(<span id=b rect="0 30 40 10">Text</span></div></div>)html"});
  }

  TEST_CASE("BlockLayout: text is transformed on first lines as they say",
            "[Layout][BlockLayout][css-pseudo-4:first-line-styling]")
  {
    // Lines break as wide as that has them, and what's left goes on as it is.
    CheckBlockLayoutRects(
      u8R"html(.t { width: 120px; font: 16px/20px 'Liberation Sans'; font-kerning: none } p { m)html"
      u8R"html(argin: 0 } p::first-line { text-transform: uppercase })html",
      {u8R"html(<div class=t rect="0 0 120 60"><p rect="0 0 120 60">One <span rect="39.109375 1 )html"
       u8R"html(37.3125 17">two</span> three <span rect="40.90625 21 32.890625 17">Four</span> f)html"
       u8R"html(ive six <span rect="24 41 42.6875 17">seven</span></p></div>)html",
       u8R"html(<div class=t rect="0 0 120 60"><p rect="0 0 120 60">stra&#223;e <span rect="79.1)html"
       u8R"html(25 1 25.765625 17">&#64257;n</span> three <span rect="40.90625 21 22.234375 17">)html"
       u8R"html(&#233;t&#233;</span> five six seven</p></div>)html",
       u8R"html(<div class=t rect="0 0 120 60"><div rect="0 0 120 60"><p rect="0 0 120 60">one t)html"
       u8R"html(wo three four five six</p></div></div>)html",
       u8R"html(<div class=t rect="0 0 120 40"><p rect="0 0 120 40">one<br>two <span rect="29.34)html"
       u8R"html(375 21 36.46875 17">three</span></p></div>)html",
       u8R"html(<div class=t rect="0 0 120 40"><p rect="0 0 120 40"><span rect="0 1 76.4375 17">)html"
       u8R"html(one two</span> <span rect="0 21 68.484375 17">three four</span></p></div>)html",
       u8R"html(<div class=t rect="0 0 120 60"><p rect="0 0 120 60"><i rect="0 0 50 30" style="f)html"
       u8R"html(loat:left;width:50px;height:30px"></i>one <span rect="50 21 24.890625 17">two</s)html"
       u8R"html(pan> three <span rect="0 41 27.5625 17">four</span> five</p></div>)html",
       u8R"html(<div class=t rect="0 0 120 40"><p rect="0 0 120 40">one <b rect="39.109375 5 40 )html"
       u8R"html(10" style="display:inline-block;width:40px;height:10px"></b> <span rect="0 21 24)html"
       u8R"html(.890625 17">two</span> three <span rect="70.25 21 27.5625 17">four</span></p></d)html"
       u8R"html(iv>)html",
       u8R"html(<div class=t rect="0 0 120 20"><p rect="0 0 120 20">one <span rect="39.109375 1 )html"
       u8R"html(37.3125 17">two</span></p></div>)html",
       u8R"html(<div class=t rect="0 0 120 40"><p rect="0 0 120 40">one <span rect="39.109375 1 )html"
       u8R"html(19.609375 17">&#1488;&#1489;</span> two <span rect="0 21 36.46875 17">three</spa)html"
       u8R"html(n></p></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.t { width: 120px; font: 16px/20px 'Liberation Sans'; font-kerning: none } p { m)html"
      u8R"html(argin: 0 } p::first-line { text-transform: lowercase })html",
      {u8R"html(<div class=t rect="0 0 120 60"><p rect="0 0 120 60">One <span rect="31.140625 1 )html"
       u8R"html(24.890625 17">two</span> three <span rect="0 21 32.890625 17">Four</span> five s)html"
       u8R"html(ix <span rect="0 41 42.6875 17">seven</span></p></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.t { width: 120px; font: 16px/20px 'Liberation Sans'; font-kerning: none } p { m)html"
      u8R"html(argin: 0 } p::first-line { text-transform: capitalize })html",
      {u8R"html(<div class=t rect="0 0 120 60"><p rect="0 0 120 60">One <span rect="34.6875 1 30)html"
       u8R"html(.21875 17">two</span> three <span rect="0 21 32.890625 17">Four</span> five six )html"
       u8R"html(<span rect="0 41 42.6875 17">seven</span></p></div>)html",
       u8R"html(<div class=t rect="0 0 120 40"><p rect="0 0 120 40">o<span rect="12.4375 1 17.79)html"
       u8R"html(6875 17">ne</span> <span rect="34.6875 1 30.21875 17">two</span> three<span rect)html"
       u8R"html(="36.46875 21 27.5625 17">four</span> five</p></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.t { width: 120px; font: 16px/20px 'Liberation Sans'; font-kerning: none } p { m)html"
      u8R"html(argin: 0 } p::first-line { text-transform: uppercase } p { width: max-content })html",
      {u8R"html(<div class=t rect="0 0 120 40"><p rect="0 0 135.10938 40">one two three<br>four)html"
       u8R"html(</p></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.t { width: 120px; font: 16px/20px 'Liberation Sans'; font-kerning: none } p { m)html"
      u8R"html(argin: 0 } .t::first-line { text-transform: uppercase })html",
      {u8R"html(<div class=t rect="0 0 120 80"><p rect="0 0 120 60">one <span rect="39.109375 1 )html"
       u8R"html(37.3125 17">two</span> three four five six</p><p rect="0 60 120 20">one <span re)html"
       u8R"html(ct="31.140625 61 24.890625 17">two</span></p></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.t { width: 120px; font: 16px/20px 'Liberation Sans'; font-kerning: none } p { m)html"
      u8R"html(argin: 0 } p::first-line { text-transform: uppercase } p::first-letter { font-si)html"
      u8R"html(ze: 30px })html",
      {u8R"html(<div class=t rect="0 0 120 65"><p rect="0 0 120 65">one <span rect="50 6 37.3125)html"
       u8R"html( 17">two</span> three <span rect="40.90625 26 27.5625 17">four</span> five six</)html"
       u8R"html(p></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.t { width: 120px; font: 16px/20px 'Liberation Sans'; font-kerning: none } p { m)html"
      u8R"html(argin: 0 } p::first-line { text-transform: uppercase } p { white-space: pre })html",
      {u8R"html(<div class=t rect="0 0 120 40"><p rect="0 0 120 40">one <span rect="39.109375 1 )html"
       u8R"html(37.3125 17">two</span>\A three<br><span rect="0 21 27.5625 17">four</span></p></)html"
       u8R"html(div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.t { width: 120px; font: 16px/20px 'Liberation Sans'; font-kerning: none } p { m)html"
      u8R"html(argin: 0 } p::first-line { text-transform: uppercase } p { word-break: break-all)html"
      u8R"html( })html",
      {u8R"html(<div class=t rect="0 0 120 60"><p rect="0 0 120 60">abcdefghijklmnop<span rect=")html"
       u8R"html(43.578125 21 14.21875 17">qr</span>stuvwxyz</p></div>)html",
       u8R"html(<div class=t rect="0 0 120 40"><p rect="0 0 120 40">&#64257;&#64257;&#64257;&#64)html"
       u8R"html(257;&#64257;&#64257;&#64257;&#64257;&#64257;<span rect="8 21 8 17">&#64257;</spa)html"
       u8R"html(n>stuvwxyz</p></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.t { width: 120px; font: 16px/20px 'Liberation Sans'; font-kerning: none } p { m)html"
      u8R"html(argin: 0 } p::first-line { text-transform: uppercase } p { overflow-wrap: anywhe)html"
      u8R"html(re })html",
      {u8R"html(<div class=t rect="0 0 120 40"><p rect="0 0 120 40">abcdefghijklmnopqrst<span re)html"
       u8R"html(ct="70.25 21 16.890625 17">uv</span> wx</p></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.t { width: 120px; font: 16px/20px 'Liberation Sans'; font-kerning: none } p { m)html"
      u8R"html(argin: 0 } p::first-line { text-transform: uppercase } p { text-align: justify })html",
      {u8R"html(<div class=t rect="0 0 120 60"><p rect="0 0 120 60">one <span rect="82.671875 1 )html"
       u8R"html(37.3125 17">two</span> three <span rect="52 21 27.5625 17">four</span> five six<)html"
       u8R"html(/p></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.t { width: 120px; font: 16px/20px 'Liberation Sans'; font-kerning: none } p { m)html"
      u8R"html(argin: 0 } p::first-line { text-transform: uppercase } p { text-align: right })html",
      {u8R"html(<div class=t rect="0 0 120 60"><p rect="0 0 120 60">one <span rect="82.671875 1 )html"
       u8R"html(37.3125 17">two</span> three <span rect="63.078125 21 27.5625 17">four</span> fi)html"
       u8R"html(ve six</p></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.t { width: 120px; font: 16px/20px 'Liberation Sans'; font-kerning: none } p { m)html"
      u8R"html(argin: 0 } p::first-line { text-transform: uppercase } p { text-transform: capit)html"
      u8R"html(alize })html",
      {u8R"html(<div class=t rect="0 0 120 60"><p rect="0 0 120 60">one <span rect="39.109375 1 )html"
       u8R"html(37.3125 17">two</span> three <span rect="46.234375 21 32.890625 17">four</span> )html"
       u8R"html(five six</p></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.t { width: 120px; font: 16px/20px 'Liberation Sans'; font-kerning: none } p { m)html"
      u8R"html(argin: 0 } p::first-line { text-transform: uppercase } p { white-space: pre-wrap)html"
      u8R"html( })html",
      {u8R"html(<div class=t rect="0 0 120 60"><p rect="0 0 120 60">one  <span rect="43.5625 1 3)html"
       u8R"html(7.3125 17">two</span> three  <span rect="45.359375 21 27.5625 17">four</span> fi)html"
       u8R"html(ve six</p></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.t { width: 120px; font: 16px/20px 'Liberation Sans'; font-kerning: none } p { m)html"
      u8R"html(argin: 0 } p::first-line { text-transform: uppercase } p { direction: rtl })html",
      {u8R"html(<div class=t rect="0 0 120 40"><p rect="0 0 120 40">one <span rect="82.671875 1 )html"
       u8R"html(37.3125 17">two</span> three <span rect="63.078125 21 27.5625 17">four</span> fi)html"
       u8R"html(ve</p></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.t { width: 120px; font: 16px/20px 'Liberation Sans'; font-kerning: none } p { m)html"
      u8R"html(argin: 0 } p::first-line { text-transform: uppercase; font-size: 20px })html",
      {u8R"html(<div class=t rect="0 0 120 60"><p rect="0 0 120 60">one <span rect="48.890625 -1)html"
       u8R"html( 46.640625 22">two</span> three <span rect="40.90625 21 27.5625 17">four</span> )html"
       u8R"html(five six</p></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.t { width: 120px; font: 16px/20px 'Liberation Sans'; font-kerning: none } p { m)html"
      u8R"html(argin: 0 } p::first-line { text-transform: uppercase } p { columns: 2; column-ga)html"
      u8R"html(p: 0; width: 240px; orphans: 1; widows: 1 })html",
      {u8R"html(<div class=t rect="0 0 120 40"><p rect="0 0 240 40">one <span rect="39.109375 1 )html"
       u8R"html(37.3125 17">two</span> three <span rect="40.90625 21 27.5625 17">four</span> fiv)html"
       u8R"html(e six</p></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.t { width: 120px; font: 16px/20px 'Liberation Sans'; font-kerning: none } p { m)html"
      u8R"html(argin: 0 } p::first-line { text-transform: uppercase } p { text-wrap: balance })html",
      {u8R"html(<div class=t rect="0 0 120 60"><p rect="0 0 120 60">one <span rect="39.109375 1 )html"
       u8R"html(37.3125 17">two</span> three <span rect="40.90625 21 27.5625 17">four</span> fiv)html"
       u8R"html(e six seven</p></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.t { width: 120px; font: 16px/20px 'Liberation Sans'; font-kerning: none } p { m)html"
      u8R"html(argin: 0 } p::first-line { text-transform: uppercase } p { hyphens: manual })html",
      {u8R"html(<div class=t rect="0 0 120 40"><p rect="0 0 120 40">one tw&shy;o th&shy;ree<span)html"
       u8R"html( rect="23.125 21 27.5625 17">four</span> five</p></div>)html"});
    // Chrome leaves out some values here, overrides what's in inline boxes, and has every line of the
    // content's intrinsic widths transformed.
    CheckBlockLayoutRects(
      u8R"html(.t { width: 120px; font: 16px/20px 'Liberation Sans'; font-kerning: none } p { m)html"
      u8R"html(argin: 0 } p::first-line { text-transform: full-width })html",
      {u8R"html(<div class=t rect="0 0 120 60"><p rect="0 0 120 60">One <span rect="52 1 36 17">)html"
       u8R"html(two</span> three <span rect="36.46875 21 32.890625 17">Four</span> five six <spa)html"
       u8R"html(n rect="24 41 42.6875 17">seven</span></p></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.t { width: 120px; font: 16px/20px 'Liberation Sans'; font-kerning: none } p { m)html"
      u8R"html(argin: 0 } p::first-line { text-transform: uppercase full-width })html",
      {u8R"html(<div class=t rect="0 0 120 60"><p rect="0 0 120 60">One <span rect="52 1 36 17">)html"
       u8R"html(two</span> three <span rect="36.46875 21 32.890625 17">Four</span> five six <spa)html"
       u8R"html(n rect="24 41 42.6875 17">seven</span></p></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.t { width: 120px; font: 16px/20px 'Liberation Sans'; font-kerning: none } p { m)html"
      u8R"html(argin: 0 } p { text-transform: uppercase } p::first-line { text-transform: none )html"
      u8R"html(})html",
      {u8R"html(<div class=t rect="0 0 120 60"><p rect="0 0 120 60">One <span rect="34.6875 1 24)html"
       u8R"html(.890625 17">two</span> three <span rect="0 21 45.328125 17">four</span> five six)html"
       u8R"html( seven</p></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.t { width: 120px; font: 16px/20px 'Liberation Sans'; font-kerning: none } p { m)html"
      u8R"html(argin: 0 } p::first-line { text-transform: uppercase } span { text-transform: lo)html"
      u8R"html(wercase })html",
      {u8R"html(<div class=t rect="0 0 120 60"><p rect="0 0 120 60">One <span rect="39.109375 1 )html"
       u8R"html(24.890625 17">TWO</span> three <span rect="40.90625 21 27.5625 17">FOUR</span> f)html"
       u8R"html(ive six seven</p></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.t { width: 120px; font: 16px/20px 'Liberation Sans'; font-kerning: none } p { m)html"
      u8R"html(argin: 0 } p::first-line { text-transform: uppercase } p { width: min-content })html",
      {u8R"html(<div class=t rect="0 0 120 80"><p rect="0 0 36.46875 80">one two three four</p><)html"
       u8R"html(/div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.t { width: 120px; font: 16px/20px 'Liberation Sans'; font-kerning: none } p { m)html"
      u8R"html(argin: 0 } p::first-line { text-transform: uppercase } p { width: max-content })html",
      {u8R"html(<div class=t rect="0 0 120 40"><p rect="0 0 128.0625 40">one<br>four five six se)html"
       u8R"html(ven</p></div>)html"});
    // An inline box goes on with the word before it, white space is as it is without transforms, and text
    // breaks as wide as that on its first line only.
    CheckBlockLayoutRects(
      u8R"html(.p { font: 16px/20px 'Liberation Sans' } .p::first-line { text-transform: capita)html"
      u8R"html(lize })html",
      {u8R"html(<div class=p rect="0 0 800 20"><b rect="0 1 10.671875 17">a</b><span rect="10.67)html"
       u8R"html(1875 1 16.890625 17">bc</span> <i rect="32.015625 1 11.546875 17">d</i><u rect=")html"
       u8R"html(43.5625 1 13.34375 17">ef</u></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.p { font: 16px/20px 'Liberation Sans' } .p::first-line { text-transform: full-w)html"
      u8R"html(idth } .p { width: min-content })html",
      {u8R"html(<div class=p rect="0 0 16.90625 80"><span>ab cd</span> <i rect="0 61 13.34375 17)html"
       u8R"html(">ef</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.p { font: 16px/20px 'Liberation Sans' } .p::first-line { text-transform: upperc)html"
      u8R"html(ase } .p { width: min-content; overflow-wrap: anywhere })html",
      {u8R"html(<div class=p rect="0 0 10.671875 120"><span>abc def</span></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.p { font: 16px/20px 'Liberation Sans' } .p::first-line { text-transform: full-w)html"
      u8R"html(idth } .p { width: max-content })html",
      {u8R"html(<div class=p rect="0 0 104 20"><span rect="0 1 64 17">ab cd</span> <i rect="80 1)html"
       u8R"html( 24 17">ef</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.p { font: 16px/20px 'Liberation Sans' } .p::first-line { text-transform: upperc)html"
      u8R"html(ase } .p { width: max-content; overflow-wrap: anywhere })html",
      {u8R"html(<div class=p rect="0 0 69.34375 20"><span rect="0 1 69.34375 17">abc def</span><)html"
       u8R"html(/div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.p { font: 16px/20px 'Liberation Sans' } .p::first-line { text-transform: upperc)html"
      u8R"html(ase } .p { width: min-content; float: left })html",
      {u8R"html(<div class=p rect="0 0 56.9375 60"><span>a bcdefgh ij</span></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.p { font: 16px/20px 'Liberation Sans' } .p::first-line { text-transform: upperc)html"
      u8R"html(ase } .p { white-space: pre-line; width: 100px })html",
      {u8R"html(<div class=p rect="0 0 100 40"><span rect="0 1 48.890625 17">ab&#9;cd&#10;</span)html"
       u8R"html(><i rect="0 21 35.578125 17">ef gh</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.p { font: 16px/20px 'Liberation Sans' } .p::first-line { text-transform: upperc)html"
      u8R"html(ase } .p { white-space-collapse: preserve-spaces; width: 100px })html",
      {u8R"html(<div class=p rect="0 0 100 40"><span rect="0 1 73.78125 17">ab&#10;cd&#9;ef</spa)html"
       u8R"html(n> <i rect="0 21 45.34375 17">gh ij kl</i></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(.p { font: 16px/20px 'Liberation Sans' } .p::first-line { text-transform: upperc)html"
      u8R"html(ase } .p { white-space-collapse: preserve-spaces })html",
      {u8R"html(<div class=p rect="0 0 800 20"><span rect="0 1 73.78125 17">ab&#10;cd&#9;ef</spa)html"
       u8R"html(n><i rect="73.78125 1 24 17">gh</i></div>)html"});
    // Text that changes length is still all of the content it's from.
    ResolverFixture fixture {
      AhemDocument(u8"p::first-line { text-transform: uppercase }", u8"<p>\ufb01<b>a</b></p>")};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);
    CHECK(DumpFragmentTree(LayoutBoxTree(tree, BlockLayoutViewportSize), tree).find(u8"\"\ufb01\"")
          != utf8_string::npos);
  }

  TEST_CASE("BlockLayout: formatted lines in formatting context roots",
            "[Layout][BlockLayout][css-inline-3:text-box-trim][css-pseudo-4:first-text-line]")
  {
    // Those in blocks are trimmed with what's around them; flex containers, grids and tables have none.
    CheckBlockLayoutRects(
      u8R"html(.t { width: 200px; font: 16px/20px 'Liberation Sans'; text-box: trim-both cap al)html"
      u8R"html(phabetic } p { margin: 0 })html",
      {u8R"html(<div class=t rect="0 0 200 11"><div rect="0 0 200 11" style='display:flow-root'>)html"
       u8R"html(<p rect="0 0 200 11">ab</p></div></div>)html",
       u8R"html(<div class=t rect="0 0 200 51"><p rect="0 0 200 16">ab</p><div rect="0 16 200 35)html"
       u8R"html(" style='display:flow-root'>ab<br>ab</div></div>)html",
       u8R"html(<div class=t rect="0 0 200 31"><div rect="0 0 200 16" style='display:flow-root'>)html"
       u8R"html(ab</div><p rect="0 16 200 15">ab</p></div>)html",
       u8R"html(<div class=t rect="0 0 200 11"><div rect="0 0 200 11" style='overflow:hidden'><p)html"
       u8R"html( rect="0 0 200 11">ab</p></div></div>)html",
       u8R"html(<div class=t rect="0 0 200 51"><p rect="0 0 200 16">ab</p><div rect="0 16 200 35)html"
       u8R"html(" style='overflow:hidden'>ab<br>ab</div></div>)html",
       u8R"html(<div class=t rect="0 0 200 31"><div rect="0 0 200 16" style='overflow:hidden'>ab)html"
       u8R"html(</div><p rect="0 16 200 15">ab</p></div>)html",
       u8R"html(<div class=t rect="0 0 200 11"><div rect="0 0 200 11" style='contain:layout'><p )html"
       u8R"html(rect="0 0 200 11">ab</p></div></div>)html",
       u8R"html(<div class=t rect="0 0 200 51"><p rect="0 0 200 16">ab</p><div rect="0 16 200 35)html"
       u8R"html(" style='contain:layout'>ab<br>ab</div></div>)html",
       u8R"html(<div class=t rect="0 0 200 31"><div rect="0 0 200 16" style='contain:layout'>ab<)html"
       u8R"html(/div><p rect="0 16 200 15">ab</p></div>)html",
       u8R"html(<div class=t rect="0 0 200 26"><div rect="0 0 200 26" style='display:flow-root;p)html"
       u8R"html(adding:3px 0'><p rect="0 3 200 20">ab</p></div></div>)html",
       u8R"html(<div class=t rect="0 0 200 62"><p rect="0 0 200 16">ab</p><div rect="0 16 200 46)html"
       u8R"html(" style='display:flow-root;padding:3px 0'>ab<br>ab</div></div>)html",
       u8R"html(<div class=t rect="0 0 200 41"><div rect="0 0 200 26" style='display:flow-root;p)html"
       u8R"html(adding:3px 0'>ab</div><p rect="0 26 200 15">ab</p></div>)html",
       u8R"html(<div class=t rect="0 0 200 18"><div rect="0 0 200 18" style='display:flow-root;b)html"
       u8R"html(order:solid;border-width:0 0 2px'><p rect="0 0 200 16">ab</p></div></div>)html",
       u8R"html(<div class=t rect="0 0 200 58"><p rect="0 0 200 16">ab</p><div rect="0 16 200 42)html"
       u8R"html(" style='display:flow-root;border:solid;border-width:0 0 2px'>ab<br>ab</div></di)html"
       u8R"html(v>)html",
       u8R"html(<div class=t rect="0 0 200 33"><div rect="0 0 200 18" style='display:flow-root;b)html"
       u8R"html(order:solid;border-width:0 0 2px'>ab</div><p rect="0 18 200 15">ab</p></div>)html",
       u8R"html(<div class=t rect="0 0 200 20"><div rect="0 0 200 20" style='display:flex'><p re)html"
       u8R"html(ct="0 0 17.796875 20">ab</p></div></div>)html",
       u8R"html(<div class=t rect="0 0 200 56"><p rect="0 0 200 16">ab</p><div rect="0 16 200 40)html"
       u8R"html(" style='display:flex'>ab<br>ab</div></div>)html",
       u8R"html(<div class=t rect="0 0 200 35"><div rect="0 0 200 20" style='display:flex'>ab</d)html"
       u8R"html(iv><p rect="0 20 200 15">ab</p></div>)html",
       u8R"html(<div class=t rect="0 0 200 20"><div rect="0 0 200 20" style='display:grid'><p re)html"
       u8R"html(ct="0 0 200 20">ab</p></div></div>)html",
       u8R"html(<div class=t rect="0 0 200 56"><p rect="0 0 200 16">ab</p><div rect="0 16 200 40)html"
       u8R"html(" style='display:grid'>ab<br>ab</div></div>)html",
       u8R"html(<div class=t rect="0 0 200 35"><div rect="0 0 200 20" style='display:grid'>ab</d)html"
       u8R"html(iv><p rect="0 20 200 15">ab</p></div>)html",
       u8R"html(<div class=t rect="0 0 200 0"><div rect="0 0 17.796875 20" style='float:left'><p)html"
       u8R"html( rect="0 0 17.796875 20">ab</p></div></div>)html",
       u8R"html(<div class=t rect="0 0 200 11"><p rect="0 0 200 11">ab</p><div rect="0 11 17.796)html"
       u8R"html(875 40" style='float:left'>ab<br>ab</div></div>)html",
       u8R"html(<div class=t rect="0 0 200 11"><div rect="0 0 17.796875 20" style='float:left'>a)html"
       u8R"html(b</div><p rect="0 0 200 11">ab</p></div>)html",
       u8R"html(<div class=t rect="0 0 200 0"><div rect="0 0 17.796875 20" style='position:absol)html"
       u8R"html(ute'><p rect="0 0 17.796875 20">ab</p></div></div>)html",
       u8R"html(<div class=t rect="0 0 200 11"><p rect="0 0 200 11">ab</p><div rect="0 11 17.796)html"
       u8R"html(875 40" style='position:absolute'>ab<br>ab</div></div>)html",
       u8R"html(<div class=t rect="0 0 200 11"><div rect="0 0 17.796875 20" style='position:abso)html"
       u8R"html(lute'>ab</div><p rect="0 0 200 11">ab</p></div>)html",
       u8R"html(<div class=t rect="0 0 200 11"><div rect="0 -4 17.796875 20" style='display:inli)html"
       u8R"html(ne-block'><p rect="0 -4 17.796875 20">ab</p></div></div>)html",
       u8R"html(<div class=t rect="0 0 200 51"><p rect="0 0 200 16">ab</p><div rect="0 16 17.796)html"
       u8R"html(875 40" style='display:inline-block'>ab<br>ab</div></div>)html",
       u8R"html(<div class=t rect="0 0 200 31"><div rect="0 -4 17.796875 20" style='display:inli)html"
       u8R"html(ne-block'>ab</div><p rect="0 16 200 15">ab</p></div>)html",
       u8R"html(<div class=t rect="0 0 200 20"><div rect="0 0 17.796875 20" style='display:table)html"
       u8R"html('><p rect="0 0 17.796875 20">ab</p></div></div>)html",
       u8R"html(<div class=t rect="0 0 200 56"><p rect="0 0 200 16">ab</p><div rect="0 16 17.796)html"
       u8R"html(875 40" style='display:table'>ab<br>ab</div></div>)html",
       u8R"html(<div class=t rect="0 0 200 35"><div rect="0 0 17.796875 20" style='display:table)html"
       u8R"html('>ab</div><p rect="0 20 200 15">ab</p></div>)html",
       u8R"html(<div class=t rect="0 0 200 15"><div rect="0 0 200 0" style='display:flow-root'><)html"
       u8R"html(/div><p rect="0 0 200 15">ab</p></div>)html",
       u8R"html(<div class=t rect="0 0 200 24"><div rect="0 0 200 9" style='display:flow-root;he)html"
       u8R"html(ight:9px'></div><p rect="0 9 200 15">ab</p></div>)html",
       u8R"html(<div class=t rect="0 0 200 31"><div rect="0 0 200 31" style='display:flow-root;t)html"
       u8R"html(ext-box:trim-start cap alphabetic'>ab<br>ab</div></div>)html",
       u8R"html(<div class=t rect="0 0 200 31"><div rect="0 0 200 31"><div rect="0 0 200 31" sty)html"
       u8R"html(le='display:flow-root'><div rect="0 0 200 31" style='overflow:hidden'>ab<br>ab</)html"
       u8R"html(div></div></div></div>)html",
       u8R"html(<div class=t rect="0 0 200 20"><div style='display:flex'><div rect="0 0 17.79687)html"
       u8R"html(5 20">ab</div></div></div>)html",
       u8R"html(<div class=t rect="0 0 200 15"><div rect="0 0 200 15" style='overflow:auto;heigh)html"
       u8R"html(t:15px'>ab<br>ab</div></div>)html"});
    // Chrome has the float go up with the line, out of its containing block.
    CheckBlockLayoutRects(
      u8R"html(.t { width: 200px; font: 16px/20px 'Liberation Sans'; text-box: trim-both cap al)html"
      u8R"html(phabetic } p { margin: 0 })html",
      {u8R"html(<div class=t rect="0 0 200 30"><div rect="0 0 200 30" style='display:flow-root'>)html"
       u8R"html(<i rect="0 0 20 30" style='float:left;width:20px;height:30px'></i>ab</div></div>)html"});
    // Also in what spans columns.
    CheckBlockLayoutRects(
      u8R"html(.c { width: 200px; columns: 2; column-gap: 20px; font: 16px/20px 'Liberation San)html"
      u8R"html(s' } p { margin: 0 })html",
      {u8R"html(<div class=c rect="0 0 200 66" style='text-box: trim-both cap alphabetic'><p rec)html"
       u8R"html(t="0 0 90 31">ab<br>ab</p><div style='column-span:all' rect="0 31 200 35"><div s)html"
       u8R"html(tyle='display:flow-root' rect="0 31 200 35">ab<br>ab</div></div></div>)html",
       u8R"html(<div class=c rect="0 0 200 71" style='text-box: trim-both cap alphabetic'><p rec)html"
       u8R"html(t="0 0 90 31">ab<br>ab</p><div style='column-span:all' rect="0 31 200 40"><div s)html"
       u8R"html(tyle='display:flex' rect="0 31 200 40">ab<br>ab</div></div></div>)html"});
  }

  TEST_CASE("BlockLayout: `text-indent` in anonymous flex and grid items",
            "[Layout][BlockLayout][css-text-3:text-indent-property]")
  {
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 20px/20px 'Liberation Sans' } .r { float: left } .r { te)html"
      u8R"html(xt-indent: 50px; width: 100px; display: flex })html",
      {u8R"html(<div class=r rect="0 0 100 20">abc <span rect="82.25 0 60 20" style="display:blo)html"
       u8R"html(ck">x</span> <b rect="142.25 0 77.8125 20">def</b></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 20px/20px 'Liberation Sans' } .r { float: left } .r { te)html"
      u8R"html(xt-indent: 50px; display: flex })html",
      {u8R"html(<div class=r rect="0 0 77.8125 20"><b rect="" style="display: contents">def</b><)html"
       u8R"html(/div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 20px/20px 'Liberation Sans' } .r { float: left } .r { te)html"
      u8R"html(xt-indent: 50px; display: flex; width: max-content })html",
      {u8R"html(<div class=r rect="0 0 110.0625 20"><b rect="0 0 0 20" style="width:0"></b>def g)html"
       u8R"html(hi</div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 20px/20px 'Liberation Sans' } .r { float: left } .r { te)html"
      u8R"html(xt-indent: 50px; width: 100px; display: grid })html",
      {u8R"html(<div class=r rect="0 0 100 60">abc <span rect="0 20 100 20" style="display:block)html"
       u8R"html(">x</span> <b rect="0 40 100 20">def</b></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 20px/20px 'Liberation Sans' } .r { float: left } .r { te)html"
      u8R"html(xt-indent: 50px; display: grid })html",
      {u8R"html(<div class=r rect="0 0 77.8125 20"><b rect="" style="display: contents">def</b><)html"
       u8R"html(/div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 20px/20px 'Liberation Sans' } .r { float: left } .r { te)html"
      u8R"html(xt-indent: 50px; display: grid; width: max-content })html",
      {u8R"html(<div class=r rect="0 0 110.0625 20"><b rect="0 0 0 0" style="width:0"></b>def gh)html"
       u8R"html(i</div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 20px/20px 'Liberation Sans' } .r { float: left } .r { te)html"
      u8R"html(xt-indent: 50px; width: 100px; display: inline-flex })html",
      {u8R"html(<div class=r rect="0 0 100 20">abc <span rect="82.25 0 60 20" style="display:blo)html"
       u8R"html(ck">x</span> <b rect="142.25 0 77.8125 20">def</b></div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 20px/20px 'Liberation Sans' } .r { float: left } .r { te)html"
      u8R"html(xt-indent: 50px; display: inline-flex })html",
      {u8R"html(<div class=r rect="0 0 77.8125 20"><b rect="" style="display: contents">def</b><)html"
       u8R"html(/div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 20px/20px 'Liberation Sans' } .r { float: left } .r { te)html"
      u8R"html(xt-indent: 50px; display: inline-flex; width: max-content })html",
      {u8R"html(<div class=r rect="0 0 110.0625 20"><b rect="0 0 0 20" style="width:0"></b>def g)html"
       u8R"html(hi</div>)html"});
    CheckBlockLayoutRects(
      u8R"html(body { margin: 0; font: 20px/20px 'Liberation Sans' } .r { float: left } .r { te)html"
      u8R"html(xt-indent: 50px; width: 200px })html",
      {u8R"html(<div class=r rect="0 0 200 60"><div rect="0 0 60 20" style="float:left">x</div>a)html"
       u8R"html(bc<div rect="0 20 200 20">y</div>def <i rect="33.359375 39 10 22">z</i></div>)html"});
  }
}
