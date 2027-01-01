#include "catch2/catch_approx.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/BoxLayout/SVGFixture.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/SVG/Elements/SVGElement.hpp"
#include <format>
#include <string>

namespace krys::web::layout::tests
{
  namespace
  {
    /// @brief @p content in a 400x300 `<svg>`, in 10px Ahem: each character is 10 wide, and reaches 8 over
    /// its baseline and 2 under it.
    KRYS_NODISCARD SVGFixture SVGTextFixture(utf8_stringview content)
    {
      auto body = utf8_string(u8"<svg id=svg width=400 height=300>");
      body += content;
      body += u8"</svg>";
      return SVGFixture(body);
    }

    /// @brief The text of the `<text>` with the id `t` in @p content, as SVGFixture::TextOf() dumps it.
    KRYS_NODISCARD std::string SVGTextIn(utf8_stringview content)
    {
      return SVGTextFixture(content).TextOf(u8"t");
    }
  }

  TEST_CASE("SVGTextLayout: where text goes", "[Layout][SVGTextLayout][svg:TextLayoutAlgorithm]")
  {
    CHECK(SVGTextIn(u8"<text id=t>ab</text>") == "ab 0,0>20,0");
    CHECK(SVGTextIn(u8"<text id=t x=10 y=50>ab</text>") == "ab 10,50>30,50");

    // Lengths are of the viewport, or of the text's font.
    CHECK(SVGTextIn(u8"<text id=t x=10% y=1em dx=2em dy=10%>ab</text>") == "ab 60,40>80,40");

    // What's in an element goes on after what's before it.
    CHECK(SVGTextIn(u8"<text id=t x=10 y=50>a<tspan>b<a>c</a></tspan>d</text>") == "abcd 10,50>50,50");

    // White space collapses across elements, and goes at the start and end.
    CHECK(SVGTextIn(u8"<text id=t x=10 y=50>  a\n<tspan> b\t</tspan>  </text>") == "a_b 10,50>40,50");
    CHECK(SVGTextIn(u8"<text id=t x=10 y=50 xml:space=preserve> a\n b </text>") == "_a__b_ 10,50>70,50");
    CHECK(SVGTextIn(u8"<text id=t x=10 y=50 style='text-transform: uppercase'>a&szlig;</text>")
          == "ASS 10,50>40,50");

    // Spacing is part of the character it's after.
    CHECK(SVGTextIn(u8"<text id=t x=10 y=50 style='letter-spacing: 5px; word-spacing: 3px'>a b</text>")
          == "a_b 10,50>58,50");
  }

  TEST_CASE("SVGTextLayout: what is in text", "[Layout][SVGTextLayout][svg:TextElement]")
  {
    // Only text content elements and links are.
    CHECK(SVGTextIn(u8"<text id=t>a<g>b</g><rect width=9 height=9 /><text>c</text>d</text>")
          == "ad 0,0>20,0");
    CHECK(SVGTextIn(u8"<text id=t>a<!-- b -->c<desc>d</desc></text>") == "ac 0,0>20,0");
    CHECK(SVGTextIn(u8"<text id=t>a<tspan style='display: none'>b</tspan>c</text>") == "ac 0,0>20,0");
    CHECK(SVGTextIn(u8"<text id=t>a<tspan systemLanguage=xx>b</tspan><a requiredExtensions=x>c</a>d</text>")
          == "ad 0,0>20,0");

    // Their boxes are always inline ones without edges.
    CHECK(SVGTextIn(u8"<text id=t>a<tspan style='display: block; float: right; position: absolute; left: "
                    u8"3px; margin: 9px; padding: 9px; border: 9px solid'>b</tspan>c</text>")
          == "abc 0,0>30,0");
    CHECK(
      SVGTextIn(
        u8"<text id=t style='text-indent: 9px; text-align: right; padding: 9px; line-height: 3'>ab</text>")
      == "ab 0,0>20,0");
    CHECK(SVGTextIn(u8"<text id=t>a<tspan style='display: contents'>b</tspan>c</text>") == "abc 0,0>30,0");
  }

  TEST_CASE("SVGTextLayout: x and y", "[Layout][SVGTextLayout][svg:TextElementXAttribute]")
  {
    // Each value is a character's, and what comes after them follows.
    CHECK(SVGTextIn(u8"<text id=t x='10 100' y='50 60 70'>abcd</text>")
          == "a 10,50>20,50 | b 100,60>110,60 | cd 110,70>130,70");

    // Those of an element are before those of what it's in.
    CHECK(SVGTextIn(u8"<text id=t x='10 100 200 300' y=50>a<tspan x=150>bc</tspan>d</text>")
          == "a 10,50>20,50 | b 150,50>160,50 | c 200,50>210,50 | d 300,50>310,50");
    CHECK(SVGTextIn(u8"<text id=t x=10 y=50><tspan x='20 30 40'>a</tspan>b</text>") == "ab 20,50>40,50");

    // Links and what isn't rendered have none.
    CHECK(SVGTextIn(
            u8"<text id=t x=10 y=50>a<a x=100>b</a><tspan style='display: contents' x=100>c</tspan></text>")
          == "abc 10,50>40,50");

    // White space that collapses isn't counted, and what's left is.
    CHECK(SVGTextIn(u8"<text id=t x='10 50 90 130'>  a  b </text>")
          == "a 10,0>20,0 | _ 50,0>60,0 | b 90,0>100,0");
    CHECK(SVGTextIn(u8"<text id=t x='10 50 90'>a <tspan> b</tspan></text>")
          == "a 10,0>20,0 | _ 50,0>60,0 | b 90,0>100,0");

    // Nor are soft hyphens and bidi controls.
    CHECK(SVGTextIn(u8"<text id=t x='10 50 90'>a&shy;b&#x200E;&#x2068;c&#x2069;</text>")
          == "a\u00AD 10,0>20,0 | b\u200E\u2068 50,0>60,0 | c\u2069 90,0>100,0");

    // They're counted after `text-transform`.
    CHECK(SVGTextIn(u8"<text id=t x='10 50 90 130' style='text-transform: uppercase'>a&szlig;b</text>")
          == "A 10,0>20,0 | S 50,0>60,0 | S 90,0>100,0 | B 130,0>140,0");

    // A character outside the basic plane is one.
    CHECK(SVGTextIn(u8"<text id=t x='10 50 90'>a&#x1F600;b</text>")
          == "a 10,0>20,0 | \U0001F600 50,0>60,0 | b 90,0>100,0");
  }

  TEST_CASE("SVGTextLayout: what is seen as one character",
            "[Layout][SVGTextLayout][svg:TextElementXAttribute][css-text:typographic-character-unit]")
  {
    // In a font with an accented e: letters are 5.56 wide.

    // What's after its first character isn't put anywhere, but starts the next text chunk.
    CHECK(SVGTextIn(u8"<text id=t font-family='Liberation Sans' x='10 100'>e&#x301;ab</text>")
          == "e\u0301ab 10,0>26.68,0");
    CHECK(SVGTextIn(u8"<text id=t font-family='Liberation Sans' x='10 100 200'>e&#x301;ab</text>")
          == "e\u0301 10,0>15.56,0 | ab 200,0>211.12,0");
    CHECK(SVGTextIn(u8"<text id=t font-family='Liberation Sans' x='10 100' text-anchor=end>e&#x301;ab</text>")
          == "e\u0301 4.44,0>10,0 | ab 4.44,0>15.56,0");

    // Its shifts are the next's.
    CHECK(SVGTextIn(u8"<text id=t font-family='Liberation Sans' dx='10 5 7' dy='0 1 2'>e&#x301;ab</text>")
          == "e\u0301 10,0>15.56,0 | ab 27.56,3>38.68,3");
    CHECK(SVGTextIn(u8"<text id=t font-family='Liberation Sans' rotate='0 90 180'>e&#x301;ab</text>")
          == "e\u0301 0,0>5.56,0 | a 5.56,0>0,0 @180 | b 11.12,0>5.56,0 @180");
  }

  TEST_CASE("SVGTextLayout: dx and dy", "[Layout][SVGTextLayout][svg:TextElementDXAttribute]")
  {
    CHECK(SVGTextIn(u8"<text id=t x=10 y=50 dx='0 5 7' dy='0 1 2'>abcd</text>")
          == "a 10,50>20,50 | b 25,51>35,51 | cd 42,53>62,53");

    // They shift what's put somewhere from there.
    CHECK(SVGTextIn(u8"<text id=t x='10 100' dx='5 6' dy='1 2'>ab</text>") == "a 15,1>25,1 | b 106,3>116,3");
    CHECK(SVGTextIn(u8"<text id=t dx='1 2 3 4'>a<tspan dx=10>bc</tspan>d</text>")
          == "a 1,0>11,0 | b 21,0>31,0 | c 34,0>44,0 | d 48,0>58,0");
  }

  TEST_CASE("SVGTextLayout: rotate", "[Layout][SVGTextLayout][svg:TextElementRotateAttribute]")
  {
    // The last angle is the rest's too.
    CHECK(SVGTextIn(u8"<text id=t rotate='90 180'>abc</text>")
          == "a 0,0>0,10 @90 | b 10,0>0,0 @180 | c 20,0>10,0 @180");
    CHECK(SVGTextIn(u8"<text id=t rotate='90 180 90 0'>a<tspan rotate=180>bc</tspan>d</text>")
          == "a 0,0>0,10 @90 | b 10,0>0,0 @180 | c 20,0>10,0 @180 | d 30,0>40,0");

    // It's about where the character starts, on its baseline.
    CHECK(SVGTextIn(u8"<text id=t x=100 rotate=90 text-anchor=middle>ab</text>")
          == "a 90,0>90,10 @90 | b 100,0>100,10 @90");
  }

  TEST_CASE("SVGTextLayout: text-anchor", "[Layout][SVGTextLayout][svg:TextAnchoringProperties]")
  {
    CHECK(SVGTextIn(u8"<text id=t x=100 text-anchor=middle>abcd</text>") == "abcd 80,0>120,0");
    CHECK(SVGTextIn(u8"<text id=t x=100 text-anchor=end>abcd</text>") == "abcd 60,0>100,0");

    // The start of text that runs from right to left is its right.
    CHECK(SVGTextIn(u8"<text id=t x=100 style='direction: rtl'>abcd</text>") == "abcd 60,0>100,0");
    CHECK(SVGTextIn(u8"<text id=t x=100 style='direction: rtl' text-anchor=middle>abcd</text>")
          == "abcd 80,0>120,0");
    CHECK(SVGTextIn(u8"<text id=t x=100 style='direction: rtl' text-anchor=end>abcd</text>")
          == "abcd 100,0>140,0");

    // Each chunk is aligned, by its first character's element, and starts where either x or y puts a
    // character.
    CHECK(SVGTextIn(u8"<text id=t x='100 200' text-anchor=end>a<tspan text-anchor=start>bc</tspan>d</text>")
          == "a 90,0>100,0 | bcd 200,0>230,0");
    CHECK(SVGTextIn(u8"<text id=t x=100 y='0 20 40' text-anchor=end>abcd</text>")
          == "a 90,0>100,0 | b 100,20>110,20 | cd 100,40>120,40");
    CHECK(SVGTextIn(u8"<text id=t x=100 text-anchor=middle>ab<tspan text-anchor=start>cd</tspan></text>")
          == "abcd 80,0>120,0");

    // A nested element that starts in the middle of a chunk doesn't end it.
    CHECK(SVGTextIn(u8"<text id=t x='10 100' text-anchor=end>a<tspan>b</tspan>c</text>")
          == "a 0,0>10,0 | bc 80,0>100,0");

    // Shifts are part of it, but for where it starts.
    CHECK(SVGTextIn(u8"<text id=t x=100 text-anchor=middle dx='10 20'>ab</text>")
          == "a 90,0>100,0 | b 120,0>130,0");
  }

  TEST_CASE("SVGTextLayout: textLength", "[Layout][SVGTextLayout][svg:TextElementTextLengthAttribute]")
  {
    // It's the space between characters that's adjusted.
    CHECK(SVGTextIn(u8"<text id=t x=10 textLength=100>abcd</text>")
          == "a 10,0>20,0 | b 40,0>50,0 | c 70,0>80,0 | d 100,0>110,0");
    CHECK(SVGTextIn(u8"<text id=t x=10 textLength=25>abcd</text>")
          == "a 10,0>20,0 | b 15,0>25,0 | c 20,0>30,0 | d 25,0>35,0");
    CHECK(SVGTextIn(u8"<text id=t x=10 textLength=20%>ab</text>") == "a 10,0>20,0 | b 70.71,0>80.71,0");

    // What's after it makes room for it.
    CHECK(SVGTextIn(u8"<text id=t>a<tspan textLength=50>bc</tspan>d<tspan y=20>e</tspan></text>")
          == "ab 0,0>20,0 | cd 50,0>70,0 | e 70,20>80,20");

    // An element that has one of its own goes as one.
    CHECK(SVGTextIn(u8"<text id=t x=10 textLength=200>ab<tspan textLength=100>cd</tspan>ef</text>")
          == "a 10,0>20,0 | b 35,0>45,0 | c 60,0>70,0 | d 150,0>160,0 | e 175,0>185,0 | f 200,0>210,0");

    // There's nothing between one character, or in an element without any.
    CHECK(SVGTextIn(u8"<text id=t textLength=100>a<tspan textLength=50></tspan></text>") == "a 0,0>10,0");
    CHECK(SVGTextIn(u8"<text id=t textLength=0>abc</text>") == "a 10,0>20,0 | b 5,0>15,0 | c 0,0>10,0");
    CHECK(SVGTextIn(u8"<text id=t textLength=-5>abc</text>") == "abc 0,0>30,0");
    CHECK(SVGTextIn(u8"<text id=t textLength=x>abc</text>") == "abc 0,0>30,0");

    // From right to left, it's the right that stays.
    CHECK(SVGTextIn(
            u8"<text id=t x=100 style='direction: rtl; unicode-bidi: bidi-override' textLength=50>abc</text>")
          == "a 100,0>90,0 | b 80,0>70,0 | c 60,0>50,0");

    // In the order they're seen in.
    CHECK(SVGTextIn(u8"<text id=t textLength=80>a<tspan style='direction: rtl; unicode-bidi: "
                    u8"bidi-override'>bc</tspan>d</text>")
          == "a 0,0>10,0 | b 56.67,0>46.67,0 | c 33.33,0>23.33,0 | d 70,0>80,0");

    // The chunks it's aligned in are as long as it made them.
    CHECK(SVGTextIn(u8"<text id=t x=100 text-anchor=middle textLength=100>ab</text>")
          == "a 50,0>60,0 | b 140,0>150,0");

    // Glyphs are stretched too if it says.
    CHECK(SVGTextIn(u8"<text id=t x=10 textLength=80 lengthAdjust=spacingAndGlyphs>ab</text>")
          == "ab 10,0>90,0 *4");
    CHECK(SVGTextIn(u8"<text id=t textLength=60 lengthAdjust=spacingAndGlyphs>a<tspan textLength=20 "
                    u8"lengthAdjust=spacingAndGlyphs>b</tspan></text>")
          == "a 0,0>20,0 *2 | b 20,0>60,0 *4");
    CHECK(SVGTextIn(u8"<text id=t x=100 style='direction: rtl; unicode-bidi: bidi-override' textLength=40 "
                    u8"lengthAdjust=spacingAndGlyphs>ab</text>")
          == "ab 100,0>60,0 *2");
  }

  TEST_CASE("SVGTextLayout: text on a path", "[Layout][SVGTextLayout][svg:TextPathElement]")
  {
    // Its middle is on the path, and it's turned to follow it.
    CHECK(SVGTextIn(u8"<path id=p d='M10 100h40v80'/><text id=t><textPath href=#p>abcdef</textPath></text>")
          == "abcd 10,100>50,100 | ef 50,100>50,120 @90");
    CHECK(SVGTextIn(u8"<path id=p d='M10 100h24v80'/><text id=t><textPath href=#p>abc</textPath></text>")
          == "ab 10,100>30,100 | c 34,96>34,106 @90");

    // It starts there wherever it would have gone, but for how far along x puts it.
    CHECK(
      SVGTextIn(u8"<path id=p d='M10 100h200'/><text id=t x=50 y=20><textPath href=#p>ab</textPath></text>")
      == "ab 60,100>80,100");
    CHECK(SVGTextIn(u8"<path id=p d='M10 100h200'/><text id=t y=20>ab<textPath href=#p>cd</textPath></text>")
          == "ab 0,20>20,20 | cd 10,100>30,100");
    CHECK(SVGTextIn(u8"<path id=p d='M10 100h200'/><text id=t dx=10 dy=5><textPath href=#p>a<tspan x=50 y=70 "
                    u8"dy=-7>b</tspan></textPath></text>")
          == "a 20,105>30,105 | b 60,98>70,98");

    // What's off either end isn't shown.
    CHECK(
      SVGTextIn(
        u8"<path id=p d='M10 100h34'/><text id=t><textPath href=#p startOffset=-6>abcde</textPath></text>")
      == "a off | bcd 14,100>44,100 | e off");

    // startOffset says how far along it starts.
    CHECK(SVGTextIn(
            u8"<path id=p d='M10 100h200'/><text id=t><textPath href=#p startOffset=20>ab</textPath></text>")
          == "ab 30,100>50,100");
    CHECK(SVGTextIn(u8"<path id=p d='M10 100h200'/><text id=t text-anchor=middle><textPath href=#p "
                    u8"startOffset=50%>ab</textPath></text>")
          == "ab 100,100>120,100");
    CHECK(SVGTextIn(u8"<path id=p d='M10 100h200'/><text id=t text-anchor=end><textPath href=#p "
                    u8"startOffset=100%>ab</textPath></text>")
          == "ab 190,100>210,100");
    CHECK(SVGTextIn(u8"<path id=p pathLength=10 d='M10 100h200'/><text id=t><textPath href=#p "
                    u8"startOffset=5>ab</textPath></text>")
          == "ab 110,100>130,100");

    // The path is where the `<text>` is, but for its own transform.
    CHECK(SVGTextIn(u8"<g transform='translate(5 5)'><path id=p transform='scale(2)' d='M10 "
                    u8"50h100'/></g><text id=t><textPath href=#p>ab</textPath></text>")
          == "ab 20,100>40,100");
    CHECK(SVGTextIn(u8"<path id=p d='M10 100h200' style='transform: translate(50%); transform-box: "
                    u8"fill-box'/><text id=t><textPath href=#p>ab</textPath></text>")
          == "ab 110,100>130,100");

    // Text on the right starts at the end.
    CHECK(SVGTextIn(u8"<path id=p d='M10 100h200'/><text id=t><textPath href=#p side=right "
                    u8"startOffset=10>ab</textPath></text>")
          == "ab 200,100>180,100 @180");

    // Shapes have paths too.
    CHECK(SVGTextIn(u8"<rect id=p x=10 y=100 width=50 height=20 /><text id=t><textPath href=#p "
                    u8"startOffset=40>ab</textPath></text>")
          == "a 50,100>60,100 | b 60,100>60,110 @90");

    // The attribute is before what's referred to, unless it's in error. An empty one shows nothing.
    CHECK(
      SVGTextIn(
        u8"<path id=p d='M10 100h200'/><text id=t><textPath path='M0 50h100' href=#p>ab</textPath></text>")
      == "ab 0,50>20,50");
    CHECK(
      SVGTextIn(
        u8"<path id=p d='M10 100h200'/><text id=t><textPath path='M0 50h100 x' href=#p>ab</textPath></text>")
      == "ab 10,100>30,100");
    CHECK(SVGTextIn(u8"<path id=p d='M10 100h200'/><text id=t><textPath path='' href=#p>ab</textPath></text>")
          == "ab off");
    CHECK(SVGTextIn(u8"<text id=t x=5 y=9>ab<textPath href=#nothing>cd</textPath>ef</text>")
          == "ab 5,9>25,9 | cd off | ef 25,9>45,9");
    CHECK(SVGTextIn(u8"<g id=g /><text id=t><textPath href=#g>ab</textPath></text>") == "ab off");
  }

  TEST_CASE("SVGTextLayout: text after a path", "[Layout][SVGTextLayout][svg:TextpathLayoutRules]")
  {
    // It goes on from the path's end, and isn't aligned.
    CHECK(SVGTextIn(u8"<path id=p d='M10 100h50v30'/><text id=t text-anchor=middle><textPath href=#p "
                    u8"startOffset=20>ab</textPath>cd</text>")
          == "ab 20,100>40,100 | cd 60,130>80,130");
    CHECK(SVGTextIn(
            u8"<path id=p d='M10 100h50v30'/><text id=t><textPath href=#p side=right>ab</textPath>cd</text>")
          == "ab 60,130>60,110 @-90 | cd 10,100>30,100");
    CHECK(SVGTextIn(u8"<path id=p d='M10 100h50v30'/><text id=t><textPath href=#p>ab</textPath><tspan dx=5 "
                    u8"dy=6>cd</tspan></text>")
          == "ab 10,100>30,100 | cd 60,130>80,130");

    // Unless it says otherwise.
    CHECK(SVGTextIn(u8"<path id=p d='M10 100h50'/><text id=t y=20>ab<textPath href=#p>cd</textPath><tspan "
                    u8"x=200>ef</tspan></text>")
          == "ab 0,20>20,20 | cd 10,100>30,100 | ef 200,20>220,20");

    // The other coordinate goes on from before the path, but for what x put along it.
    CHECK(SVGTextIn(u8"<path id=p d='M10 100h50'/><text id=t x=5 y=20>ab<textPath "
                    u8"href=#p>cd</textPath><tspan y=30>ef</tspan></text>")
          == "ab 5,20>25,20 | cd 10,100>30,100 | ef 45,30>65,30");
    CHECK(SVGTextIn(u8"<path id=p d='M10 100h50'/><text id=t x=5 y=20><textPath href=#p>ab</textPath><tspan "
                    u8"y=30>cd</tspan></text>")
          == "ab 15,100>35,100 | cd 25,30>45,30");
    CHECK(SVGTextIn(u8"<path id=p d='M10 100h50'/><text id=t x=5 y=20><textPath href=#p>ab</textPath><tspan "
                    u8"x=200>cd</tspan></text>")
          == "ab 15,100>35,100 | cd 200,0>220,0");

    // After one that isn't rendered, it goes on where that would have started.
    CHECK(SVGTextIn(u8"<text id=t x=5 y=20 dy=1><textPath href=#nothing>ab</textPath>cd</text>")
          == "ab off | cd 5,21>25,21");

    // A line after one starts under the start of its line.
    CHECK(SVGTextIn(u8"<path id=p d='M10 100h50'/><text id=t x=5 y=20 style='white-space: pre; line-height: "
                    u8"20px'><textPath href=#p>ab</textPath>\ncd</text>")
          == "ab 15,100>35,100 | cd 5,40>25,40");

    // Another path's text starts on that.
    CHECK(SVGTextIn(u8"<path id=p d='M10 100h50'/><path id=q d='M10 200h50'/><text id=t><textPath "
                    u8"href=#p>ab</textPath><textPath href=#q>cd</textPath></text>")
          == "ab 10,100>30,100 | cd 10,200>30,200");
  }

  TEST_CASE("SVGTextLayout: text around a loop",
            "[Layout][SVGTextLayout][svg:TextPathElementStartOffsetAttribute]")
  {
    // It goes round once from its start.
    CHECK(SVGTextIn(u8"<path id=p d='M0 0h20v20h-20z'/><text id=t><textPath href=#p "
                    u8"startOffset=20>abcdefghij</textPath></text>")
          == "ab 20,0>20,20 @90 | cd 20,20>0,20 @180 | ef 0,20>0,0 @-90 | gh 0,0>20,0 | ij off");
    CHECK(SVGTextIn(u8"<path id=p d='M0 0h20v20h-20z'/><text id=t text-anchor=middle><textPath "
                    u8"href=#p>abcdefghij</textPath></text>")
          == "a off | bc 20,20>0,20 @180 | de 0,20>0,0 @-90 | fg 0,0>20,0 | hi 20,0>20,20 @90 | j off");
    CHECK(SVGTextIn(u8"<path id=p d='M0 0h20v20h-20z'/><text id=t text-anchor=end><textPath "
                    u8"href=#p>abcdefghij</textPath></text>")
          == "ab off | cd 0,0>20,0 | ef 20,0>20,20 @90 | gh 20,20>0,20 @180 | ij 0,20>0,0 @-90");
    CHECK(SVGTextIn(u8"<path id=p d='M0 0h20v20h-20z'/><text id=t><textPath href=#p "
                    u8"startOffset=-10>ab</textPath>c</text>")
          == "a 0,10>0,0 @-90 | b 0,0>10,0 | c 0,10>10,10");

    // One with more than one subpath isn't one.
    CHECK(SVGTextIn(u8"<path id=p d='M0 0h20v20zM100 0h20v20z'/><text id=t><textPath href=#p "
                    u8"startOffset=-10>ab</textPath></text>")
          == "a off | b 0,0>10,0");
  }

  TEST_CASE("SVGTextLayout: writing modes",
            "[Layout][SVGTextLayout][svg:TextLayoutAlgorithm][css-writing-modes:block-flow]")
  {
    CHECK(SVGTextIn(u8"<text id=t x=50 y=20 style='writing-mode: vertical-rl'>ab</text>")
          == "ab 50,20>50,40 @90 v3");
    CHECK(SVGTextIn(u8"<text id=t x=50 y=20 style='writing-mode: vertical-lr'>ab</text>")
          == "ab 50,20>50,40 @90 v3");
    CHECK(SVGTextIn(
            u8"<text id=t x=50 y=20 style='writing-mode: vertical-rl; text-orientation: upright'>ab</text>")
          == "ab 50,20>50,40 @90 v3");
    CHECK(SVGTextIn(u8"<text id=t x=50 y=20 style='writing-mode: sideways-rl'>ab</text>")
          == "ab 50,20>50,40 @90");
    CHECK(SVGTextIn(u8"<text id=t x=50 y=20 style='writing-mode: sideways-lr'>ab</text>")
          == "ab 50,20>50,0 @-90");
    CHECK(SVGTextIn(u8"<text id=t x='50 60' y='20 40 60' dx='1 2 3' dy='4 5 6' style='writing-mode: "
                    u8"vertical-rl'>abcd</text>")
          == "a 51,24>51,34 @90 v3 | b 62,45>62,55 @90 v3 | cd 65,66>65,86 @90 v3");
    CHECK(SVGTextIn(u8"<text id=t x='50 60' y='20 40 60' dx='1 2 3' dy='4 5 6' style='writing-mode: "
                    u8"sideways-lr'>abcd</text>")
          == "a 51,24>51,14 @-90 | b 62,45>62,35 @-90 | cd 65,66>65,46 @-90");
    CHECK(SVGTextIn(u8"<text id=t x=50 y=100 text-anchor=middle style='writing-mode: vertical-rl'>ab</text>")
          == "ab 50,90>50,110 @90 v3");
    CHECK(SVGTextIn(u8"<text id=t x=50 y=100 text-anchor=end style='writing-mode: sideways-lr'>ab</text>")
          == "ab 50,120>50,100 @-90");
    CHECK(SVGTextIn(u8"<text id=t x=50 y=20 textLength=50 style='writing-mode: vertical-rl'>ab</text>")
          == "a 50,20>50,30 @90 v3 | b 50,60>50,70 @90 v3");
    CHECK(SVGTextIn(u8"<text id=t x=50 y=20 rotate=90 style='writing-mode: vertical-rl'>ab</text>")
          == "a 50,20>40,20 @180 v3 | b 50,30>40,30 @180 v3");
    CHECK(SVGTextIn(u8"<path id=p d='M10 100h40v80'/><text id=t style='writing-mode: vertical-rl'><textPath "
                    u8"href=#p>abcdef</textPath></text>")
          == "abcd 10,100>50,100 v3 | ef 50,100>50,120 @90 v3");
    CHECK(SVGTextIn(u8"<path id=p d='M10 100h40v80'/><text id=t style='writing-mode: vertical-rl'><textPath "
                    u8"href=#p>a<tspan y=30 x=5>b</tspan></textPath></text>")
          == "a 10,100>20,100 v3 | b 40,100>50,100 v3");
  }

  TEST_CASE("SVGTextLayout: text combined upright",
            "[Layout][SVGTextLayout][svg:TextLayoutAlgorithm][css-writing-modes:text-combine-upright]")
  {
    // It's one character, of which only the first is counted.
    CHECK(SVGTextIn(u8"<text id=t y='50 80 110 140' style='writing-mode: vertical-rl'>a<tspan "
                    u8"style='text-combine-upright: all'>12</tspan>bc</text>")
          == "a 0,50>0,60 @90 v3 | 12 0,80>0,90 @90 v3 | bc 0,140>0,160 @90 v3");
  }

  TEST_CASE("SVGTextLayout: baselines", "[Layout][SVGTextLayout][css-inline:baseline-alignment]")
  {
    // Ahem's ascent is 8 and its descent 2, its x-height is 8 and its baselines are where those put them.
    CHECK(SVGTextIn(u8"<text id=t dominant-baseline=text-bottom>a</text>") == "a 0,0>10,0 v-2");
    CHECK(SVGTextIn(u8"<text id=t dominant-baseline=ideographic>a</text>") == "a 0,0>10,0 v-2");
    CHECK(SVGTextIn(u8"<text id=t dominant-baseline=alphabetic>a</text>") == "a 0,0>10,0");
    CHECK(SVGTextIn(u8"<text id=t dominant-baseline=middle>a</text>") == "a 0,0>10,0 v4");
    CHECK(SVGTextIn(u8"<text id=t dominant-baseline=central>a</text>") == "a 0,0>10,0 v3");
    CHECK(SVGTextIn(u8"<text id=t dominant-baseline=mathematical>a</text>") == "a 0,0>10,0 v4");
    CHECK(SVGTextIn(u8"<text id=t dominant-baseline=hanging>a</text>") == "a 0,0>10,0 v6.4");
    CHECK(SVGTextIn(u8"<text id=t dominant-baseline=text-top>a</text>") == "a 0,0>10,0 v8");

    // A nested element is aligned by its own, from the text position.
    CHECK(SVGTextIn(u8"<text id=t dominant-baseline=central>a<tspan font-size=20>b</tspan><tspan "
                    u8"alignment-baseline=text-top>c<tspan "
                    u8"alignment-baseline=text-top>d</tspan><tspan>e</tspan></tspan></text>")
          == "a 0,0>10,0 v3 | b 10,0>30,0 v6 | cd 30,0>50,0 v8 | e 50,0>60,0 v3");
    CHECK(
      SVGTextIn(u8"<text id=t alignment-baseline=text-top dominant-baseline=central>a<tspan>b</tspan></text>")
      == "a 0,0>10,0 v8 | b 10,0>20,0 v3");

    // Shifts add up.
    CHECK(SVGTextIn(u8"<text id=t baseline-shift=5>a<tspan baseline-shift=5>b<tspan "
                    u8"alignment-baseline=text-top>c</tspan></tspan></text>")
          == "a 0,0>10,0 v-5 | b 10,0>20,0 v-10 | c 20,0>30,0 v-2");
    CHECK(SVGTextIn(u8"<text id=t>a<tspan baseline-shift=super>b</tspan><tspan "
                    u8"baseline-shift=sub>c</tspan><tspan baseline-shift=super font-size=20>d</tspan></text>")
          == "a 0,0>10,0 | b 10,0>20,0 v-3.33 | c 20,0>30,0 v2 | d 30,0>50,0 v-3.33");
    CHECK(SVGTextIn(u8"<text id=t style='line-height: 30px'>a<tspan baseline-shift=50%>b</tspan></text>")
          == "a 0,0>10,0 | b 10,0>20,0 v-15");

    // They go with text that's put somewhere, turned and on a path.
    CHECK(SVGTextIn(u8"<text id=t baseline-shift=5 x=10 y=50 rotate=90>a</text>") == "a 10,50>10,60 @90 v-5");
    CHECK(SVGTextIn(
            u8"<path id=p d='M10 100h200'/><text id=t><textPath href=#p baseline-shift=5>a</textPath></text>")
          == "a 10,100>20,100 v-5");

    // `vertical-align` sets both.
    CHECK(SVGTextIn(
            u8"<text id=t>a<tspan style='vertical-align: text-top'>b</tspan><tspan style='vertical-align: "
            u8"text-bottom'>c</tspan><tspan style='vertical-align: middle'>d</tspan><tspan "
            u8"style='vertical-align: 5px'>e</tspan><tspan style='vertical-align: super'>f</tspan><tspan "
            u8"style='vertical-align: sub'>g</tspan></text>")
          == "a 0,0>10,0 | b 10,0>20,0 v8 | c 20,0>30,0 v-2 | d 30,0>40,0 v4 | e 40,0>50,0 v-5 | f 50,0>60,0 "
             "v-3.33 | g 60,0>70,0 v2");

    // In vertical text the central baseline is the dominant one.
    CHECK(SVGTextIn(u8"<text id=t style='writing-mode: vertical-rl'>a<tspan font-size=20>b</tspan><tspan "
                    u8"dominant-baseline=alphabetic>c</tspan></text>")
          == "a 0,0>0,10 @90 v3 | b 0,10>0,30 @90 v6 | c 0,30>0,40 @90");
    CHECK(SVGTextIn(u8"<text id=t style='writing-mode: vertical-rl; text-orientation: upright' "
                    u8"dominant-baseline=middle>a</text>")
          == "a 0,0>0,10 @90 v3");
    CHECK(SVGTextIn(u8"<text id=t style='writing-mode: sideways-rl'>a</text>") == "a 0,0>0,10 @90");
  }

  TEST_CASE("SVGTextLayout: text that runs from right to left",
            "[Layout][SVGTextLayout][svg:TextLayoutAlgorithm][css-writing-modes:bidi-algo]")
  {
    CHECK(SVGTextIn(u8"<text id=t x=100>ab<tspan style='direction: rtl; unicode-bidi: "
                    u8"bidi-override'>cde</tspan>fg</text>")
          == "ab 100,0>120,0 | cde 150,0>120,0 | fg 150,0>170,0");
    CHECK(SVGTextIn(u8"<text id=t x=100 style='direction: rtl; unicode-bidi: bidi-override'>abc</text>")
          == "abc 100,0>70,0");

    // What x puts somewhere isn't reordered with what's before it.
    CHECK(
      SVGTextIn(u8"<text id=t x='200 100' style='font: 20px Liberation Sans'>&#x5D0;&#x5D1;&#x5D2;ab</text>")
      == "\u05D0 212.56,0>200,0 | \u05D1\u05D2 120.42,0>100,0 | ab 120.42,0>142.67,0");
    CHECK(SVGTextIn(u8"<text id=t x=100>ab<tspan style='direction: rtl; unicode-bidi: bidi-override' "
                    u8"x=200>cde</tspan>fg</text>")
          == "ab 100,0>120,0 | cde 180,0>150,0 | fg 180,0>200,0");
    CHECK(SVGTextIn(u8"<text id=t x='200 100' style='direction: rtl; unicode-bidi: bidi-override'>abc</text>")
          == "a 200,0>190,0 | bc 100,0>80,0");
    CHECK(SVGTextIn(u8"<text id=t x=200 style='direction: rtl'>ab <tspan y=80>cd</tspan> ef</text>")
          == "ab 180,0>200,0 | _ 180,0>170,0 | cd_ef 120,80>170,80");
    CHECK(SVGTextIn(
            u8"<text id=t x=200 dx='0 5 7' style='direction: rtl; unicode-bidi: bidi-override'>abc</text>")
          == "a 200,0>190,0 | b 195,0>185,0 | c 192,0>182,0");
  }

  TEST_CASE("SVGTextLayout: lines", "[Layout][SVGTextLayout][svg:TextLayoutAlgorithm][svg:InlineSize]")
  {
    // A line break that `white-space` keeps starts a line, under the start of the one before.
    CHECK(SVGTextIn(u8"<text id=t x=10 y=50 style='white-space: pre; line-height: 20px'>ab\nc\n\nd</text>")
          == "ab 10,50>30,50 | c 10,70>20,70 | d 10,110>20,110");
    CHECK(SVGTextIn(u8"<text id=t x=10 y=50 style='white-space: pre; line-height: 20px'>ab<tspan x=100 "
                    u8"y=80>c\nd</tspan></text>")
          == "ab 10,50>30,50 | c 100,80>110,80 | d 10,70>20,70");

    // Values are counted for it, and each line is aligned.
    CHECK(
      SVGTextIn(u8"<text id=t x='10 50 90 130' y=50 style='white-space: pre; line-height: 20px'>a\nb</text>")
      == "a 10,50>20,50 | b 90,70>100,70");
    CHECK(
      SVGTextIn(
        u8"<text id=t x=100 y=50 text-anchor=end style='white-space: pre; line-height: 20px'>ab\ncde</text>")
      == "ab 80,50>100,50 | cde 70,70>100,70");

    // `inline-size` wraps.
    CHECK(SVGTextIn(u8"<text id=t x=10 y=50 style='inline-size: 50px; line-height: 20px'>ab cd ef</text>")
          == "ab_cd 10,50>60,50 | ef 10,70>30,70");
    CHECK(
      SVGTextIn(
        u8"<text id=t x=100 y=50 text-anchor=middle style='inline-size: 30px; line-height: 20px'>ab c</text>")
      == "ab 90,50>110,50 | c 95,70>105,70");
    CHECK(
      SVGTextIn(
        u8"<text id=t x=100 y=50 style='inline-size: 30px; line-height: 20px; direction: rtl'>ab c</text>")
      == "ab 80,50>100,50 | c 90,70>100,70");
    CHECK(SVGTextIn(u8"<text id=t x=100 y=50 style='inline-size: 30px; line-height: 20px; writing-mode: "
                    u8"vertical-rl'>ab c</text>")
          == "ab 100,50>100,70 @90 v3 | c 80,50>80,60 @90 v3");
    CHECK(SVGTextIn(u8"<text id=t x=100 y=50 style='inline-size: 30px; line-height: 20px; writing-mode: "
                    u8"vertical-lr'>ab c</text>")
          == "ab 100,50>100,70 @90 v3 | c 120,50>120,60 @90 v3");

    // A hyphen where it breaks a word goes with the character before it.
    CHECK(SVGTextIn(
            u8R"html(<text id=t x=100 y=20 text-anchor=end style="inline-size:45px">abc&shy;def</text>)html")
          == "abc\u00AD\u2010 60,20>100,20 | def 70,30>100,30");
    CHECK(SVGTextIn(u8"<text id=t x=10 y=50 style='inline-size: 30px; line-height: 20px'>ab&shy;cd</text>")
          == "ab\u00AD\u2010 10,50>40,50 | cd 10,70>30,70");
    CHECK(SVGTextIn(u8"<text id=t x=100 y=50 style='inline-size: 30px; line-height: 20px; direction: rtl; "
                    u8"unicode-bidi: bidi-override'>ab&shy;cd</text>")
          == "ab\u00AD\u2010 100,50>70,50 | cd 100,70>80,70");

    // Only its first position counts then.
    CHECK(SVGTextIn(u8"<text id=t x='10 20 30' y=50 dx=5 rotate=45 textLength=300 style='inline-size: 30px; "
                    u8"line-height: 20px'>ab c</text>")
          == "ab 10,50>30,50 | c 10,70>20,70");

    // The first line may have another font.
    CHECK(SVGTextIn(u8"<style>text::first-line { font-size: 20px }</style><text id=t x=10 y=50 "
                    u8"dominant-baseline=hanging style='white-space: pre; line-height: 30px'>a\nb</text>")
          == "a 10,50>30,50 v12.8 | b 10,83.4>20,83.4 v6.4");

    // Lines of small text aren't rounded to whole pixels.
    CHECK(SVGTextIn(
            u8"<text id=t x=1 y=5 style='font-size: 1px; line-height: 1.3; white-space: pre'>ab\nc</text>")
          == "ab 1,5>3,5 | c 1,6.25>2,6.25");
    CHECK(SVGTextIn(u8"<text id=t x=1 y=5 style='font-size: 1px; letter-spacing: .5px'>ab</text>")
          == "ab 1,5>4,5");
  }

  TEST_CASE("SVGTextLayout: first letters",
            "[Layout][SVGTextLayout][svg:TextElement][css-pseudo:first-letter-pseudo]")
  {
    CHECK(SVGTextIn(u8"<style>text::first-letter { font-size: 20px; initial-letter: 3; float: left "
                    u8"}</style><text id=t x='10 40' y=50>ab</text>")
          == "a 10,50>30,50 | b 40,50>50,50");
    CHECK(SVGTextIn(u8"<style>text::before { content: 'x' } tspan::after { content: 'y' }</style><text "
                    u8"id=t>a<tspan>b</tspan></text>")
          == "ab 0,0>20,0");
  }

  TEST_CASE("SVGTextLayout: bounds", "[Layout][SVGTextLayout][svg:BoundingBoxes]")
  {
    auto svg = SVGTextFixture(
      u8"<text id=t x=10 y=50>ab<tspan id=span y=80>c<tspan id=hidden visibility=hidden>d</tspan></tspan><a "
      u8"id=link>e</a></text><text id=empty x=5> <tspan id=none> </tspan></text><path id=p d='M0 200h15'/>"
      u8"<text id=ends><textPath id=path href=#p>abc</textPath></text><text id=turned rotate=90>a b</text>"
      u8"<text id=raised>a<tspan font-size=20 baseline-shift=5>b</tspan></text>");
    // They go around the cells of the characters, whether those are seen or not.
    CHECK(svg.BoundsOf(u8"t") == "10,42 50x40");
    CHECK(svg.BoundsOf(u8"span") == "30,72 20x10");
    CHECK(svg.BoundsOf(u8"hidden") == "40,72 10x10");
    CHECK(svg.BoundsOf(u8"link") == "50,72 10x10");
    CHECK(svg.BoundsOf(u8"empty") == "none");
    CHECK(svg.BoundsOf(u8"none") == "none");
    // But not of those off the end of a path.
    CHECK(svg.BoundsOf(u8"ends") == "0,192 20x10");
    CHECK(svg.BoundsOf(u8"path") == "0,192 20x10");
    CHECK(svg.BoundsOf(u8"turned") == "-2,0 30x10");
    CHECK(svg.BoundsOf(u8"raised") == "0,-21 30x23");
  }

  TEST_CASE("SVGTextLayout: where text is laid out", "[Layout][SVGTextLayout][svg:TextElement]")
  {
    auto svg = SVGTextFixture(
      u8"<defs><text id=defined>ab</text></defs><clipPath><text id=clip>ab</text></clipPath>"
      u8"<svg x=100 width=100 height=60><text id=nested x=10% y=50%>ab</text></svg>"
      u8"<g id=g><text style='display: none'>ab</text></g><use id=use href=#defined x=5 />"
      u8"<g style='zoom: 3'><text id=zoomed x=10 style='zoom: 2; letter-spacing: 5px'>ab</text></g>"
      u8"<text id=turned x=50 y=50 style='transform: rotate(90deg); transform-box: fill-box; "
      u8"transform-origin: center'>ab</text>");
    // Even in what's only referred to.
    CHECK(svg.TextOf(u8"defined") == "ab 0,0>20,0");
    CHECK(svg.TextOf(u8"clip") == "ab 0,0>20,0");
    REQUIRE(svg[u8"use"].Children.size() == 1);
    CHECK(svg[u8"use"].Children.front().Text);
    CHECK(svg[u8"g"].Children.empty());
    // Its lengths are of the nearest viewport.
    CHECK(svg.TextOf(u8"nested") == "ab 10,30>30,30");
    // It isn't zoomed.
    CHECK(svg.TextOf(u8"zoomed") == "ab 10,0>40,0");
    // Its bounds are what `fill-box` is.
    auto centre = svg[u8"turned"].Transform.MapPoint(PointF(60, 47));
    CHECK(centre.X() == Catch::Approx(60));
    CHECK(centre.Y() == Catch::Approx(47));
    CHECK(svg[u8"turned"].Transform.B() == Catch::Approx(1));
  }

  TEST_CASE("SVGTextLayout: text without a size", "[Layout][SVGTextLayout][svg:TextElement]")
  {
    CHECK(SVGTextIn(u8"<text id=t></text>").empty());
    CHECK(SVGTextIn(u8"<text id=t x=5> </text>").empty());
    CHECK(SVGTextIn(u8"<text id=t x=5 font-size=0>ab</text>") == "ab 5,0>5,0");
    CHECK(SVGTextIn(u8"<text id=t x=5 textLength=9 lengthAdjust=spacingAndGlyphs font-size=0>ab</text>")
          == "ab 5,0>5,0");
    CHECK(SVGTextIn(u8"<text id=t x=5><textPath path='M9 9'>ab</textPath></text>") == "ab off");
  }

  TEST_CASE("SVGTextLayout: ellipses", "[Layout][SVGTextLayout][svg:TextOverflowProperty]")
  {
    // In place of what doesn't fit, and of the character before it if it doesn't fit either.
    CHECK(SVGTextIn(
            u8R"html(<text style="inline-size:25px;text-overflow:ellipsis" id=t x=10 y=26>XXXX</text>)html")
          == "X 10,26>20,26 | XXX 20,26>50,26 cut | … 20,26>30,26");
    CHECK(
      SVGTextIn(
        u8R"html(<text style="inline-size:25px;text-overflow:ellipsis" id=t x=10 y=26>XX XXXX X</text>)html")
      == "XX 10,26>30,26 | X 10,36>20,36 | XXX 20,36>50,36 cut | … 20,36>30,36 | X 10,46>20,46");
    CHECK(SVGTextIn(u8R"html(<text style="inline-size:25px;text-overflow:ellipsis" id=t x=100 y=26 )html"
                    u8R"html(text-anchor=middle>XXXX</text>)html")
          == "X 90,26>100,26 | XXX 100,26>130,26 cut | … 100,26>110,26");
    CHECK(SVGTextIn(u8R"html(<text style="inline-size:25px;text-overflow:ellipsis;)html"
                    u8R"html(direction:rtl" id=t x=100 y=26>XXXX</text>)html")
          == "XXX 60,26>90,26 cut | X 90,26>100,26 | … 80,26>90,26");
    CHECK(
      SVGTextIn(u8R"html(<text style="inline-size:25px;text-overflow:ellipsis" id=t x=10 y=26>X<tspan )html"
                u8R"html(font-size=5>XX</tspan>XX</text>)html")
      == "XX 10,26>25,26 | X 25,26>30,26 cut | … 25,26>30,26 | XX 30,26>50,26 cut");
    CHECK(SVGTextIn(
            u8R"html(<text style="inline-size:15px;text-overflow:ellipsis" id=t x=10 y=26>XXXX</text>)html")
          == "X 10,26>20,26 | XXX 20,26>50,26 cut | … 20,26>30,26");
    CHECK(SVGTextIn(u8R"html(<text style="inline-size:25px;text-overflow:ellipsis;)html"
                    u8R"html(writing-mode:vertical-rl" id=t x=10 y=26>XXXX</text>)html")
          == "X 10,26>10,36 @90 v3 | XXX 10,36>10,66 cut @90 v3 | … 10,36>10,46 @90 v3");
    CHECK(
      SVGTextIn(u8R"html(<text style="inline-size:25px;text-overflow:ellipsis" id=t x=10 y=26>X</text>)html")
      == "X 10,26>20,26");
    CHECK(
      SVGTextIn(
        u8R"html(<text style="inline-size:35px;text-overflow:ellipsis" id=t x=10 y=26>XX&#x5d0;&#x5d1;)html"
        u8R"html(&#x5d2;</text>)html")
      == "XX 10,26>30,26 | אב 46.49,26>34.23,26 cut | ג 34.23,26>30,26 | … 44.23,26>34.23,26");
    CHECK(SVGTextIn(u8R"html(<text style="inline-size:35px;text-overflow:ellipsis" id=t x=100 y=26 )html"
                    u8R"html(text-anchor=end>X<tspan>XXXX</tspan></text>)html")
          == "XX 70,26>90,26 | XXX 90,26>120,26 cut | … 90,26>100,26");
    CHECK(SVGTextIn(u8R"html(<text style="inline-size:25px;text-overflow:ellipsis;)html"
                    u8R"html(white-space:pre" id=t x=10 y=26>XXXX&#10;XX    &#10;XXX</text>)html")
          == "X 10,26>20,26 | XXX 20,26>50,26 cut | … 20,26>30,26 | XX____ 10,36>70,36 | X 10,46>20,46 | XX "
             "20,46>40,46 cut | … 20,46>30,46");
  }

  TEST_CASE("SVGTextLayout: lines of text that is down, small or in more than one font",
            "[Layout][SVGTextLayout][svg:TextLayoutAlgorithm][svg:InlineSize]")
  {
    // A percentage is of the viewport's height.
    CHECK(
      SVGTextIn(
        u8R"html(<text id=t x=50 y=10 style="writing-mode:vertical-rl;inline-size:10%">XX X XX</text>)html")
      == "XX 50,10>50,30 @90 v3 | X 40,10>40,20 @90 v3 | XX 30,10>30,30 @90 v3");
    CHECK(
      SVGTextIn(
        u8R"html(<style>text::first-line{font-size:10px}</style><text id=t x=100 y=20 font-size=14 style="writing-mode:vertical-rl;white-space:pre;line-height:2">ab&#10;cd</text>)html")
      == "ab 100,20>100,40 @90 v3 | cd 76,20>76,48 @90 v4.2");
    CHECK(
      SVGTextIn(
        u8R"html(<style>text::first-line{font-size:13px}</style><text id=t x=100 y=20 font-size=9.7 style="writing-mode:vertical-rl;white-space:pre">ab&#10;cd</text>)html")
      == "ab 100,20>100,46 @90 v3.9 | cd 88.5,20>88.5,39.4 @90 v2.91");
    CHECK(
      SVGTextIn(
        u8R"html(<text id=t x=50 y=100 style="writing-mode:sideways-lr;inline-size:35px">ab<tspan>c d</tspan>e fg</text>)html")
      == "abc 50,100>50,70 @-90 | de 60,100>60,80 @-90 | fg 70,100>70,80 @-90");
    // Small text is laid out larger than it is, spacing and all.
    CHECK(
      SVGTextIn(
        u8R"html(<text id=t x=10 y=20 font-size=4 dominant-baseline=middle style="white-space:pre">a&#10;b</text>)html")
      == "a 10,20>14,20 v1.6 | b 10,24>14,24 v1.6");
    CHECK(
      SVGTextIn(
        u8R"html(<text id=t x=10 y=20 font-size=4 style="white-space:pre;letter-spacing:2px">ab&#10;cd</text>)html")
      == "ab 10,20>22,20 | cd 10,24>22,24");
    CHECK(
      SVGTextIn(
        u8R"html(<text id=t x=10 y=20 font-size=4 style="white-space:pre;word-spacing:2px">a b&#10;c d</text>)html")
      == "a_b 10,20>24,20 | c_d 10,24>24,24");
    CHECK(
      SVGTextIn(
        u8R"html(<style>text::first-line{font-size:3px}</style><text id=t x=10 y=20 style="white-space:pre">ab&#10;cd</text>)html")
      == "ab 10,20>16,20 | cd 10,28.5>30,28.5");
    // What's raised on the first line is by its font there.
    CHECK(
      SVGTextIn(
        u8R"html(<style>text::first-line{font-size:20px}</style><text id=t x=10 y=20 style="white-space:pre">a<tspan dy=2 baseline-shift=super>b</tspan>&#10;c<tspan baseline-shift=super>d</tspan></text>)html")
      == "a 10,20>30,20 | b 30,22>50,22 v-6.67 | c 10,35.34>20,35.34 | d 20,35.34>30,35.34 v-3.33");
    // Lines are as far apart as what's in them needs, by where it's aligned.
    CHECK(
      SVGTextIn(
        u8R"html(<text id=t x=10 y=20 dominant-baseline=hanging style="white-space:pre">a<tspan font-size=30 dominant-baseline=alphabetic>b</tspan>&#10;c</text>)html")
      == "a 10,20>20,20 v6.4 | b 20,20>50,20 | c 10,30>20,30 v6.4");
    CHECK(
      SVGTextIn(
        u8R"html(<text id=t x=100 y=20 style="writing-mode:vertical-rl;white-space:pre">a<tspan font-size=30 dominant-baseline=alphabetic>b</tspan>&#10;c</text>)html")
      == "a 100,20>100,30 @90 v3 | b 100,30>100,60 @90 | c 89,20>89,30 @90 v3");
    // Text isn't wrapped to nothing, and it's aligned as `text-anchor` says only.
    CHECK(SVGTextIn(u8R"html(<text id=t x=10 y=20 style="inline-size:0">a b</text>)html")
          == "a_b 10,20>40,20");
    CHECK(
      SVGTextIn(
        u8R"html(<text id=t x=10 y=20 style="inline-size:45px;text-align:justify">a b cde fg h</text>)html")
      == "a_b 10,20>40,20 | cde 10,30>40,30 | fg_h 10,40>50,40");
    CHECK(
      SVGTextIn(
        u8R"html(<text id=t x=10 y=20 style="inline-size:45px;text-align-last:justify">a b cde fg h</text>)html")
      == "a_b 10,20>40,20 | cde 10,30>40,30 | fg_h 10,40>50,40");
    // Text that wraps isn't put on paths.
    CHECK(
      SVGTextIn(
        u8R"html(<path id=p d="M0 100h200"/><text id=t x=10 y=20 style="inline-size:100px"><textPath href=#p>ab</textPath></text>)html")
      == "ab 10,20>30,20");
  }

  TEST_CASE("SVGTextLayout: line breaks", "[Layout][SVGTextLayout][svg:TextLayoutAlgorithm]")
  {
    // A line of nothing else has a place too, which the next starts under.
    CHECK(SVGTextIn(u8R"html(<text id=t x="10 20 30" y=20 style="white-space:pre">a&#10;&#10;b</text>)html")
          == "a 10,20>20,20 | b 30,40>40,40");
    // They can end an element.
    CHECK(
      SVGTextIn(
        u8R"html(<text id=t x=50 y=20 text-anchor=middle><tspan style="white-space:pre">ab&#10;</tspan>cd</text>)html")
      == "ab 40,20>60,20 | cd 40,30>60,30");
    CHECK(
      SVGTextIn(
        u8R"html(<text id=t x=10 y=20 style="white-space:pre"><tspan>ab&#10;</tspan><tspan>&#10;</tspan>cd</text>)html")
      == "ab 10,20>30,20 | cd 10,40>30,40");
    // What has one in it isn't adjusted to a length, and what's adjusted only moves its own line.
    CHECK(
      SVGTextIn(u8R"html(<text id=t x=10 y=20 textLength=90 style="white-space:pre">ab&#10;cd</text>)html")
      == "ab 10,20>30,20 | cd 10,30>30,30");
    CHECK(
      SVGTextIn(
        u8R"html(<text id=t x=10 y=20 style="white-space:pre"><tspan textLength=50>ab</tspan>&#10;cdefgh</text>)html")
      == "a 10,20>20,20 | b 50,20>60,20 | cdefgh 10,30>70,30");
  }

  TEST_CASE("SVGTextLayout: textLength on text from right to left, and in text with its own",
            "[Layout][SVGTextLayout][svg:TextElementTextLengthAttribute]")
  {
    CHECK(
      SVGTextIn(
        u8R"html(<text id=t x=100 y=20 style="direction:rtl;unicode-bidi:bidi-override">a<tspan textLength=40 lengthAdjust=spacingAndGlyphs>bc</tspan>d</text>)html")
      == "a 100,20>90,20 | bc 90,20>50,20 *2 | d 50,20>40,20");
    CHECK(
      SVGTextIn(
        u8R"html(<text id=t x=100 y=20 style="direction:rtl;unicode-bidi:bidi-override">a<tspan textLength=40>bc</tspan>d</text>)html")
      == "ab 100,20>80,20 | cd 60,20>40,20");
    // What was adjusted together moves together, from where the first of it is seen: `b` before `c` before
    // `a`.
    CHECK(
      SVGTextIn(
        u8R"html(<text id=t x=10 y=20 textLength=200><tspan style="direction:rtl;unicode-bidi:bidi-override"><tspan textLength=60>a<tspan style="direction:ltr;unicode-bidi:bidi-override">b</tspan></tspan><tspan style="direction:ltr;unicode-bidi:bidi-override">c</tspan></tspan></text>)html")
      == "a -120,20>-130,20 | b -180,20>-170,20 | c 0,20>10,20");
  }

  TEST_CASE("SVGTextLayout: what's shifted off a path, and on one without a length",
            "[Layout][SVGTextLayout][svg:TextpathLayoutRules]")
  {
    CHECK(
      SVGTextIn(
        u8R"html(<path id=p d="M100 0v200"/><text id=t><textPath href=#p><tspan dy=5>ab</tspan></textPath></text>)html")
      == "ab 95,0>95,20 @90");
    // A `y` doesn't start a chunk there.
    CHECK(
      SVGTextIn(
        u8R"html(<path id=p d="M0 100h200"/><text id=t text-anchor=middle><textPath href=#p startOffset=100>a<tspan y=5>b</tspan>c</textPath></text>)html")
      == "abc 85,100>115,100");
    CHECK(SVGTextIn(u8R"html(<text id=t><textPath path="" font-size=0>ab</textPath></text>)html")
          == "ab off");
  }

  TEST_CASE("SVGTextLayout: vertical-align when what it is a shorthand for is set",
            "[Layout][SVGTextLayout][css-inline:transverse-alignment]")
  {
    CHECK(
      SVGTextIn(
        u8R"html(<text id=t x=10 y=20>a<tspan style="vertical-align:super;baseline-shift:sub">b</tspan></text>)html")
      == "a 10,20>20,20 | b 20,20>30,20 v2");
    CHECK(
      SVGTextIn(
        u8R"html(<text id=t x=10 y=20>a<tspan style="vertical-align:text-top;alignment-baseline:middle">b</tspan></text>)html")
      == "a 10,20>20,20 | b 20,20>30,20 v4");
    CHECK(
      SVGTextIn(
        u8R"html(<text id=t x=10 y=20>a<tspan style="vertical-align:text-top;baseline-shift:3px">b</tspan></text>)html")
      == "a 10,20>20,20 | b 20,20>30,20 v-3");
  }

  TEST_CASE("SVGTextLayout: pieces", "[Layout][SVGTextLayout][svg:TextLayoutAlgorithm]")
  {
    auto piecesOf = [](const SVGFixture &svg)
    {
      std::string dump;
      const auto &text = *svg[u8"t"].Text;
      for (const auto &run : text.Runs)
      {
        for (const auto &piece : text.PiecesOf(run))
        {
          const auto ink = text.InkBoundsOf(piece);
          dump += std::format("{}-{} {:.1f},{:.1f} {:.1f}x{:.1f}; ", piece.First, piece.End, ink.X() + 0.f,
                              ink.Y(), ink.Width(), ink.Height());
        }
      }
      return dump;
    };
    // What's drawn together is what goes on from what's before it, to a sixty-fourth of a pixel.
    CHECK(piecesOf(SVGTextFixture(u8"<text id=t x=10 y=20 dx='0 .01'>ab</text>"))
          == "0-2 10.0,12.0 20.0x10.0; ");
    CHECK(piecesOf(SVGTextFixture(u8"<text id=t x=10 y=20 dx='0 .5'>ab</text>"))
          == "0-1 10.0,12.0 10.0x10.0; 1-2 20.5,12.0 10.0x10.0; ");
    CHECK(piecesOf(SVGTextFixture(u8"<text id=t x=10 y=20 rotate='0 90'>ab</text>"))
          == "0-1 10.0,12.0 10.0x10.0; 1-2 18.0,20.0 10.0x10.0; ");

    // What an ellipsis is in place of isn't drawn.
    auto ended =
      SVGTextFixture(u8"<text id=t x=10 y=20 style='inline-size: 25px; text-overflow: ellipsis'>XXXX</text>");
    CHECK(piecesOf(ended).starts_with("0-1 10.0,12.0 10.0x10.0; 4-5 "));
    CHECK_FALSE(ended[u8"t"].Text->Runs.front().Clip);

    // A line that one doesn't fit on is clipped as well, and it's not in the text's bounds.
    auto clipped = SVGTextFixture(
      u8"<text id=t x=10 y=20 style='inline-size: 5px; text-overflow: ellipsis'>a&#x2009;</text>");
    CHECK(clipped[u8"t"].Text->Runs.front().Clip);
    CHECK(clipped.BoundsOf(u8"t") == "10,12 12x10");

    // So is a separate space's word spacing part of what has to fit.
    CHECK(
      SVGTextIn(
        u8R"html(<text id=t x=10 y=20 style="white-space:pre;word-spacing:9px;inline-size:45px;text-overflow:ellipsis"><tspan style="direction:rtl;unicode-bidi:bidi-override">ab </tspan>c</text>)html")
        .contains("cut"));

    // A hyphen is drawn where the line ends, on the left if it runs that way.
    auto hyphenated =
      SVGTextFixture(u8"<text id=t x=100 y=20 style='direction: rtl; unicode-bidi: bidi-override; "
                     u8"inline-size: 45px'>abc&shy;def</text>");
    const auto &text = *hyphenated[u8"t"].Text;
    auto pieces = text.PiecesOf(text.Runs.front());
    REQUIRE(pieces.size() == 1);
    CHECK(text.InkBoundsOf(pieces.front()).MaxX() == Catch::Approx(100));

    // Something without a width is still in the bounds.
    CHECK(SVGTextFixture(u8"<text id=t x=10 y=20>a<tspan x=100 font-size=0>b</tspan></text>").BoundsOf(u8"t")
          == "10,12 90x10");
  }
}
