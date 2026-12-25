#include "Krystal.Booey.Tests/FragmentSceneTestUtils.hpp"
#include "Krystal.Web/Platform/Events/PlatformKeyboardEvent.hpp"

namespace krys::boo::tests
{
  TEST_CASE("FragmentPainting: outlines match the render tree's", "[FragmentPainting]")
  {
    // Outlines go over the flow they're in, outside the border box by their offset, in their styles; an
    // inline box's wraps its pieces into one shape where they touch; `auto` draws a focus ring around a box
    // and its content.
    CheckFragmentPaintingMatchesRenderTree(
      "outlines",
      u8R"html(<!DOCTYPE html><style>body { font: 14px "Liberation Sans"; margin: 12px } div { display: inline-block; )html"
      u8R"html(width: 44px; height: 24px; margin: 8px; background: #eee; vertical-align: top }</style>)html"
      u8R"html(<div style="outline: 3px solid red"></div><div style="outline: 2px dashed navy; outline-offset: 4px"></div>)html"
      u8R"html(<div style="outline: 4px double green; outline-offset: -8px"></div>)html"
      u8R"html(<div style="outline: 3px solid rgb(0 0 255 / 50%); border-radius: 10px"></div>)html"
      u8R"html(<div style="outline: 2px auto orange"></div>)html"
      u8R"html(<p style="width: 200px; margin: 10px 0">Some <span style="outline: 2px solid purple">inline text that )html"
      u8R"html(wraps over</span> and <span style="outline: 1px dotted">dots</span>.</p>)html"
      u8R"html(<section style="outline: 2px solid teal; width: 150px">Block <b style="float: right; outline: 1px solid red">f</b></section>)html");
  }

  TEST_CASE("FragmentPainting: text decorations, shadows and emphasis marks match the render tree's",
            "[FragmentPainting]")
  {
    // Underlines and overlines go under the text, each at its decorating box's position, line-throughs over
    // it; shadows go under the text and its decorations; strokes and emphasis marks with it.
    CheckFragmentPaintingMatchesRenderTree(
      "text-decorations",
      u8R"html(<!DOCTYPE html><style>body { font: 14px "Liberation Sans"; margin: 8px } p { margin: 4px 0 }</style>)html"
      u8R"html(<p style="text-decoration: underline">Underlined <span style="font-size: 20px">bigger</span> <a href="#">a link</a></p>)html"
      u8R"html(<p><span style="text-decoration: overline wavy red">over</span> <s>struck</s> )html"
      u8R"html(<span style="text-decoration: underline dotted blue 2px; text-underline-offset: 3px">dotted</span> )html"
      u8R"html(<span style="text-decoration: underline line-through; text-decoration-color: green">both <span style="color: red">in</span></span></p>)html"
      u8R"html(<p style="text-shadow: 2px 2px 2px gray">Shadowed <u>underline</u> <span style="text-shadow: 0 0 3px blue, 1px 1px red">two</span></p>)html"
      u8R"html(<p style="line-height: 30px"><span style="text-emphasis: filled circle red">Dots</span> )html"
      u8R"html(<span style="text-emphasis: open sesame; text-emphasis-position: under right">below</span> )html"
      u8R"html(<span style="stroke-color: navy; stroke-width: 1px; color: yellow; font-size: 20px">Stroked</span></p>)html"
      u8R"html(<p style="text-decoration: underline; text-underline-position: under">Under <sub>sub</sub> y</p>)html");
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

  TEST_CASE("FragmentPainting: blocks inside inline boxes match the render tree's", "[FragmentPainting]")
  {
    // The inline box's pieces around a block are painted on the lines before and after it.
    CheckFragmentPaintingMatchesRenderTree(
      "blocks-in-inline-boxes",
      u8R"html(<!DOCTYPE html><style>body { font: 14px "Liberation Sans"; margin: 8px } span { border: 2px solid red; )html"
      u8R"html(background: yellow; padding: 0 4px } div { background: lightblue; border: 1px solid; margin: 3px 0 } p { margin: 0 })html"
      u8R"html(</style><p>Before <span>start <em style="color: green">em <div>Block one</div> after</em> more)html"
      u8R"html(<div>Block two</div></span> end</p><p><span><div>Alone</div></span></p>)html");
    // Not on the lines of the blocks, whose own backgrounds show.
    CheckFragmentPaintingMatchesRenderTree(
      "blocks-in-inline-box-background",
      u8R"html(<!DOCTYPE html><style>body { font: 12px/16px "Liberation Sans"; margin: 8px } .b { height: 20px; background: #3a6 }</style>)html"
      u8R"html(<div style="width: 200px"><span style="background: #fc8">Text <div class=b></div>more <div style="height: 12px"></div>after</span></div>)html");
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

  TEST_CASE("FragmentPainting: text spacing and alignment match the render tree's", "[FragmentPainting]")
  {
    // Justified text, letter and word spacing, indentation, soft hyphens, tabs and reordered text.
    CheckFragmentPaintingMatchesRenderTree(
      "text spacing",
      u8R"html(<!DOCTYPE html><style>body { font: 13px "Liberation Sans"; margin: 6px } p { margin: 0 0 4px; )html"
      u8R"html(width: 280px }</style><p style="text-align: justify; text-indent: 20px">Justified text spreads )html"
      u8R"html(its words out to fill each line but the last.</p><p style="letter-spacing: 3px; word-spacing: 6px">)html"
      u8R"html(Spaced out letters</p><p style="hyphens: manual; width: 50px; float: )html"
      u8R"html(right">Hyphen&shy;ation long&shy;er</p><p style="white-space: pre; tab-size: 6; width: 200px">)html"
      u8R"html(a&#9;bb&#9;ccc&#9;d</p><p style="width: 200px">Left <bdo dir=rtl>reversed text</bdo> and <span )html"
      u8R"html(dir=rtl style="unicode-bidi: isolate">isolated</span> end</p><p style="text-align: justify; )html"
      u8R"html(text-align-last: justify; background: #eef">Last line justified too</p>)html");
    // Inline boxes split over lines, closed on their start sides on their first pieces and their end sides on
    // their last, in bidi content and vertical lines.
    CheckFragmentPaintingMatchesRenderTree(
      "bidi inline boxes",
      u8R"html(<!DOCTYPE html><style>body { font: 13px/20px "Liberation Sans"; margin: 6px } p { margin: 0 0 6px; )html"
      u8R"html(width: 160px } span { border: 2px solid #238; padding: 0 4px; background: #dde4ff }</style>)html"
      u8R"html(<p dir=rtl>Right <span>to left text in a box that runs over lines</span> end</p>)html"
      u8R"html(<p>Left <span dir=rtl style="unicode-bidi: isolate">isolated box over two lines</span> end</p>)html"
      u8R"html(<p>Left <bdo dir=rtl><span>reversed box</span></bdo> end</p>)html"
      u8R"html(<p>Left <span style="box-decoration-break: clone">a cloned box over lines</span> end</p>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "vertical inline boxes",
      u8R"html(<!DOCTYPE html><style>body { font: 13px/20px "Liberation Sans"; margin: 6px } p { margin: 0 6px 0 0; )html"
      u8R"html(height: 120px; float: left } span { border: 2px solid #238; padding: 0 4px; background: #dde4ff })html"
      u8R"html(</style><p style="writing-mode: vertical-rl">Down <span>a box over lines</span> end</p>)html"
      u8R"html(<p style="writing-mode: vertical-lr" dir=rtl>Up <span>a box over lines</span> end</p>)html"
      u8R"html(<p style="writing-mode: vertical-rl">Down <span style="box-decoration-break: clone">a cloned box )html"
      u8R"html(</span> end</p>)html");
  }

  TEST_CASE("FragmentPainting: first lines match the render tree's", "[FragmentPainting]")
  {
    // `::first-line` styles the text and inline boxes on a block's first formatted line, a nested block's
    // too, with its colour, background, font and decorations.
    CheckFragmentPaintingMatchesRenderTree(
      "first lines",
      u8R"html(<!DOCTYPE html><style>body { font: 13px "Liberation Sans"; margin: 6px } p { width: 260px; )html"
      u8R"html(margin: 0 0 6px } p::first-line { color: crimson; font-weight: bold; background: #ffd; )html"
      u8R"html(text-decoration: underline } div::first-line { font-size: 18px; color: teal } .t::first-line { color: transparent; background: none }</style><p>The <span )html"
      u8R"html(style="font-size: 9px; vertical-align: 4px">small</span> )html"
      u8R"html(first line of this paragraph is <span style="color: navy; background: #ddf; border: 2px solid )html"
      u8R"html(green">styled with</span> ::first-line, and the lines after it are not.</p><p>Its <span )html"
      u8R"html(style="border: 4px solid; border-image: linear-gradient(orange, purple) 4">border image runs )html"
      u8R"html(on and on across the break</span> to the next line.</p><div><p>Nested first line in a paragraph that wraps onto a )html"
      u8R"html(second line.</p>After</div><p class=t style="background: linear-gradient(90deg, red, blue); text-shadow: 3px 3px green; )html"
      u8R"html(background-clip: text">Text clipped from its background, its first line bold.</p>)html");
  }

  TEST_CASE("FragmentPainting: first letters match the render tree's", "[FragmentPainting]")
  {
    // `::first-letter` styles a block's first letter, with the punctuation around it, in a box of its own:
    // inline, floated or as an initial letter, on a first line styled by `::first-line` too.
    CheckFragmentPaintingMatchesRenderTree(
      "first letters",
      u8R"html(<!DOCTYPE html><style>body { font: 13px "Liberation Sans"; margin: 6px } p { width: 280px; )html"
      u8R"html(margin: 0 0 4px } .i::first-letter { color: crimson; font-size: 22px; background: #fdd; )html"
      u8R"html(border: 1px solid; padding: 0 2px } .f::first-letter { float: left; font-size: 34px; color: )html"
      u8R"html(navy; margin-right: 4px } .n::first-letter { initial-letter: 3; )html"
      u8R"html(color: teal; font-weight: bold } .l::first-line { color: purple } )html"
      u8R"html(.l::first-letter { font-size: 20px; background: #dfd } .u { text-transform: uppercase } )html"
      u8R"html(.u::first-letter { text-transform: none; color: crimson }</style><p class=i>"Quoted," its )html"
      u8R"html(letter takes its punctuation.</p><p class=f>Floated first letters sit beside the lines they )html"
      u8R"html(start, which wrap around.</p><p class=n>Initial letters sink three lines deep into the )html"
      u8R"html(paragraph, its lines wrapping beside and below.</p><p class=l>A first letter on a first )html"
      u8R"html(line.</p><p class=u>all but the first letter</p>)html");
  }

  TEST_CASE("FragmentPainting: text emphasis and decoration offsets match the render tree's",
            "[FragmentPainting]")
  {
    // Emphasis marks above and below, underlines offset, thickened and under the text, and punctuation
    // hanging outside the line.
    CheckFragmentPaintingMatchesRenderTree(
      "text emphasis",
      u8R"html(<!DOCTYPE html><style>body { font: 13px "Liberation Sans"; margin: 6px } p { width: 280px; )html"
      u8R"html(margin: 0 0 3px }</style><p style="text-emphasis: filled circle crimson; line-height: 1.6">)html"
      u8R"html(Marked with circles</p><p style="text-emphasis: open triangle; text-emphasis-position: under )html"
      u8R"html(right; line-height: 1.6">Marked below</p><p style="text-decoration: underline; )html"
      u8R"html(text-underline-offset: 5px; text-decoration-thickness: 3px; text-decoration-color: teal">Offset )html"
      u8R"html(underline</p><p style="text-decoration: underline wavy navy; text-underline-position: under">)html"
      u8R"html(Under gjpqy</p><p style="hanging-punctuation: first last; background: #eef; width: 150px">)html"
      u8R"html("Hanging quotes either side."</p><p style="text-wrap: balance; width: 160px; background: )html"
      u8R"html(#efe">Balanced lines share the width out</p>)html");
  }

  TEST_CASE("FragmentPainting: text overflow matches the render tree's", "[FragmentPainting]")
  {
    // Text cut off where it overflows its line, ending in an ellipsis or a string of its own.
    CheckFragmentPaintingMatchesRenderTree(
      "text overflow",
      u8R"html(<!DOCTYPE html><style>body { font: 13px "Liberation Sans"; margin: 6px } p { width: 150px; )html"
      u8R"html(margin: 0 0 6px; overflow: hidden; white-space: nowrap; text-overflow: ellipsis; background: )html"
      u8R"html(#eef } .fl::first-line { color: navy; font-size: 15px }</style><p>Text that runs on past the end of its line</p><p style="color: crimson; )html"
      u8R"html(text-shadow: 1px 1px teal">Coloured text that runs on past the end</p><p dir=rtl>Right to )html"
      u8R"html(left text that runs on past the end</p><p style="text-overflow: ' [more]'">A string of its )html"
      u8R"html(own at the end</p><p class=fl>First line styled and running on past the end</p><p><span style="display: inline-block; width: 141px"></span><span style="background: lime">gone</span></p><p style="text-decoration: underline">Cut <span style="background: #fdd; border: 1px )html"
      u8R"html(solid">off in a box</span> and gone <span style="background: #dfd">here</span></p><p )html"
      u8R"html(style="writing-mode: vertical-rl; height: 100px; width: )html"
      u8R"html(auto">Vertical text that runs on</p>)html");
  }

  TEST_CASE("FragmentPainting: line clamps match the render tree's", "[FragmentPainting]")
  {
    // A block clamped to its first lines ends in an ellipsis, the lines after them discarded, through the
    // blocks in it; `max-lines` alone only ends it there.
    CheckFragmentPaintingMatchesRenderTree(
      "line clamps",
      u8R"html(<!DOCTYPE html><style>body { font: 13px "Liberation Sans"; margin: 6px } div { width: 200px; )html"
      u8R"html(margin: 0 0 6px; background: #eef }</style><div style="line-clamp: 2">A block clamped to its )html"
      u8R"html(first two lines ends in an ellipsis, and the lines after them are left out.</div><div )html"
      u8R"html(style="line-clamp: 3 ' [more]'"><p style="margin: 0">A first paragraph of one line.</p><p )html"
      u8R"html(style="margin: 0; color: teal">A second paragraph running on to the clamp and past it.</p>)html"
      u8R"html(</div><div style="max-lines: 2">Max lines alone stops the block after its second line and )html"
      u8R"html(lets the rest overflow it.</div>)html");
  }

  TEST_CASE("FragmentPainting: ruby matches the render tree's", "[FragmentPainting][css-ruby-1]")
  {
    constexpr auto style =
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/22px "Liberation Sans" } )html"
      u8R"html(div { margin-bottom: 10px } rt { color: #c35 }</style>)html";
    CheckFragmentPaintingMatchesRenderTree(
      "ruby",
      utf8_string(style)
        + u8R"html(<div>Before <ruby>base<rt>annotation</rt></ruby> after <ruby>wide base text<rt>ann</rt></ruby> and )html"
          u8R"html(<ruby><rb>one</rb><rb>two</rb><rt>1</rt><rt>2</rt></ruby> end.</div>)html"
          u8R"html(<div><ruby style="background: #dde4ff; border: 1px solid #238">styled<rt style="background: #fc8; )html"
          u8R"html(padding: 0 3px">over</rt></ruby> <ruby style="ruby-position: under; text-decoration: underline">)html"
          u8R"html(under<rt style="background: #9c6">below</rt></ruby> <ruby style="ruby-align: start">aligned<rt>start</rt>)html"
          u8R"html(</ruby> <ruby style="ruby-position: inter-character">ab<rt>cd</rt></ruby></div>)html"
          u8R"html(<div style="width: 140px; background: #eee">Text that <ruby>wraps<rt>w</rt> over<rt>o</rt> )html"
          u8R"html(lines<rt>l</rt></ruby> in a narrow box with <ruby>more<rt>m</rt></ruby> words.</div>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "ruby blocks and bidi",
      utf8_string(style)
        + u8R"html(<div>Block <ruby style="float: right; background: #eef">ruby<rt>floated</rt></ruby> and )html"
          u8R"html(<span dir=rtl>abc <ruby>x!?<rt>a</rt></ruby> def</span></div>)html"
          u8R"html(<div dir=rtl>abc <ruby>!?x<rt>b</rt></ruby> def <ruby>12 ab<rt>c</rt></ruby></div>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "ruby vertical",
      utf8_string(style)
        + u8R"html(<div style="writing-mode: vertical-rl; height: 160px; float: left; margin-right: 10px">Text <ruby )html"
          u8R"html(style="background: #dde4ff">base<rt style="background: #fc8">over</rt></ruby> and <ruby )html"
          u8R"html(style="ruby-position: under">more<rt>under</rt></ruby></div>)html"
          u8R"html(<div style="writing-mode: vertical-lr; height: 160px; float: left">Text <ruby )html"
          u8R"html(style="background: #dde4ff">base<rt style="background: #fc8">over</rt></ruby> and <span )html"
          u8R"html(style="background: #9c6">a span</span></div>)html");
    // Text between layout units, along and across vertical lines, both ways.
    CheckFragmentPaintingMatchesRenderTree(
      "ruby vertical fractions",
      utf8_string(style)
        + u8R"html(<div style="writing-mode: vertical-rl; height: 160px; float: left; line-height: 21.3px" dir=rtl>)html"
          u8R"html(Text <ruby style="background: #dde4ff">base<rt style="background: #fc8">over</rt></ruby> and )html"
          u8R"html(<ruby style="ruby-position: under">more<rt>under</rt></ruby></div>)html"
          u8R"html(<div style="writing-mode: vertical-lr; height: 160px; float: left; line-height: 21.3px">Text )html"
          u8R"html(<ruby>base<rt>over</rt></ruby> and <ruby style="ruby-position: under">more<rt>under</rt></ruby>)html"
          u8R"html(</div><div style="writing-mode: sideways-lr; height: 160px; float: left; line-height: 21.3px">)html"
          u8R"html(Text <ruby style="background: #dde4ff">base<rt>over</rt></ruby> and <ruby>more<rt>under</rt></ruby>)html"
          u8R"html(</div>)html");
  }

  TEST_CASE("FragmentPainting: inline boxes' images in vertical and right-to-left text",
            "[FragmentPainting][css-break-3:break-decoration]")
  {
    // Backgrounds, border images and shadows run along the strip that an inline box's pieces make, from
    // where its line starts.
    CheckScenesMatchRenderTree(
      "inline-images-vertical",
      {u8R"html(<p style="writing-mode:vertical-rl;height:120px;margin:0">)html"
       u8R"html(<span style="background:linear-gradient(to bottom,red,blue)">some text on a few lines )html"
       u8R"html(of it</span></p>)html",
       u8R"html(<p style="writing-mode:vertical-lr;height:120px;margin:0">)html"
       u8R"html(<span style="background:linear-gradient(to bottom,red,blue);padding:10%">some text on )html"
       u8R"html(a few lines of it</span></p>)html",
       u8R"html(<p style="writing-mode:vertical-rl;direction:rtl;height:120px;margin:0">)html"
       u8R"html(<span style="background:linear-gradient(to bottom,red,blue)">some text on a few lines )html"
       u8R"html(of it</span></p>)html",
       u8R"html(<p style="width:120px;direction:rtl;margin:0">)html"
       u8R"html(<span style="background:linear-gradient(to right,red,blue)">some text on a few lines )html"
       u8R"html(of it</span></p>)html",
       u8R"html(<p style="writing-mode:vertical-rl;height:120px;margin:0">)html"
       u8R"html(<span style="border:10px solid;border-image:linear-gradient(to bottom,red,blue) )html"
       u8R"html(10">some text on a few lines of it</span></p>)html",
       u8R"html(<p style="writing-mode:vertical-rl;height:120px;margin:0">)html"
       u8R"html(<span style="border-radius:20px;background:gold;padding:5px">some text on a few lines )html"
       u8R"html(of it</span></p>)html",
       u8R"html(<p style="writing-mode:vertical-rl;height:120px;margin:0">)html"
       u8R"html(<span style="border-radius:20px;background:gold;box-shadow:4px 4px red;)html"
       u8R"html(padding:5px">some text on a few lines of it</span></p>)html",
       u8R"html(<p style="writing-mode:vertical-rl;height:120px;margin:0">)html"
       u8R"html(<span style="border-radius:20px;background:gold;box-shadow:inset 4px 4px red;)html"
       u8R"html(padding:5px">some text on a few lines of it</span></p>)html",
       u8R"html(<p style="writing-mode:vertical-rl;height:120px;margin:0">)html"
       u8R"html(<span style="background:gold;padding:10%">some text on a few lines</span></p>)html",
       u8R"html(<p style="writing-mode:vertical-rl;height:120px;margin:0">)html"
       u8R"html(<span style="background:linear-gradient(to bottom,red,blue) content-box;)html"
       u8R"html(padding:10%">some</span></p>)html",
       u8R"html(<p style="width:120px;margin:0">)html"
       u8R"html(<span style="background:linear-gradient(to right,red,blue) content-box;)html"
       u8R"html(padding:10%">some text on a few</span></p>)html"});
    // In `sideways-lr` that's from the bottom, and in right-to-left text from the right. (The render tree
    // starts from the top, and slices border images in the order of the lines.)
    CheckScenesPaintLike(
      "inline-images-strips",
      {{u8R"html(<style>i{display:inline-block;inline-size:50px;block-size:10px}</style>)html"
        u8R"html(<p style="writing-mode:sideways-lr;height:120px;margin:0">)html"
        u8R"html(<span style="background:linear-gradient(to bottom,red,blue)"><i></i><i></i><i></i><i>)html"
        u8R"html(</i></span></p>)html",
        u8R"html(<style>i{display:inline-block;inline-size:50px;block-size:10px}</style>)html"
        u8R"html(<p style="width:120px;margin:0;transform-origin:0 0;transform:translateY(120px) )html"
        u8R"html(rotate(-90deg)"><span style="background:linear-gradient(to left,red,blue)"><i></i><i>)html"
        u8R"html(</i><i></i><i></i></span></p>)html"},
       {u8R"html(<style>i{display:inline-block;inline-size:50px;block-size:10px}</style>)html"
        u8R"html(<p style="writing-mode:sideways-lr;height:120px;margin:0">)html"
        u8R"html(<span style="border:10px solid;border-image:linear-gradient(to bottom,red,blue) 10">)html"
        u8R"html(<i></i><i></i><i></i><i></i></span></p>)html",
        u8R"html(<style>i{display:inline-block;inline-size:50px;block-size:10px}</style>)html"
        u8R"html(<p style="width:120px;margin:0;transform-origin:0 0;transform:translateY(120px) )html"
        u8R"html(rotate(-90deg)"><span style="border:10px solid;border-image:linear-gradient(to )html"
        u8R"html(left,red,blue) 10"><i></i><i></i><i></i><i></i></span></p>)html"},
       {u8R"html(<style>i{display:inline-block;inline-size:50px;block-size:10px}</style>)html"
        u8R"html(<p style="width:120px;margin:0;direction:rtl">)html"
        u8R"html(<span style="border:10px solid;border-image:linear-gradient(to right,red,blue) 10">)html"
        u8R"html(<i></i><i></i><i></i><i></i></span></p>)html",
        u8R"html(<style>i{display:inline-block;inline-size:50px;block-size:10px}</style>)html"
        u8R"html(<p style="width:120px;margin:0;transform:scaleX(-1)">)html"
        u8R"html(<span style="border:10px solid;border-image:linear-gradient(to left,red,blue) 10"><i>)html"
        u8R"html(</i><i></i><i></i><i></i></span></p>)html"}});
    // Masks reach the pieces' edges, cloned pieces have borders of their own, and text clips backgrounds in
    // vertical text too.
    CheckScenesPaintLike(
      "inline-images-other",
      {{u8R"html(<style>i{display:inline-block;inline-size:50px;block-size:10px}</style>)html"
        u8R"html(<p style="writing-mode:vertical-lr;height:120px;margin:0">)html"
        u8R"html(<span style="background:gold;mask:linear-gradient(to bottom,black,transparent)"><i>)html"
        u8R"html(</i><i></i><i></i><i></i></span></p>)html",
        u8R"html(<style>i{display:inline-block;inline-size:50px;block-size:10px}</style>)html"
        u8R"html(<p style="writing-mode:vertical-lr;height:120px;margin:0">)html"
        u8R"html(<span style="background:linear-gradient(to bottom,gold,transparent)"><i></i><i></i>)html"
        u8R"html(<i></i><i></i></span></p>)html"},
       {u8R"html(<p style="writing-mode:vertical-lr;height:120px;margin:0">)html"
        u8R"html(<span style="border:10px solid;border-image:linear-gradient(to bottom,red,blue) 10;)html"
        u8R"html(box-decoration-break:clone">some<br>text of it</span></p>)html",
        u8R"html(<p style="writing-mode:vertical-lr;height:120px;margin:0">)html"
        u8R"html(<span style="border:10px solid;border-image:linear-gradient(to bottom,red,blue) )html"
        u8R"html(10">some</span><br><span style="border:10px solid;border-image:linear-gradient(to )html"
        u8R"html(bottom,red,blue) 10">text of it</span></p>)html"},
       {u8R"html(<p style="writing-mode:vertical-rl;margin:0">)html"
        u8R"html(<span style="background:linear-gradient(to bottom,red,blue);background-clip:text;)html"
        u8R"html(color:transparent">some text</span></p>)html",
        u8R"html(<p style="writing-mode:vertical-rl;margin:0">)html"
        u8R"html(<span style="display:inline-block;background:linear-gradient(to bottom,red,blue);)html"
        u8R"html(background-clip:text;color:transparent">some text</span></p>)html"}});
  }

  TEST_CASE("FragmentPainting: blocks in inline boxes are painted between the lines around them",
            "[FragmentPainting][css2:painting-order]")
  {
    // The background of the line after it covers its text.
    CheckScenesMatchRenderTree(
      "block-between-lines",
      {u8R"html(<div>some <span style="position:relative;z-index:-1;background:gold">text)html"
       u8R"html(<div style="background:teal;height:20px;margin-bottom:-10px">block</div>more)html"
       u8R"html(</span> after</div>)html"});
  }

  TEST_CASE("FragmentPainting: an inline box's background leaves out the lines of the blocks in it",
            "[FragmentPainting][css-break-3:break-decoration]")
  {
    // Its borders and padding go on its first or last piece, or on every piece when they're cloned.
    CheckScenesMatchRenderTree(
      "inline-box-around-block",
      {u8R"html(<div><span style="border:2px solid blue;padding:0 5px;border-radius:8px;)html"
       u8R"html(background:gold">aaaa<div style="height:10px"></div>bbbb</span></div>)html",
       u8R"html(<div><span style="box-decoration-break:clone;border:2px solid blue;padding:0 5px;)html"
       u8R"html(background:linear-gradient(to right,red,blue)">aaaaaaaa<div style="height:10px">)html"
       u8R"html(</div>bbbbbbbb</span></div>)html"});
    // An image runs along its own pieces only. (The render tree counts the block's line too.)
    CheckScenesPaintLike(
      "inline-strip-around-block",
      {{u8R"html(<style>i{display:inline-block;inline-size:50px;block-size:10px}</style><div>)html"
        u8R"html(<span style="background:linear-gradient(to right,red,blue)"><i></i>)html"
        u8R"html(<div style="height:10px"></div><i></i></span></div>)html",
        u8R"html(<style>i{display:inline-block;inline-size:50px;block-size:10px}</style><div>)html"
        u8R"html(<span style="background:linear-gradient(to right,red,#7f007f)"><i></i></span>)html"
        u8R"html(<div style="height:10px"></div>)html"
        u8R"html(<span style="background:linear-gradient(to right,#7f007f,blue)"><i></i></span></div>)html"}});
  }

  TEST_CASE("FragmentPainting: right-to-left inline boxes' edges match the render tree's",
            "[FragmentPainting][css-writing-modes-4]")
  {
    CheckScenesMatchRenderTree(
      "right-to-left inline edges",
      {u8R"html(<style>i { background: lime; border: solid; border-width: 1px 6px 3px 2px; border-color: red blue )html"
       u8R"html(green orange; border-radius: 4px 0 0 9px; padding: 0 9px 0 3px; margin: 0 2px 0 12px }</style><div )html"
       u8R"html(dir=rtl style="width: 90px">aa <i>bb cc dd ee ff</i> gg</div>)html",
       u8R"html(<style>i { background: linear-gradient(to right, yellow, lime); border: solid; border-width: 1px 6px )html"
       u8R"html(3px 2px; padding: 0 9px 0 3px; margin: 0 2px 0 12px }</style><div style="width: 90px">aa <i dir=rtl>)html"
       u8R"html(bb cc dd ee ff</i> gg</div><div dir=rtl style="width: 90px">aa <i dir=ltr>bb cc dd ee ff</i> gg</div>)html",
       u8R"html(<style>i { background: lime; border: solid; border-width: 1px 6px 3px 2px; padding: 0 9px 0 3px; )html"
       u8R"html(box-decoration-break: clone; box-shadow: 2px 2px gray }</style><div dir=rtl style="width: 120px">aa )html"
       u8R"html(<i>bb cc dd ee ff</i> gg</div>)html",
       u8R"html(<style>i { background: lime; border: solid; border-width: 6px 1px 2px 3px; padding: 9px 0 3px }</style>)html"
       u8R"html(<div dir=rtl style="writing-mode: vertical-rl; height: 90px">aa <i>bb cc dd ee</i> gg</div>)html"});
  }

  TEST_CASE("FragmentPainting: upright glyphs run down vertical lines",
            "[FragmentPainting][css-writing-modes-4:text-orientation]")
  {
    // Its glyphs are squares, or a bar under the baseline for `p`, which is halfway along its advance.
    REQUIRE(AddSquareFont());
    // With their shadows and emphasis marks. (Both engines draw the references' boxes.)
    CheckScenesPaintLike(
      "upright-glyphs",
      {{u8R"html(<div style="writing-mode:vertical-rl;text-orientation:upright;)html"
        u8R"html(font:20px/20px 'Ahem CFF'">XpX</div>)html",
        u8R"html(<style>i{position:absolute;left:0;width:20px;background:black}</style>)html"
        u8R"html(<div style="position:relative;height:60px"><i style="top:0;height:20px"></i>)html"
        u8R"html(<i style="top:28px;height:4px"></i><i style="top:40px;height:20px"></i></div>)html"},
       {u8R"html(<div style="writing-mode:vertical-rl;text-orientation:upright;)html"
        u8R"html(font:20px/40px 'Ahem CFF';letter-spacing:5px;color:teal">XpX</div>)html",
        u8R"html(<style>i{position:absolute;left:10px;width:20px;background:teal}</style>)html"
        u8R"html(<div style="position:relative;height:60px"><i style="top:0;height:20px"></i>)html"
        u8R"html(<i style="top:33px;height:4px"></i><i style="top:50px;height:20px"></i></div>)html"},
       {u8R"html(<div style="writing-mode:vertical-lr;text-orientation:upright;)html"
        u8R"html(font:20px/40px 'Ahem CFF';letter-spacing:5px;color:teal">XpX</div>)html",
        u8R"html(<style>i{position:absolute;left:10px;width:20px;background:teal}</style>)html"
        u8R"html(<div style="position:relative;height:60px"><i style="top:0;height:20px"></i>)html"
        u8R"html(<i style="top:33px;height:4px"></i><i style="top:50px;height:20px"></i></div>)html"},
       {u8R"html(<div style="writing-mode:vertical-rl;text-orientation:upright;)html"
        u8R"html(font:20px/20px 'Ahem CFF';text-shadow:30px 5px red">pX</div>)html",
        u8R"html(<style>i{position:absolute;left:0;width:20px;background:black}</style>)html"
        u8R"html(<div style="position:relative;height:60px"><i style="left:30px;top:13px;height:4px;)html"
        u8R"html(background:red"></i><i style="left:30px;top:25px;height:20px;background:red"></i>)html"
        u8R"html(<i style="top:8px;height:4px"></i><i style="top:20px;height:20px"></i></div>)html"},
       {u8R"html(<div style="writing-mode:vertical-rl;text-orientation:upright;)html"
        u8R"html(font:20px/20px 'Ahem CFF';transform:rotate(90deg);transform-origin:10px 10px;)html"
        u8R"html(width:20px">pX</div>)html",
        u8R"html(<style>i{position:absolute;top:0;height:20px;background:black}</style>)html"
        u8R"html(<div style="position:relative;height:60px"><i style="left:8px;width:4px"></i>)html"
        u8R"html(<i style="left:-20px;width:20px"></i></div>)html"},
       {u8R"html(<div style="writing-mode:vertical-rl;font:20px/20px 'Ahem CFF'">XpX</div>)html",
        u8R"html(<style>i{position:absolute;left:0;background:black}</style>)html"
        u8R"html(<div style="position:relative;height:60px"><i style="top:0;height:20px;width:20px">)html"
        u8R"html(</i><i style="top:20px;height:20px;width:4px"></i>)html"
        u8R"html(<i style="top:40px;height:20px;width:20px"></i></div>)html"},
       {u8R"html(<div style="writing-mode:vertical-rl;text-orientation:upright;)html"
        u8R"html(font:20px/20px 'Ahem CFF';text-emphasis:'X' red;margin-left:0">Xp</div>)html",
        u8R"html(<style>i{position:absolute;left:0;width:20px;background:black}</style>)html"
        u8R"html(<div style="position:relative;height:60px"><i style="top:0;height:20px"></i>)html"
        u8R"html(<i style="top:28px;height:4px"></i><i style="left:20px;top:5px;width:10px;)html"
        u8R"html(height:10px;background:red"></i><i style="left:20px;top:25px;width:10px;height:10px;)html"
        u8R"html(background:red"></i></div>)html"}});
  }

  TEST_CASE("FragmentPainting: first lines and letters are painted in their styles",
            "[FragmentPainting][css-pseudo-4:first-line-inheritance]")
  {
    // Their padding, borders, margins and shadows, and the containing blocks they form, are in ems of the
    // first line's font there.
    CheckScenesPaintLike(
      "first-line-edges",
      {{u8R"html(<style>div{font:20px/40px 'Liberation Sans';width:150px}div::first-line{font-size:30)html"
        u8R"html(px;color:green}.s{padding:0 .5em;background:silver}</style>)html"
        u8R"html(<div>a<span class="s">bc</span>d eeeeee ffff</div>)html",
        u8R"html(<style>div{font:20px/40px 'Liberation Sans';width:150px}.f{font-size:30px;)html"
        u8R"html(color:green;white-space:nowrap}.s{padding:0 15px;background:silver}</style>)html"
        u8R"html(<div class="f">a<span class="s">bc</span>d</div><div>eeeeee ffff</div>)html"},
       {u8R"html(<style>div{font:20px/40px 'Liberation Sans';width:150px}div::first-line{font-size:30)html"
        u8R"html(px;color:green}.s{border:.2em solid;border-radius:.5em;margin:0 .5em}</style>)html"
        u8R"html(<div>a<span class="s">bc</span>d eeeeee ffff</div>)html",
        u8R"html(<style>div{font:20px/40px 'Liberation Sans';width:150px}.f{font-size:30px;)html"
        u8R"html(color:green;white-space:nowrap}.s{border:6px solid;border-radius:15px;)html"
        u8R"html(margin:0 15px}</style><div class="f">a<span class="s">bc</span>d</div>)html"
        u8R"html(<div>eeeeee ffff</div>)html"},
       {u8R"html(<style>div{font:20px/40px 'Liberation Sans';width:150px}div::first-line{font-size:30)html"
        u8R"html(px;color:green}.s{box-shadow:.2em .2em red;background:silver}</style>)html"
        u8R"html(<div>a<span class="s">bc</span>d eeeeee ffff</div>)html",
        u8R"html(<style>div{font:20px/40px 'Liberation Sans';width:150px}.f{font-size:30px;)html"
        u8R"html(color:green;white-space:nowrap}.s{box-shadow:6px 6px red;background:silver}</style>)html"
        u8R"html(<div class="f">a<span class="s">bc</span>d</div><div>eeeeee ffff</div>)html"},
       {u8R"html(<style>div{font:20px/40px 'Liberation Sans';width:150px}div::first-line{font-size:30)html"
        u8R"html(px;color:green}.s{padding:0 .5em;background:silver}b{border:.1em solid}</style>)html"
        u8R"html(<div>a<span class="s">b<b>c</b>d</span> eeeeee ffff</div>)html",
        u8R"html(<style>div{font:20px/40px 'Liberation Sans';width:150px}.f{font-size:30px;)html"
        u8R"html(color:green;white-space:nowrap}.s{padding:0 15px;)html"
        u8R"html(background:silver}b{border:3px solid}</style><div class="f">a<span )html"
        u8R"html(class="s">b<b>c</b>d</span></div><div>eeeeee ffff</div>)html"},
       {u8R"html(<style>div{font:20px/40px 'Liberation Sans';width:150px;)html"
        u8R"html(direction:rtl}div::first-line{font-size:30px;color:green}.s{padding-left:.5em;)html"
        u8R"html(border-right:.2em solid;background:silver}</style>)html"
        u8R"html(<div>a<span class="s">bc</span>d eeeeee ffff</div>)html",
        u8R"html(<style>div{font:20px/40px 'Liberation Sans';width:150px;)html"
        u8R"html(direction:rtl}.f{font-size:30px;color:green;white-space:nowrap}.s{padding-left:15px;)html"
        u8R"html(border-right:6px solid;background:silver}</style>)html"
        u8R"html(<div class="f">a<span class="s">bc</span>d</div><div>eeeeee ffff</div>)html"},
       {u8R"html(<style>div{font:20px/40px 'Liberation Sans';width:150px;)html"
        u8R"html(text-wrap:balance}div::first-line{font-size:30px;color:green}.s{padding:0 .5em;)html"
        u8R"html(background:silver}</style><div>a <span class="s">bc</span> d eeeeee ffff gg</div>)html",
        u8R"html(<style>div{font:20px/40px 'Liberation Sans';width:150px}.f{font-size:30px;)html"
        u8R"html(color:green;white-space:nowrap}.s{padding:0 15px;background:silver}</style>)html"
        u8R"html(<div class="f">a <span class="s">bc</span> d</div><div>eeeeee ffff gg</div>)html"},
       {u8R"html(<style>div{font:20px/40px 'Liberation Sans';width:max-content;)html"
        u8R"html(background:#eee}div::first-line{font-size:30px;color:green}.s{padding:0 .5em;)html"
        u8R"html(background:silver}</style><div>a<span class="s">bc</span>d</div>)html",
        u8R"html(<style>div{font:20px/40px 'Liberation Sans';width:max-content;)html"
        u8R"html(background:#eee}.f{font-size:30px;color:green;white-space:nowrap}.s{padding:0 15px;)html"
        u8R"html(background:silver}</style><div class="f">a<span class="s">bc</span>d</div>)html"},
       {u8R"html(<style>div{font:20px/40px 'Liberation Sans';width:150px}div::first-line{font-size:30)html"
        u8R"html(px;color:green}span{position:relative;border:.2em solid}i{position:absolute;inset:0;)html"
        u8R"html(background:rgb(255 0 0/.4)}</style><div>a<span>bc<i></i></span>d eeeeee ffff</div>)html",
        u8R"html(<style>div{font:20px/40px 'Liberation Sans';width:150px}.f{font-size:30px;)html"
        u8R"html(color:green;white-space:nowrap}span{position:relative;)html"
        u8R"html(border:6px solid}i{position:absolute;inset:0;background:rgb(255 0 0/.4)}</style>)html"
        u8R"html(<div class="f">a<span>bc<i></i></span>d</div><div>eeeeee ffff</div>)html"}});
    // Each piece of an inline box is in its line's style, but its outline in the first one's.
    CheckScenesPaintLike(
      "first-line-pieces",
      {{u8R"html(<style>div{font:20px/40px 'Liberation Sans';width:150px}div::first-line{font-size:30)html"
        u8R"html(px;color:green}span{padding:0 .5em;background:linear-gradient(currentcolor,currentco)html"
        u8R"html(lor)}</style><div>a<span>bc d eeeeee ffff</span> g</div>)html",
        u8R"html(<style>div{font:20px/40px 'Liberation Sans';width:150px}.f{font-size:30px;)html"
        u8R"html(color:green;white-space:nowrap}.p{padding-left:15px;)html"
        u8R"html(background:green}.q{padding-right:10px;background:black}</style>)html"
        u8R"html(<div class="f">a<span class="p">bc d</span></div><div>)html"
        u8R"html(<span class="q">eeeeee ffff</span> g</div>)html"},
       {u8R"html(<style>div{font:20px/40px 'Liberation Sans';width:150px}div::first-line{font-size:30)html"
        u8R"html(px;color:green}span{border:.2em solid}</style><div>a<span>bc d eeeeee ffff</span> )html"
        u8R"html(g</div>)html",
        u8R"html(<style>div{font:20px/40px 'Liberation Sans';width:150px}.f{font-size:30px;)html"
        u8R"html(color:green;white-space:nowrap}.p{border:6px solid;)html"
        u8R"html(border-right:0}.q{border:4px solid;border-left:0}</style>)html"
        u8R"html(<div class="f">a<span class="p">bc d</span></div><div>)html"
        u8R"html(<span class="q">eeeeee ffff</span> g</div>)html"},
       {u8R"html(<style>div{font:20px/40px 'Liberation Sans';width:150px}div::first-line{font-size:30)html"
        u8R"html(px;color:green}span{box-decoration-break:clone;padding:0 .5em;)html"
        u8R"html(background:silver}</style><div>a<span>bc d eeeeee ffff</span> g</div>)html",
        u8R"html(<style>div{font:20px/40px 'Liberation Sans';width:150px}.f{font-size:30px;)html"
        u8R"html(color:green;white-space:nowrap}.p{padding:0 15px;)html"
        u8R"html(background:silver}.q{padding:0 10px;background:silver}</style>)html"
        u8R"html(<div class="f">a<span class="p">bc d</span></div><div>)html"
        u8R"html(<span class="q">eeeeee ffff</span> g</div>)html"},
       {u8R"html(<style>div{font:20px/40px 'Liberation Sans';width:150px}div::first-line{font-size:30)html"
        u8R"html(px;color:green}span{position:relative;top:.5em;background:silver}</style>)html"
        u8R"html(<div>a<span>bc d eeeeee ffff</span> g</div>)html",
        u8R"html(<style>div{font:20px/40px 'Liberation Sans';width:150px}.f{font-size:30px;)html"
        u8R"html(color:green;white-space:nowrap}.p{position:relative;top:15px;)html"
        u8R"html(background:silver}.q{position:relative;top:10px;background:silver}</style>)html"
        u8R"html(<div class="f">a<span class="p">bc d</span></div><div>)html"
        u8R"html(<span class="q">eeeeee ffff</span> g</div>)html"},
       {u8R"html(<style>div{font:20px/40px 'Liberation Sans';width:150px}div::first-line{font-size:30)html"
        u8R"html(px;color:green}span{outline:3px solid}</style><div>a<span>bc d eeeeee ffff</span> )html"
        u8R"html(g</div>)html",
        u8R"html(<style>div{font:20px/40px 'Liberation Sans';width:150px}.f{font-size:30px;)html"
        u8R"html(color:green;white-space:nowrap}.p{outline:3px solid green}.q{outline:3px solid )html"
        u8R"html(green}</style><div class="f">a<span class="p">bc d</span></div><div>)html"
        u8R"html(<span class="q">eeeeee ffff</span> g</div>)html"}});
    // The first block in the flow has its ancestors' first line, but not a block after something else.
    CheckScenesPaintLike(
      "first-line-boxes",
      {{u8R"html(<style>body{font:20px/24px 'Liberation Sans'}.l::first-line{color:green;)html"
        u8R"html(font-size:26px}</style><div class="l"><i style="float:right">f</i><div>Text</div>)html"
        u8R"html(</div><div class="l"><b>ab</b><div>Text</div></div>)html",
        u8R"html(<style>body{font:20px/24px 'Liberation Sans'}.g{color:green;font-size:26px}</style>)html"
        u8R"html(<div><i style="float:right">f</i><div class="g">Text</div></div><div class="g">)html"
        u8R"html(<b>ab</b></div><div>Text</div>)html"},
       {u8R"html(<style>body{font:20px/24px 'Liberation Sans'}.l::first-line{color:green;)html"
        u8R"html(font-size:26px}</style><div class="l"><div style="overflow:hidden">Text</div><div>)html"
        u8R"html(<p style="margin:0">Text</p></div></div><div class="l">)html"
        u8R"html(<div style="display:flex">ab</div><div>Text</div></div>)html",
        u8R"html(<style>body{font:20px/24px 'Liberation Sans'}.g{color:green;font-size:26px}</style>)html"
        u8R"html(<div class="g">Text</div><div>Text</div><div>ab</div><div>Text</div>)html"},
       {u8R"html(<style>body{font:20px/24px 'Liberation Sans'}.l::first-line{color:green;)html"
        u8R"html(font-size:26px}.l::after{content:"after";display:block}</style>)html"
        u8R"html(<div class="l">Text</div><div class="l"></div>)html",
        u8R"html(<style>body{font:20px/24px 'Liberation Sans'}.g{color:green;font-size:26px}</style>)html"
        u8R"html(<div class="g">Text</div><div>after</div><div class="g">after</div>)html"}});
    // What's on it inherits from it: through display: contents, quotes and rubies, from nested ones, and past
    // a ::first-line that can't apply.
    CheckScenesPaintLike(
      "first-line-inheritance",
      {{u8R"html(<style>body{font:20px/24px 'Liberation Sans'}.l::first-line{color:green;)html"
        u8R"html(font-size:26px}</style><div class="l"><span style="display:contents;)html"
        u8R"html(color:blue">ab <b>Text</b></span> cd</div>)html",
        u8R"html(<style>body{font:20px/24px 'Liberation Sans'}.g{color:green;font-size:26px}</style>)html"
        u8R"html(<div class="g"><span style="color:blue">ab <b>Text</b></span> cd</div>)html"},
       {u8R"html(<style>body{font:20px/24px 'Liberation Sans'}.l::first-line{color:green;)html"
        u8R"html(font-size:26px}</style><div class="l"><q>Text</q> <ruby>ab<rt>c</rt></ruby></div>)html",
        u8R"html(<style>body{font:20px/24px 'Liberation Sans'}.g{color:green;font-size:26px}</style>)html"
        u8R"html(<div class="g"><q>Text</q> <ruby>ab<rt style="font-size:10px;color:black">c</rt>)html"
        u8R"html(</ruby></div>)html"},
       {u8R"html(<style>body{font:20px/24px 'Liberation Sans'}.o::first-line{color:green}.i::first-li)html"
        u8R"html(ne{font-size:26px}</style><div class="o"><div class="i">Text</div></div>)html",
        u8R"html(<style>body{font:20px/24px 'Liberation Sans'}.g{color:green;font-size:26px}</style>)html"
        u8R"html(<div class="g">Text</div>)html"},
       {u8R"html(<style>body{font:20px/24px 'Liberation Sans'}*::first-line{color:green}</style>)html"
        u8R"html(<div>a <b>Text</b> <i style="color:blue">it</i></div>)html",
        u8R"html(<style>body{font:20px/24px 'Liberation Sans'}</style>)html"
        u8R"html(<div style="color:green">a <b>Text</b> <i style="color:blue">it</i></div>)html"}});
    // A first letter is found past empty inline boxes, in formatting contexts' roots and in rubies.
    CheckScenesPaintLike(
      "first-letters",
      {{u8R"html(<style>body{font:20px/24px 'Liberation Sans'}.f::first-letter{color:red}</style>)html"
        u8R"html(<div class="f"><b></b> <i>Text</i></div><div class="f">)html"
        u8R"html(<div style="overflow:hidden">Text</div></div><div class="f"><ruby>Text<rt>a</rt>)html"
        u8R"html(</ruby></div>)html",
        u8R"html(<style>body{font:20px/24px 'Liberation Sans'}u{color:red;)html"
        u8R"html(text-decoration:none}</style><div><i><u>T</u>ext</i></div><div><u>T</u>ext</div>)html"
        u8R"html(<div><ruby><u>T</u>ext<rt>a</rt></ruby></div>)html"}});
  }

  TEST_CASE("FragmentPainting: line decorations are those of each box around the text",
            "[FragmentPainting][css-text-decor-4:line-decoration]")
  {
    REQUIRE(AddSquareFont());
    CheckScenesPaintLike(
      "line-decorations",
      {// Each keeps its own colour, over that of the box around it.
       {u8R"html(<style>body{margin:0;font:20px/40px 'Ahem CFF';color:transparent;)html"
        u8R"html(text-decoration-skip-ink:none} div{width:240px}p{margin:0}b{position:absolute;)html"
        u8R"html(display:block}</style><div style='text-decoration:underline overline 2px red'>)html"
        u8R"html(<u style='text-decoration:underline 2px blue'>XX</u>X</div>)html",
        u8R"html(<style>body{margin:0;font:20px/40px 'Ahem CFF';color:transparent;)html"
        u8R"html(text-decoration-skip-ink:none} div{width:240px}p{margin:0}b{position:absolute;)html"
        u8R"html(display:block}</style><b style='left:0px;top:27px;width:60px;height:2px;)html"
        u8R"html(background:red'></b><b style='left:0px;top:27px;width:40px;height:2px;)html"
        u8R"html(background:blue'></b><b style='left:0px;top:10px;width:60px;height:2px;)html"
        u8R"html(background:red'></b>)html"},
       // Those of blocks around the line's keep their thickness.
       {u8R"html(<style>body{margin:0;font:20px/40px 'Ahem CFF';color:transparent;)html"
        u8R"html(text-decoration-skip-ink:none} div{width:240px}p{margin:0}b{position:absolute;)html"
        u8R"html(display:block}</style><div style='text-decoration:underline 4px red'><p>XX</p>)html"
        u8R"html(</div>)html",
        u8R"html(<style>body{margin:0;font:20px/40px 'Ahem CFF';color:transparent;)html"
        u8R"html(text-decoration-skip-ink:none} div{width:240px}p{margin:0}b{position:absolute;)html"
        u8R"html(display:block}</style><b style='left:0px;top:27px;width:40px;height:4px;)html"
        u8R"html(background:red'></b>)html"},
       // A line-through goes through the middle of each font.
       {u8R"html(<style>body{margin:0;font:20px/40px 'Ahem CFF';color:transparent;)html"
        u8R"html(text-decoration-skip-ink:none} div{width:240px}p{margin:0}b{position:absolute;)html"
        u8R"html(display:block}</style><s style='text-decoration:line-through 4px red'>X<span )html"
        u8R"html(style='font-size:40px'>X</span></s>)html",
        u8R"html(<style>body{margin:0;font:20px/40px 'Ahem CFF';color:transparent;)html"
        u8R"html(text-decoration-skip-ink:none} div{width:240px}p{margin:0}b{position:absolute;)html"
        u8R"html(display:block}</style><b style='left:0px;top:26px;width:20px;height:4px;)html"
        u8R"html(background:red'></b><b style='left:20px;top:21px;width:40px;height:4px;)html"
        u8R"html(background:red'></b>)html"},
       // A block and its `::first-line` both decorate its first line.
       {u8R"html(<style>body{margin:0;font:20px/40px 'Ahem CFF';color:transparent;)html"
        u8R"html(text-decoration-skip-ink:none}.l::first-line{text-decoration:overline 2px blue} )html"
        u8R"html(div{width:240px}p{margin:0}b{position:absolute;display:block}</style>)html"
        u8R"html(<div class=l style='text-decoration:underline 4px red'>XX<br>X</div>)html",
        u8R"html(<style>body{margin:0;font:20px/40px 'Ahem CFF';color:transparent;)html"
        u8R"html(text-decoration-skip-ink:none} div{width:240px}p{margin:0}b{position:absolute;)html"
        u8R"html(display:block}</style><b style='left:0px;top:27px;width:40px;height:4px;)html"
        u8R"html(background:red'></b><b style='left:0px;top:10px;width:40px;height:2px;)html"
        u8R"html(background:blue'></b><b style='left:0px;top:67px;width:20px;height:4px;)html"
        u8R"html(background:red'></b>)html"},
       // `currentcolor` is that of the first line in it.
       {u8R"html(<style>body{margin:0;font:20px/40px 'Ahem CFF';color:transparent;)html"
        u8R"html(text-decoration-skip-ink:none}.l::first-line{color:green} )html"
        u8R"html(div{width:240px}p{margin:0}b{position:absolute;display:block}</style><div class=l>)html"
        u8R"html(<span style='text-decoration:overline 2px'>pp</span></div>)html",
        u8R"html(<style>body{margin:0;font:20px/40px 'Ahem CFF';color:transparent;)html"
        u8R"html(text-decoration-skip-ink:none} div{width:240px}p{margin:0}b{position:absolute;)html"
        u8R"html(display:block}</style><b style='left:0px;top:26px;width:40px;height:4px;)html"
        u8R"html(background:green'></b><b style='left:0px;top:10px;width:40px;height:2px;)html"
        u8R"html(background:green'></b>)html"},
       // They go on through word spacing.
       {u8R"html(<style>body{margin:0;font:20px/40px 'Ahem CFF';color:transparent;)html"
        u8R"html(text-decoration-skip-ink:none} div{width:240px}p{margin:0}b{position:absolute;)html"
        u8R"html(display:block}</style><u style='word-spacing:20px;)html"
        u8R"html(text-decoration:underline 4px red'>X X</u>)html",
        u8R"html(<style>body{margin:0;font:20px/40px 'Ahem CFF';color:transparent;)html"
        u8R"html(text-decoration-skip-ink:none} div{width:240px}p{margin:0}b{position:absolute;)html"
        u8R"html(display:block}</style><b style='left:0px;top:27px;width:80px;height:4px;)html"
        u8R"html(background:red'></b>)html"},
       // They don't go into atomic inlines.
       {u8R"html(<style>body{margin:0;font:20px/40px 'Ahem CFF';color:transparent;)html"
        u8R"html(text-decoration-skip-ink:none} div{width:240px}p{margin:0}b{position:absolute;)html"
        u8R"html(display:block}</style><div style='text-decoration:underline 4px red'>X<span )html"
        u8R"html(style='display:inline-block'>X</span>X</div>)html",
        u8R"html(<style>body{margin:0;font:20px/40px 'Ahem CFF';color:transparent;)html"
        u8R"html(text-decoration-skip-ink:none} div{width:240px}p{margin:0}b{position:absolute;)html"
        u8R"html(display:block}</style><b style='left:0px;top:27px;width:20px;height:4px;)html"
        u8R"html(background:red'></b><b style='left:40px;top:27px;width:20px;height:4px;)html"
        u8R"html(background:red'></b>)html"},
       // Down vertical lines, they're beside the text.
       {u8R"html(<style>body{margin:0;font:20px/40px 'Ahem CFF';color:transparent;)html"
        u8R"html(text-decoration-skip-ink:none} div{width:240px}p{margin:0}b{position:absolute;)html"
        u8R"html(display:block}</style><div style='writing-mode:vertical-rl;width:40px;height:100px;)html"
        u8R"html(text-decoration:underline 4px red'>X<u style='text-decoration:underline 2px )html"
        u8R"html(blue'>X</u></div>)html",
        u8R"html(<style>body{margin:0;font:20px/40px 'Ahem CFF';color:transparent;)html"
        u8R"html(text-decoration-skip-ink:none} div{width:240px}p{margin:0}b{position:absolute;)html"
        u8R"html(display:block}</style><b style='left:5px;top:0px;width:4px;height:40px;)html"
        u8R"html(background:red'></b><b style='left:7px;top:20px;width:2px;height:20px;)html"
        u8R"html(background:blue'></b>)html"},
       // Thick dots are round.
       {u8R"html(<style>body{margin:0;font:20px/40px 'Ahem CFF';color:transparent;)html"
        u8R"html(text-decoration-skip-ink:none} div{width:240px}p{margin:0}b{position:absolute;)html"
        u8R"html(display:block}</style><u style='text-decoration:underline dotted 6px red'>XXX</u>)html",
        u8R"html(<style>body{margin:0;font:20px/40px 'Ahem CFF';color:transparent;)html"
        u8R"html(text-decoration-skip-ink:none} div{width:240px}p{margin:0}b{position:absolute;)html"
        u8R"html(display:block}</style><b style='left:0px;top:27px;width:6px;height:6px;)html"
        u8R"html(background:red;border-radius:50%'></b><b style='left:12px;top:27px;width:6px;)html"
        u8R"html(height:6px;background:red;border-radius:50%'></b>)html"
        u8R"html(<b style='left:24px;top:27px;width:6px;height:6px;background:red;)html"
        u8R"html(border-radius:50%'></b><b style='left:36px;top:27px;width:6px;height:6px;)html"
        u8R"html(background:red;border-radius:50%'></b><b style='left:48px;top:27px;width:6px;)html"
        u8R"html(height:6px;background:red;border-radius:50%'></b>)html"},
       // A floated first letter's is under it.
       {u8R"html(<style>body{margin:0;font:20px/40px 'Ahem CFF';color:transparent;)html"
        u8R"html(text-decoration-skip-ink:none}.f::first-letter{float:left;font-size:40px;)html"
        u8R"html(text-decoration:underline 4px red} div{width:240px}p{margin:0}b{position:absolute;)html"
        u8R"html(display:block}</style><p class=f>X</p>)html",
        u8R"html(<style>body{margin:0;font:20px/40px 'Ahem CFF';color:transparent;)html"
        u8R"html(text-decoration-skip-ink:none} div{width:240px}p{margin:0}b{position:absolute;)html"
        u8R"html(display:block}</style><b style='left:0px;top:34px;width:40px;height:4px;)html"
        u8R"html(background:red'></b>)html"},
       // What's in a layer isn't cut off where its text's own line would end.
       {u8R"html(<style>body{margin:0;font:20px/40px 'Ahem CFF';color:transparent;)html"
        u8R"html(text-decoration-skip-ink:none} div{width:240px}p{margin:0}b{position:absolute;)html"
        u8R"html(display:block}</style><div style='line-height:20px;opacity:.5;)html"
        u8R"html(text-decoration:underline 12px red'><span style='text-decoration-thickness:1px'>XX<)html"
        u8R"html(/span></div>)html",
        u8R"html(<style>body{margin:0;font:20px/40px 'Ahem CFF';color:transparent;)html"
        u8R"html(text-decoration-skip-ink:none} div{width:240px}p{margin:0}b{position:absolute;)html"
        u8R"html(display:block}</style><b style='left:0px;top:17px;width:40px;height:12px;)html"
        u8R"html(background:red;opacity:.5'></b>)html"}},
      8u);
  }

  // FIXME: Text is transformed before it's known what's on the first line.
  TEST_CASE("FragmentPainting: a first line's text is transformed as it says",
            "[FragmentPainting][css-pseudo-4:first-line-styling]")
  {
    CheckScenesPaintLike(
      "first-line-transform",
      {{u8"<style>p::first-line{text-transform:uppercase}</style><p>first<br>second</p>",
        u8"<p>FIRST<br>second</p>"},
       {u8"<style>p::first-line{text-transform:uppercase}</style><p>\u00df\ufb01n<br>\ufb01n</p>",
        u8"<p>SSFIN<br>\ufb01n</p>"},
       {u8"<style>p{text-transform:uppercase}p::first-line{text-transform:capitalize}</style>"
        u8"<p>one t<b>wo</b><br>three</p>",
        u8"<p>One T<b>wo</b><br>THREE</p>"}});
  }

  TEST_CASE("FragmentPainting: letters join up across inline boxes",
            "[FragmentPainting][css-text-3:boundary-shaping]")
  {
    CheckScenesPaintAlike(
      "joined-letters",
      {{u8R"html(<div dir=rtl style='font-size:40px;line-height:50px'>ع<span style=color:blue>ع</span>ع</div>)html",
        u8R"html(<div dir=rtl style='font-size:40px;line-height:50px'>ع&zwj;<span style=color:blue>&zwj;ع&zwj;</span>&zwj;ع</div>)html"},
       {u8R"html(<div dir=rtl style='font-size:40px;line-height:50px;writing-mode:vertical-rl;height:180px'>ع<span style=color:blue>ع</span>ع</div>)html",
        u8R"html(<div dir=rtl style='font-size:40px;line-height:50px;writing-mode:vertical-rl;height:180px'>ع&zwj;<span style=color:blue>&zwj;ع&zwj;</span>&zwj;ع</div>)html"},
       {u8R"html(<div dir=rtl style='font-size:40px;line-height:50px'>عع<span style=color:blue>ع</span> ع<b style=font-weight:400;color:red>ع</b></div>)html",
        u8R"html(<div dir=rtl style='font-size:40px;line-height:50px'>عع&zwj;<span style=color:blue>&zwj;ع</span> ع&zwj;<b style=font-weight:400;color:red>&zwj;ع</b></div>)html"}});
  }

  TEST_CASE("FragmentPainting: markers of list items that are pseudo-elements match the render tree's",
            "[FragmentPainting][css-lists-3:marker-pseudo]")
  {
    CheckScenesMatchRenderTree(
      "pseudo-element-markers",
      {u8R"html(<!DOCTYPE html><style>body{margin:0;font:16px 'Arial'}div{margin-left:60px;text-transform:uppercase}div::before{content:'x';display:list-item;list-style:inside 'abc '}</style><div>y</div>)html",
       u8R"html(<!DOCTYPE html><style>body{margin:0;font:16px 'Arial'}div{margin-left:60px;font-variant-numeric:oldstyle-nums proportional-nums;font-family:'Constantia'}div::before{content:'x';display:list-item;list-style:outside decimal}</style><div>y</div>)html",
       u8R"html(<!DOCTYPE html><style>body{margin:0;font:16px 'Arial'}div{margin-left:60px;unicode-bidi:bidi-override;direction:rtl;width:200px}div::before{content:'xy';display:list-item;list-style:inside 'ab1 '}</style><div>y</div>)html",
       u8R"html(<!DOCTYPE html><style>body{margin:0;font:16px 'Arial'}div{margin-left:60px;white-space:normal}div::before{content:'x';display:list-item;list-style:inside 'a   b  '}</style><div>y</div>)html",
       u8R"html(<!DOCTYPE html><style>body{margin:0;font:16px 'Arial'}div{margin-left:60px;width:30px}div::before{content:'x';display:list-item;list-style:inside 'ab cd ef '}</style><div>y</div>)html",
       u8R"html(<!DOCTYPE html><style>body{margin:0;font:16px 'Arial'}div{margin-left:60px;}div::after{content:'x';display:list-item;list-style:outside lower-roman;counter-set:list-item 3}</style><div>y</div>)html"});
  }

  TEST_CASE("FragmentPainting: text split into inline boxes looks as it does whole",
            "[FragmentPainting][css-text-3:boundary-shaping]")
  {
    CheckScenesPaintAlike(
      "split-text",
      {{u8R"html(<!DOCTYPE html><style>body{margin:0}p{margin:4px;font:32px 'Arial'}</style><p dir=rtl>س<b style='font-weight:normal'>ل</b>ا<span>م ع</span>لي</p>)html",
        u8R"html(<!DOCTYPE html><style>body{margin:0}p{margin:4px;font:32px 'Arial'}</style><p dir=rtl>سلام علي</p>)html"},
       {u8R"html(<!DOCTYPE html><style>body{margin:0}p{margin:4px;font:32px 'Arial'}</style><p dir=rtl><span>سل</span><span>ام</span> <span>ع</span>لي</p>)html",
        u8R"html(<!DOCTYPE html><style>body{margin:0}p{margin:4px;font:32px 'Arial'}</style><p dir=rtl>سلام علي</p>)html"},
       {u8R"html(<!DOCTYPE html><style>body{margin:0}p{margin:4px;font:32px 'Arial'}</style><p dir=ltr>س<b style='font-weight:normal'>ل</b>ا<span>م ع</span>لي</p>)html",
        u8R"html(<!DOCTYPE html><style>body{margin:0}p{margin:4px;font:32px 'Arial'}</style><p dir=ltr>سلام علي</p>)html"},
       {u8R"html(<!DOCTYPE html><style>body{margin:0}p{margin:4px;font:32px 'Arial'}</style><p dir=ltr><span>سل</span><span>ام</span> <span>ع</span>لي</p>)html",
        u8R"html(<!DOCTYPE html><style>body{margin:0}p{margin:4px;font:32px 'Arial'}</style><p dir=ltr>سلام علي</p>)html"},
       {u8R"html(<!DOCTYPE html><style>body{margin:0}p{margin:4px;font:32px 'Arial'}</style><p dir=rtl><span>سل</span><span>ام</span> <span>ع</span>لي abc س<b style='font-weight:normal'>ل</b>ا<span>م ع</span>لي</p>)html",
        u8R"html(<!DOCTYPE html><style>body{margin:0}p{margin:4px;font:32px 'Arial'}</style><p dir=rtl>سلام علي abc سلام علي</p>)html"}});
  }
}
