#include "catch2/generators/catch_generators.hpp"
#include "Krystal.Booey.Tests/FragmentSceneTestUtils.hpp"
#include "Krystal.Web/DOM/Collections/HTMLCollection.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/FileApi/FileList.hpp"
#include "Krystal.Web/HTML/Canvas/CanvasRenderingContext2D.hpp"
#include "Krystal.Web/HTML/Elements/HTMLCanvasElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLSelectElement.hpp"
#include "Krystal.Web/Page/FrameView.hpp"
#include "Krystal.Web/Platform/Events/PlatformKeyboardEvent.hpp"
#include "Krystal.Web/Platform/Scrolling/Scrollbar.hpp"

#include <string>

namespace krys::boo::tests
{
  namespace
  {
    /// @brief A 32x16 JPEG of eight squares, which its metadata turns a quarter turn clockwise.
    constexpr utf8_stringview TurnedImage =
      u8"data:image/jpeg;base64,/9j/4QAiRXhpZgAATU0AKgAAAAgAAQESAAMAAAABAAYAAAAAAAD/2wBDAAQEBAQEB"
      u8"AQEBAQEBAQEBAQEBAQEBAQEBAQEBAQEBAQEBAQEBAQEBAQEBAQEBAQEBAQEBAQEBAQEBAQEBAQEBAT/wAARCAAQA"
      u8"CADAREAAhEAAxEA/8QAHwAAAAAMAAAAAAAAAAAAAAAAAAECAwQFBgcICQoL/8QAFBABAAAAAAAAAAAAAAAAAAAAA"
      u8"P/aAAwDAQACAAMAAD8Adad+i+NOS0sU7BGWeOdChpNqm2oSDxD30W53aRmACIY79F8//9k=";

    /// @brief The same image as that shows it, without the metadata.
    constexpr utf8_stringview TurnedImageAsShown =
      u8"data:image/jpeg;base64,/9j/2wBDAAQEBAQEBAQEBAQEBAQEBAQEBAQEBAQEBAQEBAQEBAQEBAQEBAQEBAQEB"
      u8"AQEBAQEBAQEBAQEBAQEBAQEBAQEBAT/wAARCAAgABADAREAAhEAAxEA/8QAHwAAAAAMAAAAAAAAAAAAAAAAAAECA"
      u8"wQFBgcICQoL/8QAFBABAAAAAAAAAAAAAAAAAAAAAP/aAAwDAQACAAMAAD8AiVQkHiIGD9z+k0Y8BCClwGKODQpG1"
      u8"P8AD3kSxijUIKUeaHk8BCC//9k=";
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

  TEST_CASE("FragmentPainting: background images match the render tree's", "[FragmentPainting]")
  {
    // Each layer is sized, positioned and tiled in its origin box, clipped to its clip box (or the text or
    // borders), under rounded corners; an inline box's run along its fragments, a row's across its cells, and
    // the canvas's from the root element's box.
    CheckFragmentPaintingMatchesRenderTree(
      "background-images",
      u8R"html(<!DOCTYPE html><style>body { margin: 6px } div { display: inline-block; width: 52px; height: 30px; margin: 2px; vertical-align: top }</style>)html"
      u8R"html(<div style="background: url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==)"></div>)html"
      u8R"html(<div style="background: url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==) no-repeat center"></div>)html"
      u8R"html(<div style="background: url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==) repeat-x 0 50%"></div>)html"
      u8R"html(<div style="background: url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==) space"></div>)html"
      u8R"html(<div style="background: url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==) round; background-size: 7px 7px"></div>)html"
      u8R"html(<div style="background: url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==) no-repeat; background-size: contain"></div>)html"
      u8R"html(<div style="background: url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==) no-repeat; background-size: cover"></div>)html"
      u8R"html(<div style="background: url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==) no-repeat 100% 100% / 12px auto content-box; padding: 4px"></div>)html"
      u8R"html(<div style="background: url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==) padding-box; border: 4px dashed navy"></div>)html"
      u8R"html(<div style="background: lime url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==) content-box content-box; padding: 5px"></div>)html"
      u8R"html(<div style="background: linear-gradient(to right, rgb(255 0 0 / 50%), transparent), url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==)"></div>)html"
      u8R"html(<div style="background: url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==), linear-gradient(red, blue); background-blend-mode: multiply"></div>)html"
      u8R"html(<div style="background: url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==) orange; border: 4px solid rgb(0 0 0 / 50%); border-radius: 10px"></div>)html"
      u8R"html(<div style="background: teal; border: 3px dotted; border-radius: 12px"></div>)html"
      u8R"html(<div style="background: coral; border: 6px solid navy; border-radius: 14px"></div>)html"
      u8R"html(<div style="background: url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==) 2px 3px; border: 5px solid rgb(0 0 255 / 40%); border-radius: 8px 0"></div>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "inline-backgrounds",
      u8R"html(<!DOCTYPE html><style>body { font: 14px "Liberation Sans"; margin: 8px; width: 200px } p { margin: 2px 0 } span { padding: 0 3px; border: 2px solid }</style>)html"
      u8R"html(<p>Some <span style="background: url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==)">inline text with an image that wraps</span> here.</p>)html"
      u8R"html(<p>And <span style="background: url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==); box-decoration-break: clone">cloned in each of its pieces</span>.</p>)html"
      u8R"html(<p style="font: bold 20px 'Liberation Sans'; background: linear-gradient(90deg, red, blue); background-clip: text; color: transparent">Clipped</p>)html"
      u8R"html(<p style="background: linear-gradient(red, blue) border-area; border: 6px dashed; color: transparent; height: 10px"></p>)html");
    // The cells are whole pixels wide: the render tree softens a row's image where one ends between pixels.
    CheckFragmentPaintingMatchesRenderTree(
      "table-background-images",
      u8R"html(<!DOCTYPE html><style>body { font: 14px "Liberation Sans"; margin: 8px } td { padding: 4px; border: 1px solid; width: 40px }</style>)html"
      u8R"html(<table style="border-spacing: 3px"><col style="background: url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==) 2px 2px"><tbody style="background: linear-gradient(to right, #fcc, #ccf)">)html"
      u8R"html(<tr style="background: url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==) no-repeat 50% 0"><td>One</td><td>Two</td><td>Three</td></tr>)html"
      u8R"html(<tr><td>Four</td><td style="background: url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==) no-repeat 100% 100%">Five</td><td>Six</td></tr></tbody></table>)html"
      u8R"html(<table style="border-collapse: collapse; margin-top: 4px"><tr style="background: url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==) 1px 0"><td>Seven</td><td>Eight</td></tr></table>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "canvas-background-image",
      u8R"html(<!DOCTYPE html><style>html { background: #eef url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==) no-repeat 20px 30px } body { margin: 8px; height: 100px; border: 2px solid }</style>)html"
      u8R"html(<div style="height: 40px; margin: 10px; background: url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==) fixed no-repeat 50% 50%; border: 1px solid"></div>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "body-background-image",
      u8R"html(<!DOCTYPE html><style>body { background: url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==) repeat-y 10px 0; margin: 8px }</style><p>The body background paints the canvas.</p>)html");
  }

  TEST_CASE("FragmentPainting: box shadows match the render tree's", "[FragmentPainting]")
  {
    // Outer shadows go under the background and inset ones over it, under the borders, following the border
    // radii; an inline box's pieces leave out the sides they don't have.
    CheckFragmentPaintingMatchesRenderTree(
      "box-shadows",
      u8R"html(<!DOCTYPE html><style>body { font: 14px "Liberation Sans"; margin: 12px } div { display: inline-block; )html"
      u8R"html(width: 50px; height: 30px; margin: 6px; background: #eee; vertical-align: top }</style>)html"
      u8R"html(<div style="box-shadow: 3px 4px navy"></div><div style="box-shadow: 0 0 6px red"></div>)html"
      u8R"html(<div style="box-shadow: 2px 2px 0 4px rgb(0 128 0 / 50%); border-radius: 8px"></div>)html"
      u8R"html(<div style="box-shadow: inset 4px 4px 6px black; border: 3px solid teal"></div>)html"
      u8R"html(<div style="box-shadow: 4px 4px orange, -3px -3px 2px purple; background: none"></div>)html"
      u8R"html(<div style="box-shadow: inset 0 0 0 5px gold, 2px 2px 3px gray; border-radius: 12px; border: 2px dashed"></div>)html"
      u8R"html(<p style="width: 200px">Some <span style="box-shadow: 2px 2px 3px red; background: yellow">inline text )html"
      u8R"html(that wraps over</span> and <span style="box-shadow: inset 0 -3px blue">inset</span>.</p>)html");
  }

  TEST_CASE("FragmentPainting: border images match the render tree's", "[FragmentPainting]")
  {
    // An image or gradient sliced into the border image area in place of the borders: stretched, repeated,
    // rounded or spaced, filling the middle, with widths and outsets of its own, around blocks and inline
    // boxes.
    CheckFragmentPaintingMatchesRenderTree(
      "border-images",
      u8R"html(<!DOCTYPE html><style>body { font: 14px "Liberation Sans"; margin: 12px } div { display: inline-block; )html"
      u8R"html(width: 36px; height: 22px; margin: 6px; vertical-align: top; border: 6px solid red; )html"
      u8R"html(border-image-source: url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==) }</style>)html"
      u8R"html(<div style="border-image-slice: 3"></div><div style="border-image-slice: 3; border-image-repeat: repeat"></div>)html"
      u8R"html(<div style="border-image-slice: 3 fill; border-image-repeat: round"></div>)html"
      u8R"html(<div style="border-image-slice: 2; border-image-repeat: space; border-image-width: 10px"></div>)html"
      u8R"html(<div style="border-image-slice: 3; border-image-outset: 4px"></div>)html"
      u8R"html(<div style="border-image: linear-gradient(red, blue) 10 / 8px"></div>)html"
      u8R"html(<div style="border-image: repeating-linear-gradient(45deg, green 0 3px, yellow 3px 6px) 6 round; border-style: dashed"></div>)html"
      u8R"html(<p style="width: 200px; margin: 6px 0">Some <span style="border: 4px solid; border-image: url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==) 3 repeat">inline )html"
      u8R"html(text that wraps</span> over.</p>)html"
      u8R"html(<p style="width: 110px; margin: 0">Split <span style="border: 4px solid; border-image: url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==) 3 round; )html"
      u8R"html(border-image-outset: 2px">across two lines</span> here.</p>)html");
  }

  TEST_CASE("FragmentPainting: cross-faded images match the render tree's", "[FragmentPainting]")
  {
    // A cross-fade of images and gradients as a background, a border image and a list marker. (As content,
    // the render tree lays it out empty: its cross-fade doesn't tell it when its images load.)
    CheckFragmentPaintingMatchesRenderTree(
      "cross-fades",
      u8R"html(<!DOCTYPE html><style>body { font: 14px "Liberation Sans"; margin: 12px } div { display: inline-block; )html"
      u8R"html(width: 50px; height: 30px; margin: 6px; vertical-align: top }</style>)html"
      u8R"html(<div style="background: cross-fade(url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==) 30%, linear-gradient(red, blue))"></div>)html"
      u8R"html(<div style="background: cross-fade(url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==), url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==) 50%) 0 0 / 16px 16px"></div>)html"
      u8R"html(<div style="border: 6px solid; border-image: cross-fade(url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==) 60%, linear-gradient(green, yellow)) 3"></div>)html"
      u8R"html(<ul style="margin: 4px 0"><li style="list-style-image: cross-fade(url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==) 40%, url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==))">marker</li></ul>)html");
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

  TEST_CASE("FragmentPainting: formulas match the render tree's", "[FragmentPainting][MathML]")
  {
    CheckFragmentPaintingMatchesRenderTree(
      "math operators",
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
      u8R"html(math { font-size: 24px }</style><math><mo style="color: red">(</mo><mfrac><mi>)html"
      u8R"html(x</mi><mfrac><mi>x</mi><mi>y</mi></mfrac></mfrac><mo>)</mo><mo>−</mo><mo minsi)html"
      u8R"html(ze="90px">{</mo><mi>a</mi><mo>&#x2062;</mo><mover><mi>xyzxyz</mi><mo>⏞</mo></m)html"
      u8R"html(over></math>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "math large operators",
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
      u8R"html(math { font-size: 24px }</style><math display=block><munderover><mo style="bac)html"
      u8R"html(kground: gold">∑</mo><mi>i</mi><mn>10</mn></munderover><msubsup><mo>∫</mo><mn>)html"
      u8R"html(0</mn><mn>1</mn></msubsup><mi>x</mi></math>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "math fractions and roots",
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
      u8R"html(math { font-size: 24px }</style><math style="background: #eee"><mfrac style="c)html"
      u8R"html(olor: red; padding: 3px; border: 1px solid blue"><mi>x</mi><mn>12</mn></mfrac>)html"
      u8R"html(<mfrac linethickness="4px"><mi>x</mi><mn>12</mn></mfrac><mfrac linethickness=0)html"
      u8R"html(><mi>x</mi><mn>12</mn></mfrac><msqrt><mi>x</mi></msqrt><mroot style="color: gr)html"
      u8R"html(een"><mfrac><mi>x</mi><mi>y</mi></mfrac><mn>3</mn></mroot></math><br><math dir)html"
      u8R"html(=rtl><mroot><mi>x</mi><mn>3</mn></mroot></math>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "math visibility",
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
      u8R"html(math { font-size: 24px }</style><math><msqrt style="visibility: hidden"><mi st)html"
      u8R"html(yle="visibility: visible">x</mi></msqrt><mphantom><mfrac><mi>x</mi><mi>y</mi><)html"
      u8R"html(/mfrac></mphantom><mo style="visibility: hidden">−</mo><menclose notation="box)html"
      u8R"html(" style="visibility: hidden"><mi style="visibility: visible">x</mi></menclose>)html"
      u8R"html(<mi>z</mi></math><div style="opacity: .5"><math><msqrt style="position: relati)html"
      u8R"html(ve; padding: 0 3px 3px"><mi>x</mi></msqrt><mo style="position: relative">−</mo)html"
      u8R"html(></math></div>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "math fractions with widths",
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
      u8R"html(math { font-size: 24px }</style><math><mfrac style="width: 100px"><mi>x</mi><m)html"
      u8R"html(n>12</mn></mfrac><mi>y</mi></math>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "math enclosures",
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
      u8R"html(math { font-size: 24px }</style><math><menclose notation="box"><mi>x</mi></men)html"
      u8R"html(close><menclose notation="roundedbox"><mi>x</mi></menclose><menclose notation=)html"
      u8R"html("circle"><mi>x</mi></menclose><menclose><mi>x</mi></menclose></math><br><math>)html"
      u8R"html(<menclose notation="updiagonalstrike downdiagonalstrike" style="color: red"><m)html"
      u8R"html(i>x</mi></menclose><menclose notation="horizontalstrike verticalstrike"><mi>x<)html"
      u8R"html(/mi></menclose><menclose notation="left bottom" style="padding: 4px"><mi>x</mi)html"
      u8R"html(></menclose></math>)html");
  }

  TEST_CASE("FragmentPainting: the root element's effects apply to its canvas",
            "[FragmentPainting][css-backgrounds-3:special-backgrounds]")
  {
    // They apply to the fixed and absolutely positioned boxes in it too. Its background is the canvas's
    // whatever it's clipped to.
    CheckScenesMatchRenderTree(
      "root-effects",
      {u8R"html(<style>html{opacity:.5}</style><div style="background:red;width:100px;height:50px">)html"
       u8R"html(<div style="position:absolute;left:50px;top:30px;width:50px;height:50px;)html"
       u8R"html(background:blue"></div></div>)html",
       u8R"html(<style>html{opacity:.5}</style><div style="background:red;width:100px;height:50px">)html"
       u8R"html(<div style="position:fixed;left:50px;top:30px;width:50px;height:50px;background:blue;)html"
       u8R"html(z-index:-1"></div></div>)html",
       u8R"html(<style>html{clip-path:inset(20px)}</style>)html"
       u8R"html(<div style="background:red;width:100px;height:50px">)html"
       u8R"html(<div style="position:absolute;left:50px;top:30px;width:50px;height:50px;)html"
       u8R"html(background:blue"></div></div>)html",
       u8R"html(<style>html{background:linear-gradient(to right,red,blue) fixed;)html"
       u8R"html(transform:translate(50px,20px)}</style><p>text</p>)html",
       u8R"html(<style>html{background:linear-gradient(to right,red,blue);background-clip:content-box;)html"
       u8R"html(padding:20px;border:5px solid}</style><p>text</p>)html",
       u8R"html(<style>html{background:linear-gradient(to right,red,blue);background-clip:text;)html"
       u8R"html(padding:20px;border:5px solid}</style><p>text</p>)html"});
    // The canvas covers the view however the root element is moved, and shows though the element is hidden;
    // the view's own background isn't part of it. (The render tree has all of these wrong.)
    CheckScenesPaintLike(
      "root-effects-canvas",
      {{u8R"html(<style>html{visibility:hidden;background:gold}</style>)html"
        u8R"html(<p style="visibility:visible">text</p>)html",
        u8R"html(<style>html{background:gold}</style><p>text</p>)html"},
       {u8R"html(<style>html{background:gold;margin:20px;transform:translate(10px)}</style>)html",
        u8R"html(<style>html{background:gold}</style>)html"},
       {u8R"html(<style>html{background:gold;margin:20px;filter:invert(1)}</style>)html",
        u8R"html(<style>html{background:#0028ff}</style>)html"},
       {u8R"html(<style>html{filter:invert(1)}</style><p style="background:gold;height:20px">text</p>)html",
        u8R"html(<p style="background:#0028ff;color:white;height:20px">text</p>)html"},
       {u8R"html(<style>html{background:gold;height:100%;mask:linear-gradient(to )html"
        u8R"html(right,black,transparent)}</style>)html",
        u8R"html(<style>html,body{height:100%;margin:0}</style>)html"
        u8R"html(<div style="height:100%;background:linear-gradient(to right,gold,transparent)"></div>)html"}});
  }

  TEST_CASE("FragmentPainting: canvases match the render tree's",
            "[FragmentPainting][html:the-canvas-element][css-images-3:the-object-fit]")
  {
    // Four colours in a canvas of 8 by 4 pixels, or the size it says, in its content box as `object-fit` and
    // `object-position` have it, scaled as `image-rendering` says. A canvas nothing asked a context of is
    // transparent.
    auto draw = [](web::Document &document)
    {
      auto canvases = document.GetElementsByTagName(u8"canvas");
      for (size_t index = 0; index < canvases->Length(); ++index)
      {
        auto &canvas = Downcast<web::HTMLCanvasElement>(*canvases->Item(index));
        if (canvas.HasAttribute(u8"empty"))
        {
          continue;
        }
        auto context = canvas.GetContext2d();
        REQUIRE(context);
        auto width = canvas.Width() / 2.;
        auto height = canvas.Height() / 2.;
        context->SetFillStyle(web::DOMString(u8"red"));
        context->FillRect(0, 0, width, height);
        context->SetFillStyle(web::DOMString(u8"lime"));
        context->FillRect(width, 0, width, height);
        context->SetFillStyle(web::DOMString(u8"blue"));
        context->FillRect(0, height, width, height);
        context->SetFillStyle(web::DOMString(u8"rgb(0 0 0 / 50%)"));
        context->FillRect(width, height, width, height);
      }
    };
    CheckFragmentPaintingMatchesRenderTree(
      "canvases",
      u8R"html(<!DOCTYPE html><style>canvas { background: silver }</style><canvas width=40 height=40></canvas>)html"
      u8R"html(<canvas width=8 height=4 style="width: 60px; height: 60px"></canvas><canvas width=8 height=4 )html"
      u8R"html(style="width: 60px; height: 60px; image-rendering: pixelated"></canvas><canvas empty width=40 )html"
      u8R"html(height=40></canvas><br><canvas width=40 height=40 style="border: 3px solid; padding: 5px; )html"
      u8R"html(border-radius: 15px"></canvas><canvas width=40 height=40 style="opacity: .5"></canvas>)html"
      u8R"html(<canvas width=40 height=40 style="visibility: hidden"></canvas><canvas width=40 height=40 )html"
      u8R"html(style="transform: rotate(20deg); margin: 10px"></canvas>)html",
      {}, draw);
    CheckFragmentPaintingMatchesRenderTree(
      "canvases fitted",
      u8R"html(<!DOCTYPE html><style>canvas { width: 50px; height: 60px; background: silver; image-rendering: )html"
      u8R"html(pixelated }</style><canvas width=8 height=4 style="object-fit: contain"></canvas><canvas width=8 )html"
      u8R"html(height=4 style="object-fit: cover"></canvas><canvas width=80 height=40 style="object-fit: none">)html"
      u8R"html(</canvas><canvas width=80 height=40 style="object-fit: scale-down"></canvas><canvas width=20 )html"
      u8R"html(height=10 style="object-fit: scale-down"></canvas><br><canvas width=8 height=4 )html"
      u8R"html(style="object-fit: contain; object-position: 0 0"></canvas><canvas width=80 height=40 )html"
      u8R"html(style="object-fit: none; object-position: right 10px bottom 5px; padding: 4px"></canvas><canvas )html"
      u8R"html(width=80 height=40 style="object-fit: none; object-position: 50px 0; border-radius: 20px"></canvas>)html",
      {}, draw);
    CheckFragmentPaintingMatchesRenderTree(
      "canvases positioned",
      u8R"html(<!DOCTYPE html><style>body { margin: 4.4px } canvas { background: silver }</style><canvas width=40 )html"
      u8R"html(height=20 style="float: right; margin: 3.3px"></canvas><canvas width=40 height=20 )html"
      u8R"html(style="position: absolute; top: 50.5px; left: 60.3px"></canvas><div style="display: flex; height: )html"
      u8R"html(40px"><canvas width=8 height=4></canvas><canvas width=8 height=4 style="flex: 1"></canvas></div>)html"
      u8R"html(<div style="writing-mode: vertical-rl"><canvas width=40 height=20 style="display: block; margin: )html"
      u8R"html(5px; outline: 2px solid lime"></canvas></div>)html",
      {}, draw);
  }

  TEST_CASE("FragmentPainting: images as the content of elements match the render tree's",
            "[FragmentPainting][css-content-3:content-property]")
  {
    // They replace blocks, inline boxes, list items, line breaks, checkboxes and `<img>`s, but not controls
    // or fieldsets laid out by rules of their own, nor elements whose content is more than an image.
    CheckScenesMatchRenderTree(
      "content-images",
      {u8R"html(<div style="width:60px;height:60px;background:red;content:url(data:image/png;)html"
       u8R"html(base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIg)html"
       u8R"html(dHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==)"></div>)html",
       u8R"html(<div>text <span style="content:url(data:image/png;)html"
       u8R"html(base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIg)html"
       u8R"html(dHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==);border:2px solid teal">gone</span> )html"
       u8R"html(text</div>)html",
       u8R"html(<p style="content:url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLb)html"
       u8R"html(SncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==);)html"
       u8R"html(width:60px;height:30px;object-fit:contain;background:gold;padding:4px">gone</p>)html",
       u8R"html(<ul><li style="content:url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIA)html"
       u8R"html(AABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==)html"
       u8R"html();width:20px">gone</li><li>next</li></ul>)html",
       u8R"html(<input type="checkbox" style="content:url(data:image/png;)html"
       u8R"html(base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIg)html"
       u8R"html(dHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==);width:30px;height:30px">after)html",
       u8R"html(<img src="data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAIAAAACCAYAAABytg0kAAAAFElEQ)html"
       u8R"html(VR4nGP8z8Dwn4GBgYGJAQoAHxcCAk+Uzr4AAAAASUVORK5CYII=" )html"
       u8R"html(style="content:url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSnc)html"
       u8R"html(AAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==);)html"
       u8R"html(width:40px;height:40px"><img style="content:url(data:image/png;)html"
       u8R"html(base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIg)html"
       u8R"html(dHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==);width:40px">)html"
       u8R"html(<img alt="Something" style="content:url(data:image/png;)html"
       u8R"html(base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIg)html"
       u8R"html(dHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==)">)html",
       u8R"html(<div>before<br style="content:url(data:image/png;)html"
       u8R"html(base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIg)html"
       u8R"html(dHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==)">after</div>)html",
       u8R"html(<style>b{counter-increment:c}i::after{content:counter(c)}</style>)html"
       u8R"html(<div style="content:url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAAB)html"
       u8R"html(LbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==)">)html"
       u8R"html(<b></b></div><i></i>)html",
       u8R"html(<div style="content:url(data:image/png,x) / 'alternative'">gone</div>)html"
       u8R"html(<div style="content:url(data:image/png,x)">gone</div>)html"
       u8R"html(<div style="content:url(data:image/png,x);width:50px;)html"
       u8R"html(height:30px" alt="not this">gone</div>)html",
       u8R"html(<button style="content:url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIA)html"
       u8R"html(AABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==)html"
       u8R"html()">Button</button><select style="content:url(data:image/png;)html"
       u8R"html(base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIg)html"
       u8R"html(dHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==)"><option>One</option></select>)html"
       u8R"html(<textarea style="content:url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICA)html"
       u8R"html(IAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg)html"
       u8R"html(==)">Text</textarea>)html",
       u8R"html(<div style="display:flex"><div style="content:url(data:image/png;)html"
       u8R"html(base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIg)html"
       u8R"html(dHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==);flex:1;height:20px">gone</div>)html"
       u8R"html(<div>item</div></div>)html",
       u8R"html(<div style="content:url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAAB)html"
       u8R"html(LbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==) )html"
       u8R"html('text'">stays</div><div style="content:'text'">stays</div>)html",
       u8R"html(<fieldset style="content:url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICA)html"
       u8R"html(IAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg)html"
       u8R"html(==)"><legend>Legend</legend>stays</fieldset>)html",
       u8R"html(<div style="content:url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAAB)html"
       u8R"html(LbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==);)html"
       u8R"html(zoom:2">gone</div>)html",
       u8R"html(<div style="content:url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAAB)html"
       u8R"html(LbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==);)html"
       u8R"html(float:left;margin:5px">gone</div>floated <div style="content:url(data:image/png;)html"
       u8R"html(base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIg)html"
       u8R"html(dHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==);position:absolute;left:100px;top:50px;)html"
       u8R"html(width:30px;height:30px"></div>)html",
       u8R"html(<style>div::before{content:'before'}</style><div style="content:url(data:image/png;)html"
       u8R"html(base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIg)html"
       u8R"html(dHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==);width:20px;height:20px">gone</div>)html",
       u8R"html(<h1 style="content:url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABL)html"
       u8R"html(bSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==);)html"
       u8R"html(display:contents">stays</h1>)html",
       u8R"html(<div style="content:url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAAB)html"
       u8R"html(LbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==);)html"
       u8R"html(image-rendering:pixelated;width:40px;height:40px;border-radius:10px">gone</div>)html",
       u8R"html(<div style="content:url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAAB)html"
       u8R"html(LbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==);)html"
       u8R"html(width:40px;height:40px;visibility:hidden"></div>)html"
       u8R"html(<div style="content:url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAAB)html"
       u8R"html(LbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==);)html"
       u8R"html(width:40px;height:40px;opacity:.5"></div>)html"});
    // A table cell that one replaces is inline. The render tree shows gradients, `image-set()`s and
    // `filter()` images as broken images, or not at all, and leaves an `<img>` whose content fails to load
    // without its own image.
    CheckScenesPaintLike(
      "content-image-kinds",
      {{u8R"html(<table><tr><td style="content:url(data:image/png;)html"
        u8R"html(base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbI)html"
        u8R"html(gdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==)">gone</td><td>cell</td></tr></table>)html",
        u8R"html(<table><tr><td style="padding:0"><img src="data:image/png;)html"
        u8R"html(base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbI)html"
        u8R"html(gdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==" style="padding:1px"></td>)html"
        u8R"html(<td>cell</td></tr></table>)html"},
       {u8R"html(<div style="width:100px;height:60px;content:linear-gradient(red,blue)"></div>)html",
        u8R"html(<div style="width:100px;height:60px;background:linear-gradient(red,blue)"></div>)html"},
       {u8R"html(<div style="content:linear-gradient(red,blue)">gone</div>)html",
        u8R"html(<div style="width:300px;height:150px;background:linear-gradient(red,blue)"></div>)html"},
       {u8R"html(<div style="content:linear-gradient(red,blue);float:left">gone</div>x)html",
        u8R"html(<div style="float:left;width:300px;height:150px;)html"
        u8R"html(background:linear-gradient(red,blue)"></div>x)html"},
       {u8R"html(<div style="content:image-set(linear-gradient(red,blue) 1x);width:50px;)html"
        u8R"html(height:40px">gone</div>)html",
        u8R"html(<div style="width:50px;height:40px;background:linear-gradient(red,blue)"></div>)html"},
       {u8R"html(<div style="content:filter(linear-gradient(red,blue),invert(1));width:50px;)html"
        u8R"html(height:40px">gone</div>)html",
        u8R"html(<div style="width:50px;height:40px;background:linear-gradient(cyan,yellow)"></div>)html"},
       {u8R"html(<div style="content:filter(url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAA)html"
        u8R"html(ICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5Erk)html"
        u8R"html(Jggg==),invert(1));width:40px;height:40px">gone</div>)html",
        u8R"html(<div style="content:url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAA)html"
        u8R"html(BLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==))html"
        u8R"html(;width:40px;height:40px;filter:invert(1)">gone</div>)html"},
       {u8R"html(<div style="content:filter(url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAA)html"
        u8R"html(ICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5Erk)html"
        u8R"html(Jggg==),invert(1))">gone</div>x)html",
        u8R"html(<div style="content:url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAA)html"
        u8R"html(BLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==))html"
        u8R"html(;filter:invert(1)">gone</div>x)html"},
       {u8R"html(<div style="content:filter(url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAA)html"
        u8R"html(ICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5Erk)html"
        u8R"html(Jggg==),invert(1));width:60px;height:30px;object-fit:contain">gone</div>)html",
        u8R"html(<div style="content:url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAA)html"
        u8R"html(BLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==))html"
        u8R"html(;filter:invert(1);width:60px;height:30px;object-fit:contain">gone</div>)html"},
       {u8R"html(<style>p::before{content:filter(url(data:image/png;)html"
        u8R"html(base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbI)html"
        u8R"html(gdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==),invert(1))}</style><p>text</p>)html",
        u8R"html(<style>p::before{content:'';display:inline-block;width:8px;height:8px;)html"
        u8R"html(background:url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAA)html"
        u8R"html(AH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==);)html"
        u8R"html(filter:invert(1)}</style><p>text</p>)html"},
       {u8R"html(<style>p::before{content:image-set(url(data:image/png;)html"
        u8R"html(base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbI)html"
        u8R"html(gdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==) 2x)}</style><p>text</p>)html",
        u8R"html(<style>p::before{content:'';display:inline-block;width:4px;height:4px;)html"
        u8R"html(background:url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAA)html"
        u8R"html(AH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==) 0 0/4px )html"
        u8R"html(4px}</style><p>text</p>)html"},
       {u8R"html(<style>p::before{content:image-set(linear-gradient(red,blue) 1x)}</style><p>text</p>)html",
        u8R"html(<style>p::before{content:'';display:inline-block;width:300px;height:150px;)html"
        u8R"html(background:linear-gradient(red,blue)}</style><p>text</p>)html"},
       {u8R"html(<ul style="list-style-image:filter(url(data:image/png;)html"
        u8R"html(base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbI)html"
        u8R"html(gdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==),invert(1))"><li>item</li></ul>)html",
        u8R"html(<style>li::before{content:'';display:inline-block;margin-left:-15px;)html"
        u8R"html(margin-right:7px;width:8px;height:8px;background:url(data:image/png;)html"
        u8R"html(base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbI)html"
        u8R"html(gdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==);filter:invert(1)}</style>)html"
        u8R"html(<ul style="list-style:none"><li>item</li></ul>)html"},
       {u8R"html(<ul style="list-style-image:image-set(linear-gradient(red,blue) 1x)"><li>item</li>)html"
        u8R"html(</ul>)html",
        u8R"html(<ul style="list-style-image:linear-gradient(red,blue)"><li>item</li></ul>)html"},
       {u8R"html(<ul style="list-style-image:filter(url(data:image/png,x),invert(1))"><li>item</li>)html"
        u8R"html(</ul>)html",
        u8R"html(<ul><li>item</li></ul>)html"},
       {u8R"html(<div style="background:filter(url(data:image/png;)html"
        u8R"html(base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbI)html"
        u8R"html(gdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==),invert(1)) 0 0/40px 40px;)html"
        u8R"html(image-rendering:pixelated;width:40px;height:40px"></div>)html",
        u8R"html(<div style="background:url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAI)html"
        u8R"html(AAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg)html"
        u8R"html(==) 0 0/40px 40px;image-rendering:pixelated;filter:invert(1);width:40px;)html"
        u8R"html(height:40px"></div>)html"},
       {u8R"html(<div style="background:cross-fade(url(data:image/png;)html"
        u8R"html(base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbI)html"
        u8R"html(gdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==) 50%,url(data:image/png;)html"
        u8R"html(base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbI)html"
        u8R"html(gdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==)) 0 0/40px 40px;)html"
        u8R"html(image-rendering:pixelated;width:40px;height:40px"></div>)html",
        u8R"html(<div style="background:url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAI)html"
        u8R"html(AAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg)html"
        u8R"html(==) 0 0/40px 40px;image-rendering:pixelated;width:40px;height:40px"></div>)html"},
       {u8R"html(<img src="data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lE)html"
        u8R"html(QVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==" )html"
        u8R"html(style="content:url(data:image/png,x)">)html",
        u8R"html(<img src="data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lE)html"
        u8R"html(QVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==">)html"},
       {u8R"html(<div style="content:url(data:image/png,x)" alt="no">gone</div>)html",
        u8R"html(<div><img src="data:image/png,x" style="display:block"></div>)html"},
       {u8R"html(<div style="content:url(data:image/png,x) / 'yes'">gone</div>x)html",
        u8R"html(<div><img src="data:image/png,x" alt="yes" style="display:block"></div>x)html"}});
  }

  TEST_CASE("FragmentPainting: images are turned as their metadata says, or not",
            "[FragmentPainting][css-images-3:the-image-orientation]")
  {
    auto [name, markup] = GENERATE(
      as<Pair<const char *, utf8_stringview>> {}, Pair {"img", u8R"html(<img src="$">)html"},
      Pair {"background", u8R"html(<div style="width:90px;height:60px;background:url($)"></div>)html"},
      Pair {
        "background-position",
        u8R"html(<div style="width:50px;height:50px;background:gray url($) -9px -5px no-repeat"></div>)html"},
      Pair {"background-size",
            u8R"html(<div style="width:90px;height:60px;background:url($) 0 0/20px auto"></div>)html"},
      Pair {
        "background-contain",
        u8R"html(<div style="width:90px;height:60px;background:url($) center/contain no-repeat"></div>)html"},
      Pair {"border",
            u8R"html(<div style="width:60px;height:40px;border:12px solid;border-image:url($) 8 round">)html"
            u8R"html(</div>)html"},
      Pair {"stretched-border", u8R"html(<div style="width:60px;height:40px;border:12px solid;)html"
                                u8R"html(border-image:url($) 8 fill"></div>)html"},
      Pair {"mask", u8R"html(<div style="width:90px;height:60px;background:teal;mask-image:url($);)html"
                    u8R"html(mask-mode:luminance"></div>)html"},
      Pair {"marker", u8R"html(<ul style="margin-left:60px;font:16px/20px 'Liberation Sans';)html"
                      u8R"html(list-style-image:url($)"><li>one<li>two</ul>)html"},
      Pair {"inside-marker",
            u8R"html(<ul style="font:16px/20px 'Liberation Sans';list-style:inside url($)">)html"
            u8R"html(<li>one</ul>)html"},
      Pair {"generated", u8R"html(<style>p::before{content:url($)}</style><p>text</p>)html"},
      Pair {"content", u8R"html(<div style="content:url($);width:60px"></div>)html"},
      Pair {"filtered",
            u8R"html(<div style="width:90px;height:60px;background:filter(url($),opacity(.5))"></div>)html"},
      Pair {"cross-fade", u8R"html(<div style="width:90px;height:60px;)html"
                          u8R"html(background:cross-fade(url($) 50%,url($)) no-repeat"></div>)html"},
      Pair {"image-set",
            u8R"html(<div style="width:90px;height:60px;background:image-set(url($) 1x)"></div>)html"},
      Pair {"object-fit", u8R"html(<img src="$" style="width:80px;height:50px;object-fit:contain;)html"
                          u8R"html(background:gray">)html"});
    auto turned = WithImage(markup, TurnedImage);
    auto unturned = u8"<div style=\"image-orientation:none\">" + turned + u8"</div>";
    CheckScenesPaintLike(("turned-image-" + std::string(name)).c_str(),
                         {{turned, WithImage(markup, TurnedImageAsShown)},
                          {unturned, u8"<div>" + WithImage(markup, TurnedImageAsStored) + u8"</div>"}});
    CheckScenesMatchRenderTree(("turned-image-" + std::string(name)).c_str(), {turned, unturned});
  }

  TEST_CASE("FragmentPainting: the canvas's background is turned as the element's it comes from",
            "[FragmentPainting][css-images-3:the-image-orientation][css-backgrounds-3:special-backgrounds]")
  {
    // The render tree sizes it by the root's `image-orientation`.
    constexpr auto body = utf8_stringview {u8"<style>body { background: url($) }</style>"};
    CheckScenesPaintLike("turned-canvas",
                         {{WithImage(body, TurnedImage), WithImage(body, TurnedImageAsShown)},
                          {u8"<style>body { image-orientation: none }</style>" + WithImage(body, TurnedImage),
                           WithImage(body, TurnedImageAsStored)}});
  }
}
