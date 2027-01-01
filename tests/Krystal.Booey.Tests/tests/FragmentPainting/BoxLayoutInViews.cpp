#include "catch2/generators/catch_generators.hpp"
#include "Krystal.Booey.Tests/RepaintFixture.hpp"
#include "Krystal.Booey.Tests/ViewTestUtils.hpp"
#include "Krystal.Core/Utils/ScopeExit.hpp"
#include "Krystal.Web/BoxLayout/Tree/BoxTree.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutElementBox.hpp"
#include "Krystal.Web/DOM/Collections/HTMLCollection.hpp"
#include "Krystal.Web/DOM/Collections/NodeList.hpp"
#include "Krystal.Web/DOM/Nodes/CharacterData.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/DOM/Nodes/Text.hpp"
#include "Krystal.Web/Editing/CompositionUnderline.hpp"
#include "Krystal.Web/Editing/Editor.hpp"
#include "Krystal.Web/Editing/Position.hpp"
#include "Krystal.Web/Editing/Selection/FrameSelection.hpp"
#include "Krystal.Web/Editing/Selection/VisiblePosition.hpp"
#include "Krystal.Web/Graphics/ImageBuffers/ImageBuffer.hpp"
#include "Krystal.Web/Graphics/Layers/GraphicsLayer.hpp"
#include "Krystal.Web/HTML/Canvas/CanvasRenderingContext2D.hpp"
#include "Krystal.Web/HTML/Elements/HTMLBodyElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLCanvasElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLDialogElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLInputElement.hpp"
#include "Krystal.Web/Page/Frame.hpp"
#include "Krystal.Web/Page/FrameView.hpp"
#include "Krystal.Web/Page/Settings.hpp"
#include "Krystal.Web/Painting/Placement/FragmentPlacement.hpp"
#include "Krystal.Web/Platform/Pasteboard/DragImage.hpp"
#include "Krystal.Web/Platform/Scrolling/ScrollbarTheme.hpp"
#include "Krystal.Web/Platform/Scrolling/ScrollbarThemeAdwaita.hpp"
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <functional>
#include <string>
#include <thread>
#include <tuple>

namespace krys::boo::tests
{
  namespace
  {
    /// @brief Checks that @p view paints alike from its box layout and from its layers.
    void CheckPaintsAlikeFromBoxLayout(RepaintFixture &fixture, View &view, const std::string &step)
    {
      view.SetUsesBoxLayout(false);
      auto expected = fixture.Painted(view);
      view.SetUsesBoxLayout(true);
      auto actual = fixture.Painted(view);
      auto comparison = CompareImages(actual, expected, 2u);
      INFO(step << ": largest difference " << comparison.LargestDifference << ", " << comparison.PixelsOver
                << " pixels over 2");
      if (comparison.PixelsOver)
      {
        (void)SavePng(GoldenOutputDirectory() / ("box-layout-in-views." + step + ".fragments.png"), actual);
        (void)SavePng(GoldenOutputDirectory() / ("box-layout-in-views." + step + ".layers.png"), expected);
      }
      CHECK(comparison.PixelsOver == 0u);
    }
  }

  TEST_CASE("View: pages can be painted from their box layout", "[UI][GPU]")
  {
    static const auto fonts = View::AddFontDirectory(std::filesystem::path {KRYS_BOOEY_TESTS_FONTS_DIR});
    (void)fonts;
    RepaintFixture fixture(300u, 200u);
    View view({300, 200});
    // Documents share their settings.
    auto restore =
      MakeScopeExit([&, was = view.Document().GetSettings().UsesBoxLayout] { view.SetUsesBoxLayout(was); });
    view.LoadHTML(
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px "Liberation Sans" })html"
      u8R"html(#box { width: 80px; height: 40px; background: teal } #scroller { width: 120px; )html"
      u8R"html(height: 50px; overflow: auto } #layer { will-change: transform; width: 60px; )html"
      u8R"html(height: 20px; background: orange } #tall { height: 400px })html"
      u8R"html(</style><p id=text>Some text</p><div id=box></div><div id=scroller>)html"
      u8R"html(<div style="height: 150px; background: linear-gradient(red, blue)"></div></div>)html"
      u8R"html(<div id=layer></div><div id=tall></div>)html");
    WaitForLoad(view);
    auto element = [&](const char8_t *id)
    {
      return view.Document().GetElementById(utf8_string(id));
    };
    CheckPaintsAlikeFromBoxLayout(fixture, view, "first");

    (void)element(u8"box")->SetAttribute(u8"style", u8"background: red; width: 140px");
    CheckPaintsAlikeFromBoxLayout(fixture, view, "style");

    (void)element(u8"text")->TextContent(u8"Other text");
    element(u8"scroller")->ScrollTo(0, 60);
    CheckPaintsAlikeFromBoxLayout(fixture, view, "content");

    view.Document().View()->SetScrollPosition({0, 45});
    CheckPaintsAlikeFromBoxLayout(fixture, view, "scrolled");

    // Another document, in the same view.
    view.LoadHTML(u8"<!DOCTYPE html><body style='background: pink'><p>Another page</p>");
    WaitForLoad(view);
    CheckPaintsAlikeFromBoxLayout(fixture, view, "another");

    // A faded group in a scroller, holding a box that neither contains.
    view.LoadHTML(
      u8"<!DOCTYPE html><body style='margin: 0'><div id=outer style='width: 100px; height: 60px; "
      u8"overflow: auto'><div style='opacity: .5; height: 300px; background: linear-gradient(red, "
      u8"blue)'><u style='position: absolute; left: 80px; top: 40px; width: 60px; height: 50px; "
      u8"background: green'></u></div></div>");
    WaitForLoad(view);
    element(u8"outer")->ScrollTo(0, 35);
    // The render tree clips it away with the rest of the group.
    view.SetUsesBoxLayout(true);
    auto escaping = fixture.Painted(view);
    CHECK(escaping.Pixels[70u * escaping.Width + 120u][1] > escaping.Pixels[70u * escaping.Width + 120u][0]);
    CHECK(escaping.Pixels[70u * escaping.Width + 20u] == escaping.Pixels[150u * escaping.Width + 20u]);

    // The top layer: over everything, out of what's around it, over their backdrops.
    view.LoadHTML(
      u8"<!DOCTYPE html><body style='margin: 0'><p style='position: relative; z-index: 9; margin: "
      u8"0; height: 60px; background: teal'></p><div style='opacity: .5; overflow: hidden; height: "
      u8"20px; transform: scale(.5)'><div id=first style='left: 20px; top: 40px; background: orange; width: "
      u8"90px; height: "
      u8"50px; border: 0'>first</div></div><div id=second style='position: fixed; right: 170px; bottom: "
      u8"30px; background: pink; width: 60px; "
      u8"height: 90px; z-index: -1; border: 0'>second</div><style>#second::backdrop { background: "
      u8"rgb(0 0 255 / .3) }</style><div style='height: 400px'></div>");
    WaitForLoad(view);
    element(u8"first")->AddToTopLayer();
    element(u8"second")->AddToTopLayer();
    view.Document().View()->SetScrollPosition({0, 15});
    CheckPaintsAlikeFromBoxLayout(fixture, view, "top-layer");

    // Zoomed in, about a point.
    view.LoadHTML(u8"<!DOCTYPE html><body style='margin: 0'><div style='width: 100px; height: 50px; "
                  u8"background: teal'></div><p style='margin: 7px'>zoomed</p><div style='height: 300px; "
                  u8"width: 40px; background: orange'></div>");
    WaitForLoad(view);
    view.Document().Frame()->SetPageScaleFactor(2, PointI(31, 43));
    CheckPaintsAlikeFromBoxLayout(fixture, view, "page-scale");
    view.Document().Frame()->SetPageScaleFactor(1, PointI());

    // A scrollbar on the left.
    view.LoadHTML(u8"<!DOCTYPE html><html dir=rtl><body><p>To the left</p><div style='height: 500px'></div>");
    WaitForLoad(view);
    CheckPaintsAlikeFromBoxLayout(fixture, view, "left");
    view.LoadHTML(u8"<!DOCTYPE html><html style='scrollbar-gutter: stable both-edges'><body><p>Between</p>");
    WaitForLoad(view);
    // The canvas fills the gutters, which the render tree leaves transparent.
    view.SetUsesBoxLayout(true);
    auto image = fixture.Painted(view);
    CHECK(std::ranges::all_of(image.Pixels, [](const auto &pixel) { return pixel[3] == 255u; }));
  }

  TEST_CASE("View: a box layout that's kept from frame to frame paints what changed", "[UI][GPU]")
  {
    // Painting takes what's changed, so it's looked at by giving the layer that here in its place.
    const auto looksAtAreas = GENERATE(false, true);
    static const auto fonts = View::AddFontDirectory(std::filesystem::path {KRYS_BOOEY_TESTS_FONTS_DIR});
    (void)fonts;
    RepaintFixture fixture(300u, 300u);
    View view({300, 300});
    auto restore =
      MakeScopeExit([&, was = view.Document().GetSettings().UsesBoxLayout] { view.SetUsesBoxLayout(was); });
    view.SetUsesBoxLayout(true);
    view.LoadHTML(
      u8R"html(<!DOCTYPE html><style>body { margin: 4px; font: 14px/18px "Liberation Sans" } p { margin: 2px } .on { background: gold; letter-spacing: 2px } #scroller { height: 30px; overflow: auto } @media (max-width: 250px) { p { color: green } }</style><p id=text>Some text</p><div id=box style="width: 50px; height: 10px; background: teal"></div><p id=edit contenteditable>edited</p><input id=field value=text size=6> <input id=check type=checkbox> <input id=range type=range style="width: 60px"> <select id=select><option>One<option>Two</select><progress id=progress max=10 value=2 style="width: 60px"></progress><textarea id=area rows=2 cols=8>area</textarea><details id=details><summary>More</summary>inside</details><div id=scroller>one<br>two<br>three<br>four</div><svg width=60 height=20><rect id=rect width=20 height=20 fill=red></rect><text id=label x=22 y=14>svg</text></svg><ol id=list><li>first<li id=item>second</ol><svg id=view width=60 style="background: pink" viewBox="0 0 60 20"><circle cx=10 cy=10 r=8></circle></svg><canvas id=canvas width=20 height=10 style="background: teal"></canvas><img id=image alt="An image"><table><colgroup><col id=column></colgroup><tr><td style="background: gold">a<td>b</table><p><img id=titled title="A title"> <input id=picture type=image alt="Go"> <input id=named type=image value="Named"> <input id=reset type=reset value="Reset"> <input id=placeholder size=6 placeholder="hint"></p><table><tr><td id=cell style="background: gold">a<td>b<tr><td>c<td>d</table><select id=options size=2><optgroup id=group label="Group"><option id=option>One</select><math><mtable><mtr><mtd id=math style="background: gold"><mn>1</mn></mtd><mtd><mn>2</mn></mtd></mtr><mtr><mtd><mn>3</mn></mtd><mtd><mn>4</mn></mtd></mtr></mtable></math><table><tr><td>first<td>row<tr id=middle><td id=in-row style="background: pink">second<td><p id=in-cell>text</p><tr><td>third<td>row<tr><td>last<td>row</table><p>after the table</p><div style="display: grid; grid-template-columns: 1fr 1fr 1fr; gap: 4px"><div style="background: pink">one</div><div id=in-grid style="background: gold">two</div><div style="background: pink; align-self: end">three</div><div style="background: teal">four</div></div><p>after the grid</p><div style="display: flex; flex-wrap: wrap; gap: 4px"><div style="background: pink; width: 90px">one</div><div id=in-flex style="background: gold; width: 90px">two</div><div style="background: teal; width: 90px">three</div><div style="background: pink; width: 90px">four</div></div><div style="height: 300px"></div>)html");
    WaitForLoad(view);
    auto &document = view.Document();
    auto element = [&](const char8_t *id) -> web::Element &
    {
      return *document.GetElementById(utf8_string(id));
    };
    auto last = fixture.Painted(view);
    size_t knownAreas = 0;
    // Everything that shows differently is where it's said to.
    auto checkArea = [&](const web::ChangedArea &area, const decltype(last) &fresh)
    {
      knownAreas += !area.IsAll();
      if (!area.ChangedLayers().empty())
      {
        // The page's layer moves all of it.
        return;
      }
      if (area.IsAll() || fresh.Width != last.Width || fresh.Height != last.Height)
      {
        CHECK(area.IsAll());
        return;
      }
      const auto scale = view.DeviceScaleFactor();
      size_t outside = 0;
      auto first = PointI {};
      for (uint32 y = 0; y < fresh.Height; ++y)
      {
        for (uint32 x = 0; x < fresh.Width; ++x)
        {
          const auto point = PointI(static_cast<int32>(static_cast<float>(x) / scale),
                                    static_cast<int32>(static_cast<float>(y) / scale));
          const auto index = static_cast<size_t>(y) * fresh.Width + x;
          if (fresh.Pixels[index] != last.Pixels[index] && !area.Region().Contains(point))
          {
            first = outside++ ? first : point;
          }
        }
      }
      INFO(outside << " pixels changed outside the area, the first at " << first.X() << ", " << first.Y());
      CHECK(outside == 0u);
    };
    auto check = [&](const std::string &step, bool shows = true)
    {
      INFO("at " << step);
      view.UpdateRendering();
      auto area = web::ChangedArea {};
      if (looksAtAreas)
      {
        area = document.View()->TakeChangedArea();
        if (area.IsAll() || !area.ChangedLayers().empty())
        {
          // The layers would have been told, had that not been taken from them.
          document.View()->RepaintEntireView();
        }
        // What's behind the page, that, and the scrollbars over it, or one with all of them.
        const auto &layers = document.View()->UpdateFragmentLayers()->Children();
        REQUIRE((layers.size() == 1 || layers.size() == 3));
        const auto mark = [&](this const auto &self, web::GraphicsLayer &layer, PointF origin) -> void
        {
          origin.MoveBy(layer.Position());
          for (const auto &rect : area.Region().Rects())
          {
            auto inLayer = RectF(rect);
            inLayer.MoveBy(-origin);
            layer.SetNeedsDisplayInRect(inLayer);
          }
          for (const auto &child : layer.Children())
          {
            self(*child, origin);
          }
        };
        for (const auto &layer : layers)
        {
          mark(*layer, {});
        }
      }
      auto kept = fixture.Painted(view);
      document.View()->DropFragments();
      view.UpdateRendering();
      auto fresh = fixture.Painted(view);
      auto comparison = CompareImages(kept, fresh, 0u);
      INFO(step << ": " << comparison.PixelsOver << " pixels differ");
      if (comparison.PixelsOver)
      {
        (void)SavePng(GoldenOutputDirectory() / ("kept-layout." + step + ".kept.png"), kept);
        (void)SavePng(GoldenOutputDirectory() / ("kept-layout." + step + ".fresh.png"), fresh);
      }
      CHECK(comparison.PixelsOver == 0u);
      if (looksAtAreas)
      {
        INFO(step);
        checkArea(area, fresh);
      }
      // It's a change that shows, or this checks nothing.
      CHECK((CompareImages(fresh, last, 0u).PixelsOver > 0u) == shows);
      last = fresh;
    };
    check("nothing", false);
    auto set = [&](const char8_t *id, const char8_t *name, const char8_t *value, const std::string &step)
    {
      (void)element(id).SetAttribute(name, value);
      check(step);
    };
    set(u8"box", u8"style", u8"width: 90px; height: 10px; background: red", "colour");
    set(u8"box", u8"style", u8"width: 90px; height: 16px; background: red", "height");
    set(u8"text", u8"class", u8"on", "class");
    (void)element(u8"text").TextContent(u8"Other text");
    check("text");
    set(u8"rect", u8"fill", u8"blue", "svg-colour");
    set(u8"rect", u8"width", u8"12", "svg-size");
    (void)element(u8"label").TextContent(u8"SVG");
    check("svg-text");
    // Several in a frame are each updated where they are.
    const auto knownBefore = knownAreas;
    (void)element(u8"rect").SetAttribute(u8"fill", u8"green");
    (void)element(u8"text").TextContent(u8"Text again");
    set(u8"box", u8"style", u8"width: 90px; height: 16px; background: blue", "several");
    (void)element(u8"rect").SetAttribute(u8"width", u8"16");
    (void)element(u8"text").TextContent(u8"Some text that takes more than one line of the page");
    (void)element(u8"edit").TextContent(u8"longer, edited text that takes two lines too");
    set(u8"box", u8"style", u8"width: 90px; height: 24px; background: teal", "several-heights");
    CHECK(knownAreas == (looksAtAreas ? knownBefore + 2 : 0u));
    (void)element(u8"edit").TextContent(u8"edited");
    set(u8"text", u8"style", u8"color: red", "several-with-a-colour");
    // What's painted outside a box doesn't move anything.
    const auto knownBeforeOutside = knownAreas;
    for (const auto &[outside, step] : {std::pair {u8"box-shadow: 0 0 0 3px gold", "shadow"},
                                        {u8"box-shadow: 2px 5px 4px gold", "larger-shadow"},
                                        {u8"outline: 2px solid gold", "outline"},
                                        {u8"outline: 2px dotted gold; outline-offset: 3px", "outline-offset"},
                                        {u8"", "nothing-outside"}})
    {
      const auto style = utf8_string(u8"width: 90px; height: 24px; background: teal; ") + outside;
      (void)element(u8"box").SetAttribute(u8"style", style);
      document.UpdateStyleIfNeeded();
      CHECK_FALSE(element(u8"box").LayoutMarks().contains(web::dom::LayoutMark::NeedsLayout));
      check(step);
    }
    CHECK(knownAreas == (looksAtAreas ? knownBeforeOutside + 5 : 0u));
    set(u8"progress", u8"value", u8"7", "progress");
    set(u8"details", u8"open", u8"", "details");
    set(u8"list", u8"start", u8"5", "list-numbers");
    set(u8"list", u8"reversed", u8"", "list-reversed");
    set(u8"item", u8"value", u8"30", "item-number");
    (void)Downcast<web::HTMLInputElement>(element(u8"field")).SetValue(u8"typed");
    check("field");
    (void)Downcast<web::HTMLInputElement>(element(u8"range")).SetValue(u8"90");
    check("range");
    // One that's a block places its thumb all the same.
    set(u8"range", u8"style", u8"display: block; width: 90px", "block-range");
    (void)Downcast<web::HTMLInputElement>(element(u8"range")).SetValue(u8"30");
    check("block-range-moves");
    set(u8"range", u8"style", u8"width: 60px", "range-again");
    const auto box = element(u8"check").GetBoundingClientRect();
    const PointI inside(static_cast<int32>(box->X()) + 4, static_cast<int32>(box->Y()) + 4);
    view.MousePressed(inside, pal::MouseButton::Left);
    view.MouseReleased(inside, pal::MouseButton::Left);
    check("checkbox");
    element(u8"scroller").ScrollTo(0, 25);
    check("scroller");
    auto &edited = Downcast<web::HTMLElement>(element(u8"edit"));
    edited.Focus();
    document.Selection().SelectAll();
    check("selection");
    CHECK(view.InsertText(u8"new"));
    check("typing");
    // The caret goes to another place, and a selection grows from it.
    auto &text = Downcast<web::Text>(*edited.FirstChild());
    auto at = [&](uint32 offset)
    {
      return web::CreateContainerOffsetPosition(ShareRefPtr(&text), offset);
    };
    const auto known = knownAreas;
    document.Selection().MoveTo(at(1), web::Affinity::Downstream);
    check("caret");
    document.Selection().SetSelection(web::VisibleSelection(at(1), at(2)));
    check("selection-starts");
    document.Selection().SetSelection(web::VisibleSelection(at(0), at(3)));
    check("selection-grows");
    element(u8"scroller").ScrollTo(0, 5);
    check("scroller-with-selection");
    CHECK(knownAreas == (looksAtAreas ? known + 4 : 0u));
    document.Selection().MoveTo(at(3), web::Affinity::Downstream);
    check("selection-goes");
    document.View()->SetScrollPosition({0, 200});
    check("scrolled");
    set(u8"view", u8"viewBox", u8"0 0 60 40", "svg-ratio");
    set(u8"canvas", u8"width", u8"40", "canvas-size");
    set(u8"image", u8"alt", u8"Other", "alternative-text");
    set(u8"column", u8"width", u8"50", "column-width");
    document.View()->SetScrollPosition({0, 330});
    check("scrolled-further");
    set(u8"titled", u8"title", u8"Another", "title");
    set(u8"picture", u8"alt", u8"Went", "button-alternative-text");
    set(u8"named", u8"value", u8"Renamed", "button-named");
    set(u8"reset", u8"value", u8"Clear it", "button-value");
    set(u8"placeholder", u8"placeholder", u8"other", "placeholder");
    set(u8"placeholder", u8"size", u8"12", "field-size");
    set(u8"cell", u8"colspan", u8"2", "colspan");
    set(u8"cell", u8"rowspan", u8"2", "rowspan");
    set(u8"group", u8"label", u8"Longer group", "group-label");
    set(u8"option", u8"label", u8"Labelled", "option-label");
    set(u8"math", u8"columnspan", u8"2", "math-columnspan");
    // A table's row, and what's in its cells, are updated where they are.
    document.View()->SetScrollPosition({0, 450});
    check("scrolled-to-rows");
    set(u8"in-row", u8"style", u8"background: pink; padding-bottom: 14px", "row-height");
    set(u8"in-cell", u8"style", u8"padding-top: 9px; background: gold", "in-row-height");
    set(u8"in-row", u8"style", u8"background: pink; padding-bottom: 4px; vertical-align: bottom",
        "row-shrinks");
    set(u8"in-cell", u8"style", u8"margin-top: 30px", "in-row-margin");
    set(u8"middle", u8"style", u8"height: 80px", "row-own-height");
    (void)element(u8"in-cell").TextContent(u8"wider text");
    check("in-row-text");
    document.View()->SetScrollPosition({0, 560});
    check("scrolled-to-grid");
    set(u8"in-grid", u8"style", u8"background: gold; padding-bottom: 20px", "grid-row-height");
    set(u8"in-grid", u8"style", u8"background: gold; padding-top: 5px", "grid-row-shrinks");
    set(u8"in-flex", u8"style", u8"background: gold; width: 90px; padding-bottom: 20px", "flex-line-height");
    document.View()->SetScrollPosition({0, 200});
    check("scrolled-back");
    auto style = document.CreateElement(u8"style");
    REQUIRE_FALSE(style.HasException());
    auto rules = style.ReleaseValue();
    rules->TextContent(u8"td { padding: 6px } li { list-style: upper-roman }");
    (void)element(u8"text").AppendChild(*rules);
    check("rules");
    document.Frame()->SetPageScaleFactor(1.5f, PointI(0, 200));
    check("page-scale");
    document.Frame()->SetPageScaleFactor(1.f, PointI(0, 200));
    check("page-scale-back");
    view.Resize({240, 300});
    check("resized");
    element(u8"item").Remove();
    check("removed");
    view.SetDeviceScaleFactor(1.5f);
    check("device-scale");
    INFO(knownAreas << " changes had a known area");
    CHECK((!looksAtAreas || knownAreas >= 20u));
  }

  TEST_CASE("View: what changes in an SVG shows wherever it's used", "[UI][GPU]")
  {
    static const auto fonts = View::AddFontDirectory(std::filesystem::path {KRYS_BOOEY_TESTS_FONTS_DIR});
    (void)fonts;
    RepaintFixture fixture(300u, 200u);
    View view({300, 200});
    auto restore =
      MakeScopeExit([&, was = view.Document().GetSettings().UsesBoxLayout] { view.SetUsesBoxLayout(was); });
    view.SetUsesBoxLayout(true);
    view.LoadHTML(
      u8R"html(<!DOCTYPE html><style>body { margin: 4px; font: 14px/18px "Liberation Sans" } p { margin: 2px }</style><p id=text>text</p><svg id=defs width=60 height=30><defs><linearGradient id=paint><stop id=stop stop-color=gold></stop><stop offset=1 stop-color=teal></stop></linearGradient><clipPath id=clip clipPathUnits=objectBoundingBox><circle id=circle cx=.5 cy=.5 r=.5></circle></clipPath><pattern id=tiles width=8 height=8 patternUnits=userSpaceOnUse><rect id=tile width=4 height=4 fill=red></rect></pattern><rect id=shape width=20 height=10 fill="url(#paint)"></rect></defs><use id=use href="#shape" x=5 y=5></use></svg><svg width=60 height=30><rect width=50 height=25 fill="url(#paint)"></rect></svg><svg width=60 height=30><text x=2 y=20 font-size=20 fill="url(#tiles)">Text</text></svg><div id=clipped style="width: 60px; height: 40px; background: pink; clip-path: url(#clip)">in a clip</div><svg id=alone width=60 height=30><defs><radialGradient id=own><stop id=own-stop stop-color=pink></stop><stop offset=1 stop-color=navy></stop></radialGradient></defs><rect id=own-shape width=40 height=20 fill="url(#own)"></rect><foreignObject x=40 width=20 height=20><i id=foreign>f</i></foreignObject></svg><svg id=open width=20 height=20 style="overflow: visible"><circle id=out cx=10 cy=10 r=8></circle></svg>)html");
    WaitForLoad(view);
    auto &document = view.Document();
    auto last = fixture.Painted(view);
    const auto set = [&](const char8_t *id, const char8_t *name, const char8_t *value, bool alsoText = false)
    {
      const auto step = std::string(reinterpret_cast<const char *>(id)) + " "
                        + reinterpret_cast<const char *>(name) + " " + reinterpret_cast<const char *>(value);
      INFO(step);
      auto element = document.GetElementById(utf8_string(id));
      REQUIRE(element);
      (void)element->SetAttribute(name, value);
      if (alsoText)
      {
        document.GetElementById(u8"text")->TextContent(utf8_string(value));
      }
      view.UpdateRendering();
      const auto kept = fixture.Painted(view);
      document.View()->DropFragments();
      view.UpdateRendering();
      const auto fresh = fixture.Painted(view);
      const auto comparison = CompareImages(kept, fresh, 2u);
      INFO(comparison.PixelsOver << " pixels differ, by up to " << comparison.LargestDifference);
      CHECK(comparison.PixelsOver == 0u);
      CHECK(CompareImages(fresh, last, 0u).PixelsOver > 0u);
      last = fresh;
    };
    for (const auto alsoText : {false, true})
    {
      INFO(alsoText);
      set(u8"stop", u8"stop-color", alsoText ? u8"orange" : u8"red", alsoText);
      set(u8"circle", u8"r", alsoText ? u8".4" : u8".3", alsoText);
      set(u8"tile", u8"fill", alsoText ? u8"purple" : u8"green", alsoText);
      set(u8"use", u8"x", alsoText ? u8"20" : u8"12", alsoText);
      set(u8"shape", u8"width", alsoText ? u8"30" : u8"25", alsoText);
      set(u8"own-stop", u8"stop-color", alsoText ? u8"gold" : u8"white", alsoText);
      set(u8"own-shape", u8"height", alsoText ? u8"28" : u8"12", alsoText);
      set(u8"foreign", u8"style", alsoText ? u8"color: red" : u8"color: blue", alsoText);
      set(u8"out", u8"r", alsoText ? u8"17" : u8"14", alsoText);
      set(u8"clipped", u8"style",
          alsoText ? u8"width: 50px; height: 40px; background: gold; clip-path: url(#clip)"
                   : u8"width: 60px; height: 40px; background: red; clip-path: url(#clip)",
          alsoText);
      // References that start and stop leading somewhere.
      set(u8"paint", u8"id", u8"other", alsoText);
      set(u8"other", u8"id", u8"paint", alsoText);
      set(u8"alone", u8"width", alsoText ? u8"45" : u8"30", alsoText);
    }
    document.GetElementById(u8"defs")->Remove();
    view.UpdateRendering();
    const auto kept = fixture.Painted(view);
    document.View()->DropFragments();
    view.UpdateRendering();
    CHECK(CompareImages(kept, fixture.Painted(view), 0u).PixelsOver == 0u);
  }

  TEST_CASE("View: boxes with layers of their own paint as if they had none", "[UI][GPU]")
  {
    static const auto fonts = View::AddFontDirectory(std::filesystem::path {KRYS_BOOEY_TESTS_FONTS_DIR});
    (void)fonts;
    // How many layers there are: what's under them, theirs, and one for what overlaps those.
    const auto [name, layerCount, page] = GENERATE(values<std::tuple<std::string, size_t, utf8_string>>({
      {"one", 2, u8R"html(<p>under</p><i class=w style="left: 20px; top: 20px"></i>)html"},
      {"under-text", 3,
       u8R"html(<i class=w style="left: 20px; top: 20px"></i><b style="left: 40px; top: 40px">over</b>)html"},
      {"apart", 2,
       u8R"html(<i class=w style="left: 20px; top: 20px"></i><b style="left: 200px; top: 120px">apart</b>)html"},
      {"two", 4,
       u8R"html(<i class=w style="left: 20px; top: 20px"></i><b style="left: 50px; top: 30px">between</b><i class=w style="left: 70px; top: 50px; background: teal"></i><b style="left: 190px; top: 10px">apart</b>)html"},
      {"negative", 3,
       u8R"html(<i class=w style="left: 20px; top: 0; z-index: -1"></i><p style="background: rgb(0 0 255 / .4)">over it</p>)html"},
      {"clipped-and-turned", 2,
       u8R"html(<div style="position: absolute; left: 30px; top: 20px; width: 90px; height: 70px; overflow: hidden; border-radius: 20px; transform: rotate(10deg)"><i class=w style="left: 30px; top: 20px"></i><b style="left: 20px; top: 40px; width: 50px; height: 60px"></b></div>)html"},
      {"in-a-moved-box", 3,
       u8R"html(<div style="position: absolute; left: 30px; top: 20px; width: 90px; height: 70px; background: silver; transform: translate(10px, 5px)"><i class=w style="left: 30px; top: 20px; opacity: .6"></i><b style="left: 20px; top: 40px">over</b></div><b style="left: 120px; top: 50px">over all of it</b>)html"},
      {"in-two-groups", 2,
       u8R"html(<div style="opacity: .5; background: silver"><p>under</p><div style="opacity: .6; background: teal; height: 60px"><i class=w style="left: 20px; top: 30px"><i class=w style="left: 20px; top: 20px; background: blue"></i></i><b style="left: 60px; top: 40px">over</b></div></div>)html"},
      {"in-a-clipped-group", 2,
       u8R"html(<div style="width: 90px; height: 70px; overflow: hidden; background: silver"><div style="opacity: .5; margin: 20px 0 0 40px"><div class=w>text</div></div></div>)html"},
      {"in-a-clip-path", 2,
       u8R"html(<div style="clip-path: circle(35px at 40px 40px); width: 100px; height: 80px; background: silver"><i class=w style="left: 40px; top: 30px"></i></div>)html"},
      {"in-its-own-clip-path", 2,
       u8R"html(<div class=w style="clip-path: circle(35px at 40px 40px); width: 100px; height: 80px"><i class=w style="left: 40px; top: 30px; background: teal"></i></div>)html"},
      {"in-a-filter", 2,
       u8R"html(<div style="filter: blur(1px)"><i class=w style="left: 20px; top: 20px"></i></div>)html"},
      {"in-a-group", 2,
       u8R"html(<div style="opacity: .5"><i class=w style="left: 20px; top: 20px"></i><b style="left: 40px; top: 40px">over</b></div>)html"},
      {"faint", 3,
       u8R"html(<p>under</p><i class=w style="left: 20px; top: 20px; opacity: .5"><u style="position: absolute; left: 10px; top: 10px; width: 80px; height: 20px; background: blue"></u></i><b style="left: 40px; top: 60px">over</b>)html"},
      {"moved", 2,
       u8R"html(<p>under</p><i class=w style="left: 20.4px; top: 20.7px; transform: translate(30px, 40px)">text</i>)html"},
      {"faint-and-moved", 2,
       u8R"html(<p>under</p><i class=w style="left: 20px; top: 20px; opacity: .3; transform: translate(-40px, -30px)">text</i>)html"},
      {"fixed-background", 2,
       u8R"html(<i class=w style="left: 25px; top: 25px; background: linear-gradient(red, blue) fixed"></i>)html"},
      {"shadow-and-outline", 2,
       u8R"html(<i class=w style="left: 60px; top: 60px; box-shadow: 30px 30px 10px black; outline: 5px solid blue; outline-offset: 9px"></i>)html"},
      {"filtered", 2, u8R"html(<i class=w style="left: 60px; top: 60px; filter: blur(4px)">text</i>)html"},
      {"in-its-own", 2,
       u8R"html(<i class=w style="left: 30px; top: 30px"><i class=w style="left: 20px; top: 30px; opacity: .5; background: blue"></i></i>)html"},
      {"in-a-scroller", 2,
       u8R"html(<div style="width: 90px; height: 70px; overflow: hidden; background: silver"><div class=w style="margin: 40px 0 0 50px; opacity: .7">text</div></div>)html"},
      {"in-two", 3,
       u8R"html(<div style="width: 190px; height: 70px; overflow: clip visible; background: silver"><div style="width: 90px; height: 150px; overflow: hidden; background: teal"><div class=w style="margin: 40px 0 0 50px; transform: translate(-10px, 5px)">text</div></div></div><b style="left: 80px; top: 60px">over</b>)html"},
      {"in-a-clip", 2,
       u8R"html(<div style="position: absolute; width: 90px; height: 70px; clip: rect(10px, 80px, 60px, 5px); background: silver"><div class=w style="margin: 30px 0 0 50px">text</div></div>)html"},
      {"in-a-rounded-clip", 2,
       u8R"html(<div style="width: 90px; height: 70px; overflow: hidden; border: 4px solid teal; border-radius: 30px"><div class=w style="margin: 20px 0 0 40px">text</div></div>)html"},
      {"out-of-a-scroller", 2,
       u8R"html(<div style="width: 90px; height: 70px; overflow: hidden; background: silver"><i class=w style="left: 60px; top: 40px"></i></div>)html"},
      // The scrollbar's over it.
      {"scrolled", 3,
       u8R"html(<i class=w style="left: 20px; top: 60px"></i><p style="height: 500px">tall</p>)html"},
    }));
    INFO(name);
    RepaintFixture fixture(300u, 200u);
    View view({300, 200});
    auto restore =
      MakeScopeExit([&, was = view.Document().GetSettings().UsesBoxLayout] { view.SetUsesBoxLayout(was); });
    view.SetUsesBoxLayout(true);
    const auto paint = [&](const char8_t *willChange)
    {
      view.LoadHTML(
        u8R"html(<!DOCTYPE html><style>body { margin: 0; font: 16px/20px "Liberation Sans" } p { margin: 0 } i, b { position: absolute } b { z-index: 1; background: rgb(255 0 0 / .3) } .w { width: 60px; height: 50px; background: orange; z-index: 0; will-change: )html"
        + utf8_string(willChange) + u8" }</style>" + page);
      WaitForLoad(view);
      if (name == "scrolled")
      {
        view.Document().View()->SetScrollPosition({0, 30});
      }
      view.UpdateRendering();
      return fixture.Painted(view);
    };
    const auto whole = paint(u8"auto");
    // What's filtered has one either way, and a page that scrolls, with one for the scrollbars over it.
    CHECK(view.Document().View()->UpdateFragmentLayers()->Children().size()
          == (name == "scrolled"                            ? 3u
              : name == "filtered" || name == "in-a-filter" ? 2u
                                                            : 1u));
    const auto split = paint(u8"transform");
    CHECK(view.Document().View()->UpdateFragmentLayers()->Children().size() == layerCount);
    // The edges of a turned layer are as smooth as what's in it, drawn at an angle.
    // Those of a clip path cut what's in a layer together, rather than each thing in it by itself.
    const auto isCutTogether = name == "in-a-clip-path" || name == "in-its-own-clip-path";
    const auto comparison =
      CompareImages(split, whole, name == "clipped-and-turned" ? 96u : (isCutTogether ? 64u : 1u));
    INFO(comparison.PixelsOver << " pixels differ, by up to " << comparison.LargestDifference);
    if (comparison.PixelsOver)
    {
      (void)SavePng(GoldenOutputDirectory() / ("own-layers." + name + ".split.png"), split);
      (void)SavePng(GoldenOutputDirectory() / ("own-layers." + name + ".whole.png"), whole);
    }
    CHECK(comparison.PixelsOver == 0u);
  }

  TEST_CASE("View: boxes that are blended leave the page its layers", "[UI][GPU]")
  {
    static const auto fonts = View::AddFontDirectory(std::filesystem::path {KRYS_BOOEY_TESTS_FONTS_DIR});
    (void)fonts;
    const auto [name, page] = GENERATE(values<std::pair<std::string, utf8_string>>({
      {"apart",
       u8R"html(<i class=w style="left: 200px; top: 20px"></i><b style="left: 20px; top: 30px"></b>)html"},
      {"over",
       u8R"html(<i class=w style="left: 20px; top: 20px"></i><b style="left: 50px; top: 40px"></b>)html"},
      {"over-another",
       u8R"html(<i class=w style="left: 20px; top: 20px"></i><b style="left: 50px; top: 40px"></b><b style="left: 70px; top: 60px; mix-blend-mode: difference"></b>)html"},
      {"under",
       u8R"html(<b style="left: 50px; top: 40px"></b><i class=w style="left: 20px; top: 20px"></i>)html"},
      {"between",
       u8R"html(<i class=w style="left: 20px; top: 20px"></i><b style="left: 50px; top: 40px"></b><i class=w style="left: 80px; top: 60px; background: teal"></i>)html"},
      {"clipped",
       u8R"html(<i class=w style="left: 20px; top: 20px"></i><div style="position: relative; width: 80px; height: 60px; overflow: hidden; border-radius: 20px"><b style="left: 30px; top: 20px"></b></div>)html"},
      {"faint",
       u8R"html(<i class=w style="left: 20px; top: 20px"></i><b style="left: 50px; top: 40px; opacity: .5"></b>)html"},
      {"turned",
       u8R"html(<i class=w style="left: 20px; top: 20px"></i><b style="left: 50px; top: 40px; rotate: 90deg"></b>)html"},
      {"isolated",
       u8R"html(<i class=w style="left: 20px; top: 20px"></i><div style="isolation: isolate; position: absolute; left: 40px; top: 30px; background: teal; width: 50px; height: 50px"><b style="left: 20px; top: 20px"></b></div>)html"},
      {"in-its-own",
       u8R"html(<i class=w style="left: 20px; top: 20px; z-index: 0"><i class=w style="left: 10px; top: 10px; background: teal"></i><b style="left: 20px; top: 20px"></b></i>)html"},
      {"inline",
       u8R"html(<i class=w style="left: 20px; top: 0"></i><p>text <span style="position: relative; background: gold; mix-blend-mode: multiply">blended text</span></p>)html"},
      {"in-a-transform",
       u8R"html(<i class=w style="left: 20px; top: 20px"></i><div style="transform: translate(5px, 5px)"><i class=w style="left: 40px; top: 40px; background: teal"></i><b style="left: 50px; top: 40px"></b></div>)html"},
      {"layered-itself",
       u8R"html(<i class=w style="left: 20px; top: 20px"></i><b class=w style="left: 50px; top: 40px"></b>)html"},
    }));
    INFO(name);
    RepaintFixture fixture(300u, 200u);
    View view({300, 200});
    auto restore =
      MakeScopeExit([&, was = view.Document().GetSettings().UsesBoxLayout] { view.SetUsesBoxLayout(was); });
    view.SetUsesBoxLayout(true);
    const auto compare = [&](const std::string &step, const GoldenImage &one, const GoldenImage &other)
    {
      const auto comparison = CompareImages(one, other, 2u);
      INFO(step << ": " << comparison.PixelsOver << " pixels differ, by up to "
                << comparison.LargestDifference);
      if (comparison.PixelsOver)
      {
        (void)SavePng(GoldenOutputDirectory() / ("own-layers.blended-" + name + "." + step + ".png"), one);
        (void)SavePng(GoldenOutputDirectory() / ("own-layers.blended-" + name + "." + step + ".whole.png"),
                      other);
      }
      // A rounded clip's edges are cut once by a layer.
      CHECK(comparison.PixelsOver <= (name == "clipped" ? 40u : 0u));
    };
    for (const auto *height : {u8"100px", u8"900px"})
    {
      const auto load = [&](const char8_t *willChange)
      {
        view.LoadHTML(
          u8R"html(<!DOCTYPE html><style>html { background: linear-gradient(90deg, gold, white) } body { margin: 0; font: 16px/20px "Liberation Sans" } p { margin: 0 } i, b { position: absolute; width: 60px; height: 50px } i { background: tomato } b { background: skyblue; mix-blend-mode: multiply } .w { will-change: )html"
          + utf8_string(willChange) + u8" }</style><div id=tall style='height: " + height + u8"'>" + page
          + u8"</div>");
        WaitForLoad(view);
        view.UpdateRendering();
        return fixture.Painted(view);
      };
      const auto whole = load(u8"auto");
      const auto split = load(u8"transform");
      const auto step = std::string(reinterpret_cast<const char *>(height));
      compare(step, split, whole);
      compare(step + "-painted", split, fixture.PaintedWithoutLayers(view));
      // Moved over and off what has a layer.
      for (const auto *style : {u8"margin-left: 90px", u8"margin-top: 40px", u8""})
      {
        for (const auto *selector : {u8"b", u8"span"})
        {
          auto found = view.Document().QuerySelector(selector);
          if (auto blended = found.HasException() ? nullptr : found.ReleaseValue())
          {
            const auto was = blended->GetAttribute(u8"style").value_or(web::DOMString {});
            (void)blended->SetAttribute(u8"style", was + u8";" + style);
            view.UpdateRendering();
            const auto moved = fixture.Painted(view);
            compare(step + "-moved", moved, fixture.PaintedWithoutLayers(view));
            (void)blended->SetAttribute(u8"style", was);
          }
        }
      }
    }
  }

  TEST_CASE("View: what changes on a page with layers of its boxes' own is painted again", "[UI][GPU]")
  {
    // What changes is taken by painting, so it's counted without.
    const auto countsAreas = GENERATE(true, false);
    static const auto fonts = View::AddFontDirectory(std::filesystem::path {KRYS_BOOEY_TESTS_FONTS_DIR});
    (void)fonts;
    RepaintFixture fixture(300u, 200u);
    View view({300, 200});
    auto restore =
      MakeScopeExit([&, was = view.Document().GetSettings().UsesBoxLayout] { view.SetUsesBoxLayout(was); });
    view.SetUsesBoxLayout(true);
    view.LoadHTML(
      u8R"html(<!DOCTYPE html><style>body { margin: 0; font: 16px/20px "Liberation Sans" } i, b { position: absolute; z-index: 1; background: rgb(255 0 0 / .3) } .w { width: 60px; height: 50px; background: orange; will-change: transform } #in { position: relative; width: 300px; height: 190px; overflow: hidden } #lift { height: 0 }</style>
<div id=in><p id=flow>the flow, under it all</p><div id=lift></div><div id=inflow class=w style="margin-left: 230px"></div><i id=own class=w style="left: 20px; top: 20px"></i><b id=over style="left: 60px; top: 50px">partly over it</b><b id=apart style="left: 170px; top: 120px">apart from it</b></div>)html");
    WaitForLoad(view);
    view.UpdateRendering();
    (void)fixture.Painted(view);
    const auto changes = std::to_array<std::tuple<const char *, utf8_string, utf8_string>>({
      {"its colour", u8"own", u8"left: 20px; top: 20px; background: rgb(0 128 0 / .5)"},
      {"the flow", u8"flow", u8"color: blue"},
      {"what's over it", u8"over", u8"left: 60px; top: 50px; color: green"},
      {"moved over another", u8"own", u8"left: 150px; top: 90px"},
      {"moved off both", u8"own", u8"left: 230px; top: 10px"},
      {"moved back", u8"own", u8"left: 20px; top: 20px"},
      {"another moved over it", u8"apart", u8"left: 30px; top: 30px"},
      {"another moved off it", u8"apart", u8"left: 170px; top: 120px"},
      {"without its own", u8"own", u8"left: 20px; top: 20px; will-change: auto"},
      {"with its own again", u8"own", u8"left: 20px; top: 20px"},
      {"bigger", u8"own", u8"left: 20px; top: 20px; width: 160px; height: 120px"},
      {"gone", u8"own", u8"display: none"},
      {"there again", u8"own", u8"left: 20px; top: 20px"},
      {"moved by a transform", u8"own", u8"left: 20px; top: 20px; transform: translate(140px, 80px)"},
      {"moved back by it", u8"own", u8"left: 20px; top: 20px; transform: translate(0, 0)"},
      {"fainter", u8"own", u8"left: 20px; top: 20px; opacity: .8"},
      {"fainter still", u8"own", u8"left: 20px; top: 20px; opacity: .3"},
      {"fainter and another colour", u8"own", u8"left: 20px; top: 20px; opacity: .6; background: blue"},
      {"turned", u8"own", u8"left: 20px; top: 20px; opacity: .6; background: blue; rotate: 30deg"},
      {"fainter turned", u8"own", u8"left: 20px; top: 20px; opacity: .4; background: blue; rotate: 30deg"},
      {"another colour turned", u8"own",
       u8"left: 20px; top: 20px; opacity: .4; background: red; rotate: 30deg"},
      {"moved over another", u8"own", u8"left: 20px; top: 20px; transform: translate(140px, 80px)"},
      {"moved partly off it", u8"own", u8"left: 20px; top: 20px; transform: translate(200px, 60px)"},
      {"moved out of the view", u8"own", u8"left: 20px; top: 20px; transform: translate(400px, 60px)"},
      {"moved back into it", u8"own", u8"left: 20px; top: 20px; transform: translate(10px, 10px)"},
      {"what's over it moved", u8"over", u8"left: 60px; top: 50px; transform: translate(0, 1px)"},
      {"moved again", u8"over", u8"left: 60px; top: 50px; transform: translate(70px, -30px) rotate(9deg)"},
      {"what's over it moved back", u8"over", u8"left: 60px; top: 50px"},
      {"as it was", u8"own", u8"left: 20px; top: 20px"},
      {"pushed under another", u8"lift", u8"height: 40px"},
      {"pushed past it", u8"lift", u8"height: 100px"},
      {"let back up", u8"lift", u8"height: 0"},
      {"another with its own", u8"apart", u8"left: 150px; top: 60px; will-change: transform"},
    });
    size_t knownAreas = 0;
    for (const auto &[name, id, style] : changes)
    {
      INFO(name);
      view.Document().GetElementById(id)->SetAttribute(u8"style", style);
      view.UpdateRendering();
      if (countsAreas)
      {
        const auto isKnown = !view.Document().View()->TakeChangedArea().IsAll();
        knownAreas += isKnown;
        UNSCOPED_INFO(name << (isKnown ? ": part of it" : ": all of it"));
        continue;
      }
      const auto kept = fixture.Painted(view);
      view.Document().View()->RepaintEntireView();
      view.UpdateRendering();
      const auto fresh = fixture.Painted(view);
      const auto comparison = CompareImages(kept, fresh, 1u);
      INFO(comparison.PixelsOver << " pixels differ");
      CHECK(comparison.PixelsOver == 0u);
    }
    // All of it is painted again when a layer moves.
    CHECK((!countsAreas || knownAreas >= 12u));
  }

  TEST_CASE("View: what a scrolled box with a layer goes over changes layers", "[UI][GPU]")
  {
    static const auto fonts = View::AddFontDirectory(std::filesystem::path {KRYS_BOOEY_TESTS_FONTS_DIR});
    (void)fonts;
    const auto countsAreas = GENERATE(true, false);
    RepaintFixture fixture(300u, 200u);
    View view({300, 200});
    auto restore =
      MakeScopeExit([&, was = view.Document().GetSettings().UsesBoxLayout] { view.SetUsesBoxLayout(was); });
    view.SetUsesBoxLayout(true);
    // What's over the scroller is partly outside it, where scrolling changes nothing else.
    view.LoadHTML(
      u8R"html(<!DOCTYPE html><style>body { margin: 0; font: 16px/20px "Liberation Sans" } b { position: absolute; z-index: 1; left: 60px; top: 90px; width: 150px; height: 60px; background: rgb(255 0 0 / .3) } #scroller { width: 100px; height: 120px; overflow: hidden; background: silver } .w { height: 30px; background: orange; will-change: transform }</style>
<div id=scroller><div class=w></div><div style="height: 300px"></div></div><b>over it</b>)html");
    WaitForLoad(view);
    view.UpdateRendering();
    (void)fixture.Painted(view);
    const auto scroller = view.Document().GetElementById(u8"scroller");
    size_t knownAreas = 0;
    List<size_t> layerCounts;
    // The box with a layer goes under what's over the scroller at first, and then not.
    scroller->QuerySelector(u8".w").Value()->SetAttribute(u8"style", u8"margin-top: 80px");
    for (const auto top : {0, 60, 0, 20, 100, 0})
    {
      INFO("scrolled to " << top);
      scroller->SetScrollTop(top);
      view.UpdateRendering();
      if (countsAreas)
      {
        knownAreas += !view.Document().View()->TakeChangedArea().IsAll();
        continue;
      }
      const auto kept = fixture.Painted(view);
      layerCounts.push_back(view.Document().View()->UpdateFragmentLayers()->Children().size());
      view.Document().View()->RepaintEntireView();
      view.UpdateRendering();
      const auto comparison = CompareImages(kept, fixture.Painted(view), 1u);
      INFO(comparison.PixelsOver << " pixels differ");
      CHECK(comparison.PixelsOver == 0u);
    }
    if (countsAreas)
    {
      CHECK(knownAreas == 6u);
    }
    else
    {
      CHECK(layerCounts == List<size_t> {3, 2, 3, 3, 2, 3});
    }
  }

  TEST_CASE("View: what's known of the boxes that scroll keeps up with changes beside them", "[UI][GPU]")
  {
    static const auto fonts = View::AddFontDirectory(std::filesystem::path {KRYS_BOOEY_TESTS_FONTS_DIR});
    (void)fonts;
    RepaintFixture fixture(300u, 200u);
    View view({300, 200});
    auto restore =
      MakeScopeExit([&, was = view.Document().GetSettings().UsesBoxLayout] { view.SetUsesBoxLayout(was); });
    view.SetUsesBoxLayout(true);
    view.LoadHTML(
      u8R"html(<!DOCTYPE html><style>body { margin: 0; font: 16px/20px "Liberation Sans" } #scroller { width: 100px; height: 60px; overflow: auto; background: silver } #scroller div { height: 200px; background: linear-gradient(red, blue) } #beside { height: 40px; background: rgb(0 128 0 / .5) }</style>
<div id=before>before it</div><div id=scroller><div></div></div><div id=beside>beside it</div><div id=after>after it</div>)html");
    WaitForLoad(view);
    view.UpdateRendering();
    (void)fixture.Painted(view);
    const auto check = [&](std::string_view what)
    {
      INFO(what);
      view.UpdateRendering();
      const auto kept = fixture.Painted(view);
      view.Document().View()->RepaintEntireView();
      view.UpdateRendering();
      const auto comparison = CompareImages(kept, fixture.Painted(view), 1u);
      INFO(comparison.PixelsOver << " pixels differ");
      CHECK(comparison.PixelsOver == 0u);
    };
    const auto elementOf = [&](utf8_stringview id)
    {
      return view.Document().GetElementById(id);
    };
    (void)elementOf(u8"after")->TextContent(u8"something else");
    check("text away from it");
    elementOf(u8"scroller")->SetScrollTop(30);
    check("scrolled");
    elementOf(u8"before")->SetAttribute(u8"style", u8"color: red");
    check("another colour");
    elementOf(u8"beside")->SetAttribute(u8"style", u8"box-shadow: 0 -30px 5px red");
    check("a shadow over it");
    elementOf(u8"scroller")->SetScrollTop(60);
    check("scrolled under that");
    elementOf(u8"beside")->SetAttribute(u8"style", u8"");
    check("no shadow");
    (void)elementOf(u8"beside")
      ->InnerHTML(
        u8R"(<div style="width: 80px; height: 40px; overflow: auto"><p>one more<p>that scrolls</div>)");
    check("another that scrolls");
    elementOf(u8"scroller")->SetScrollTop(90);
    check("scrolled beside that");
    (void)elementOf(u8"beside")->TextContent(u8"no more");
    check("only one again");
    (void)elementOf(u8"scroller")->InnerHTML(u8"short");
    check("nothing left to scroll");
    (void)elementOf(u8"scroller")->InnerHTML(u8"<div></div>");
    elementOf(u8"scroller")->SetScrollTop(50);
    check("something to scroll again");
  }

  TEST_CASE("View: a page that's resized comes out as one opened at that size", "[UI][GPU]")
  {
    static const auto fonts = View::AddFontDirectory(std::filesystem::path {KRYS_BOOEY_TESTS_FONTS_DIR});
    (void)fonts;
    const auto content = GENERATE(
      as<utf8_string> {},
      u8R"html(<div style="display: flex; gap: 5px"><p style="flex: 1">one two three four five<p style="flex: 2; border: 2px solid">six seven eight nine</div><div style="display: grid; grid-template-columns: repeat(auto-fill, minmax(70px, 1fr))"><i>a<i>b c d e f<i>g<i>h</div>)html",
      u8R"html(<table border=1><tr><td>one two three<td rowspan=2>four<tr><td>five six seven eight</table><ul><li>first<li>second item that wraps<ol><li>nested</ol></ul>)html",
      u8R"html(<div style="height: 60px; overflow: auto"><p>scrolls<p>more<p>and more</div><div style="width: 50vw; height: 20vh; background: silver">of the view</div><div style="position: fixed; right: 5px; bottom: 5px">fixed</div>)html",
      u8R"html(<style>@media (max-width: 250px) { .wide { display: none } } @media (min-width: 251px) { .narrow { display: none } } p::first-letter { font-size: 30px } p::first-line { color: red }</style><p>The first line of this one is red<div class=wide>wide</div><div class=narrow>narrow</div>)html",
      u8R"html(<div style="columns: 2"><p>one two three four five<p>six seven eight nine ten</div><div style="position: relative; height: 40px"><b style="position: absolute; left: 50%; bottom: 0">placed</b></div><svg width=50% height=30><circle cx=50% cy=15 r=12 fill=green /></svg>)html",
      u8R"html(<div style="display: grid; grid-template-columns: 1fr 2fr"><div style="display: grid; grid-column: span 2; grid-template-columns: subgrid"><b>one two<b>three four five six</div></div><span style="display: inline-block; width: 40%">in a block</span><button>press</button><img alt="none here" src=nothing.png>)html");
    INFO(std::string(content.begin(), content.end()));
    const auto page =
      utf8_string(
        u8R"html(<!DOCTYPE html><style>body { font: 14px/18px "Liberation Sans"; margin: 4px } p { margin: 4px 0 }</style><div id=changes>before</div>)html")
      + content;
    RepaintFixture fixture(300u, 200u);
    View view({300, 200});
    auto restore =
      MakeScopeExit([&, was = view.Document().GetSettings().UsesBoxLayout] { view.SetUsesBoxLayout(was); });
    view.SetUsesBoxLayout(true);
    view.LoadHTML(page);
    WaitForLoad(view);
    view.UpdateRendering();
    (void)fixture.Painted(view);
    auto changes = 0;
    for (const auto size : {SizeI(240, 200), SizeI(260, 180), SizeI(200, 180), SizeI(300, 200)})
    {
      INFO("at " << size.Width() << " by " << size.Height());
      // Something else changes with it, or not.
      const auto text = ++changes % 2 ? u8"before" : u8"changed at the same time, and longer";
      (void)view.Document().GetElementById(u8"changes")->TextContent(text);
      view.Resize(size);
      view.UpdateRendering();
      const auto resized = fixture.Painted(view);
      View opened(size);
      opened.SetUsesBoxLayout(true);
      opened.LoadHTML(page);
      WaitForLoad(opened);
      (void)opened.Document().GetElementById(u8"changes")->TextContent(text);
      opened.UpdateRendering();
      const auto comparison = CompareImages(resized, fixture.Painted(opened), 1u);
      INFO(comparison.PixelsOver << " pixels differ");
      CHECK(comparison.PixelsOver == 0u);
    }
  }

  TEST_CASE("View: grids in grids are laid out once for each size they're given", "[UI][GPU]")
  {
    // Laid out again for each time that what they're in is, these would take hours.
    const auto isFlex = GENERATE(false, true);
    RepaintFixture fixture(200u, 200u);
    View view({200, 200});
    auto restore =
      MakeScopeExit([&, was = view.Document().GetSettings().UsesBoxLayout] { view.SetUsesBoxLayout(was); });
    view.SetUsesBoxLayout(true);
    utf8_string page = u8"<!DOCTYPE html><style>body { margin: 0 } .in { display: grid } .flex .in { "
                       u8"display: flex; flex-wrap: wrap } "
                       u8"#deepest { width: 30px; height: 40px }</style><div class='";
    page += isFlex ? u8"flex" : u8"grid";
    page += u8"' style='display: grid; grid-template-columns: auto auto'><div id=beside style='height: "
            u8"50px'></div><div class=in>";
    for (auto depth = 0; depth < 30; ++depth)
    {
      page += u8"<div class=in>";
    }
    page += u8"<div id=deepest></div>";
    view.LoadHTML(page);
    WaitForLoad(view);
    view.UpdateRendering();
    (void)fixture.Painted(view);
    const auto deepest = view.Document().GetElementById(u8"deepest");
    CHECK(deepest->OffsetHeight() == 40);
    CHECK(deepest->ParentElement()->ClientHeight() == 50);
    view.Document().GetElementById(u8"beside")->SetAttribute(u8"style", u8"height: 70px");
    view.UpdateRendering();
    (void)fixture.Painted(view);
    CHECK(deepest->ParentElement()->ClientHeight() == 70);
    CHECK(deepest->OffsetHeight() == 40);
    deepest->SetAttribute(u8"style", u8"height: 90px");
    view.UpdateRendering();
    (void)fixture.Painted(view);
    CHECK(deepest->ParentElement()->ClientHeight() == 90);
    CHECK(view.Document().GetElementById(u8"beside")->OffsetHeight() == 70);
  }

  TEST_CASE("View: subgrids are laid out once for each size that the grid around them is given", "[UI][GPU]")
  {
    RepaintFixture fixture(200u, 200u);
    View view({200, 200});
    auto restore =
      MakeScopeExit([&, was = view.Document().GetSettings().UsesBoxLayout] { view.SetUsesBoxLayout(was); });
    view.SetUsesBoxLayout(true);
    utf8_string page =
      u8"<!DOCTYPE html><style>body { margin: 0 } .in { display: grid; grid-template-columns: auto auto } "
      u8".sub { display: grid; grid-column: 1 / -1; grid-template-columns: subgrid }</style><div id=all>";
    for (auto depth = 0; depth < 14; ++depth)
    {
      page += u8"<div class=in><div class=sub>";
    }
    page +=
      u8"<div id=first style='width: 30px; height: 40px'></div><div id=second style='width: 20px'></div>";
    view.LoadHTML(page);
    WaitForLoad(view);
    view.UpdateRendering();
    (void)fixture.Painted(view);
    const auto first = view.Document().GetElementById(u8"first");
    const auto second = view.Document().GetElementById(u8"second");
    const auto widthBetween = [&]
    {
      return second->GetBoundingClientRect()->X() - first->GetBoundingClientRect()->X();
    };
    const auto before = widthBetween();
    CHECK(first->OffsetHeight() == 40);
    first->SetAttribute(u8"style", u8"width: 90px; height: 60px");
    view.UpdateRendering();
    (void)fixture.Painted(view);
    // The columns that they all share are wider.
    CHECK(widthBetween() > before);
    CHECK(view.Document().GetElementById(u8"all")->OffsetHeight() == 60);
  }

  TEST_CASE("View: subgrids in subgrids are laid out once for each size and tracks they're given",
            "[UI][GPU]")
  {
    RepaintFixture fixture(200u, 200u);
    View view({200, 200});
    auto restore =
      MakeScopeExit([&, was = view.Document().GetSettings().UsesBoxLayout] { view.SetUsesBoxLayout(was); });
    view.SetUsesBoxLayout(true);
    utf8_string page =
      u8"<!DOCTYPE html><style>body { margin: 0 } div { min-width: 0 } #all { display: grid; "
      u8"grid-template-columns: auto auto } .sub { display: grid; grid-column: 1 / -1; "
      u8"grid-template-columns: subgrid }</style><div id=all>";
    constexpr auto Depth = 24;
    for (auto depth = 0; depth < Depth; ++depth)
    {
      page += u8"<div class=sub>";
    }
    page +=
      u8"<div id=first style='width: 30px; height: 40px'></div><div id=second style='width: 20px'></div>";
    for (auto depth = 0; depth < Depth; ++depth)
    {
      page += u8"</div>";
    }
    page += u8"<div id=beside style='height: 10px'></div></div>";
    view.LoadHTML(page);
    WaitForLoad(view);
    view.UpdateRendering();
    (void)fixture.Painted(view);
    const auto first = view.Document().GetElementById(u8"first");
    const auto second = view.Document().GetElementById(u8"second");
    const auto widthBetween = [&]
    {
      return second->GetBoundingClientRect()->X() - first->GetBoundingClientRect()->X();
    };
    const auto before = widthBetween();
    CHECK(first->OffsetHeight() == 40);
    // The columns are the outermost grid's, so another of its items can make them wider.
    const auto beside = view.Document().GetElementById(u8"beside");
    beside->SetAttribute(u8"style", u8"width: 140px; height: 10px");
    view.UpdateRendering();
    (void)fixture.Painted(view);
    CHECK(widthBetween() > before);
    // They share the 40px that 140px and 20px leave.
    CHECK(widthBetween() == 160.);
    CHECK(view.Document().GetElementById(u8"all")->OffsetHeight() == 50);
  }

  TEST_CASE("View: items whose heights are percentages are laid out once for each size they're given",
            "[UI][GPU]")
  {
    const auto [outer, item] = GENERATE(values<Pair<utf8_string, utf8_string>>({
      {u8"height: 150px", u8"flex: 1 0 100%"},
      {u8"", u8"flex: 1 0 100%"},
      {u8"height: 150px", u8"flex: 1 1 60%; padding-bottom: 1px"},
      {u8"height: 150px", u8"height: 100%"},
      {u8"height: 150px; align-items: start", u8"flex: 0 1 auto; height: 90%"},
    }));
    INFO(std::string(outer.begin(), outer.end()) << " / " << std::string(item.begin(), item.end()));
    RepaintFixture fixture(200u, 200u);
    View view({200, 200});
    auto restore =
      MakeScopeExit([&, was = view.Document().GetSettings().UsesBoxLayout] { view.SetUsesBoxLayout(was); });
    view.SetUsesBoxLayout(true);
    // Each level takes the render tree, which is laid out beside it, twice as long as what's in it.
    constexpr auto Depth = 7;
    auto page = u8"<!DOCTYPE html><style>body { margin: 0; font: 10px/12px Ahem } .f { display: flex; " + item
                + u8" } .f:nth-child(odd) { flex-direction: column }</style><div style='display: flex; "
                + outer + u8"'>";
    for (auto depth = 0; depth < Depth; ++depth)
    {
      page += depth % 2 ? u8"<div class=f>" : u8"<div class=f style='flex-direction: column'>";
    }
    page += u8"<p id=text style='margin: 0'>a b c</p>";
    view.LoadHTML(page);
    WaitForLoad(view);
    const auto rects = [&]
    {
      view.UpdateRendering();
      (void)fixture.Painted(view);
      std::string found;
      auto result = view.Document().QuerySelectorAll(u8"body *");
      REQUIRE_FALSE(result.HasException());
      const auto all = result.ReleaseValue();
      for (uint32 index = 0; index < all->Length(); ++index)
      {
        const auto rect = Downcast<web::Element>(*all->Item(index)).GetBoundingClientRect();
        found += std::format("{} {} {} {}; ", rect->X(), rect->Y(), rect->Width(), rect->Height());
      }
      return found;
    };
    for (const auto *style : {u8"margin: 0", u8"margin: 0; height: 40px", u8"margin: 0; width: 30px"})
    {
      view.Document().GetElementById(u8"text")->SetAttribute(u8"style", style);
      view.SetUsesBoxLayout(true);
      const auto actual = rects();
      view.SetUsesBoxLayout(false);
      CHECK(actual == rects());
    }
  }

  TEST_CASE("View: text that's edited is laid out as if it were new", "[UI][GPU]")
  {
    const auto around = GENERATE(values<utf8_string>({
      u8"display: block",
      u8"display: flex",
      u8"display: grid; grid-template-columns: auto 60px",
      u8"display: table-cell",
      u8"float: left",
      u8"width: fit-content",
      u8"display: flow-root; width: min-content",
      u8"display: grid; width: min-content",
      u8"max-width: max-content; min-width: min-content; width: 50px",
    }));
    const auto text = GENERATE(values<utf8_string>({
      u8"",
      u8"line-height: 1.37",
      u8"white-space: pre-wrap; text-align: center",
      u8"overflow-wrap: break-word; width: 42px",
      u8"text-align: right; text-indent: 9px",
      u8"text-wrap: balance",
    }));
    INFO(std::string(around.begin(), around.end()) << " / " << std::string(text.begin(), text.end()));
    RepaintFixture fixture(260u, 400u);
    View view({260, 400});
    auto restore =
      MakeScopeExit([&, was = view.Document().GetSettings().UsesBoxLayout] { view.SetUsesBoxLayout(was); });
    view.SetUsesBoxLayout(true);
    view.LoadHTML(
      u8"<!DOCTYPE html><style>html { overflow-y: scroll } body { margin: 3px; font: 11px 'Liberation "
      u8"Sans' } p { margin: 0 }</style><div style='width: 170px'><div id=around style='"
      + around + u8"'><p id=text style='" + text
      + u8"'>One of the paragraphs that somebody is writing, with some words in it that are long "
        u8"and\nsome that are not, and which goes on for a while so that it has a few lines<br>It "
        u8"even has a line break in it, after which it says a little more than it did before</p>"
        u8"</div></div><p>After it</p>");
    WaitForLoad(view);
    auto &document = view.Document();
    const auto paragraph = document.GetElementById(u8"text");
    const auto show = [&]
    {
      view.UpdateRendering();
      (void)fixture.Painted(view);
      view.UpdateRendering();
      std::string rects;
      for (auto *node = paragraph->FirstChild(); node; node = node->NextSibling())
      {
        const auto *characters = DynamicDowncast<web::Text>(*node);
        const auto length = characters ? characters->Data().size() : 0;
        for (size_t offset = 0; offset < length; offset += 3)
        {
          auto range = document.CreateRange();
          REQUIRE_FALSE(range->SetStart(*node, static_cast<uint32>(offset)).HasException());
          REQUIRE_FALSE(range->SetEnd(*node, static_cast<uint32>(offset + 1)).HasException());
          const auto rect = range->GetBoundingClientRect();
          rects += std::format("{} {} {} {}; ", rect->X(), rect->Y(), rect->Width(), rect->Height());
        }
      }
      const auto rect = paragraph->GetBoundingClientRect();
      rects += std::format("{} {} {} {}", rect->X(), rect->Y(), rect->Width(), rect->Height());
      return Pair(rects, fixture.Painted(view).Pixels);
    };
    (void)show();
    auto *first = &Downcast<web::Text>(*paragraph->FirstChild());
    auto *last = &Downcast<web::Text>(*paragraph->LastChild());

    struct Edit
    {
      web::Text *Node;
      size_t Offset;
      size_t Removed;
      const char8_t *Added;
    };

    const auto edits = std::to_array<Edit>({
      {last, 80, 0, u8"x"},
      {last, 40, 0, u8" "},
      {first, 0, 0, u8"A "},
      {first, 60, 0, u8"q"},
      {first, 61, 0, u8" "},
      {first, 60, 2, u8""},
      {first, 90, 9, u8"extraordinarilylongword"},
      {first, 90, 23, u8""},
      {first, 30, 0, u8"several more words than there were on this line, which move the rest of them down "},
      {first, 30, 82, u8""},
      {last, 0, 12, u8""},
      {last, 20, 30, u8"-"},
      {first, 100, 1, u8"\n"},
      {first, 10, 90, u8""},
      {last, 5, 0, u8"end"},
    });
    auto *around1 = paragraph->ParentElement();
    for (size_t index = 0; index < edits.size(); ++index)
    {
      const auto &[node, offset, removed, added] = edits[index];
      REQUIRE_FALSE(node->ReplaceData(std::min(offset, node->Data().size()), removed, added).HasException());
      const auto edited = show();
      REQUIRE_FALSE(around1->RemoveChild(*paragraph).HasException());
      view.UpdateRendering();
      (void)fixture.Painted(view);
      REQUIRE_FALSE(around1->AppendChild(*paragraph).HasException());
      const auto fresh = show();
      INFO("edit " << index);
      CHECK(edited.first == fresh.first);
      CHECK((edited.second == fresh.second));
    }
    for (const auto *added :
         {u8" and then", u8"some", u8" more of it that goes on for more than a line of its own"})
    {
      REQUIRE_FALSE(paragraph->AppendChild(*document.CreateTextNode(added)).HasException());
      const auto edited = show();
      REQUIRE_FALSE(around1->RemoveChild(*paragraph).HasException());
      view.UpdateRendering();
      (void)fixture.Painted(view);
      REQUIRE_FALSE(around1->AppendChild(*paragraph).HasException());
      const auto fresh = show();
      CHECK(edited.first == fresh.first);
      CHECK((edited.second == fresh.second));
    }
  }

  TEST_CASE("View: text beside floats is laid out as in the render tree", "[UI][GPU]")
  {
    const auto floats = GENERATE(values<utf8_string>({
      u8"<div style='float: left; width: 60px; height: 45px'></div>",
      u8"<div style='float: right; width: 70px; height: 60px; shape-outside: circle(50%)'></div>",
      u8"<div style='float: left; width: 194px; height: 20px'></div>",
      u8"<div style='float: left; width: 50px; height: 33px'></div><div style='float: right; width: 60px; "
      u8"height: 70px'></div>",
      u8"<div style='float: left; width: 90px; height: 25px'></div><div style='float: left; clear: left; "
      u8"width: 140px; height: 20px'></div><div style='float: right; clear: left; width: 40px; height: "
      u8"50px'></div>",
      u8"<div style='float: left; width: 120px; height: 80px; shape-outside: polygon(0 0, 100% 0, 20% 50%, "
      u8"100% 100%, 0 100%)'></div>",
    }));
    const auto style = GENERATE(values<utf8_string>({
      u8"",
      u8"white-space: nowrap",
      u8"white-space: pre-wrap",
      u8"overflow-wrap: anywhere",
      u8"word-break: break-all; text-align: right",
      u8"text-align: center; line-height: 9px",
      u8"line-height: 1.37",
    }));
    const auto doctype = GENERATE(values<utf8_string>({u8"<!DOCTYPE html>", u8""}));
    INFO(std::string(floats.begin(), floats.end())
         << " / " << std::string(style.begin(), style.end()) << " / " << (doctype.empty() ? "quirks" : ""));
    RepaintFixture fixture(200u, 300u);
    View view({200, 300});
    auto restore =
      MakeScopeExit([&, was = view.Document().GetSettings().UsesBoxLayout] { view.SetUsesBoxLayout(was); });
    const auto pixels = [&](bool usesBoxLayout)
    {
      view.SetUsesBoxLayout(usesBoxLayout);
      view.LoadHTML(
        doctype + u8"<style>body { margin: 3px; font: 11px/14.3px 'Liberation Sans' } p { margin: 0 0 5px; "
        + style + u8" }</style>" + floats
        + u8"<p>A paragraph that starts beside a float and goes <br><br>on for some lines\nafter "
          u8"it, with extra&shy;ordi&shy;narily long words, so that<br>they're as wide as the page. "
          u8"This has an extraordinarilylongwordthatdoesnotfitonanyofthelines in it, and ends "
          u8"here.<p>Another<p>   <br>x");
      WaitForLoad(view);
      view.UpdateRendering();
      (void)fixture.Painted(view);
      view.UpdateRendering();
      return fixture.Painted(view).Pixels;
    };
    const auto actual = pixels(true);
    CHECK((actual == pixels(false)));
  }

  TEST_CASE("View: a pseudo-element that a transform moves is known to be where it shows", "[UI][GPU]")
  {
    const auto *pseudoElement = GENERATE(as<const char8_t *> {}, u8"before", u8"after");
    RepaintFixture fixture(200u, 150u);
    View view({200, 150});
    auto restore =
      MakeScopeExit([&, was = view.Document().GetSettings().UsesBoxLayout] { view.SetUsesBoxLayout(was); });
    view.SetUsesBoxLayout(true);
    view.LoadHTML(
      utf8_string(u8"<!DOCTYPE html><style>body { margin: 0 } #host { width: 0 } #host::") + pseudoElement
      + u8" { content: ''; display: block; width: 30px; height: 30px; background: teal; transform: "
        u8"translate(1px, 0) } "
        u8"#host.moved::"
      + pseudoElement + u8" { transform: translate(100px, 60px) }</style><div id=host></div>");
    WaitForLoad(view);
    auto &document = view.Document();
    const auto host = document.GetElementById(u8"host");
    const auto isHit = [&](double x, double y)
    {
      view.UpdateRendering();
      (void)fixture.Painted(view);
      return document.ElementFromPoint(x, y).get() == host.get();
    };
    const auto left = [&]
    {
      const auto &placement = *document.View()->Placement();
      const auto &box = Downcast<web::layout::ElementBox>(*placement.Tree().BoxOf(*host));
      const auto placed = placement.FragmentsOf(*box.FirstChild());
      REQUIRE(placed.size() == 1u);
      return placement.ToView(placed.front(), placed.front().Rect).BoundingBox().X();
    };
    CHECK(isHit(10, 10));
    CHECK_FALSE(isHit(110, 70));
    CHECK(left() == 1.f);
    host->SetAttribute(u8"class", u8"moved");
    CHECK_FALSE(isHit(10, 10));
    CHECK(isHit(110, 70));
    CHECK(left() == 100.f);
    host->SetAttribute(u8"class", u8"");
    CHECK(isHit(10, 10));
    CHECK_FALSE(isHit(110, 70));
    CHECK(left() == 1.f);
  }

  TEST_CASE("View: a horizontal scrollbar in quirks mode doesn't make room for a vertical one", "[UI][GPU]")
  {
    RepaintFixture fixture(200u, 150u);
    View view({200, 150});
    auto restore =
      MakeScopeExit([&, was = view.Document().GetSettings().UsesBoxLayout] { view.SetUsesBoxLayout(was); });
    view.SetUsesBoxLayout(true);
    view.LoadHTML(
      u8"<style>body { margin: 5px }</style><div id=wide style='width: 300px; height: 20px'></div>"
      u8"<div id=fits style='height: 20px'></div>");
    WaitForLoad(view);
    auto &document = view.Document();
    const auto widthThatFits = [&]
    {
      view.UpdateRendering();
      (void)fixture.Painted(view);
      return document.GetElementById(u8"fits")->GetBoundingClientRect()->Width();
    };
    const auto bodyHeight = [&]
    {
      return document.Body()->GetBoundingClientRect()->Height();
    };
    CHECK(widthThatFits() == 190.0);
    const auto height = bodyHeight();
    CHECK(height < 140.0);
    // It comes and goes with what's too wide.
    const auto wide = document.GetElementById(u8"wide");
    wide->SetAttribute(u8"style", u8"width: 30px; height: 20px");
    CHECK(widthThatFits() == 190.0);
    CHECK(bodyHeight() == 140.0);
    wide->SetAttribute(u8"style", u8"width: 300px; height: 20px");
    CHECK(widthThatFits() == 190.0);
    CHECK(bodyHeight() == height);
  }

  TEST_CASE("View: a page with a float at its top changes as if it were opened anew", "[UI][GPU]")
  {
    RepaintFixture fixture(300u, 300u);
    View view({300, 300});
    auto restore =
      MakeScopeExit([&, was = view.Document().GetSettings().UsesBoxLayout] { view.SetUsesBoxLayout(was); });
    view.SetUsesBoxLayout(true);

    struct Change
    {
      const char8_t *Id;
      const char8_t *Style;
      SizeI Size;
    };

    const auto changes = std::array {
      Change {u8"early", u8"height: 34px", {300, 300}},
      Change {u8"early", u8"height: 5px", {300, 300}},
      Change {u8"late", u8"height: 31px", {300, 300}},
      Change {u8"up", u8"margin-top: -70px", {300, 300}},
      Change {u8"up", u8"margin-top: -25px", {300, 300}},
      Change {u8"inner", u8"margin-top: -90px", {300, 300}},
      Change {u8"inner", u8"margin-top: 3px", {300, 300}},
      Change {u8"float", u8"height: 120px", {300, 300}},
      Change {u8"float", u8"height: 20px", {300, 300}},
      Change {u8"wide", u8"width: 280px", {220, 300}},
      Change {u8"wide", u8"width: 280px", {300, 260}},
      Change {u8"columns", u8"columns: 3", {220, 260}},
    };
    HashMap<utf8_string, utf8_string> styles;
    const auto open = [&]
    {
      const auto element = [&](const utf8_string &id, const utf8_string &content)
      {
        const auto style = styles.find(id);
        return u8"<div id=" + id + u8" style='" + (style == styles.end() ? utf8_string() : style->second)
               + u8"'>" + content + u8"</div>";
      };
      const utf8_string text = u8"<p>Some words that take a few lines, at least on a page this narrow</p>";
      // With a scrollbar whether it fits or not, as one that fitted without goes on without.
      view.LoadHTML(u8"<!DOCTYPE html><style>html { overflow-y: scroll } body { margin: 4px; font-size: 10px "
                    u8"} p { margin: 6px 0 } "
                    u8"#float { float: left; width: 60px; height: 40px } #wide { height: 2px } "
                    u8"#columns { columns: 2 } .c { clear: both }</style>"
                    + element(u8"float", u8"") + element(u8"wide", u8"") + element(u8"early", u8"") + text
                    + text + u8"<div><section>" + element(u8"late", u8"") + text + u8"</section></div>"
                    + element(u8"up", text) + u8"<div>" + element(u8"inner", text) + text
                    + u8"</div><div class=c>x</div>" + element(u8"columns", text + text + text) + text);
      WaitForLoad(view);
    };
    const auto rects = [&]
    {
      view.UpdateRendering();
      (void)fixture.Painted(view);
      std::string found;
      auto result = view.Document().QuerySelectorAll(u8"body *");
      REQUIRE_FALSE(result.HasException());
      const auto all = result.ReleaseValue();
      for (uint32 index = 0; index < all->Length(); ++index)
      {
        const auto rect = Downcast<web::Element>(*all->Item(index)).GetBoundingClientRect();
        found += std::format("{} {} {} {}; ", rect->X(), rect->Y(), rect->Width(), rect->Height());
      }
      return found;
    };
    open();
    (void)rects();
    List<std::string> updated;
    for (const auto &[id, style, size] : changes)
    {
      view.Document().GetElementById(id)->SetAttribute(u8"style", style);
      view.Resize(size);
      updated.push_back(rects());
    }
    for (size_t index = 0; index < changes.size(); ++index)
    {
      INFO("change " << index);
      styles.insert_or_assign(changes[index].Id, changes[index].Style);
      view.Resize(changes[index].Size);
      open();
      CHECK(rects() == updated[index]);
    }
  }

  TEST_CASE("View: an SVG image that's resized shows what a new one does", "[UI][GPU]")
  {
    static const auto fonts = View::AddFontDirectory(std::filesystem::path {KRYS_BOOEY_TESTS_FONTS_DIR});
    (void)fonts;
    const auto [name, attributes, content] =
      GENERATE(values<std::tuple<std::string, utf8_string, utf8_string>>({
        {"view box", u8"viewBox='0 0 40 30'",
         u8"<rect x='10%' y='4' width='50%' height='9' fill='teal' stroke='red' stroke-width='2'/>"
         u8"<circle cx='30' cy='20' r='7' fill='url(#g)'/><defs><linearGradient id='g'>"
         u8"<stop stop-color='blue'/><stop offset='1' stop-color='lime'/></linearGradient></defs>"},
        {"no view box", u8"width='40' height='30'",
         u8"<rect x='10%' y='4' width='50%' height='90%' fill='teal'/>"},
        {"strokes that don't scale", u8"viewBox='0 0 40 30'",
         u8"<path d='M4 4h30v20' fill='none' stroke='red' stroke-width='3' "
         u8"vector-effect='non-scaling-stroke'/>"},
        {"foreign content", u8"viewBox='0 0 40 30'",
         u8"<foreignObject width='100%' height='100%'><div xmlns='http://www.w3.org/1999/xhtml' "
         u8"style='width: 50%; height: 40%; background: teal'></div></foreignObject>"},
        {"text", u8"viewBox='0 0 40 30'",
         u8"<text x='2' y='20' font-size='12' font-family='Liberation Sans'>text</text>"},
        {"stretched", u8"viewBox='0 0 40 30' preserveAspectRatio='none'",
         u8"<svg x='5' y='5' width='50%' height='20' viewBox='0 0 10 10'><rect width='100%' height='8' "
         u8"fill='teal'/></svg>"},
      }));
    INFO(name);
    RepaintFixture fixture(200u, 200u);
    View view({200, 200});
    auto restore =
      MakeScopeExit([&, was = view.Document().GetSettings().UsesBoxLayout] { view.SetUsesBoxLayout(was); });
    view.SetUsesBoxLayout(true);
    const auto open = [&](const utf8_string &style)
    {
      auto file = u8"<svg xmlns='http://www.w3.org/2000/svg' " + attributes + u8">" + content + u8"</svg>";
      utf8_string escaped;
      for (const auto character : file)
      {
        escaped += character == u8'#' ? u8"%23" : utf8_string(1, character);
      }
      view.LoadHTML(
        u8"<!DOCTYPE html><style>body { margin: 0 }</style><img id=image src=\"data:image/svg+xml," + escaped
        + u8"\" style='" + style + u8"'>");
      WaitForLoad(view);
    };
    const auto pixels = [&]
    {
      view.UpdateRendering();
      (void)fixture.Painted(view);
      view.UpdateRendering();
      return fixture.Painted(view).Pixels;
    };
    const auto styles = std::array<utf8_string, 6> {u8"width: 80px; height: 60px",
                                                    u8"width: 160px; height: 120px",
                                                    u8"width: 160px; height: 90px",
                                                    u8"width: 53px; height: 41px",
                                                    u8"width: 700px; height: 525px; margin: -150px",
                                                    u8"width: 80px; height: 60px"};
    open(styles.front());
    List<decltype(pixels())> resized;
    for (const auto &style : styles)
    {
      view.Document().GetElementById(u8"image")->SetAttribute(u8"style", style);
      resized.push_back(pixels());
    }
    CHECK(resized[0] != resized[1]);
    for (size_t index = 0; index < styles.size(); ++index)
    {
      INFO("size " << index);
      open(styles[index]);
      CHECK((pixels() == resized[index]));
    }
  }

  TEST_CASE("View: what's in columns comes out as on a new page whatever width it was before", "[UI][GPU]")
  {
    RepaintFixture fixture(200u, 200u);
    View view({200, 200});
    auto restore =
      MakeScopeExit([&, was = view.Document().GetSettings().UsesBoxLayout] { view.SetUsesBoxLayout(was); });
    view.SetUsesBoxLayout(true);
    const auto styleOf = [](int width)
    {
      const auto style = std::format("width: {}px", width);
      return utf8_string(style.begin(), style.end());
    };
    const auto open = [&](int width)
    {
      utf8_string page =
        u8"<!DOCTYPE html><style>body { margin: 0 } #all { columns: 2; column-gap: 10px; font-size: 10px } "
        u8"p { margin: 6px 0; widows: 2; orphans: 2 } td { padding: 1px } .f { display: flex } "
        u8".f div { flex: 1 }</style>";
      page += u8"<div id=all style='" + styleOf(width) + u8"'>";
      page +=
        u8"<p>Some text that goes on for <b>several lines</b> in columns<br>and then some more after it</p>";
      page += u8"<table>";
      for (auto row = 0; row < 8; ++row)
      {
        page += u8"<tr><td>a cell with a few words<td><p>another</p><p>with two</p>";
      }
      page += u8"</table><div class=f><div>one two three four five</div><div>six seven</div></div>";
      page += u8"<p>The last of it, which is also a few lines long, to be broken</p></div>";
      view.LoadHTML(page);
      WaitForLoad(view);
    };
    const auto rects = [&]
    {
      view.UpdateRendering();
      (void)fixture.Painted(view);
      std::string text;
      auto found = view.Document().QuerySelectorAll(u8"#all *");
      REQUIRE_FALSE(found.HasException());
      const auto all = found.ReleaseValue();
      for (uint32 index = 0; index < all->Length(); ++index)
      {
        const auto rect = Downcast<web::Element>(*all->Item(index)).GetBoundingClientRect();
        text += std::format("{} {} {} {}; ", rect->X(), rect->Y(), rect->Width(), rect->Height());
      }
      return text;
    };
    List<std::string> fresh;
    const auto widths = std::array {180, 120, 200, 150};
    for (const auto width : widths)
    {
      open(width);
      fresh.push_back(rects());
    }
    open(widths.front());
    CHECK(rects() == fresh.front());
    for (size_t index = 1; index < widths.size(); ++index)
    {
      view.Document().GetElementById(u8"all")->SetAttribute(u8"style", styleOf(widths[index]));
      CHECK(rects() == fresh[index]);
    }
  }

  TEST_CASE("View: floats that haven't changed are placed around one that has", "[UI][GPU]")
  {
    RepaintFixture fixture(200u, 200u);
    View view({200, 200});
    auto restore =
      MakeScopeExit([&, was = view.Document().GetSettings().UsesBoxLayout] { view.SetUsesBoxLayout(was); });
    view.SetUsesBoxLayout(true);
    view.LoadHTML(u8R"html(<!DOCTYPE html><style>
      body { margin: 0 } i { float: left; width: 50px; height: 20px; margin: 2px; padding: 3px; font-style: normal }
      .r { float: right } p { margin: 0; clear: both }
    </style><div><i id=a>a</i><i id=b>b</i><i id=c class=r>c</i><i id=d>d<b id=in style="float: right">in</b></i></div><p id=after>x</p>)html");
    WaitForLoad(view);
    const auto rects = [&]
    {
      view.UpdateRendering();
      (void)fixture.Painted(view);
      std::string text;
      for (const auto *id : {u8"a", u8"b", u8"c", u8"d", u8"in", u8"after"})
      {
        const auto rect = view.Document().GetElementById(id)->GetBoundingClientRect();
        text += std::format("{} {} {} {}; ", rect->X(), rect->Y(), rect->Width(), rect->Height());
      }
      return text;
    };
    const auto first = rects();
    const auto a = view.Document().GetElementById(u8"a");
    // The next no longer fits beside it.
    a->SetAttribute(u8"style", u8"width: 150px; height: 40px");
    CHECK(rects() != first);
    const auto b = view.Document().GetElementById(u8"b");
    CHECK(b->OffsetTop() == 52);
    CHECK(view.Document().GetElementById(u8"d")->OffsetTop() == b->OffsetTop());
    a->RemoveAttribute(u8"style");
    CHECK(rects() == first);
  }

  TEST_CASE("View: pages as deep as the parser makes them are laid out and painted", "[UI][GPU]")
  {
    const auto *display = GENERATE(u8"block", u8"flex", u8"grid");
    RepaintFixture fixture(200u, 200u);
    View view({200, 200});
    auto restore =
      MakeScopeExit([&, was = view.Document().GetSettings().UsesBoxLayout] { view.SetUsesBoxLayout(was); });
    view.SetUsesBoxLayout(true);
    utf8_string page = u8"<!DOCTYPE html><style>div { display: ";
    page += display;
    page += u8" } #deepest { width: 30px; height: 40px; background: blue }</style>";
    for (auto depth = 0; depth < 500; ++depth)
    {
      page += u8"<div>";
    }
    page += u8"<div id=deepest>";
    view.LoadHTML(page);
    WaitForLoad(view);
    view.UpdateRendering();
    (void)fixture.Painted(view);
    CHECK(view.Document().GetElementById(u8"deepest")->OffsetHeight() == 40);
  }

  TEST_CASE("View: a page that fits goes on without a scrollbar, though it wouldn't fit beside one",
            "[UI][GPU]")
  {
    static const auto fonts = View::AddFontDirectory(std::filesystem::path {KRYS_BOOEY_TESTS_FONTS_DIR});
    (void)fonts;
    const auto usesBoxLayout = GENERATE(false, true);
    INFO("box layout: " << usesBoxLayout);
    RepaintFixture fixture(200u, 100u);
    View view({200, 100});
    auto restore =
      MakeScopeExit([&, was = view.Document().GetSettings().UsesBoxLayout] { view.SetUsesBoxLayout(was); });
    view.SetUsesBoxLayout(usesBoxLayout);
    // Each float goes under the last where there's a scrollbar.
    view.LoadHTML(
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } i { float: left; width: 95px; height: 40px }</style><i></i><i></i><div id=changes style="clear: both; height: 20px"></div>)html");
    WaitForLoad(view);
    view.UpdateRendering();
    (void)fixture.Painted(view);
    const auto root = view.Document().DocumentElement();
    REQUIRE(root->ClientWidth() == 200);
    // It's 90 high as it is, and would be 130 beside a scrollbar.
    view.Document().GetElementById(u8"changes")->SetAttribute(u8"style", u8"clear: both; height: 50px");
    view.UpdateRendering();
    (void)fixture.Painted(view);
    CHECK(root->ClientWidth() == 200);
    // A float takes laying all of it out again.
    view.Document().QuerySelector(u8"i").ReleaseValue()->SetAttribute(u8"style", u8"height: 41px");
    view.UpdateRendering();
    (void)fixture.Painted(view);
    CHECK(root->ClientWidth() == 200);
    view.Document().GetElementById(u8"changes")->SetAttribute(u8"style", u8"clear: both; height: 70px");
    view.UpdateRendering();
    (void)fixture.Painted(view);
    CHECK(root->ClientWidth() < 200);
  }

  TEST_CASE("View: a box that's animated keeps its layer, and only that changes", "[UI][GPU]")
  {
    const auto [name, keyframes] = GENERATE(values<std::tuple<std::string, utf8_string>>({
      {"fading", u8"from { opacity: 1 } to { opacity: 0 }"},
      {"turning", u8"from { transform: none } to { transform: rotate(90deg) }"},
      {"moving over", u8"from { translate: 0 } to { translate: 90px 40px }"},
      {"growing", u8"from { scale: 1 } to { scale: 2 }"},
      {"filtered", u8"from { filter: grayscale(0) } to { filter: grayscale(1) }"},
    }));
    // Finding what's changed takes it from what's painted.
    const auto countsAreas = GENERATE(false, true);
    INFO(name);
    RepaintFixture fixture(300u, 200u);
    View view({300, 200});
    auto restore =
      MakeScopeExit([&, was = view.Document().GetSettings().UsesBoxLayout] { view.SetUsesBoxLayout(was); });
    view.SetUsesBoxLayout(true);
    view.LoadHTML(
      u8"<!DOCTYPE html><style>body { margin: 0 } @keyframes run { " + keyframes
      + u8" } #box { width: 80px; height: 50px; background: teal; animation: run 1s linear(0, .5, 1) "
        u8"infinite } #after "
        u8"{ "
        u8"position: relative; left: 60px; width: 120px; height: 60px; background: rgb(255 165 0 / .7) "
        u8"}</style><p>before</p><div id=box>"
      + utf8_string(name == "growing" ? u8"" : u8"in it") + u8"</div><div id=after>after</div>");
    WaitForLoad(view);
    auto time = web::html::EventLoop::Current().Now() + 1s;
    const auto update = [&]
    {
      time += 48ms;
      (void)view.Update(time);
    };
    for (auto frame = 0; frame < 4; ++frame)
    {
      update();
      (void)fixture.Painted(view);
    }
    auto *frameView = view.Document().View();
    const auto layers = [&]
    {
      List<const web::GraphicsLayer *> found;
      for (const auto &child : frameView->UpdateFragmentLayers()->Children())
      {
        found.push_back(&*child);
      }
      return found;
    };
    const auto before = layers();
    CHECK(before.size() > 1u);
    for (auto frame = 0; frame < 24; ++frame)
    {
      INFO("frame " << frame);
      update();
      if (countsAreas)
      {
        const auto area = frameView->TakeChangedArea();
        CHECK(!area.IsAll());
        CHECK(area.Region().IsEmpty());
        continue;
      }
      const auto kept = fixture.Painted(view);
      const auto comparison = CompareImages(kept, fixture.PaintedWithoutLayers(view), 2u);
      INFO(comparison.PixelsOver << " pixels differ, by up to " << comparison.LargestDifference);
      // A layer's edges are soft where it's stretched, and text is where it was painted, between pixels.
      const auto differsBy = name == "growing"                            ? 700u
                             : name == "turning" || name == "moving over" ? 210u
                                                                          : 0u;
      CHECK(comparison.PixelsOver <= differsBy);
      CHECK(layers() == before);
    }
  }

  namespace
  {
    /// @brief A page with a box that's animated by @p keyframes once it has the class `run`: by its layer, or
    /// if @p isOnPage, with an easing that those can't have, which is the same.
    utf8_string AnimatedPage(const utf8_string &keyframes, const utf8_string &style, bool isOnPage)
    {
      return u8"<!DOCTYPE html><style>body { margin: 0; font: 16px/20px "
             u8"'Liberation Sans' } p { margin: 0 } "
             u8"@keyframes run { "
             + keyframes + u8" } #box { width: 80px; height: 50px; background: linear-gradient(teal, lime); "
             + style + u8" } .run #box { animation: run 1s infinite; animation-timing-function: "
             + utf8_string(isOnPage ? u8"linear(0, .5, 1)" : u8"linear")
             + u8" } #after { position: relative; left: 60px; width: 120px; height: 60px; background: "
               u8"rgb(255 165 0 / .7) "
               u8"}</style><p id=text>before</p><div id=around><div id=box><b id=inner style='display: "
               u8"block; width: 20px; "
               u8"height: 20px; background: red'></b></div></div><div id=after></div>";
    }
  }

  TEST_CASE("View: SVG that changes out of view is up to date once it shows or is asked about", "[UI][GPU]")
  {
    RepaintFixture fixture(300u, 200u);
    // In view, something may be clipped by what's in the one that isn't.
    const auto usesIt = GENERATE(false, true);
    INFO("used in view: " << usesIt);
    const auto isBlock = GENERATE(true, false);
    INFO("a block: " << isBlock);
    const auto page = [&](utf8_stringview width)
    {
      return utf8_string(u8"<!DOCTYPE html><style>body { margin: 0 } #user { width: "
                         u8"200px; height: 50px; background: teal; ")
             + (usesIt ? u8"clip-path: url(#clip)" : u8"") + (isBlock ? u8" } svg { display: block" : u8"")
             + u8" }</style><div id=user></div><div style='height: 2000px'></div><svg id=svg width=200 "
               u8"height=100><defs><g id=shape><circle r=5 /></g></defs><use href=#shape opacity=0>"
               u8"<animateTransform attributeName=transform type=rotate from=0 to=360 dur=2s "
               u8"repeatCount=indefinite /></use><clipPath id=clip><rect id=clipping width="
             + utf8_string(width) + u8" height=40 /></clipPath><rect id=box fill=gold height=60 width="
             + utf8_string(width) + u8" /></svg><div style='height: 500px'></div>";
    };
    View view({300, 200});
    View reference({300, 200});
    auto restore = MakeScopeExit(
      [&, was = view.Document().GetSettings().UsesBoxLayout]
      {
        view.SetUsesBoxLayout(was);
        reference.SetUsesBoxLayout(was);
      });
    const auto show = [&](View &shown)
    {
      shown.UpdateRendering();
      return fixture.Painted(shown);
    };
    const auto load = [&](View &shown, utf8_stringview width)
    {
      shown.SetUsesBoxLayout(true);
      shown.LoadHTML(page(width));
      WaitForLoad(shown);
      (void)show(shown);
    };
    load(view, u8"40");
    const auto resize = [&](utf8_stringview width)
    {
      for (const auto *id : {u8"box", u8"clipping"})
      {
        view.Document().GetElementById(id)->SetAttribute(u8"width", utf8_string(width));
      }
    };
    const auto checkShown = [&](const std::string &step)
    {
      INFO(step);
      CHECK(CompareImages(show(view), show(reference), 3u).PixelsOver == 0u);
    };
    const auto laidOut = [&]
    {
      return view.Document()
        .View()
        ->Placement()
        ->FragmentsOf(*view.Document().GetElementById(u8"svg"))
        .front()
        .Fragment->SVG->Content.ObjectBoundingBox;
    };
    const auto before = laidOut();
    REQUIRE(before);
    resize(u8"70");
    load(reference, u8"70");
    checkShown("changed out of view");
    // It's left as it was unless it shows.
    CHECK((laidOut() == before) == !usesIt);
    resize(u8"90");
    (void)show(view);
    // It's asked about while it's out of view.
    CHECK(view.Document().GetElementById(u8"box")->GetBoundingClientRect()->Width() == 90);
    resize(u8"110");
    (void)show(view);
    resize(u8"120");
    load(reference, u8"120");
    for (const auto y : {0, 1'950, 0, 2'050})
    {
      view.ScrollTo({0, y});
      reference.ScrollTo({0, y});
      checkShown("scrolled to " + std::to_string(y));
    }
    // All of it is laid out again while it's out of date.
    view.ScrollTo({0, 0});
    reference.ScrollTo({0, 0});
    (void)show(view);
    resize(u8"150");
    (void)show(view);
    view.Resize({280, 200});
    view.Resize({300, 200});
    load(reference, u8"150");
    CHECK(view.Document().GetElementById(u8"box")->GetBoundingClientRect()->Width() == 150);
    for (const auto y : {0, 2'000})
    {
      view.ScrollTo({0, y});
      reference.ScrollTo({0, y});
      checkShown("laid out again, at " + std::to_string(y));
    }
  }

  TEST_CASE("View: what's placed stays as it is until animations move on", "[UI][GPU]")
  {
    RepaintFixture fixture(300u, 200u);
    View view({300, 200});
    auto restore =
      MakeScopeExit([&, was = view.Document().GetSettings().UsesBoxLayout] { view.SetUsesBoxLayout(was); });
    view.SetUsesBoxLayout(true);
    view.LoadHTML(
      u8R"html(<!DOCTYPE html><style>@keyframes turn { to { transform: translate(90px, 90px) } } #moving { width: 40px; height: 40px; background: gold; animation: turn 1s linear infinite } #timed { animation: turn linear both; animation-timeline: view() }</style><div id=moving></div><p id=timed>text</p><div style="height: 900px"></div>)html");
    WaitForLoad(view);
    // Its layer takes the animation over once it's been shown.
    auto time = web::html::EventLoop::Current().Now() + 1s;
    const auto showFrame = [&]
    {
      time += 16ms;
      (void)view.Update(time);
      (void)fixture.Painted(view);
    };
    for (auto frame = 0; frame < 4; ++frame)
    {
      showFrame();
    }
    auto &document = view.Document();
    auto moving = document.GetElementById(u8"moving");
    REQUIRE(moving);
    const auto *placement = document.View()->Placement();
    REQUIRE(placement);
    const auto placed = placement->FragmentsOf(*moving);
    REQUIRE(placed.size() == 1u);
    // A layer moves it.
    REQUIRE(placement->IsForNow());
    std::this_thread::sleep_for(std::chrono::milliseconds(5));
    // Time goes on, but what was given out may still be in use.
    CHECK(document.View()->Placement() == placement);
    CHECK(document.View()->ScrollContainers());
    CHECK(&placed.front().GeneratingBox() == placement->Tree().BoxOf(*moving));
    // It's elsewhere in the next frame.
    const auto before = moving->GetBoundingClientRect()->X();
    time += 200ms;
    showFrame();
    showFrame();
    CHECK(moving->GetBoundingClientRect()->X() != before);
  }

  TEST_CASE("View: layers run animations by themselves", "[UI][GPU]")
  {
    const auto [name, keyframes, style] = GENERATE(values<std::tuple<std::string, utf8_string, utf8_string>>({
      {"fading", u8"from { opacity: 1 } to { opacity: 0 }", u8""},
      {"turning", u8"from { transform: none } to { transform: rotate(180deg) }", u8""},
      {"turning about a corner", u8"from { transform: none } to { transform: rotate(90deg) }",
       u8"transform-origin: 0 0"},
      {"transformed already", u8"from { translate: 0 } to { translate: 50% 40px }",
       u8"scale: .5; transform: skewX(10deg)"},
      {"moving over", u8"from { translate: 0 } to { translate: 90px 40px }", u8""},
      {"from outside", u8"from { transform: translateX(-200px) } to { transform: translateX(200px) }", u8""},
      {"growing", u8"from { scale: 1 } to { scale: 2 }", u8""},
      {"flipping in perspective", u8"from { transform: rotateY(0) } to { transform: rotateY(180deg) }",
       u8"} #around { perspective: 150px; perspective-origin: 20% 30%; width: 200px"},
      {"flipping in perspective, clipped", u8"from { rotate: x 10deg } to { rotate: x 170deg }",
       u8"} #around { perspective: 120px; width: 90px; overflow: hidden"},
      {"moving in what's moved", u8"from { translate: 0 } to { translate: 90px 40px }",
       u8"} #around { transform: translate(15px, 9px)"},
      {"flipping in perspective in what's moved",
       u8"from { transform: rotateY(0) } to { transform: rotateY(180deg) }",
       u8"} body { position: relative; transform: translate(15px, 9px) } #around { perspective: 150px; "
       u8"width: 200px"},
      {"flipping in its own perspective",
       u8"from { transform: perspective(150px) rotateX(0) } to { transform: perspective(150px) "
       u8"rotateX(180deg) }",
       u8""},
      {"filtered", u8"from { filter: grayscale(0) } to { filter: grayscale(1) }", u8""},
      {"backdrop", u8"from { backdrop-filter: invert(0) } to { backdrop-filter: invert(1) }",
       u8"background: none; position: absolute; top: 5px"},
      {"both", u8"from { opacity: 1; rotate: 0deg } 50% { opacity: .3 } to { opacity: 1; rotate: 90deg }",
       u8""},
      {"fixed", u8"from { transform: none } to { transform: translateY(90px) }",
       u8"position: fixed; left: 150px; top: 20px"},
      {"with a layer", u8"to { transform: translate(60px, 60px) }", u8"will-change: transform; margin: 7px"},
    }));
    INFO(name);
    RepaintFixture fixture(300u, 200u);
    View view({300, 200});
    View reference({300, 200});
    auto restore = MakeScopeExit(
      [&, was = view.Document().GetSettings().UsesBoxLayout]
      {
        view.SetUsesBoxLayout(was);
        reference.SetUsesBoxLayout(was);
      });
    for (auto *shown : {&view, &reference})
    {
      shown->SetUsesBoxLayout(true);
      shown->LoadHTML(AnimatedPage(keyframes, style, shown == &reference));
      WaitForLoad(*shown);
      shown->UpdateRendering();
      (void)fixture.Painted(*shown);
    }
    auto time = web::html::EventLoop::Current().Now() + 1s;
    for (auto *shown : {&view, &reference})
    {
      (void)shown->Update(time);
      shown->Document().DocumentElement()->SetAttribute(u8"class", u8"run");
    }
    HashMap<utf8_string, RectF> lastAt;
    HashMap<utf8_string, utf8_string> lastIds;
    const auto check = [&](const std::string &step, bool isByLayer)
    {
      INFO(step);
      time += 16ms;
      const auto updated = view.Update(time);
      if (isByLayer)
      {
        // The page has nothing to do.
        CHECK_FALSE(updated);
        CHECK(view.NeedsPaint());
      }
      (void)reference.Update(time);
      for (const auto *id : {u8"box", u8"inner"})
      {
        const auto isAt = view.Document().GetElementById(id)->GetBoundingClientRect();
        const auto shouldBeAt = reference.Document().GetElementById(id)->GetBoundingClientRect();
        const auto isSame = [&](const RectF &rect)
        {
          return std::abs(isAt->X() - rect.X()) < .1 && std::abs(isAt->Y() - rect.Y()) < .1
                 && std::abs(isAt->Width() - rect.Width()) < .1;
        };
        const auto now =
          RectF(static_cast<float>(shouldBeAt->X()), static_cast<float>(shouldBeAt->Y()),
                static_cast<float>(shouldBeAt->Width()), static_cast<float>(shouldBeAt->Height()));
        // The timeline's time holds for up to a frame once it's been asked for.
        auto &last = lastAt[id];
        CHECK((isSame(now) || isSame(last)));
        last = now;
        const auto x = shouldBeAt->X() + shouldBeAt->Width() / 2;
        const auto y = shouldBeAt->Y() + shouldBeAt->Height() / 2;
        const auto idAt = [&](View &in)
        {
          const auto at = in.Document().ElementFromPoint(x, y);
          return at ? utf8_string(at->GetAttribute(u8"id").value_or(u8"none")) : utf8_string(u8"nothing");
        };
        // As that's by the time that's held too.
        const auto idNow = idAt(reference);
        auto &lastId = lastIds[id];
        // Close to edge on, it moves further than it's wide.
        const auto isClickable = shouldBeAt->Width() > 8 && shouldBeAt->Height() > 8;
        CHECK((!isClickable || idAt(view) == idNow || idAt(view) == lastId));
        lastId = idNow;
      }
      const auto shown = fixture.Painted(view);
      const auto expected = fixture.Painted(reference);
      const auto comparison = CompareImages(shown, expected, 3u);
      INFO(comparison.PixelsOver << " pixels differ, by up to " << comparison.LargestDifference);
      if (comparison.PixelsOver > 0u)
      {
        (void)SavePng(GoldenOutputDirectory() / ("animated." + name + ".png"), shown);
        (void)SavePng(GoldenOutputDirectory() / ("animated." + name + ".page.png"), expected);
      }
      CHECK(comparison.PixelsOver == 0u);
    };
    // They share an event loop, which may start one a frame after the other.
    time += 16ms;
    for (auto *shown : {&view, &reference})
    {
      (void)shown->Update(time);
    }
    for (auto *shown : {&view, &reference})
    {
      const auto animations = shown->Document().GetElementById(u8"box")->GetAnimations({});
      REQUIRE(animations.size() == 1u);
      CHECK(!animations.front()->SetCurrentTime(web::WebAnimationTime(web::Seconds {0})).HasException());
    }
    for (auto frame = 0; frame < 40; ++frame)
    {
      check("frame " + std::to_string(frame), frame > 3);
    }
    const auto change = [&](utf8_stringview id, const char8_t *value)
    {
      for (auto *shown : {&view, &reference})
      {
        shown->Document().GetElementById(id)->SetAttribute(u8"style", value);
      }
    };
    change(u8"text", u8"color: red; padding-bottom: 7px");
    check("a change elsewhere", false);
    change(u8"inner", u8"display: block; width: 20px; height: 20px; background: blue");
    check("a change in it", false);
    change(u8"around", u8"opacity: .9; mask: linear-gradient(black, black)");
    for (auto frame = 0; frame < 4; ++frame)
    {
      check("in what has no layers " + std::to_string(frame), false);
    }
    change(u8"around", u8"");
    for (auto frame = 0; frame < 8; ++frame)
    {
      check("out of that " + std::to_string(frame), false);
    }
    check("by its layer again", true);
    for (auto *shown : {&view, &reference})
    {
      shown->Document().DocumentElement()->RemoveAttribute(u8"class");
    }
    check("without", false);
    check("still without", false);
    CHECK_FALSE(view.NeedsPaint());
  }

  TEST_CASE("View: animations that layers run pause, scroll and go from one engine to the other", "[UI][GPU]")
  {
    RepaintFixture fixture(300u, 200u);
    View view({300, 200});
    View reference({300, 200});
    auto restore = MakeScopeExit(
      [&, was = view.Document().GetSettings().UsesBoxLayout]
      {
        view.SetUsesBoxLayout(was);
        reference.SetUsesBoxLayout(was);
      });
    const auto forBoth = [&](const auto &act)
    {
      act(view);
      act(reference);
    };
    forBoth(
      [&](View &shown)
      {
        shown.SetUsesBoxLayout(true);
        shown.LoadHTML(
          AnimatedPage(u8"from { translate: 0; opacity: 1 } to { translate: 90px 40px; opacity: .2 }",
                       u8"margin-bottom: 900px", &shown == &reference));
        WaitForLoad(shown);
        shown.UpdateRendering();
        (void)fixture.Painted(shown);
      });
    auto time = web::html::EventLoop::Current().Now() + 1s;
    const auto frame = [&]
    {
      time += 16ms;
      const auto updated = view.Update(time);
      (void)reference.Update(time);
      return updated;
    };
    const auto check = [&](const std::string &step)
    {
      INFO(step);
      const auto comparison = CompareImages(fixture.Painted(view), fixture.Painted(reference), 3u);
      INFO(comparison.PixelsOver << " pixels differ, by up to " << comparison.LargestDifference);
      CHECK(comparison.PixelsOver == 0u);
    };
    (void)frame();
    forBoth([](View &shown) { shown.Document().DocumentElement()->SetAttribute(u8"class", u8"run"); });
    (void)frame();
    const auto animationOf = [](View &shown)
    {
      const auto animations = shown.Document().GetElementById(u8"box")->GetAnimations({});
      REQUIRE(animations.size() == 1u);
      return animations.front();
    };
    forBoth(
      [&](View &shown)
      {
        CHECK(!animationOf(shown)->SetCurrentTime(web::WebAnimationTime(web::Seconds {0})).HasException());
      });
    const auto run = [&](const std::string &step, int32 frames)
    {
      auto updates = 0;
      for (auto index = 0; index < frames; ++index)
      {
        updates = frame() ? updates + 1 : 0;
        check(step + " " + std::to_string(index));
      }
      INFO(step);
      // It's settled by the end, with nothing for the page to do.
      CHECK(updates == 0);
    };
    run("at first", 10);
    forBoth([&](View &shown) { CHECK(!animationOf(shown)->Pause().HasException()); });
    run("paused", 8);
    CHECK_FALSE(view.NeedsPaint());
    forBoth([&](View &shown) { CHECK(!animationOf(shown)->Play().HasException()); });
    run("resumed", 8);
    for (const auto y : {10, 60, 0})
    {
      forBoth([&](View &shown) { shown.Document().View()->SetScrollPosition({0, y}); });
      (void)frame();
      check("scrolled to " + std::to_string(y));
    }
    run("scrolled back", 6);
    view.SetUsesBoxLayout(false);
    const auto shownAt = [&]
    {
      (void)frame();
      return fixture.Painted(view);
    };
    for (auto index = 0; index < 5; ++index)
    {
      (void)shownAt();
    }
    // The render tree's moves as well.
    CHECK(CompareImages(shownAt(), shownAt(), 3u).PixelsOver > 100u);
    view.SetUsesBoxLayout(true);
    run("back from the render tree", 10);
  }

  TEST_CASE("View: layers run animations of pseudo-elements", "[UI][GPU]")
  {
    const auto [name, style] = GENERATE(values<std::tuple<std::string, utf8_string>>({
      {"before",
       u8"#host::before { content: ''; display: block; width: 60px; height: 30px; background: teal"},
      {"after",
       u8"#host::after { content: 'after'; position: absolute; left: 40px; top: 60px; background: lime"},
      {"backdrop", u8"#top::backdrop { background: rgb(255 0 0 / .5)"},
    }));
    INFO(name);
    RepaintFixture fixture(300u, 200u);
    View view({300, 200});
    View reference({300, 200});
    auto restore = MakeScopeExit(
      [&, was = view.Document().GetSettings().UsesBoxLayout]
      {
        view.SetUsesBoxLayout(was);
        reference.SetUsesBoxLayout(was);
      });
    auto time = web::html::EventLoop::Current().Now() + 1s;
    for (auto *shown : {&view, &reference})
    {
      shown->SetUsesBoxLayout(true);
      shown->LoadHTML(u8"<!DOCTYPE html><style>body { font: 16px/20px 'Liberation Sans' } @keyframes run { "
                      u8"from { opacity: 1; "
                      u8"translate: 0 } to { opacity: .2; translate: 50px 20px } } "
                      + style + u8"; animation: run 1s infinite; animation-timing-function: "
                      + utf8_string(shown == &reference ? u8"linear(0, .5, 1)" : u8"linear")
                      + u8" }</style><div id=host>host</div><dialog id=top>a dialog</dialog>");
      WaitForLoad(*shown);
      const auto dialog = DynamicDowncast<web::HTMLDialogElement>(shown->Document().GetElementById(u8"top"));
      if (name == "backdrop")
      {
        CHECK(!dialog->ShowModal().HasException());
      }
    }
    const auto frame = [&]
    {
      time += 16ms;
      const auto updated = view.Update(time);
      (void)reference.Update(time);
      return updated;
    };
    (void)frame();
    for (auto *shown : {&view, &reference})
    {
      const auto animations = shown->Document().GetAnimations();
      REQUIRE(animations.size() == 1u);
      CHECK(!animations.front()->SetCurrentTime(web::WebAnimationTime(web::Seconds {0})).HasException());
    }
    for (auto index = 0; index < 30; ++index)
    {
      INFO("frame " << index);
      const auto updated = frame();
      if (index > 4)
      {
        CHECK_FALSE(updated);
        CHECK(view.NeedsPaint());
      }
      const auto comparison = CompareImages(fixture.Painted(view), fixture.Painted(reference), 3u);
      INFO(comparison.PixelsOver << " pixels differ, by up to " << comparison.LargestDifference);
      CHECK(comparison.PixelsOver == 0u);
    }
  }

  TEST_CASE("View: a backdrop shows animations that the page runs", "[UI][GPU]")
  {
    RepaintFixture fixture(300u, 200u);
    View view({300, 200});
    auto restore =
      MakeScopeExit([&, was = view.Document().GetSettings().UsesBoxLayout] { view.SetUsesBoxLayout(was); });
    view.SetUsesBoxLayout(true);
    view.LoadHTML(
      u8"<!DOCTYPE html><style>@keyframes run { from { background: rgb(255 0 0) } to { background: rgb(0 0 "
      u8"255) } } #top::backdrop { animation: run 10s linear }</style><dialog id=top>a dialog</dialog>");
    WaitForLoad(view);
    const auto dialog = DynamicDowncast<web::HTMLDialogElement>(view.Document().GetElementById(u8"top"));
    REQUIRE(dialog);
    CHECK(!dialog->ShowModal().HasException());
    auto time = web::html::EventLoop::Current().Now() + 1s;
    auto last = 256;
    for (auto frame = 0; frame < 8; ++frame)
    {
      INFO("frame " << frame);
      time += 480ms;
      (void)view.Update(time);
      const auto image = fixture.Painted(view);
      const auto red = static_cast<int32>(image.Pixels[10 * image.Width + 10][0]);
      CHECK(red < last);
      last = red;
    }
  }

  TEST_CASE("View: scroll anchoring doesn't follow what a layer moves", "[UI][GPU]")
  {
    RepaintFixture fixture(300u, 200u);
    View view({300, 200});
    auto restore =
      MakeScopeExit([&, was = view.Document().GetSettings().UsesBoxLayout] { view.SetUsesBoxLayout(was); });
    view.SetUsesBoxLayout(GENERATE(false, true));
    view.LoadHTML(
      u8"<!DOCTYPE html><style>body { margin: 0 } @keyframes run { from { translate: 0 } to { translate: "
      u8"0 90px } } #box { width: 80px; height: 60px; background: teal; animation: run 1s linear infinite "
      u8"}</style><div style='height: 20px'></div><div id=box></div><div id=below style='height: "
      u8"900px'></div>");
    WaitForLoad(view);
    auto time = web::html::EventLoop::Current().Now() + 1s;
    const auto frame = [&]
    {
      time += 16ms;
      const auto updated = view.Update(time);
      (void)fixture.Painted(view);
      return updated;
    };
    (void)frame();
    view.Document().View()->SetScrollPosition({0, 30});
    for (auto index = 0; index < 8; ++index)
    {
      (void)frame();
    }
    // Its layer moves it.
    CHECK_FALSE(frame());
    for (auto index = 0; index < 10; ++index)
    {
      INFO("layout " << index);
      const auto height = std::to_string(901 + index);
      const auto style = u8"height: " + utf8_string(height.begin(), height.end()) + u8"px";
      view.Document().GetElementById(u8"below")->SetAttribute(u8"style", style);
      (void)frame();
      CHECK(view.Document().View()->GetScrollPosition().Y() == 30);
    }
  }

  TEST_CASE("View: boxes without a node keep their layers", "[UI][GPU]")
  {
    View view({300, 200});
    auto restore =
      MakeScopeExit([&, was = view.Document().GetSettings().UsesBoxLayout] { view.SetUsesBoxLayout(was); });
    view.SetUsesBoxLayout(true);
    view.LoadHTML(
      u8"<!DOCTYPE html><style>#own::before, #own::after { content: 'its'; display: block; will-change: "
      u8"transform }</style><p id=changed>text</p><div id=own>own</div><dialog id=top>a dialog</dialog>");
    WaitForLoad(view);
    auto &document = view.Document();
    const auto dialog = DynamicDowncast<web::HTMLDialogElement>(document.GetElementById(u8"top"));
    REQUIRE(dialog);
    CHECK(!dialog->ShowModal().HasException());
    view.UpdateRendering();
    const auto layers = [&]
    {
      List<const web::GraphicsLayer *> found;
      const auto list = [&](this const auto &self, const web::GraphicsLayer &layer) -> void
      {
        found.push_back(&layer);
        for (const auto &child : layer.Children())
        {
          self(*child);
        }
      };
      list(*document.View()->UpdateFragmentLayers());
      return found;
    };
    const auto before = layers();
    CHECK(before.size() > 5u);
    document.GetElementById(u8"changed")->SetAttribute(u8"style", u8"color: green");
    view.UpdateRendering();
    CHECK(layers() == before);
  }

  TEST_CASE("View: a change is in the layer of the box that it's in", "[UI][GPU]")
  {
    View view({300, 200});
    auto restore =
      MakeScopeExit([&, was = view.Document().GetSettings().UsesBoxLayout] { view.SetUsesBoxLayout(was); });
    view.SetUsesBoxLayout(true);
    view.LoadHTML(u8R"html(<!DOCTYPE html><style>.w { will-change: transform }</style>
<p id=flow>in none</p><div class=w id=own><p id=in-it>in its</p></div><div class=w id=outer><div class=w id=inner><p id=deep>in the outer one's</p></div></div>
<div class=w id=scroller style="height: 40px; overflow: hidden"><p style="height: 100px">tall</p></div>
<div id=plain-scroller style="height: 40px; overflow: hidden"><p style="height: 100px">tall</p></div>)html");
    WaitForLoad(view);
    view.UpdateRendering();
    auto &document = view.Document();
    (void)document.View()->TakeChangedArea();
    const auto [id, ownerId, scrolls] = GENERATE(values<std::tuple<utf8_string, utf8_string, bool>>({
      {u8"flow", u8"", false},
      {u8"own", u8"own", false},
      {u8"in-it", u8"own", false},
      {u8"deep", u8"inner", false},
      {u8"scroller", u8"scroller", true},
    }));
    auto changed = document.GetElementById(id);
    if (scrolls)
    {
      changed->SetScrollTop(20);
    }
    else
    {
      changed->SetAttribute(u8"style", u8"color: green");
    }
    view.UpdateRendering();
    const auto area = document.View()->TakeChangedArea();
    REQUIRE_FALSE(area.IsAll());
    CHECK(area.Anywhere().IsEmpty());
    REQUIRE(area.Parts().size() == 1);
    const auto &part = area.Parts().front();
    CHECK(part.HasOwner == !ownerId.empty());
    CHECK(part.Owner.get() == (ownerId.empty() ? nullptr : document.GetElementById(ownerId).get()));
    CHECK_FALSE(part.Region.IsEmpty());

    // What's in it may have layers, which move then.
    document.GetElementById(u8"plain-scroller")->SetScrollTop(20);
    view.UpdateRendering();
    const auto scrolled = document.View()->TakeChangedArea();
    CHECK(scrolled.Parts().size() == 1u);
    CHECK(scrolled.Anywhere().IsEmpty());
  }

  TEST_CASE("View: how faint a box with a layer is, is the layer's", "[UI][GPU]")
  {
    View view({300, 200});
    auto restore =
      MakeScopeExit([&, was = view.Document().GetSettings().UsesBoxLayout] { view.SetUsesBoxLayout(was); });
    view.SetUsesBoxLayout(true);
    view.LoadHTML(
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } .w { will-change: transform; opacity: .5; width: 50px; height: 50px }</style>
<p id=under>under</p><div class=w id=own>own</div><div style="overflow: hidden; height: 40px"><div class=w id=clipped>clipped</div></div>)html");
    WaitForLoad(view);
    view.UpdateRendering();
    auto &document = view.Document();
    const auto &layers = document.View()->UpdateFragmentLayers()->Children();
    REQUIRE(layers.size() >= 3);
    CHECK(layers[1]->Opacity() == .5f);
    CHECK(layers[1]->Transform().IsIdentity());
    // What clips one is a layer around its own.
    CHECK(layers[2]->ContentsRectClipsDescendants());
    REQUIRE(layers[2]->Children().size() == 1);
    CHECK(layers[2]->Children().front()->Opacity() == .5f);

    document.GetElementById(u8"own")->SetAttribute(u8"style", u8"opacity: .7");
    view.UpdateRendering();
    CHECK(document.View()->UpdateFragmentLayers()->Children()[1]->Opacity() == .7f);

    document.GetElementById(u8"own")->SetAttribute(u8"style", u8"opacity: .8");
    view.UpdateRendering();
    const auto area = document.View()->TakeChangedArea();
    CHECK_FALSE(area.IsAll());
    CHECK(area.Region().IsEmpty());
    REQUIRE(area.ChangedLayers().size() == 1);
    CHECK(area.ChangedLayers().front().get() == document.GetElementById(u8"own").get());

    document.GetElementById(u8"own")->SetAttribute(u8"style", u8"opacity: .8; transform: rotate(10deg)");
    view.UpdateRendering();
    CHECK_FALSE(document.View()->UpdateFragmentLayers()->Children()[1]->Transform().IsIdentity());

    // Another transform moves the layer, and paints nothing.
    document.GetElementById(u8"own")->SetAttribute(u8"style", u8"opacity: .8; transform: rotate(15deg)");
    view.UpdateRendering();
    const auto turned = document.View()->TakeChangedArea();
    CHECK_FALSE(turned.IsAll());
    CHECK(turned.Region().IsEmpty());
    CHECK(turned.ChangedLayers().size() == 1);

    // As does another filter.
    document.GetElementById(u8"own")->SetAttribute(
      u8"style", u8"opacity: .8; transform: rotate(15deg); filter: blur(1px)");
    view.UpdateRendering();
    (void)document.View()->UpdateFragmentLayers();
    document.GetElementById(u8"own")->SetAttribute(
      u8"style", u8"opacity: .8; transform: rotate(15deg); filter: blur(5px)");
    view.UpdateRendering();
    const auto filtered = document.View()->TakeChangedArea();
    CHECK_FALSE(filtered.IsAll());
    CHECK(filtered.Region().IsEmpty());
    CHECK(filtered.ChangedLayers().size() == 1);

    document.GetElementById(u8"own")->SetAttribute(u8"style", u8"opacity: .8; transform: rotate(20deg)");
    view.UpdateRendering();
    CHECK_FALSE(document.View()->UpdateFragmentLayers()->Children()[1]->Transform().IsIdentity());
  }

  TEST_CASE("View: what changes in layers in others is painted again", "[UI][GPU]")
  {
    static const auto fonts = View::AddFontDirectory(std::filesystem::path {KRYS_BOOEY_TESTS_FONTS_DIR});
    (void)fonts;
    const auto countsAreas = GENERATE(true, false);
    RepaintFixture fixture(300u, 200u);
    View view({300, 200});
    auto restore =
      MakeScopeExit([&, was = view.Document().GetSettings().UsesBoxLayout] { view.SetUsesBoxLayout(was); });
    view.SetUsesBoxLayout(true);
    view.LoadHTML(
      u8R"html(<!DOCTYPE html><style>body { margin: 0; font: 16px/20px "Liberation Sans" } i, b { position: absolute; z-index: 1; background: rgb(255 0 0 / .3) } .w { width: 60px; height: 50px; background: orange; will-change: transform } #group { position: absolute; left: 20px; top: 10px; width: 200px; height: 150px; background: silver; opacity: .7; transform: translate(5px, 5px) }</style>
<div id=group><p id=in-group>in the group</p><i class=w id=outer style="left: 20px; top: 40px">a<i class=w id=inner style="left: 30px; top: 20px; background: teal"><span id=in-inner>b</span></i><b id=over-inner style="left: 40px; top: 40px">c</b></i><b id=over style="left: 90px; top: 90px">over</b></div><b id=over-all style="left: 150px; top: 130px">over it all</b>)html");
    WaitForLoad(view);
    view.UpdateRendering();
    (void)fixture.Painted(view);
    const auto changes = std::to_array<std::tuple<const char *, utf8_string, utf8_string>>({
      {"the group's text", u8"in-group", u8"color: red"},
      {"the outer's text", u8"outer", u8"left: 20px; top: 40px; color: blue"},
      {"the inner's colour", u8"inner", u8"left: 30px; top: 20px; background: green"},
      {"over the inner", u8"over-inner", u8"left: 40px; top: 40px; color: white"},
      {"over the outer", u8"over", u8"left: 90px; top: 90px; color: white"},
      {"over it all", u8"over-all", u8"left: 150px; top: 130px; color: white"},
      {"the inner moves", u8"inner", u8"left: 30px; top: 20px; transform: translate(9px, 9px)"},
      {"the inner moves on", u8"inner", u8"left: 30px; top: 20px; transform: translate(50px, 20px)"},
      {"the inner off what's over it", u8"inner",
       u8"left: 30px; top: 20px; transform: translate(-40px, -30px)"},
      {"the inner fades", u8"inner",
       u8"left: 30px; top: 20px; transform: translate(-40px, -30px); opacity: .5"},
      {"the inner fades on", u8"inner",
       u8"left: 30px; top: 20px; transform: translate(-40px, -30px); opacity: .4"},
      {"the outer moves", u8"outer", u8"left: 20px; top: 40px; transform: translate(1px, 1px)"},
      {"the outer moves on", u8"outer", u8"left: 20px; top: 40px; transform: translate(20px, 10px)"},
      {"the outer turns", u8"outer", u8"left: 20px; top: 40px; transform: rotate(20deg)"},
      {"the inner's colour in that", u8"inner", u8"left: 30px; top: 20px; background: navy"},
      {"the group fades", u8"group", u8"opacity: .4"},
      {"the group moves", u8"group", u8"opacity: .4; transform: translate(30px, 20px)"},
      {"the inner shrinks", u8"inner", u8"left: 30px; top: 20px; transform: scale(.5)"},
      {"the inner shrinks to nothing", u8"inner", u8"left: 30px; top: 20px; transform: scale(0)"},
      {"what's in that changes", u8"in-inner", u8"color: white"},
      {"the inner grows from nothing", u8"inner", u8"left: 30px; top: 20px; transform: scale(1.5)"},
      {"the group shrinks to nothing", u8"group", u8"opacity: .4; transform: scale(0)"},
      {"what's in that changes too", u8"in-group", u8"color: green"},
      {"the group grows from nothing", u8"group", u8"opacity: .4; transform: scale(1)"},
      {"the group's no group", u8"group", u8"opacity: 1; transform: none"},
      {"it's one again", u8"group", u8""},
      {"the inner's gone", u8"inner", u8"display: none"},
      {"it's there again", u8"inner", u8"left: 30px; top: 20px"},
    });
    (void)view.Document().View()->TakeChangedArea();
    size_t knownAreas = 0;
    for (const auto &[name, id, style] : changes)
    {
      INFO(name);
      view.Document().GetElementById(id)->SetAttribute(u8"style", style);
      view.UpdateRendering();
      if (countsAreas)
      {
        knownAreas += !view.Document().View()->TakeChangedArea().IsAll();
        continue;
      }
      const auto kept = fixture.Painted(view);
      view.Document().View()->RepaintEntireView();
      view.UpdateRendering();
      const auto comparison = CompareImages(kept, fixture.Painted(view), 1u);
      INFO(comparison.PixelsOver << " pixels differ");
      CHECK(comparison.PixelsOver == 0u);
    }
    CHECK((!countsAreas || knownAreas >= 10u));
  }

  TEST_CASE("View: boxes in 3D are drawn in perspective", "[UI][GPU]")
  {
    const auto [name, page] = GENERATE(values<std::tuple<std::string, utf8_string>>({
      {"perspective",
       u8R"html(<div style="perspective: 150px; width: 200px"><i style="transform: rotateY(50deg)"></i></div>)html"},
      {"perspective-origin",
       u8R"html(<div style="perspective: 150px; perspective-origin: 0 100%; width: 200px"><i style="transform: rotateX(50deg)"></i></div>)html"},
      {"own-perspective", u8R"html(<i style="transform: perspective(150px) rotateX(40deg)"></i>)html"},
      {"nearer",
       u8R"html(<div style="perspective: 200px; width: 200px"><i style="transform: translateZ(60px)"></i></div>)html"},
      {"preserved",
       u8R"html(<div style="perspective: 200px; width: 200px"><div style="transform-style: preserve-3d; transform: rotateY(40deg); width: 100px; height: 80px; background: silver"><i style="transform: rotateY(-40deg)"></i></div></div>)html"},
      {"flattened",
       u8R"html(<div style="perspective: 200px; width: 200px"><div style="transform: rotateY(40deg); width: 100px; height: 80px; background: silver"><i style="transform: rotateY(-40deg)"></i></div></div>)html"},
      {"card-front",
       u8R"html(<div style="transform-style: preserve-3d; transform: rotateY(20deg); width: 100px; height: 80px"><i class=face></i><i class=face style="background: teal; transform: rotateY(180deg)"></i></div>)html"},
      {"card-back",
       u8R"html(<div style="transform-style: preserve-3d; transform: rotateY(200deg); width: 100px; height: 80px"><i class=face></i><i class=face style="background: teal; transform: rotateY(180deg)"></i></div>)html"},
      {"faint",
       u8R"html(<div style="opacity: .5; perspective: 200px; width: 200px"><i style="transform: rotateY(50deg)"></i></div>)html"},
      {"over",
       u8R"html(<div style="perspective: 200px; width: 200px"><i style="transform: rotateY(50deg)"></i></div><b></b>)html"},
    }));
    INFO(name);
    RepaintFixture fixture(300u, 200u);
    View view({300, 200});
    auto restore =
      MakeScopeExit([&, was = view.Document().GetSettings().UsesBoxLayout] { view.SetUsesBoxLayout(was); });
    const auto paint = [&](bool usesBoxLayout)
    {
      view.SetUsesBoxLayout(usesBoxLayout);
      view.LoadHTML(u8"<!DOCTYPE html><style>body { margin: 30px } i { display: block; width: 100px; height: "
                    u8"80px; background: "
                    u8"linear-gradient(orange, red) } .face { position: absolute; backface-visibility: "
                    u8"hidden } b { position: absolute; left: "
                    u8"60px; top: 60px; width: 90px; height: 30px; background: rgb(0 0 255 / .4) }</style>"
                    + page);
      WaitForLoad(view);
      view.UpdateRendering();
      return fixture.Painted(view);
    };
    const auto fresh = paint(true);
    CHECK(view.Document().View()->UpdateFragmentLayers()->Children().size() >= 2);
    // The render tree flattens each box into the one it's in, and shows those that face away.
    if (name == "card-front" || name == "preserved")
    {
      const auto &front = fresh.Pixels[70u * fresh.Width + 80u];
      CHECK(front[0] > 200u);
      CHECK(front[2] < 50u);
      if (name == "preserved")
      {
        // Turned back by as much, it's as wide as it was, and goes through what it's in, whose left is
        // nearer.
        CHECK(fresh.Pixels[70u * fresh.Width + 32u][2] > 150u);
        CHECK(fresh.Pixels[70u * fresh.Width + 127u][2] < 50u);
      }
      return;
    }
    if (name == "perspective")
    {
      // Its left edge is nearer, at 19.7, where it's 107.4 high, and its right one is at 115.8 and 63.7 high.
      const auto heightAt = [&](uint32 x)
      {
        auto height = 0;
        for (auto y = 0u; y < fresh.Height; ++y)
        {
          height += fresh.Pixels[y * fresh.Width + x][2] < 128u ? 1 : 0;
        }
        return height;
      };
      CHECK(std::abs(heightAt(21) - 107) <= 2);
      CHECK(std::abs(heightAt(114) - 64) <= 2);
      CHECK(heightAt(17) == 0);
      CHECK(heightAt(118) == 0);
    }
    // Everything's drawn where it says it is.
    auto expected = Maybe<RectF> {};
    for (const auto *tag : {u8"i", u8"b"})
    {
      const auto elements = view.Document().GetElementsByTagName(tag);
      for (auto index = 0u; index < elements->Length(); ++index)
      {
        const auto rect = elements->Item(index)->GetBoundingClientRect();
        const auto bounds = RectF(static_cast<float>(rect->X()), static_cast<float>(rect->Y()),
                                  static_cast<float>(rect->Width()), static_cast<float>(rect->Height()));
        expected = expected ? UnionRect(*expected, bounds) : bounds;
      }
    }
    REQUIRE(expected);
    expected->Intersect(RectF(0, 0, 300, 200));
    auto drawn = Maybe<RectI> {};
    for (auto y = 0u; y < fresh.Height; ++y)
    {
      for (auto x = 0u; x < fresh.Width; ++x)
      {
        const auto &pixel = fresh.Pixels[y * fresh.Width + x];
        // Not what it's on, which is silver.
        if (std::max({pixel[0], pixel[1], pixel[2]}) - std::min({pixel[0], pixel[1], pixel[2]}) > 60)
        {
          const auto at = RectI(static_cast<int32>(x), static_cast<int32>(y), 1, 1);
          drawn = drawn ? UnionRect(*drawn, at) : at;
        }
      }
    }
    REQUIRE(drawn);
    CHECK(std::abs(static_cast<float>(drawn->X()) - expected->X()) < 1.5f);
    CHECK(std::abs(static_cast<float>(drawn->Y()) - expected->Y()) < 1.5f);
    CHECK(std::abs(static_cast<float>(drawn->MaxX()) - expected->MaxX()) < 1.5f);
    CHECK(std::abs(static_cast<float>(drawn->MaxY()) - expected->MaxY()) < 1.5f);
  }

  TEST_CASE("View: boxes that share a 3D space are drawn by how near they are", "[UI][GPU]")
  {
    // Each box is of the colour it's called.
    const auto [name, page] = GENERATE(values<std::tuple<std::string, utf8_string>>({
      {"behind what's before it",
       u8"<div class=space><i id=red style='transform: translateZ(30px)'></i><i id=blue style='transform: "
       u8"translate(30px, 20px)'></i></div>"},
      {"crossed",
       u8"<div class=space><i id=red style='transform: rotateY(40deg)'></i><i id=blue style='transform: "
       u8"rotateY(-40deg)'></i></div>"},
      {"crossed three ways",
       u8"<div class=space><i id=red style='transform: rotateY(50deg)'></i><i id=blue style='transform: "
       u8"rotateX(50deg)'></i><i id=lime style='transform: rotate3d(1, 1, 0, 30deg)'></i></div>"},
      {"through what holds them",
       u8"<div class=space id=yellow style='background: yellow; transform: rotateX(20deg)'><i id=red "
       u8"style='transform: rotateY(60deg)'></i></div>"},
      {"in another space", u8"<div class=space><i id=blue style='transform: rotateX(-30deg)'></i><div "
                           u8"class=space style='margin: 0; "
                           u8"perspective: none; transform: rotateY(30deg)'><i id=red></i></div></div>"},
      {"with something in it", u8"<div class=space><i id=red style='transform: rotateY(40deg)'><b id=lime "
                               u8"style='will-change: transform; "
                               u8"position: absolute; left: 70px; top: 10px; width: 60px; height: "
                               u8"30px'></b></i><i id=blue style='transform: "
                               u8"rotateY(-40deg)'></i></div>"},
      {"a cube",
       u8"<div class=space style='transform: rotateX(-25deg) rotateY(35deg)'><i id=red style='transform: "
       u8"translateZ(40px)'></i><i id=blue style='transform: rotateY(90deg) translateZ(40px)'></i><i id=lime "
       u8"style='transform: rotateX(90deg) translateZ(40px)'></i><i id=yellow style='transform: "
       u8"rotateY(180deg) "
       u8"translateZ(40px)'></i></div>"},
      {"not in a 3D space", u8"<div class=space style='transform-style: flat'><i id=red style='transform: "
                            u8"translateZ(30px)'></i><i id=blue "
                            u8"style='transform: translate(30px, 20px)'></i></div>"},
      {"in perspective, reaching under what's after it",
       u8"<div style='perspective: 200px; margin: 40px 100px; width: 80px; height: 50px'><b id=red "
       u8"style='display: block; width: 80px; height: 50px; transform: translateZ(120px)'></b></div><p "
       u8"id=blue "
       u8"style='position: relative; margin: -20px 60px 0; width: 150px; height: 30px'></p>"},
      {"in perspective, beside a block",
       u8"<div style='perspective: 200px; margin: 40px 100px; width: 80px; height: 80px'><p style='margin: "
       u8"0'></p><b id=red style='display: inline-block; vertical-align: top; width: 80px; height: 80px; "
       u8"transform: "
       u8"rotateY(50deg)'></b></div>"},
    }));
    INFO(name);
    RepaintFixture fixture(300u, 200u);
    View view({300, 200});
    auto restore =
      MakeScopeExit([&, was = view.Document().GetSettings().UsesBoxLayout] { view.SetUsesBoxLayout(was); });
    view.SetUsesBoxLayout(true);
    view.LoadHTML(
      u8"<!DOCTYPE html><style>.space { pointer-events: none } [id] { pointer-events: auto } body { margin: "
      u8"0; perspective: 400px; width: 300px; height: 200px; "
      u8"overflow: hidden } .space { transform-style: preserve-3d; margin: 60px 100px; width: 80px; "
      u8"height: 80px } i { position: absolute; width: 80px; height: 80px } #red { background: rgb(255 0 "
      u8"0) } #blue { background: rgb(0 0 255) } #lime { background: rgb(0 255 0) } #yellow { "
      u8"background: rgb(255 255 0) }</style>"
      + page);
    WaitForLoad(view);
    view.UpdateRendering();
    const auto image = fixture.Painted(view);
    const auto drawnAt = [&](uint32 x, uint32 y) -> std::string
    {
      const auto &pixel = image.Pixels[y * image.Width + x];
      const auto is = [&](int32 red, int32 green, int32 blue)
      {
        return pixel[0] == red && pixel[1] == green && pixel[2] == blue;
      };
      return is(255, 0, 0)       ? "red"
             : is(0, 0, 255)     ? "blue"
             : is(0, 255, 0)     ? "lime"
             : is(255, 255, 0)   ? "yellow"
             : is(255, 255, 255) ? "none"
                                 : "mixed";
    };
    auto shown = HashMap<std::string, int32> {};
    auto different = 0;
    auto mixedInside = 0;
    for (auto y = 1u; y < 199u; ++y)
    {
      for (auto x = 1u; x < 299u; ++x)
      {
        const auto drawn = drawnAt(x, y);
        const auto around = drawnAt(x - 1, y);
        const auto isInside =
          drawnAt(x + 1, y) == around && drawnAt(x, y - 1) == around && drawnAt(x, y + 1) == around;
        // A cut that showed what's behind would be mixed in what's otherwise the same.
        mixedInside += isInside && around != "mixed" && drawn != around ? 1 : 0;
        // Edges may be on either side of a pixel's middle.
        if (x % 3 || y % 3 || !isInside || drawn != around)
        {
          continue;
        }
        const auto at = view.Document().ElementFromPoint(x + .5, y + .5);
        const auto id = at ? at->GetAttribute(u8"id") : Maybe<web::DOMString> {};
        const auto idText = id ? utf8_string(*id) : utf8_string(u8"none");
        ++shown[drawn];
        different += drawn == std::string(idText.begin(), idText.end()) ? 0 : 1;
      }
    }
    if (different || mixedInside)
    {
      (void)SavePng(GoldenOutputDirectory() / ("in-3d." + name.substr(0, 12) + ".new.png"), image);
    }
    CHECK(different == 0);
    CHECK(mixedInside == 0);
    CHECK(shown["red"] > 40);
    if (name == "in perspective, beside a block")
    {
      // Its nearer edge is higher than it is.
      CHECK(view.Document().GetElementById(u8"red")->GetBoundingClientRect()->Height() > 90);
      auto height = 0;
      for (auto y = 0u; y < image.Height; ++y)
      {
        height += drawnAt(111, y) == "red" ? 1 : 0;
      }
      CHECK(height > 85);
    }
    if (name.starts_with("crossed"))
    {
      CHECK(shown["blue"] > 40);
    }
  }

  TEST_CASE("View: what changes in 3D is painted again", "[UI][GPU]")
  {
    RepaintFixture fixture(300u, 200u);
    View view({300, 200});
    auto restore =
      MakeScopeExit([&, was = view.Document().GetSettings().UsesBoxLayout] { view.SetUsesBoxLayout(was); });
    view.SetUsesBoxLayout(true);
    view.LoadHTML(
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } div { width: 120px; height: 90px } u { display: block; width: 30px; height: 20px; background: blue } .face { position: absolute; backface-visibility: hidden }</style>
<div style="perspective: 120px; perspective-origin: 60% 40%; position: absolute; left: 10px; top: 10px"><div id=turned style="transform: rotateY(50deg); background: gold"><u id=in-turned></u><div style="will-change: transform; width: 60px; height: 40px; background: pink"><u id=in-inner></u></div></div></div>
<div id=own style="position: absolute; left: 150px; top: 10px; transform: perspective(80px) rotateX(50deg); background: silver"><u id=in-own></u></div>
<div id=card style="position: absolute; left: 150px; top: 100px; transform-style: preserve-3d; transform: rotateY(10deg)"><div class=face style="background: orange"><u id=in-front></u></div><div class=face style="background: teal; transform: rotateY(180deg)"><u id=in-back></u></div></div>)html");
    WaitForLoad(view);
    view.UpdateRendering();
    auto last = fixture.Painted(view);
    // Whether each shows: what's on the back of a card doesn't, until it's turned.
    const auto changes = std::to_array<std::tuple<const char *, utf8_string, utf8_string, bool>>({
      {"in what's turned", u8"in-turned", u8"background: red", true},
      {"in a layer in that", u8"in-inner", u8"background: red", true},
      {"in its own perspective", u8"in-own", u8"background: red", true},
      {"on the front", u8"in-front", u8"background: red", true},
      {"on the back", u8"in-back", u8"background: red", false},
      {"the card turns", u8"card",
       u8"position: absolute; left: 150px; top: 100px; transform-style: preserve-3d; transform: "
       u8"rotateY(190deg)",
       true},
      {"on the back, turned", u8"in-back", u8"background: lime", true},
      {"on the front, turned", u8"in-front", u8"background: lime", false},
      {"the card turns back", u8"card",
       u8"position: absolute; left: 150px; top: 100px; transform-style: preserve-3d; transform: "
       u8"rotateY(20deg)",
       true},
      {"turned right away", u8"turned", u8"transform: rotateY(90deg); background: gold", true},
      {"in that, which is seen from the side", u8"in-turned", u8"background: black", true},
      {"turned less", u8"turned", u8"transform: rotateY(30deg); background: gold", true},
      {"not in 3D", u8"turned", u8"transform: rotate(5deg); background: gold", true},
    });
    for (const auto &[name, id, style, shows] : changes)
    {
      INFO(name);
      view.Document().GetElementById(id)->SetAttribute(u8"style", style);
      view.UpdateRendering();
      const auto kept = fixture.Painted(view);
      view.Document().View()->RepaintEntireView();
      view.UpdateRendering();
      const auto fresh = fixture.Painted(view);
      const auto comparison = CompareImages(kept, fresh, 1u);
      INFO(comparison.PixelsOver << " pixels differ");
      CHECK(comparison.PixelsOver == 0u);
      CHECK((CompareImages(fresh, last, 1u).PixelsOver > 0u) == shows);
      last = fresh;
    }
  }

  TEST_CASE("View: layers that nothing changed in are right once they're painted again", "[UI][GPU]")
  {
    RepaintFixture fixture(300u, 200u);
    View view({300, 200});
    auto restore =
      MakeScopeExit([&, was = view.Document().GetSettings().UsesBoxLayout] { view.SetUsesBoxLayout(was); });
    view.SetUsesBoxLayout(true);
    view.LoadHTML(
      u8R"html(<!DOCTYPE html><style>body { margin: 0; height: 700px } div { position: absolute; width: 70px; height: 60px; will-change: transform } #fixed { left: 10px; top: 20px } #fixed p { margin: 0; height: 60px; background: linear-gradient(red, blue) fixed } #plain { left: 100px; top: 40px; background: teal; color: white } #low { left: 190px; top: 170px; background: orange } #nested { left: 190px; top: 30px; background: silver } #nested div { left: 20px; top: 20px; background: green } .stays { width: 90px; height: 25px; background: linear-gradient(45deg, red, blue) fixed }</style>
<p id=flow style="color: black">flow</p><svg id=art width=80 height=40><rect id=shape width=30 height=20 fill=purple /></svg><p class=stays style="margin: 70px 0 0"></p><p class=stays style="position: relative; margin: 10px 0 0 40px"></p><div id=fixed><p>a</p></div><div id=plain>b<span id=in-plain>c</span><svg width=40 height=20><rect id=in-layer width=10 height=10 fill=lime /></svg></div><div id=low>d</div><div id=nested>e<div id=in-nested>f</div></div>)html");
    WaitForLoad(view);
    view.UpdateRendering();
    (void)fixture.Painted(view);
    auto &document = view.Document();
    const auto style = [&](utf8_string id, utf8_string value)
    {
      return [&document, id, value]
      {
        document.GetElementById(id)->SetAttribute(u8"style", value);
      };
    };
    const auto attribute = [&](utf8_string id, web::DOMStringAtom name, utf8_string value)
    {
      return [&document, id, name, value]
      {
        document.GetElementById(id)->SetAttribute(name, value);
      };
    };
    const auto text = [&](utf8_string id, utf8_string value)
    {
      return [&document, id, value]
      {
        Downcast<web::CharacterData>(*document.GetElementById(id)->FirstChild()).Data(value);
      };
    };
    const auto scroll = [&](int y)
    {
      return [&view, y]
      {
        view.ScrollTo({0, y});
      };
    };
    const auto both = [](auto first, auto second)
    {
      return [first, second]
      {
        first();
        second();
      };
    };
    const auto changes = std::to_array<std::pair<const char *, std::function<void()>>>({
      {"a drawing under a layer", attribute(u8"shape", u8"width", u8"60")},
      {"it moves", attribute(u8"shape", u8"x", u8"15")},
      {"a drawing in a layer", attribute(u8"in-layer", u8"width", u8"30")},
      {"both", both(attribute(u8"shape", u8"height", u8"35"), attribute(u8"in-layer", u8"height", u8"15"))},
      {"text", text(u8"flow", u8"wolf")},
      {"text and a drawing in a layer",
       both(text(u8"flow", u8"fowl"), attribute(u8"in-layer", u8"x", u8"5"))},
      {"the flow", style(u8"flow", u8"color: red")},
      {"the flow, and the page scrolls", both(style(u8"flow", u8"color: blue"), scroll(15))},
      {"the page scrolls on", scroll(60)},
      {"it scrolls back as the flow changes", both(style(u8"flow", u8"color: green"), scroll(5))},
      {"one of them", style(u8"plain", u8"background: navy")},
      {"what's in it", style(u8"in-plain", u8"color: yellow")},
      {"another moves", style(u8"fixed", u8"transform: translate(8px, 9px)")},
      {"another grows", style(u8"plain", u8"background: navy; height: 90px")},
      {"another fades as the flow changes",
       both(style(u8"low", u8"opacity: .5"), style(u8"flow", u8"color: black"))},
      {"one that holds another", style(u8"nested", u8"background: gold")},
      {"what's in that", style(u8"in-nested", u8"background: red")},
      {"another is no layer", style(u8"plain", u8"will-change: auto")},
      {"it's one again", style(u8"plain", u8"")},
      {"the page scrolls far", scroll(150)},
      {"and back", scroll(0)},
      {"a drawing after all that", attribute(u8"shape", u8"width", u8"20")},
      {"a drawing as the page scrolls", both(attribute(u8"shape", u8"width", u8"70"), scroll(12))},
    });
    for (const auto &[name, change] : changes)
    {
      INFO(name);
      change();
      view.UpdateRendering();
      const auto kept = fixture.Painted(view);
      view.Document().View()->RepaintEntireView();
      view.UpdateRendering();
      const auto comparison = CompareImages(kept, fixture.Painted(view), 1u);
      INFO(comparison.PixelsOver << " pixels differ");
      CHECK(comparison.PixelsOver == 0u);
      // So that what's next is after a frame of which only some was painted.
      style(u8"flow", document.GetElementById(u8"flow")->GetAttribute(u8"style").value() + u8";")();
      view.UpdateRendering();
      (void)fixture.Painted(view);
    }
  }

  TEST_CASE("View: styles that decide layers, and boxes that grow over them, look as when all's painted",
            "[UI][GPU]")
  {
    RepaintFixture fixture(300u, 200u);
    View view({300, 200});
    auto restore =
      MakeScopeExit([&, was = view.Document().GetSettings().UsesBoxLayout] { view.SetUsesBoxLayout(was); });
    view.SetUsesBoxLayout(true);
    view.LoadHTML(
      u8R"html(<!DOCTYPE html><style>body { margin: 0; height: 600px } .layer { position: absolute; width: 70px; height: 60px; will-change: transform } #a { left: 60px; top: 20px; background: teal } #b { left: 170px; top: 30px; background: orange } #c { left: 100px; top: 120px; background: silver } #inner { position: relative; width: 40px; height: 30px; background: green } #bar { width: 40px; height: 20px; background: navy } #over { position: relative; width: 40px; height: 20px; background: crimson } #top { position: relative; width: 30px; height: 14px; margin-top: -8px; background: gold } #in-a { width: 20px; height: 15px; background: white }</style>
<div id=bar></div><div class=layer id=a><div id=in-a></div></div><div class=layer id=b>b</div><div class=layer id=c><div id=inner></div></div><div id=over></div><div id=top></div>)html");
    WaitForLoad(view);
    view.UpdateRendering();
    (void)fixture.Painted(view);
    auto &document = view.Document();
    const auto changes = std::to_array<std::pair<const char8 *, const char8 *>>({
      {u8"bar", u8"width: 120px"},
      {u8"bar", u8"width: 50px; background: blue"},
      {u8"in-a", u8"width: 60px"},
      {u8"in-a", u8"width: 60px; height: 30px"},
      {u8"over", u8"width: 90px"},
      {u8"over", u8"width: 200px"},
      {u8"over", u8"width: 40px"},
      {u8"over", u8"width: 200px; background: lime"},
      {u8"top", u8"width: 90px"},
      {u8"over", u8""},
      {u8"top", u8""},
      {u8"a", u8"opacity: .5"},
      {u8"a", u8"opacity: .5; background: red"},
      {u8"a", u8"transform: translate(9px, 4px)"},
      {u8"a", u8"transform: rotate(20deg); background: teal"},
      {u8"a", u8"filter: invert(1)"},
      {u8"a", u8"filter: invert(.4)"},
      {u8"a", u8"filter: blur(3px)"},
      {u8"a", u8"clip-path: inset(10px)"},
      {u8"a", u8"mask-image: linear-gradient(black, transparent)"},
      {u8"a", u8"mix-blend-mode: multiply"},
      {u8"a", u8"backdrop-filter: invert(1); background: none"},
      {u8"a", u8"will-change: auto"},
      {u8"a", u8"will-change: auto; opacity: .5"},
      {u8"a", u8"z-index: 5"},
      {u8"a", u8"z-index: -1"},
      {u8"a", u8"isolation: isolate"},
      {u8"a", u8"visibility: hidden"},
      {u8"a", u8""},
      {u8"inner", u8"opacity: .5"},
      {u8"inner", u8"will-change: transform"},
      {u8"inner", u8"will-change: transform; transform: translate(5px, 5px)"},
      {u8"c", u8"transform: translate(-6px, 3px)"},
      {u8"c", u8"transform: translate(-6px, 3px); perspective: 90px"},
      {u8"inner", u8"transform: rotateY(40deg)"},
      {u8"c", u8""},
      {u8"inner", u8"mix-blend-mode: difference"},
      {u8"inner", u8""},
      {u8"over", u8"opacity: .5; width: 200px"},
      {u8"over", u8"will-change: opacity; width: 200px"},
      {u8"over", u8"z-index: -1; width: 200px"},
      {u8"over", u8""},
      // What's in it has layers.
      {u8"c", u8"box-shadow: 0 0 9px 5px black"},
      {u8"c", u8"box-shadow: 0 0 3px 2px red; color: red; border-radius: 9px"},
      {u8"c", u8"will-change: auto; box-shadow: 0 0 9px 5px black"},
      {u8"c", u8"will-change: auto; outline: 4px solid lime"},
      {u8"c", u8"will-change: auto; background: linear-gradient(red, blue)"},
      {u8"c", u8""},
      // Added, taken away and put in another order.
      {u8"top", u8"position: static"},
      {u8"top", u8"width: 90px; z-index: 1"},
      {u8"over", u8"width: 90px; z-index: 2"},
      {u8"top", u8"width: 90px; z-index: 3"},
      {u8"bar", u8"position: relative; width: 110px"},
      {u8"bar", u8"position: relative; width: 110px; z-index: 4"},
      {u8"bar", u8"position: relative; width: 110px; z-index: -1"},
      {u8"b", u8"z-index: -2"},
      {u8"bar", u8"width: 200px"},
      {u8"b", u8"z-index: 6; left: 40px"},
      {u8"b", u8"display: none"},
      {u8"b", u8"left: 30px"},
      {u8"in-a", u8"position: relative; width: 60px"},
      {u8"in-a", u8"position: relative; width: 60px; z-index: -1"},
      {u8"in-a", u8"will-change: transform; width: 60px"},
      {u8"in-a", u8""},
      {u8"a", u8"overflow: auto; height: 20px"},
      {u8"in-a", u8"height: 80px"},
      {u8"in-a", u8"height: 80px; position: relative; opacity: .7"},
      {u8"a", u8""},
    });
    for (const auto &[id, value] : changes)
    {
      INFO(reinterpret_cast<const char *>(id) << ": " << reinterpret_cast<const char *>(value));
      document.GetElementById(id)->SetAttribute(u8"style", value);
      view.UpdateRendering();
      const auto kept = fixture.Painted(view);
      view.Document().View()->RepaintEntireView();
      view.UpdateRendering();
      const auto comparison = CompareImages(kept, fixture.Painted(view), 1u);
      INFO(comparison.PixelsOver << " pixels differ");
      CHECK(comparison.PixelsOver == 0u);
      // So that what's next is after a frame of which only some was painted.
      document.GetElementById(u8"in-a")->SetAttribute(u8"class", utf8_string(id));
      view.UpdateRendering();
      (void)fixture.Painted(view);
    }
  }

  TEST_CASE("View: several changes in a row in one frame look as a page that starts with them", "[UI][GPU]")
  {
    RepaintFixture fixture(300u, 200u);
    View view({300, 200});
    View fresh({300, 200});
    const auto was = view.Document().GetSettings().UsesBoxLayout;
    auto restore = MakeScopeExit(
      [&]
      {
        view.SetUsesBoxLayout(was);
        fresh.SetUsesBoxLayout(was);
      });
    view.SetUsesBoxLayout(true);
    fresh.SetUsesBoxLayout(true);
    using Styles = std::array<utf8_string, 3>;
    const auto load = [](View &into, const Styles &styles)
    {
      into.LoadHTML(
        u8"<!DOCTYPE html><style>body { margin: 4px } .row { display: flex; gap: 6px } .card { flex: 1; "
        u8"padding: 5px; background: silver } .card div { box-sizing: border-box; width: 60px; height: 18px; "
        u8"margin: 4px 0; border: 1px solid black; background: teal }</style><div class=row><div "
        u8"class=card><div id=one style='"
        + styles[0] + u8"'></div><div id=two style='" + styles[1]
        + u8"'></div></div><div class=card><div id=three style='" + styles[2]
        + u8"'></div></div></div><div class=card>after</div>");
      WaitForLoad(into);
      into.UpdateRendering();
    };
    load(view, {});
    (void)fixture.Painted(view);
    for (const auto &styles : std::to_array<Styles>({
           {u8"width: 90px", u8"width: 40px", u8""},
           {u8"width: 170px", u8"width: 200px", u8"width: 80px"},
           {u8"border-width: 1px", u8"border-width: 4px", u8"border-width: 3px"},
           {u8"height: 30px", u8"background: red", u8"height: 9px"},
           {u8"background: lime", u8"width: 190px", u8"background: navy"},
           {u8"", u8"", u8""},
         }))
    {
      INFO(reinterpret_cast<const char *>(styles[0].c_str())
           << " | " << reinterpret_cast<const char *>(styles[1].c_str()) << " | "
           << reinterpret_cast<const char *>(styles[2].c_str()));
      size_t index = 0;
      for (const auto *id : {u8"one", u8"two", u8"three"})
      {
        view.Document().GetElementById(id)->SetAttribute(u8"style", styles[index++]);
      }
      view.UpdateRendering();
      const auto updated = fixture.Painted(view);
      load(fresh, styles);
      const auto comparison = CompareImages(updated, fixture.Painted(fresh), 1u);
      INFO(comparison.PixelsOver << " pixels differ");
      CHECK(comparison.PixelsOver == 0u);
    }
  }

  TEST_CASE("View: layers that a change in the row around them moves look as when all's painted", "[UI][GPU]")
  {
    const auto [name, inIt] = GENERATE(values<Pair<std::string, utf8_string>>({
      {"a layer", u8"<div class=box style='will-change: transform'></div>"},
      {"a turned layer", u8"<div class=box style='will-change: transform; transform: rotate(20deg)'></div>"},
      {"an animated one", u8"<div class=box style='animation: turn 1s infinite paused'></div>"},
      {"animated ones on a line", u8"<span class=dot></span><span class=dot></span><span class=dot></span>"},
      {"a layer in a layer", u8"<div class=box style='will-change: transform'><div class=in "
                             u8"style='will-change: transform'></div></div>"},
      {"a layer in a positioned box",
       u8"<div class=box style='position: relative'><div class=in style='will-change: opacity'></div></div>"},
      {"a layer in a group",
       u8"<div class=box style='opacity: .5'><div class=in style='will-change: transform'></div></div>"},
      {"a positioned box in a scroller",
       u8"<div class=box id=scroller style='overflow: auto'><div style='height: 90px'><p style='position: "
       u8"relative; margin: 0; top: 20px; height: 40px; background: lime'></p></div></div>"},
      {"a clipped layer",
       u8"<div class=box style='overflow: hidden'><div class=in style='width: 90px; will-change: "
       u8"transform'></div></div>"},
      {"a masked box", u8"<div class=box style='mask: linear-gradient(black, transparent)'></div>"},
      {"a turned box", u8"<div class=box style='transform: rotate(9deg)'></div>"},
    }));
    INFO(name);
    RepaintFixture fixture(300u, 200u);
    View view({300, 200});
    auto restore =
      MakeScopeExit([&, was = view.Document().GetSettings().UsesBoxLayout] { view.SetUsesBoxLayout(was); });
    view.SetUsesBoxLayout(true);
    view.LoadHTML(
      u8"<!DOCTYPE html><style>@keyframes turn { from { transform: rotate(10deg) } to { transform: "
      u8"rotate(80deg) } } body { margin: 4px } .row { display: flex; gap: 6px } .card { flex: 1; padding: "
      u8"5px; background: silver } #bar { width: 60px; height: 18px; background: teal } .box { width: 50px; "
      u8"height: 40px; background: gold } .in { margin: 8px; width: 20px; height: 20px; background: navy } "
      u8".dot { display: inline-block; width: 12px; height: 12px; background: red; animation: turn 1s "
      u8"infinite "
      u8"paused } #after { margin-top: 6px; height: 30px; background: pink; will-change: transform "
      u8"}</style><div class=row><div class=card><div id=bar></div></div><div class=card>"
      + inIt + u8"</div></div><div id=after></div>");
    WaitForLoad(view);
    view.UpdateRendering();
    if (const auto scroller = view.Document().GetElementById(u8"scroller"))
    {
      scroller->SetScrollTop(15);
      view.UpdateRendering();
    }
    (void)fixture.Painted(view);
    for (const auto *style : {u8"width: 170px", u8"width: 200px", u8"width: 200px; height: 90px",
                              u8"width: 90px; height: 90px", u8"width: 210px; background: red", u8""})
    {
      INFO(reinterpret_cast<const char *>(style));
      view.Document().GetElementById(u8"bar")->SetAttribute(u8"style", style);
      view.UpdateRendering();
      const auto kept = fixture.Painted(view);
      view.Document().View()->RepaintEntireView();
      view.UpdateRendering();
      const auto comparison = CompareImages(kept, fixture.Painted(view), 1u);
      INFO(comparison.PixelsOver << " pixels differ");
      CHECK(comparison.PixelsOver == 0u);
      // So that what's next is after a frame of which only some was painted.
      view.Document().GetElementById(u8"after")->SetAttribute(u8"style", style[0] ? u8"color: red" : u8"");
      view.UpdateRendering();
      (void)fixture.Painted(view);
    }
  }

  TEST_CASE("View: what changes as things scroll looks as when all's painted", "[UI][GPU]")
  {
    const auto [name, around, onScroller] =
      GENERATE(values<std::tuple<std::string, utf8_string, utf8_string>>({
        {"a scroller with a layer", u8"", u8""},
        {"one that something overlaps", u8"margin-top: 1px", u8"margin-bottom: -20px"},
        {"one in a layer", u8"will-change: transform", u8"position: relative"},
        {"one in a group", u8"opacity: .6", u8""},
        {"one that's a layer", u8"", u8"position: relative; z-index: 1; will-change: opacity"},
      }));
    INFO(name);
    RepaintFixture fixture(300u, 200u);
    View view({300, 200});
    auto restore =
      MakeScopeExit([&, was = view.Document().GetSettings().UsesBoxLayout] { view.SetUsesBoxLayout(was); });
    view.SetUsesBoxLayout(true);
    view.LoadHTML(
      u8"<!DOCTYPE html><style>body { margin: 4px; height: 900px } #around { width: 160px; background: "
      u8"silver "
      u8"} #scroller { height: 80px; overflow: auto; background: white } #scroller div { height: 30px; "
      u8"margin: "
      u8"5px } #own { width: 40px; background: gold; will-change: transform } #flow { background: teal } "
      u8"#stuck { position: sticky; top: 2px; background: pink } #late { background: purple } #end { height: "
      u8"200px !important } #apart { position: absolute; left: 200px; top: 30px; width: 50px; height: 50px; "
      u8"background: navy; will-change: transform } #fixed { position: fixed; left: 200px; top: 120px; "
      u8"width: "
      u8"40px; height: 40px; background: red }</style><div id=around style='"
      + around + u8"'><div id=scroller style='" + onScroller
      + u8"'><div id=stuck></div><div id=flow></div><div id=own></div><div id=late></div><div "
        u8"id=end></div></div></div><p id=after style='margin: 0; height: 40px; background: orange'></p><div "
        u8"id=apart></div><div id=fixed></div>");
    WaitForLoad(view);
    view.UpdateRendering();
    (void)fixture.Painted(view);
    auto &document = view.Document();
    const auto style = [&](utf8_stringview id, const char8_t *value)
    {
      document.GetElementById(id)->SetAttribute(u8"style", value);
    };
    const auto scroll = [&](int32 top)
    {
      document.GetElementById(u8"scroller")->SetScrollTop(top);
    };
    const auto check = [&](const char *step)
    {
      INFO(step);
      view.UpdateRendering();
      const auto kept = fixture.Painted(view);
      document.View()->RepaintEntireView();
      view.UpdateRendering();
      const auto comparison = CompareImages(kept, fixture.Painted(view), 1u);
      INFO(comparison.PixelsOver << " pixels differ");
      CHECK(comparison.PixelsOver == 0u);
      // So that what's next is after a frame of which only some was painted.
      document.GetElementById(u8"end")->SetAttribute(u8"class",
                                                     utf8_string(reinterpret_cast<const char8_t *>(step)));
      view.UpdateRendering();
      (void)fixture.Painted(view);
    };
    scroll(20);
    check("scrolled");
    style(u8"flow", u8"background: red");
    scroll(35);
    check("a colour, then scrolled");
    scroll(10);
    style(u8"own", u8"background: lime");
    check("scrolled, then a layer's colour");
    scroll(25);
    (void)document.GetElementById(u8"flow")->GetBoundingClientRect();
    style(u8"flow", u8"background: blue");
    style(u8"own", u8"background: black");
    (void)document.GetElementById(u8"flow")->GetBoundingClientRect();
    scroll(50);
    check("scrolled, changed and scrolled");
    document.View()->SetScrollPosition({0, 15});
    style(u8"apart", u8"background: green; transform: translate(5px, 9px)");
    check("the page, and a layer moved");
    document.View()->SetScrollPosition({0, 40});
    scroll(0);
    style(u8"after", u8"margin: 0; height: 60px; background: orange");
    check("both, and a height");
    document.View()->SetScrollPosition({0, 0});
    style(u8"fixed", u8"background: gold");
    style(u8"late", u8"opacity: .4");
    check("the page, what's fixed, and a new group");
    scroll(70);
    style(u8"stuck", u8"background: cyan");
    style(u8"late", u8"will-change: transform");
    check("a new layer in what's scrolled");
    document.View()->SetScrollPosition({0, 60});
    style(u8"own", u8"display: none");
    check("the page, and a layer gone");
  }

  TEST_CASE("View: changes whose place isn't known look as when all's painted", "[UI][GPU]")
  {
    const auto [name, markup, style] = GENERATE(values<std::tuple<std::string, utf8_string, utf8_string>>({
      {"a cell with shared borders",
       u8"<table style='border-collapse: collapse'><tr><td id=x style='border: 3px solid'>a<td "
       u8"style='border: 1px "
       u8"solid'>b</table>",
       u8"border: 3px solid red; background: gold"},
      {"a table's column",
       u8"<table><colgroup><col id=x><col></colgroup><tr><td>a<td>b<tr><td>c<td>d</table>",
       u8"background: gold"},
      {"in columns",
       u8"<div style='columns: 2'><p id=x>some text that goes over the columns</p><p>more</p></div>",
       u8"color: red; background: gold"},
      {"in a mask",
       u8"<div style='mask: linear-gradient(black, transparent)'><p id=x>masked</p><p>more</p></div>",
       u8"background: red"},
      {"in a filter from SVG",
       u8"<svg width=0 height=0><filter id=f><feOffset dx=30 dy=9 /></filter></svg><div style='filter: "
       u8"url(#f)'><p id=x>filtered</p></div>",
       u8"background: red"},
      {"in SVG", u8"<svg width=90 height=50><g><rect id=x width=40 height=30 fill=teal /></g></svg>",
       u8"fill: red; stroke: lime"},
      {"on a line", u8"<p>some <b id=x style='position: relative; left: 9px'>text</b> here</p>",
       u8"position: relative; left: 9px; background: gold"},
      {"a group with things in it",
       u8"<div id=x><p style='position: relative; left: 60px'>in it</p><i style='position: absolute; left: "
       u8"150px; "
       u8"top: 60px'>out</i><u class=layer style='left: 120px'></u></div>",
       u8"opacity: .4"},
      {"what's in a layer in a group",
       u8"<div style='opacity: .8'><div style='will-change: transform'><p id=x>in it</p></div></div>",
       u8"background: red"},
      {"a transform in a group",
       u8"<div style='opacity: .8'><div id=x style='will-change: transform'><p>in it</p></div></div>",
       u8"will-change: transform; transform: translate(40px, 9px)"},
      {"shrunk to nothing",
       u8"<div style='will-change: transform; transform: scale(0)' id=y><p id=x>in it</p></div>",
       u8"background: red"},
    }));
    const auto isOnLayer = GENERATE(false, true);
    INFO(name << (isOnLayer ? " in a layer" : ""));
    RepaintFixture fixture(300u, 200u);
    View view({300, 200});
    auto restore =
      MakeScopeExit([&, was = view.Document().GetSettings().UsesBoxLayout] { view.SetUsesBoxLayout(was); });
    view.SetUsesBoxLayout(true);
    view.LoadHTML(
      u8"<!DOCTYPE html><style>body { margin: 4px; height: 700px } p { margin: 4px } .layer { position: "
      u8"absolute; left: 220px; top: 20px; width: 40px; height: 40px; background: navy; will-change: "
      u8"transform "
      u8"}</style><div class=layer></div><div style='"
      + utf8_string(isOnLayer ? u8"will-change: transform" : u8"") + u8"'>" + markup
      + u8"</div><p id=after>after</p>");
    WaitForLoad(view);
    view.UpdateRendering();
    (void)fixture.Painted(view);
    auto &document = view.Document();
    const auto check = [&](const char *step)
    {
      INFO(step);
      view.UpdateRendering();
      const auto kept = fixture.Painted(view);
      document.View()->RepaintEntireView();
      view.UpdateRendering();
      const auto comparison = CompareImages(kept, fixture.Painted(view), 1u);
      INFO(comparison.PixelsOver << " pixels differ");
      CHECK(comparison.PixelsOver == 0u);
      // So that what's next is after a frame of which only some was painted.
      document.GetElementById(u8"after")->SetAttribute(u8"class",
                                                       utf8_string(reinterpret_cast<const char8_t *>(step)));
      view.UpdateRendering();
      (void)fixture.Painted(view);
    };
    const auto before = document.GetElementById(u8"x")->GetAttribute(u8"style");
    document.GetElementById(u8"x")->SetAttribute(u8"style", style);
    check("changed");
    if (const auto shrunk = document.GetElementById(u8"y"))
    {
      shrunk->SetAttribute(u8"style", u8"will-change: transform");
      check("shown again");
    }
    document.View()->SetScrollPosition({0, 9});
    document.GetElementById(u8"x")->SetAttribute(u8"style", before ? utf8_string(*before) : u8"");
    check("back, and scrolled");
    document.Body()->SetAttribute(u8"style", u8"background: silver");
    check("the body's background");
    document.DocumentElement()->SetAttribute(u8"style", u8"background: pink");
    check("the root's");
    document.Body()->SetAttribute(u8"style", u8"");
    check("and not the body's");
  }

  TEST_CASE("View: what a layout of the whole page changes looks as when all's painted", "[UI][GPU]")
  {
    const auto isOverlay = GENERATE(false, true);
    auto restoreScrollbars = MakeScopeExit([&, was = web::ScrollbarTheme::Theme().UsesOverlayScrollbars()]
                                           { web::ScrollbarThemeAdwaita::SetUsesOverlayScrollbars(was); });
    web::ScrollbarThemeAdwaita::SetUsesOverlayScrollbars(isOverlay);
    RepaintFixture fixture(300u, 200u);
    View view({300, 200});
    auto restore =
      MakeScopeExit([&, was = view.Document().GetSettings().UsesBoxLayout] { view.SetUsesBoxLayout(was); });
    view.SetUsesBoxLayout(true);
    view.LoadHTML(
      u8R"html(<!DOCTYPE html><style>body { margin: 4px } p { margin: 4px } .own { will-change: transform; width: 40px; height: 20px; background: navy } #float { float: right; width: 60px; height: 40px; background: gold } #rel { position: relative; background: silver } #abs { position: absolute; right: 5px; top: 5px; width: 20px; height: 20px; background: red } #scroller { height: 40px; overflow: auto; background: pink } #turned { transform: rotate(3deg); background: lime } #flex { display: flex; gap: 4px } #flex div { flex: 1; background: orange } #end { height: 300px }</style>
<div id=box><div id=float></div><p id=one>one</p><p id=two>two</p></div><div id=rel>rel<div id=abs></div><div class=own id=inner></div></div><div id=scroller><p id=in>in it</p><p>more</p><p>and more</p></div><div id=turned><p id=three>three</p></div><div id=flex><div id=item>a</div><div><div class=own></div></div></div><table><tr><td id=cell>cell<td>b</table><div id=end></div>)html");
    WaitForLoad(view);
    view.UpdateRendering();
    (void)fixture.Painted(view);
    auto &document = view.Document();
    const auto element = [&](utf8_stringview id) -> web::Element &
    {
      return *document.GetElementById(id);
    };
    const auto style = [&](utf8_stringview id, const char8_t *value)
    {
      element(id).SetAttribute(u8"style", value);
    };
    size_t knownAreas = 0;
    const auto check = [&](const char *step)
    {
      INFO(step << (isOverlay ? " with overlay scrollbars" : ""));
      view.UpdateRendering();
      const auto kept = fixture.Painted(view);
      document.View()->RepaintEntireView();
      view.UpdateRendering();
      const auto comparison = CompareImages(kept, fixture.Painted(view), 1u);
      INFO(comparison.PixelsOver << " pixels differ");
      CHECK(comparison.PixelsOver == 0u);
      // So that what's next is after a frame of which only some was painted.
      element(u8"end").SetAttribute(u8"class", utf8_string(reinterpret_cast<const char8_t *>(step)));
      view.UpdateRendering();
      (void)fixture.Painted(view);
    };
    style(u8"float", u8"height: 90px");
    check("a float is higher");
    style(u8"float", u8"width: 120px; background: teal");
    check("a float is wider");
    style(u8"box", u8"display: flow-root");
    check("a block has its own floats");
    Downcast<web::CharacterData>(*element(u8"one").FirstChild()).Data(u8"some more text in the first one");
    style(u8"float", u8"float: left");
    check("text, and the float on the other side");
    element(u8"two").Remove();
    style(u8"float", u8"");
    check("one's gone");
    style(u8"rel", u8"margin-top: 20px; float: left");
    check("a positioned box floats");
    element(u8"scroller").SetScrollTop(12);
    check("scrolled");
    style(u8"in", u8"float: right; background: lime");
    check("something in the scroller floats");
    style(u8"rel", u8"");
    element(u8"scroller").SetScrollTop(25);
    check("moved, and scrolled");
    style(u8"three", u8"float: left; height: 40px");
    check("in what's turned");
    document.View()->SetScrollPosition({0, 40});
    style(u8"float", u8"height: 10px");
    check("as the page scrolls");
    style(u8"item", u8"flex: 3; float: left; height: 60px");
    style(u8"float", u8"height: 70px");
    check("a flex item");
    style(u8"cell", u8"padding: 9px; background: aqua");
    style(u8"float", u8"height: 20px");
    check("a table's cell");
    style(u8"inner", u8"height: 50px; will-change: auto");
    style(u8"float", u8"height: 60px");
    check("a layer goes, and is higher");
    style(u8"abs", u8"will-change: transform; top: 30px");
    style(u8"float", u8"display: none");
    check("another comes");
    document.Body()->SetAttribute(u8"style", u8"margin: 12px; background: linear-gradient(white, silver)");
    check("the body");
    style(u8"end", u8"height: 10px");
    style(u8"float", u8"height: 30px");
    check("nothing left to scroll");
    (void)document.View()->TakeChangedArea();
    style(u8"float", u8"height: 45px");
    view.UpdateRendering();
    knownAreas += !document.View()->TakeChangedArea().IsAll();
    CHECK(knownAreas == 1u);
  }

  TEST_CASE("View: which layers there are is found again as that changes", "[UI][GPU]")
  {
    RepaintFixture fixture(300u, 200u);
    View view({300, 200});
    auto restore =
      MakeScopeExit([&, was = view.Document().GetSettings().UsesBoxLayout] { view.SetUsesBoxLayout(was); });
    view.SetUsesBoxLayout(true);
    view.LoadHTML(
      u8R"html(<!DOCTYPE html><style>body { margin: 4px } .at { position: absolute; width: 60px; height: 40px } #a { left: 20px; top: 20px; background: red; z-index: 1 } #b { left: 40px; top: 40px; background: lime; z-index: 2; will-change: transform } #c { left: 60px; top: 60px; background: blue } #group { height: 30px; background: silver } #in { left: 50px; top: 30px; background: gold; z-index: 5 } #scroller { overflow: auto; height: 40px; margin-top: 60px } #far { position: relative; left: 5px; height: 90px; width: 50px; background: teal }</style>
<p id=text>text</p><div id=group><div class=at id=in></div></div><div class=at id=a></div><div class=at id=b></div><div class=at id=c></div><div id=scroller><div id=far></div></div><div style="height: 300px"></div>)html");
    WaitForLoad(view);
    view.UpdateRendering();
    (void)fixture.Painted(view);
    auto &document = view.Document();
    const auto style = [&](utf8_stringview id, const char8_t *value)
    {
      document.GetElementById(id)->SetAttribute(u8"style", value);
    };
    const auto check = [&](const char *step)
    {
      INFO(step);
      view.UpdateRendering();
      const auto kept = fixture.Painted(view);
      document.View()->RepaintEntireView();
      view.UpdateRendering();
      const auto comparison = CompareImages(kept, fixture.Painted(view), 1u);
      INFO(comparison.PixelsOver << " pixels differ");
      CHECK(comparison.PixelsOver == 0u);
    };
    style(u8"a", u8"background: orange");
    check("a colour");
    style(u8"a", u8"z-index: 3");
    check("over another");
    style(u8"group", u8"opacity: 0.8");
    check("a group for what's in it");
    style(u8"group", u8"");
    check("none again");
    style(u8"b", u8"transform: translateX(30px)");
    check("a transform");
    style(u8"b", u8"transform: translateX(30px); opacity: 0.5");
    check("and an opacity");
    Downcast<web::CharacterData>(*document.GetElementById(u8"text")->FirstChild()).Data(u8"other");
    check("text by itself");
    document.GetElementById(u8"scroller")->SetScrollTop(20);
    check("scrolled");
    document.View()->SetScrollPosition({0, 15});
    check("the page scrolled");
    style(u8"in", u8"left: 90px");
    check("a box in another place");
    document.GetElementById(u8"c")->Remove();
    check("one's gone");
    style(u8"group", u8"transform: translateX(10px)");
    check("what's in it is placed by it");
    style(u8"text", u8"position: relative; left: 40px; z-index: 9; background: pink");
    check("another layer");
  }

  TEST_CASE("View: layers' filters look as what's painted with them does", "[UI][GPU]")
  {
    const auto [name, isLayers, style] = GENERATE(values<std::tuple<std::string, bool, utf8_string>>({
      {"blur", true, u8"filter: blur(4px)"},
      {"colours", true, u8"filter: invert(1) sepia(.5)"},
      {"shadow", true, u8"filter: drop-shadow(12px 9px 3px navy)"},
      {"moved", true, u8"filter: drop-shadow(12px 9px 0 navy); transform: translate(10px, 4px)"},
      {"faint", true, u8"filter: brightness(.5); opacity: .5"},
      {"a url", false, u8"filter: url(#f)"},
      {"masked", false, u8"filter: blur(2px); clip-path: circle(30px)"},
    }));
    INFO(name);
    RepaintFixture fixture(300u, 200u);
    View view({300, 200});
    auto restore =
      MakeScopeExit([&, was = view.Document().GetSettings().UsesBoxLayout] { view.SetUsesBoxLayout(was); });
    view.SetUsesBoxLayout(true);
    const auto paint = [&](const char8_t *around)
    {
      view.LoadHTML(u8"<!DOCTYPE html><body style='margin: 0; overflow: hidden'><svg width=0 height=0 "
                    u8"style='position: absolute'><filter "
                    u8"id=f><feOffset dx=9 dy=9 /></filter></svg><div style='"
                    + utf8_string(around)
                    + u8"'><div style='position: absolute; left: 60px; top: 50px; width: 90px; height: 60px; "
                      u8"background: orange; "
                    + style + u8"'><p style='width: 40px; height: 20px; background: teal'></p></div></div>");
      WaitForLoad(view);
      view.UpdateRendering();
      return fixture.Painted(view);
    };
    // What's in something that's blended has no layers, and over white that changes nothing.
    const auto painted = paint(u8"mix-blend-mode: multiply; width: 300px; height: 200px");
    CHECK(view.Document().View()->UpdateFragmentLayers()->Children().size() == 1);
    const auto layered = paint(u8"");
    const auto &layers = view.Document().View()->UpdateFragmentLayers()->Children();
    REQUIRE(layers.size() == 2);
    CHECK(layers[1]->Filters().empty() == !isLayers);
    const auto comparison = CompareImages(layered, painted, 6u);
    INFO(comparison.PixelsOver << " pixels differ, by up to " << comparison.LargestDifference);
    if (comparison.PixelsOver)
    {
      (void)SavePng(GoldenOutputDirectory() / ("filters." + name + ".layer.png"), layered);
      (void)SavePng(GoldenOutputDirectory() / ("filters." + name + ".painted.png"), painted);
    }
    CHECK(comparison.PixelsOver == 0u);
  }

  TEST_CASE("View: what starts or stops being faint is painted again", "[UI][GPU]")
  {
    static const auto fonts = View::AddFontDirectory(std::filesystem::path {KRYS_BOOEY_TESTS_FONTS_DIR});
    (void)fonts;
    RepaintFixture fixture(300u, 200u);
    View view({300, 200});
    auto restore =
      MakeScopeExit([&, was = view.Document().GetSettings().UsesBoxLayout] { view.SetUsesBoxLayout(was); });
    view.SetUsesBoxLayout(true);
    // What's in the first has a z-index over what's after it, unless it's faint.
    view.LoadHTML(
      u8"<!DOCTYPE html><style>body { margin: 0; font: 16px/20px 'Liberation Sans' } p { margin: 0 } div { "
      u8"width: 200px; height: 40px; background: gold }</style><div id=a><p style='position: relative; "
      u8"z-index: 2; top: 30px; width: 90px; background: teal'>over</p></div><div id=b style='position: "
      u8"relative; z-index: 1; width: 60px; background: pink'></div><p id=c style='margin-top: -10px'>some "
      u8"<b id=d>text</b> in a line</p><div id=e style='overflow: auto'><p style='height: 90px'>scrolled</p>"
      u8"</div>");
    WaitForLoad(view);
    view.UpdateRendering();
    (void)fixture.Painted(view);
    const auto check = [&](const char8_t *id, const utf8_string &style)
    {
      INFO(reinterpret_cast<const char *>(id) << " has " << reinterpret_cast<const char *>(style.c_str()));
      view.Document().GetElementById(id)->SetAttribute(u8"style", style);
      view.UpdateRendering();
      const auto kept = fixture.Painted(view);
      const auto comparison = CompareImages(kept, fixture.PaintedWithoutLayers(view), 2u);
      INFO(comparison.PixelsOver << " pixels differ, by up to " << comparison.LargestDifference);
      CHECK(comparison.PixelsOver == 0u);
    };
    for (const auto *opacity : {u8"; opacity: .4", u8"; opacity: 1"})
    {
      check(u8"a", utf8_string(u8"color: red") + opacity);
      check(u8"c", utf8_string(u8"margin-top: -10px") + opacity);
      check(u8"d", utf8_string(u8"color: red") + opacity);
      check(u8"e", utf8_string(u8"overflow: auto") + opacity);
    }
    for (const auto *index : {u8"3", u8"auto", u8"-1", u8"auto"})
    {
      check(u8"b", utf8_string(u8"position: relative; width: 60px; background: pink; z-index: ") + index);
    }
  }

  TEST_CASE("View: what changes in what's masked, or about its mask, is painted again", "[UI][GPU]")
  {
    RepaintFixture fixture(300u, 200u);
    View view({300, 200});
    auto restore =
      MakeScopeExit([&, was = view.Document().GetSettings().UsesBoxLayout] { view.SetUsesBoxLayout(was); });
    view.SetUsesBoxLayout(true);
    view.LoadHTML(
      u8"<!DOCTYPE html><style>body { margin: 0 } #m { position: absolute; left: 20px; top: 10px; "
      u8"width: 160px; height: 120px; background: gold } #w { width: 90px; height: 60px; "
      u8"background: teal; will-change: transform }</style><div id=m><p id=p>text</p><div "
      u8"id=w></div></div>");
    WaitForLoad(view);
    const auto set = [&](const char8_t *id, const char8_t *style, bool isMasked)
    {
      INFO(std::string(reinterpret_cast<const char *>(id))
           << " is " << reinterpret_cast<const char *>(style));
      view.Document().GetElementById(id)->SetAttribute(u8"style", style);
      view.UpdateRendering();
      const auto kept = fixture.Painted(view);
      const auto comparison = CompareImages(kept, fixture.PaintedWithoutLayers(view), 2u);
      INFO(comparison.PixelsOver << " pixels differ, by up to " << comparison.LargestDifference);
      CHECK(comparison.PixelsOver == 0u);
      const auto &layers = view.Document().View()->UpdateFragmentLayers()->Children();
      CHECK(std::ranges::any_of(layers, [](const auto &layer) { return layer->MaskLayer() != nullptr; })
            == isMasked);
    };
    set(u8"m", u8"mask: linear-gradient(90deg, black, transparent)", true);
    set(u8"p", u8"color: red; background: lime", true);
    set(u8"w", u8"background: navy", true);
    set(u8"w", u8"background: navy; transform: translate(30px, 20px)", true);
    set(u8"m", u8"mask: linear-gradient(transparent, black)", true);
    set(u8"m", u8"clip-path: inset(10px 20px)", true);
    set(u8"m", u8"clip-path: inset(10px 20px); mask: linear-gradient(transparent, black); height: 90px",
        true);
    set(u8"m", u8"", false);
    set(u8"m", u8"mask: linear-gradient(transparent, black)", true);
    // Nothing in it has a layer.
    set(u8"w", u8"will-change: auto", false);
  }

  TEST_CASE("View: what changes in what's filtered is painted again", "[UI][GPU]")
  {
    RepaintFixture fixture(300u, 200u);
    View view({300, 200});
    auto restore =
      MakeScopeExit([&, was = view.Document().GetSettings().UsesBoxLayout] { view.SetUsesBoxLayout(was); });
    view.SetUsesBoxLayout(true);
    view.LoadHTML(
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } div { position: absolute; width: 80px; height: 60px; background: silver } u { display: block; width: 30px; height: 20px; background: blue }</style><svg width=0 height=0 style="position: absolute"><filter id=f><feOffset dx=30 dy=20 /></filter></svg>
<div id=blurred style="left: 20px; top: 20px; filter: blur(5px)"><u id=in-blurred></u></div>
<div id=offset style="left: 130px; top: 10px; filter: url(#f)"><u id=in-offset></u></div>
<div id=masked style="left: 20px; top: 110px; filter: drop-shadow(20px 20px 0 red); clip-path: inset(-40px)"><u id=in-masked></u></div>
<div id=outer style="left: 170px; top: 110px; filter: drop-shadow(20px 10px 0 red)"><div id=inner style="left: 10px; top: 10px; width: 40px; height: 40px; filter: blur(2px)"><u id=in-inner></u></div></div>)html");
    WaitForLoad(view);
    view.UpdateRendering();
    auto last = fixture.Painted(view);
    const auto changes = std::to_array<Pair<utf8_string, utf8_string>>({
      {u8"in-blurred", u8"background: red"},
      {u8"in-offset", u8"background: red"},
      {u8"in-masked", u8"background: green"},
      {u8"in-inner", u8"background: red"},
      {u8"in-blurred", u8"width: 50px"},
      {u8"in-inner", u8"height: 30px"},
      {u8"blurred", u8"left: 20px; top: 20px; filter: blur(9px)"},
      {u8"blurred", u8"left: 20px; top: 20px; filter: blur(2px) invert(1)"},
      {u8"blurred", u8"left: 20px; top: 20px; filter: url(#f)"},
      {u8"blurred", u8"left: 20px; top: 20px; filter: none"},
      {u8"blurred", u8"left: 20px; top: 20px; filter: drop-shadow(30px 30px 0 navy)"},
      {u8"in-blurred", u8"background: lime"},
      {u8"outer", u8"left: 170px; top: 110px; filter: drop-shadow(-20px 10px 0 red)"},
      {u8"masked", u8"left: 20px; top: 110px; filter: drop-shadow(30px 10px 0 red); clip-path: inset(-40px)"},
      {u8"offset", u8"left: 130px; top: 10px; filter: none"},
    });
    for (const auto &[id, style] : changes)
    {
      INFO(reinterpret_cast<const char *>(id.c_str())
           << ": " << reinterpret_cast<const char *>(style.c_str()));
      view.Document().GetElementById(id)->SetAttribute(u8"style", style);
      view.UpdateRendering();
      const auto kept = fixture.Painted(view);
      view.Document().View()->RepaintEntireView();
      view.UpdateRendering();
      const auto fresh = fixture.Painted(view);
      const auto comparison = CompareImages(kept, fresh, 1u);
      INFO(comparison.PixelsOver << " pixels differ");
      CHECK(comparison.PixelsOver == 0u);
      CHECK(CompareImages(fresh, last, 1u).PixelsOver > 0u);
      last = fresh;
    }
  }

  TEST_CASE("View: layers' backdrops look as what's painted with them does", "[UI][GPU]")
  {
    const auto [name, page] = GENERATE(values<std::tuple<std::string, utf8_string>>({
      {"blur", u8"<div class=b></div>"},
      {"round", u8"<div class=b style='border-radius: 20px; background: rgb(255 255 0 / .3)'>on it</div>"},
      {"invert", u8"<div class=b style='backdrop-filter: invert(1)'></div>"},
      {"faint", u8"<div class=b style='backdrop-filter: invert(1); opacity: .5'></div>"},
      {"filtered", u8"<div class=b style='backdrop-filter: invert(1); filter: brightness(.5)'></div>"},
      {"in a group",
       u8"<div style='opacity: .6; position: absolute; left: 40px; top: 30px; width: 100px; height: 90px; "
       u8"background: teal'><div class=b style='backdrop-filter: invert(1); left: 20px'></div></div>"},
      {"in a root",
       u8"<div style='will-change: opacity; position: absolute; left: 40px; top: 30px; width: 70px; height: "
       u8"90px; background: teal'><div class=b style='backdrop-filter: invert(1); left: 20px'></div></div>"},
      {"in another", u8"<div class=b style='backdrop-filter: invert(1)'><div class=b style='backdrop-filter: "
                     u8"invert(1); left: 20px; top: 20px; width: 90px'></div></div>"},
      {"over another", u8"<div class=b style='backdrop-filter: invert(1)'></div><div class=b "
                       u8"style='backdrop-filter: blur(3px); left: 90px; top: 60px'></div>"},
      {"over a layer", u8"<div style='will-change: transform; position: absolute; left: 80px; top: 60px; "
                       u8"width: 60px; height: 40px; background: navy'></div><div class=b></div>"},
      {"clipped", u8"<div style='overflow: hidden; width: 110px; height: 80px'><div class=b style='position: "
                  u8"relative; backdrop-filter: invert(1)'></div></div>"},
    }));
    INFO(name);
    RepaintFixture fixture(300u, 200u);
    View view({300, 200});
    auto restore =
      MakeScopeExit([&, was = view.Document().GetSettings().UsesBoxLayout] { view.SetUsesBoxLayout(was); });
    view.SetUsesBoxLayout(true);
    view.LoadHTML(u8"<!DOCTYPE html><style>body { margin: 0; overflow: hidden; background: "
                  u8"repeating-linear-gradient(90deg, orange 0 20px, "
                  u8"white 20px 40px) } .b { position: absolute; left: 50px; top: 40px; width: 100px; "
                  u8"height: 70px; backdrop-filter: blur(4px) }</style>"
                  + page);
    WaitForLoad(view);
    view.UpdateRendering();
    const auto layered = fixture.Painted(view);
    CHECK(view.Document().View()->UpdateFragmentLayers()->Children().size() >= 2);
    // All of it, by itself, without layers.
    const auto painted = fixture.PaintedWithoutLayers(view);
    const auto comparison = CompareImages(layered, painted, 6u);
    INFO(comparison.PixelsOver << " pixels differ, by up to " << comparison.LargestDifference);
    if (comparison.PixelsOver)
    {
      (void)SavePng(GoldenOutputDirectory() / ("backdrops." + name + ".layer.png"), layered);
      (void)SavePng(GoldenOutputDirectory() / ("backdrops." + name + ".painted.png"), painted);
    }
    CHECK(comparison.PixelsOver == 0u);
  }

  TEST_CASE("View: what changes under a backdrop filter shows through it", "[UI][GPU]")
  {
    const auto isMasked = GENERATE(false, true);
    const auto countsAreas = GENERATE(true, false);
    RepaintFixture fixture(300u, 200u);
    View view({300, 200});
    auto restore =
      MakeScopeExit([&, was = view.Document().GetSettings().UsesBoxLayout] { view.SetUsesBoxLayout(was); });
    view.SetUsesBoxLayout(true);
    view.LoadHTML(
      u8"<!DOCTYPE html><style>body { margin: 0; overflow: hidden } div { position: absolute } u { display: "
      u8"block; width: 60px; height: 20px; background: orange } #glass { left: 20px; top: 10px; width: "
      u8"150px; height: 120px; backdrop-filter: blur(5px)"
      + utf8_string(isMasked ? u8"; clip-path: circle(60px)" : u8"")
      + u8" }</style><u id=under style='margin: 40px 0 0 50px'></u><u id=apart style='margin: 100px 0 0 "
        u8"200px'></u><div id=layer style='left: 90px; top: 80px; width: 40px; height: 40px; background: "
        u8"navy; will-change: transform'></div><div id=glass><u id=on-it></u></div>");
    WaitForLoad(view);
    view.UpdateRendering();
    auto last = fixture.Painted(view);
    (void)view.Document().View()->TakeChangedArea();
    const auto changes = std::to_array<Pair<utf8_string, utf8_string>>({
      {u8"under", u8"margin: 40px 0 0 50px; background: red"},
      {u8"apart", u8"margin: 100px 0 0 200px; background: red"},
      {u8"on-it", u8"background: red"},
      {u8"layer",
       u8"left: 90px; top: 80px; width: 40px; height: 40px; background: red; will-change: transform"},
      {u8"layer", u8"left: 90px; top: 80px; width: 40px; height: 40px; background: red; will-change: "
                  u8"transform; transform: translate(-9px, -9px)"},
      {u8"layer", u8"left: 90px; top: 80px; width: 40px; height: 40px; background: red; will-change: "
                  u8"transform; transform: translate(-40px, -30px)"},
      {u8"glass", u8"backdrop-filter: blur(1px)"},
      {u8"glass", u8"backdrop-filter: invert(1)"},
      {u8"glass", u8"backdrop-filter: none"},
      {u8"glass", u8""},
    });
    size_t knownAreas = 0;
    for (const auto &[id, style] : changes)
    {
      INFO(reinterpret_cast<const char *>(id.c_str())
           << ": " << reinterpret_cast<const char *>(style.c_str()));
      view.Document().GetElementById(id)->SetAttribute(u8"style", style);
      view.UpdateRendering();
      if (countsAreas)
      {
        knownAreas += !view.Document().View()->TakeChangedArea().IsAll();
        continue;
      }
      const auto kept = fixture.Painted(view);
      view.Document().View()->RepaintEntireView();
      view.UpdateRendering();
      const auto fresh = fixture.Painted(view);
      const auto comparison = CompareImages(kept, fresh, 1u);
      INFO(comparison.PixelsOver << " pixels differ");
      CHECK(comparison.PixelsOver == 0u);
      CHECK(CompareImages(fresh, last, 1u).PixelsOver > 0u);
      last = fresh;
    }
    CHECK((!countsAreas || knownAreas >= 5u));
  }

  TEST_CASE("View: only the backdrops that a change is under are painted again, and all of those are",
            "[UI][GPU]")
  {
    const auto [name, around] = GENERATE(values<Pair<std::string, utf8_string>>({
      {"on the page", u8""},
      {"in a group", u8"opacity: .8"},
      {"in a masked group", u8"clip-path: inset(0)"},
      {"in a layer", u8"will-change: transform"},
      {"in a scroller", u8"overflow: auto; scrollbar-width: none"},
    }));
    INFO(name);
    RepaintFixture fixture(300u, 200u);
    View view({300, 200});
    auto restore =
      MakeScopeExit([&, was = view.Document().GetSettings().UsesBoxLayout] { view.SetUsesBoxLayout(was); });
    view.SetUsesBoxLayout(true);
    view.LoadHTML(
      u8"<!DOCTYPE html><style>body { margin: 0; height: 900px } div { position: absolute } #around { left: "
      u8"0; top: 0; width: 280px; height: 190px } .glass { clip-path: circle(60px); backdrop-filter: "
      u8"blur(4px); width: 90px; height: 80px } #first { left: 20px; top: 20px } #second { left: 70px; top: "
      u8"40px } #third { left: 180px; top: 90px; backdrop-filter: invert(1) } .under { width: 30px; height: "
      u8"20px; background: orange }</style><div id=layer style='left: 200px; top: 10px; width: 20px; height: "
      u8"20px; background: navy; will-change: transform'></div><div class=under id=a style='left: 30px; "
      u8"top: 40px'></div><div id=around style='"
      + around
      + u8"'><div class=under id=b style='left: 200px; top: 110px'></div><div class=glass "
        u8"id=first></div><div "
        u8"class=glass id=second></div><div class=glass id=third></div></div>");
    WaitForLoad(view);
    view.UpdateRendering();
    (void)fixture.Painted(view);
    for (const auto &[id, style] : std::to_array<Pair<utf8_string, utf8_string>>({
           {u8"a", u8"left: 30px; top: 40px; background: red"},
           {u8"b", u8"left: 200px; top: 110px; background: blue"},
           {u8"a", u8"left: 120px; top: 60px; background: red"},
           {u8"b", u8"left: 90px; top: 50px; background: lime"},
           {u8"first", u8"backdrop-filter: invert(1)"},
           {u8"third", u8"left: 100px; top: 70px"},
           {u8"layer", u8"left: 200px; top: 10px; width: 20px; height: 20px; background: navy; will-change: "
                       u8"transform; transform: translate(-80px, 60px)"},
           {u8"second", u8"display: none"},
           {u8"a", u8"left: 230px; top: 5px; background: red"},
           {u8"second", u8""},
           {u8"third", u8"backdrop-filter: none"},
           {u8"around", around + u8"; background: rgb(0 90 0 / .3)"},
         }))
    {
      INFO(reinterpret_cast<const char *>(id.c_str())
           << ": " << reinterpret_cast<const char *>(style.c_str()));
      view.Document().GetElementById(id)->SetAttribute(u8"style", style);
      view.UpdateRendering();
      const auto kept = fixture.Painted(view);
      view.Document().View()->RepaintEntireView();
      view.UpdateRendering();
      const auto comparison = CompareImages(kept, fixture.Painted(view), 1u);
      INFO(comparison.PixelsOver << " pixels differ");
      CHECK(comparison.PixelsOver == 0u);
      // So that what's next is after a frame of which only some was painted.
      view.Document().GetElementById(u8"b")->SetAttribute(u8"class", u8"under " + id);
      view.UpdateRendering();
      (void)fixture.Painted(view);
    }
  }

  TEST_CASE("View: a canvas that the GPU draws is shown by a layer", "[UI][GPU][Canvas]")
  {
    const auto [name, isLayer, page] = GENERATE(values<std::tuple<std::string, bool, utf8_string>>({
      {"plain", true, u8"<canvas id=c width=100 height=60></canvas>"},
      {"in the flow", true,
       u8"<p>before</p><canvas id=c width=100 height=60></canvas> text beside it<p>after</p>"},
      {"fitted", true,
       u8"<canvas id=c width=100 height=60 style='width: 120px; height: 120px; border: 5px solid navy; "
       u8"padding: 4px; object-fit: contain'></canvas>"},
      {"cut", true,
       u8"<canvas id=c width=100 height=60 style='width: 60px; height: 60px; object-fit: cover'></canvas>"},
      {"round", true, u8"<canvas id=c width=100 height=60 style='border-radius: 20px'></canvas>"},
      {"pixelated", true,
       u8"<canvas id=c width=100 height=60 style='width: 200px; height: 120px; image-rendering: "
       u8"pixelated'></canvas>"},
      {"under text", true,
       u8"<canvas id=c width=100 height=60></canvas><b style='position: absolute; left: 30px; top: 20px; "
       u8"background: rgb(255 255 255 / .5)'>over it</b>"},
      {"faint", true,
       u8"<canvas id=c width=100 height=60 style='opacity: .5; will-change: transform'></canvas>"},
      {"in a clip", true,
       u8"<div style='overflow: hidden; width: 70px; height: 40px'><canvas id=c width=100 "
       u8"height=60></canvas></div>"},
      {"in a mask", true,
       u8"<div style='mask-image: linear-gradient(black, transparent)'><canvas id=c width=100 "
       u8"height=60></canvas></div>"},
      {"in a round clip in a faded box", true,
       u8"<div style='opacity: .5'><p>before</p><div style='overflow: hidden; border: 3px solid; "
       u8"border-radius: 9px; width: 70px; height: 40px'><canvas id=c width=100 height=60></canvas></div> "
       u8"after</div>"},
      {"in a scroller", true,
       u8"<div style='overflow: auto; width: 90px; height: 70px'><canvas id=c width=100 "
       u8"height=60></canvas><p style='height: 90px'>after</p></div>"},
      {"in a blended box", false,
       u8"<div style='mix-blend-mode: multiply'><canvas id=c width=100 height=60></canvas></div>"},
      {"hidden", false, u8"<canvas id=c width=100 height=60 style='visibility: hidden'></canvas>"},
    }));
    INFO(name);
    static const auto fonts = View::AddFontDirectory(std::filesystem::path {KRYS_BOOEY_TESTS_FONTS_DIR});
    (void)fonts;
    RepaintFixture fixture(300u, 200u);
    View view({300, 200});
    view.SetDevice(fixture.Device());
    auto restore =
      MakeScopeExit([&, was = view.Document().GetSettings().UsesBoxLayout] { view.SetUsesBoxLayout(was); });
    view.SetUsesBoxLayout(true);
    view.LoadHTML(
      u8"<!DOCTYPE html><style>body { margin: 0; font: 16px/20px 'Liberation Sans' } p { margin: 0 }</style>"
      + page);
    WaitForLoad(view);
    auto canvas = view.Document().GetElementById(u8"c");
    auto &element = Downcast<web::HTMLCanvasElement>(*canvas);
    const auto made = element.GetContext(u8"2d");
    auto *context = DynamicDowncast<web::html::CanvasRenderingContext2D>(made.get());
    REQUIRE(context);
    context->SetFillStyle(web::DOMString(u8"red"));
    context->FillRect(0, 0, 50, 60);
    context->SetFillStyle(web::DOMString(u8"rgba(0, 0, 255, 0.5)"));
    context->FillRect(40, 20, 60, 40);
    const auto check = [&]
    {
      view.UpdateRendering();
      const auto painted = fixture.Painted(view);
      const auto comparison = CompareImages(painted, fixture.PaintedWithoutLayers(view), 6u);
      INFO(comparison.PixelsOver << " pixels differ, by up to " << comparison.LargestDifference);
      CHECK(comparison.PixelsOver == 0u);
      return painted;
    };
    const auto first = check();
    size_t canvases = 0;
    const auto count = [&](this auto &self, const web::GraphicsLayer &layer) -> void
    {
      canvases += !layer.DrawsContent() && !layer.ContentsRect().IsEmpty();
      for (const auto &child : layer.Children())
      {
        self(*child);
      }
    };
    count(*view.Document().View()->UpdateFragmentLayers());
    CHECK(canvases == (isLayer ? 1u : 0u));

    // What's drawn on it is shown, without painting where a layer shows it.
    context->SetFillStyle(web::DOMString(u8"lime"));
    context->FillRect(10, 10, 30, 30);
    view.UpdateRendering();
    CHECK(view.Document().View()->ShowDrawn(element) == isLayer);
    const auto second = check();
    CHECK((CompareImages(second, first, 6u).PixelsOver > 0u) == (name != "hidden"));

    // As is it in another size, and moved.
    element.SetAttribute(u8"style", u8"margin-left: 40px; width: 80px; height: 70px");
    const auto third = check();
    CHECK(CompareImages(third, second, 6u).PixelsOver > 0u);
    context->FillRect(0, 0, 100, 60);
    CHECK(CompareImages(check(), third, 6u).PixelsOver > 0u);
  }

  namespace
  {
    /// @brief Checks that the page with @p extra at its start paints alike from its layers and without as
    /// it's scrolled and changed, and, if @p scrolls, that scrolling it does no more than move them.
    void CheckScrollingPage(const std::string &name, bool scrolls, const utf8_string &extra, float scale)
    {
      static const auto fonts = View::AddFontDirectory(std::filesystem::path {KRYS_BOOEY_TESTS_FONTS_DIR});
      (void)fonts;
      INFO(name << " at " << scale);
      RepaintFixture fixture(static_cast<uint32>(300 * scale), static_cast<uint32>(200 * scale));
      View view({static_cast<int32>(300 * scale), static_cast<int32>(200 * scale)});
      view.SetDeviceScaleFactor(scale);
      auto restore =
        MakeScopeExit([&, was = view.Document().GetSettings().UsesBoxLayout] { view.SetUsesBoxLayout(was); });
      view.SetUsesBoxLayout(true);
      utf8_string page = u8"<!DOCTYPE html><style>body { margin: 0; font: 16px/20px 'Liberation Sans' } p { "
                         u8"margin: 4px }</style>"
                         + extra;
      for (auto line = 0; line < 120; ++line)
      {
        page += u8"<p id=l" + utf8_string(1, static_cast<char8_t>(u8'a' + line % 26))
                + (line < 26 ? u8"" : u8"x") + u8">A line of the page, long enough to go on</p>";
      }
      view.LoadHTML(page);
      WaitForLoad(view);
      if (const auto dialog =
            DynamicDowncast<web::HTMLDialogElement>(view.Document().GetElementById(u8"top")))
      {
        CHECK(!dialog->ShowModal().HasException());
      }
      view.UpdateRendering();
      (void)fixture.Painted(view);
      auto &document = view.Document();
      const auto check = [&](const std::string &step)
      {
        INFO(step);
        view.UpdateRendering();
        const auto kept = fixture.Painted(view);
        const auto comparison = CompareImages(kept, fixture.PaintedWithoutLayers(view), 2u);
        INFO(comparison.PixelsOver << " pixels differ, by up to " << comparison.LargestDifference);
        if (comparison.PixelsOver)
        {
          (void)SavePng(GoldenOutputDirectory() / ("page-scroll." + name + ".png"), kept);
        }

        CHECK(comparison.PixelsOver == 0u);
      };

      check("first");
      // By little, by more than what's kept, back, and to the end.
      for (const auto y : {8, 60, 190, 900, 1'700, 1'650, 300, 0, 100'000, 40})
      {
        document.View()->SetScrollPosition({y % 3 ? 0 : y / 3, y});
        check("scrolled to " + std::to_string(y));
      }
      if (name == "plain" && scale != 1)
      {
        // By half a pixel of the device it's as sharp, so the same as a pixel further on but for that.
        const auto scrolledTo = [&](int32 y)
        {
          document.View()->SetScrollPosition({0, y});
          view.UpdateRendering();
          return fixture.Painted(view);
        };
        const auto between = scrolledTo(7);
        const auto whole = scrolledTo(8);
        size_t different = 0;
        for (uint32 y = 0; y + 1 < whole.Height; ++y)
        {
          // Beside the scrollbar.
          for (uint32 x = 0; x < 390; ++x)
          {
            different += whole.Pixels[y * whole.Width + x] != between.Pixels[(y + 1) * whole.Width + x];
          }
        }
        CHECK(different == 0u);
      }
      const auto style = [&](utf8_stringview id, const char8_t *value)
      {
        document.GetElementById(id)->SetAttribute(u8"style", value);
      };
      style(u8"lc", u8"color: red");
      check("a colour");
      style(u8"lc", u8"color: red; height: 60px");
      check("a height");
      // What's out of the view changes, and is scrolled to.
      style(u8"lz", u8"color: blue; background: silver");
      check("something further down");
      document.View()->SetScrollPosition({0, 500});
      check("scrolled to that");
      // Under the scrollbar too, if it's wide, which then goes out of the way.
      style(u8"lm", u8"background: lime; width: 900px");
      check("something wide");
      document.View()->SetScrollPosition({60, 500});
      check("scrolled to its side");
      // Out of the view, moving all that's after it, and then scrolled to.
      document.View()->SetScrollPosition({0, 1'000});
      check("scrolled further");
      document.View()->SetScrollPosition({0, 0});
      check("scrolled back up");
      // Both in a frame, in either order, with what's asked for in between.
      style(u8"lc", u8"color: green; height: 60px");
      document.View()->SetScrollPosition({0, 30});
      check("a colour, then scrolled");
      document.View()->SetScrollPosition({0, 70});
      style(u8"lc", u8"color: red; height: 90px");
      check("scrolled, then a height");
      style(u8"lc", u8"color: blue; height: 90px; background: gold");
      (void)document.GetElementById(u8"lc")->GetBoundingClientRect();
      document.View()->SetScrollPosition({0, 20});
      (void)document.GetElementById(u8"lc")->GetBoundingClientRect();
      style(u8"lc", u8"color: blue; height: 20px; background: teal");
      (void)document.GetElementById(u8"lc")->GetBoundingClientRect();
      document.View()->SetScrollPosition({0, 50});
      style(u8"ld", u8"background: pink");
      check("changed and scrolled twice");
      document.View()->SetScrollPosition({0, 0});
      check("scrolled back up again");
      style(u8"lz", u8"height: 90px; background: silver");
      check("a height further down");
      document.View()->SetScrollPosition({0, 1'040});
      check("scrolled to what that moved");
      document.View()->SetScrollPosition({0, 500});
      check("scrolled back");
      // Both in a frame, in either order, with what's asked for in between.
      style(u8"lx", u8"background: gold");
      document.View()->SetScrollPosition({0, 520});
      check("changed, then scrolled");
      document.View()->SetScrollPosition({0, 480});
      (void)document.GetElementById(u8"lx")->GetBoundingClientRect();
      style(u8"lx", u8"background: lime");
      (void)document.GetElementById(u8"lx")->GetBoundingClientRect();
      document.View()->SetScrollPosition({0, 530});
      check("scrolled, changed and scrolled");
      if (name == "with a layer")
      {
        document.View()->SetScrollPosition({0, 30});
        check("back to the layer");
        style(u8"own", u8"position: absolute; left: 60px; top: 90px; width: 90px; height: 60px; background: "
                       u8"orange; opacity: .5; will-change: transform; transform: translate(10px, 20px)");
        check("the layer moved");
      }

      // Scrolling by a little paints none of it.
      document.View()->SetScrollPosition({0, 100});
      check("to 100");
      (void)document.View()->TakeChangedArea();
      document.View()->SetScrollPosition({0, 110});
      view.UpdateRendering();
      const auto area = document.View()->TakeChangedArea();
      CHECK(area.IsAll() == !scrolls);
      CHECK(area.ChangedLayers().size() == (scrolls ? 1u : 0u));
      // The layers haven't been told of that.
      document.View()->RepaintEntireView();
      check("to 110");

      // Something that stays in the view from now on, and a page that no longer scrolls and does again.
      style(u8"lf", u8"height: 90px; background: linear-gradient(red, blue) fixed");
      check("a fixed background");
      document.View()->SetScrollPosition({0, 150});
      check("scrolled under that");
      document.Body()->SetAttribute(u8"style", u8"display: none");
      check("nothing to scroll");
      document.Body()->SetAttribute(u8"style", u8"");
      check("something to scroll again");
    }
  }

  TEST_CASE("View: scrolling the page moves its layer", "[UI][GPU]")
  {
    const auto [name, scrolls, extra] = GENERATE(values<std::tuple<std::string, bool, utf8_string>>({
      {"plain", true, u8""},
      {"with a layer", true,
       u8"<div id=own style='position: absolute; left: 61px; top: 91px; width: 91px; height: 60px; "
       u8"background: orange; opacity: .8; will-change: transform'></div><b style='position: absolute; left: "
       u8"100px; top: 130px; background: rgb(255 0 0 / .4)'>over it</b>"},
      {"with a background", true,
       u8"<style>html { background: linear-gradient(gold, teal) } body { background: rgb(255 255 255 / .5) "
       u8"}</style>"},
      {"wide", true,
       u8"<div style='width: 900px; height: 20px; background: linear-gradient(90deg, red, blue)'></div>"},
      {"with a scroller", true,
       u8"<div id=inner style='width: 150px; height: 60px; overflow: auto'><p style='height: 200px'>in "
       u8"it</p></div>"},
      {"with a backdrop filter", true,
       u8"<div style='position: absolute; left: 30px; top: 50px; width: 120px; height: 90px; "
       u8"backdrop-filter: invert(1)'></div>"},
    }));
    // At the larger one, scrolling isn't always by whole pixels of the device.
    CheckScrollingPage(name, scrolls, extra, GENERATE(1.f, 1.5f));
  }

  TEST_CASE("View: scrolling the page leaves what's fixed where it is", "[UI][GPU]")
  {
    const auto [name, scrolls, extra] = GENERATE(values<std::tuple<std::string, bool, utf8_string>>({
      {"fixed", true,
       u8"<div style='position: fixed; left: 10px; top: 10px; width: 40px; height: 40px; background: "
       u8"red'></div>"},
      {"fixed and turned", true,
       u8"<div style='position: fixed; left: 20px; top: 30px; width: 60px; height: 40px; background: red; "
       u8"transform: rotate(90deg); opacity: .6'><b style='position: absolute; top: 20px; width: 30px; "
       u8"height: 10px; background: "
       u8"lime'></b></div>"},
      {"fixed under and over others", true,
       u8"<div style='position: fixed; left: 10px; top: 20px; width: 80px; height: 90px; background: red; "
       u8"z-index: "
       u8"1'></div><div style='position: absolute; left: 40px; top: 60px; width: 90px; height: 50px; "
       u8"background: "
       u8"rgb(0 0 255 / .5); z-index: 2'></div><div style='position: fixed; left: 60px; bottom: 9px; width: "
       u8"80px; "
       u8"height: 40px; background: gold; z-index: -1'></div>"},
      {"fixed background and layers under scrollbars", true,
       u8"<div style='width: 900px; height: 30px; background: linear-gradient(red, blue) fixed'></div><div "
       u8"style='position: "
       u8"absolute; left: 230px; top: 120px; width: 90px; height: 90px; background: green; will-change: "
       u8"transform'></div><div "
       u8"style='position: fixed; left: 10px; bottom: -20px; width: 60px; height: 40px; background: "
       u8"gold'></div>"},
      {"fixed in a group", true,
       u8"<div style='opacity: .5; background: silver'>a group<div style='position: fixed; left: 30px; top: "
       u8"40px; "
       u8"width: 60px; height: 60px; background: green'></div></div>"},
      {"fixed in a masked group", true,
       u8"<div style='mask: linear-gradient(black, black); height: 90px; background: silver'>a group<div "
       u8"style='position: fixed; left: 30px; top: 40px; width: 60px; height: 60px; background: "
       u8"green'></div></div>"},
      {"fixed in a scroller", true,
       u8"<div style='width: 150px; height: 60px; overflow: auto'><p style='height: 200px'>in it</p><div "
       u8"style='position: fixed; left: 30px; top: 40px; width: 60px; height: 60px; background: "
       u8"green'></div></div>"},
      {"sticky", true,
       u8"<div style='position: sticky; top: 0; width: 80px; height: 30px; background: red'></div>"},
      {"fixed by an anchor on the page", true,
       u8"<div style='width: 60px; height: 30px; background: gold; anchor-name: --a'></div><div "
       u8"style='position: fixed; position-anchor: --a; left: anchor(right); top: anchor(bottom); width: "
       u8"50px; "
       u8"height: 20px; background: green'></div>"},
      {"by a sticky anchor", true,
       u8"<div style='position: sticky; top: 5px; width: 60px; height: 30px; background: gold; anchor-name: "
       u8"--a'></div><div style='position: absolute; position-anchor: --a; position-area: bottom right; "
       u8"width: "
       u8"50px; height: 20px; background: green'></div>"},
      {"layers that move", true,
       u8"<style>p:nth-of-type(3n) { position: relative; left: 9px; background: rgb(0 128 0 / .3) } "
       u8"p:nth-of-type(4n)::after { "
       u8"content: 'out'; position: absolute; left: 150px; top: -30px; background: pink } "
       u8"p:nth-of-type(5n)::before { content: "
       u8"'own'; will-change: transform; display: inline-block; background: aqua } p:nth-of-type(7n) { "
       u8"position: sticky; "
       u8"bottom: 4px; background: gold }</style>"},
      {"sticky headers", true,
       u8"<style>h4 { position: sticky; top: 5px; margin: 0; height: 20px; width: 120px; background: rgb(0 0 "
       u8"255 / .6) } "
       u8"section { height: 90px; border: 2px solid "
       u8"}</style><section><h4>one</h4></section><section><h4>two</h4><p "
       u8"style='position: relative; background: pink; width: 60px'>over</p></section><section><h4 "
       u8"style='top: auto; "
       u8"bottom: 4px; transform: scale(.5)'></h4></section>"},
      {"sticky in sticky", true,
       u8"<div style='position: sticky; top: 4px; height: 90px; width: 140px; background: silver'><div "
       u8"style='position: "
       u8"sticky; top: 30px; height: 20px; background: green'></div></div>"},
      {"sticky on a line", true,
       u8"<p>some <b style='position: sticky; top: 9px; background: lime'>stuck</b> text</p>"},
      {"sticky in a masked group", true,
       u8"<div style='mask: linear-gradient(black, black); height: 190px; background: silver'>a group<div "
       u8"style='position: sticky; top: 3px; width: 60px; height: 30px; background: green'></div></div>"},
      {"fixed background", true,
       u8"<div style='width: 200px; height: 400px; background: linear-gradient(red, blue) fixed'></div>"},
      {"fixed background on the canvas", true,
       u8"<style>html { background: linear-gradient(red, blue) fixed }</style>"},
      {"fixed backgrounds in layers", true,
       u8"<style>.b { width: 90px; height: 70px; background: linear-gradient(red, blue) fixed }</style><div "
       u8"class=b style='will-change: transform'></div><div class=b style='position: sticky; top: "
       u8"5px'></div><div class=b style='position: fixed; left: 150px; top: 60px'></div><div class=b "
       u8"style='transform: rotate(9deg)'></div>"},
      {"fixed backgrounds in groups and scrollers", true,
       u8"<style>.b { width: 90px; height: 170px; background: linear-gradient(red, blue) fixed }</style><div "
       u8"style='opacity: .5'><div class=b></div></div><div style='height: 60px; overflow: auto'><div "
       u8"class=b></div></div>"},
      {"fixed before", true,
       u8"<style>#l::before { content: 'x'; position: fixed; left: 200px; top: 50px; width: 40px; height: "
       u8"40px; "
       u8"background: red }</style><div id=l></div>"},
      {"fixed background before", true,
       u8"<style>#l::before { content: ''; display: block; width: 200px; height: 400px; background: "
       u8"linear-gradient(red, blue) fixed }</style><div id=l></div>"},
      {"fixed first letter", true,
       u8"<style>#l { height: 90px; font-size: 60px; line-height: 90px } #l::first-letter { background: "
       u8"linear-gradient(red, blue) fixed }</style><div id=l>Letter</div>"},
      {"modal", true, u8"<dialog open style='position: fixed'>a dialog</dialog>"},
      {"top modal", true,
       u8"<dialog id=top>a dialog <b style='position: relative; background: lime'>in it</b></dialog>"},
      {"top modal with layers", true,
       u8"<style>#top::backdrop { background: rgb(0 0 255 / .3) }</style><dialog id=top style='overflow: "
       u8"auto; height: "
       u8"60px; border-radius: 9px'><p style='height: 200px'>a dialog</p></dialog><div style='position: "
       u8"fixed; left: "
       u8"9px; top: 9px; width: 90px; height: 90px; background: gold'></div>"},
      {"top modal on the page", true,
       u8"<dialog id=top style='position: absolute; top: 90px; margin: 0'>a dialog</dialog>"},
    }));
    // At the larger one, scrolling isn't always by whole pixels of the device.
    CheckScrollingPage(name, scrolls, extra, name == "fixed" || name == "sticky" ? 1.5f : 1.f);
  }

  TEST_CASE("View: scrolling a box that nothing overlaps moves its layer", "[UI][GPU]")
  {
    static const auto fonts = View::AddFontDirectory(std::filesystem::path {KRYS_BOOEY_TESTS_FONTS_DIR});
    (void)fonts;
    // The scroller is in what's between, or is given what's before it as its style.
    const auto [name, isLayered, style, before,
                after] = GENERATE(values<std::tuple<std::string, bool, utf8_string, utf8_string,
                                                    utf8_string>>({
      {"in the flow", true, u8"", u8"<p>before it</p>", u8"<p>after it</p>"},
      {"rounded", true, u8"border-radius: 12px; border: 3px solid", u8"", u8""},
      {"floated", true, u8"float: left", u8"<p>before it</p>", u8"<p>beside it</p>"},
      {"a flex item", true, u8"flex: none", u8"<div style='display: flex'><p>first</p>",
       u8"<p>last</p></div>"},
      {"in a flex item", true, u8"", u8"<div style='display: flex'><p>first</p><div>", u8"</div></div>"},
      {"positioned", true, u8"position: absolute; left: 41px; top: 31px; z-index: 1",
       u8"<p>under it, with a line that goes on to the end</p>", u8"<p>more under it</p>"},
      {"with a layer", true, u8"will-change: transform; transform: translate(4px, 6px)", u8"<p>before</p>",
       u8""},
      {"beside a layer", true, u8"",
       u8"<div style='width: 40px; height: 20px; background: red; will-change: transform'></div>",
       u8"<p>after</p>"},
      {"under a layer", true, u8"", u8"",
       u8"<div style='position: relative; top: -30px; left: 20px; width: 50px; height: 40px; background: "
       u8"rgb(0 128 0 / .5)'></div>"},
      {"on a page that scrolls", true, u8"", u8"<p>before</p>", u8"<p style='height: 600px'>after</p>"},
      {"in one", true, u8"",
       u8"<div id=outer style='width: 200px; height: 130px; overflow: auto'><p>before</p>",
       u8"<p style='height: 200px'>after</p></div>"},
      {"right to left", true, u8"direction: rtl", u8"<p>before</p>", u8"<p>after</p>"},
      {"at a fraction", true, u8"margin: 3.3px 5.7px", u8"<p>before</p>", u8"<p>after</p>"},
      {"with layers in it", true, u8"",
       u8"<style>#lb, #ld, #lf { position: relative; left: 8px; background: rgb(255 0 0 / .3) } #lf { "
       u8"z-index: 2 }</style><p>before</p>",
       u8"<p>after</p>"},
      {"with layers under it", true, u8"",
       u8"<style>#lb, #ld { position: relative; z-index: -1; background: lime } #lc { will-change: "
       u8"transform; background: aqua }</style>",
       u8"<p style='position: relative; top: -30px; width: 90px; background: rgb(0 0 255 / .4)'>over</p>"},
      {"with one that stays", true, u8"",
       u8"<style>#lb { position: absolute; left: 90px; top: 40px; background: pink } #ld { position: "
       u8"relative; background: gold }</style>",
       u8""},
      {"a stacking context with layers", true, u8"position: relative; z-index: 0",
       u8"<style>#lb { position: absolute; left: 90px; top: 40px; background: pink } #ld { position: "
       u8"relative; z-index: -1; background: gold }</style>",
       u8""},
      {"in one with layers", true, u8"",
       u8"<style>#lb, #lt { position: relative; background: pink }</style><div id=outer style='width: "
       u8"200px; height: 130px; overflow: auto'><p id=lt>before</p>",
       u8"<p style='height: 200px'>after</p></div>"},
      {"with a group that reaches out", false, u8"",
       u8"<style>#lb { opacity: .5; background: lime } #lb::after { content: 'out'; position: absolute; "
       u8"left: 140px; top: 60px; width: 60px; height: 50px; background: green }</style>",
       u8""},
      {"with sticky boxes", true, u8"",
       u8"<style>#lb, #lf { position: sticky; top: 4px; background: rgb(0 0 255 / .5) } #lg { position: "
       u8"sticky; left: 9px; width: 40px; background: lime }</style>",
       u8""},
      {"in one with sticky boxes", true, u8"position: relative",
       u8"<style>#lb, #lt { position: sticky; top: 6px; background: pink }</style><div id=outer "
       u8"style='width: 200px; height: 130px; overflow: auto'><p id=lt>before</p>",
       u8"<p style='height: 200px'>after</p></div>"},
      {"on a line", true, u8"display: inline-block", u8"<p>before</p><span style='background: pink'>on it ",
       u8" and</span> more that wraps on to another line<p>after</p>"},
      {"on a line with layers", true, u8"display: inline-block; border: 2px solid",
       u8"<style>#lb, #ld { position: relative; left: 8px; background: rgb(255 0 0 / .3) } #lf { position: "
       u8"sticky; "
       u8"top: 3px; background: lime }</style>on it ",
       u8" and more"},
      {"in a box on a line", true, u8"",
       u8"on it <div style='display: inline-block; border: 2px solid; padding: 3px'><p>before</p>",
       u8"<p>after</p></div> and more"},
      {"on a line in what clips", true, u8"display: inline-block",
       u8"<div id=clip style='width: 150px; height: 80px; overflow: hidden'>on <br>",
       u8" and more<p style='height: 60px'>after</p></div>"},
      {"on a line in a positioned one", false, u8"display: inline-block",
       u8"<span style='position: relative; left: 5px; background: pink'>on it ", u8" and</span> more"},
      {"on a line under text", false, u8"display: inline-block", u8"on it ",
       u8"<span style='margin-left: -50px'>over it</span>"},
      {"on a line in an outline", false, u8"display: inline-block",
       u8"<span style='outline: 4px solid red'>on it ", u8" and</span> more"},
      {"in columns", true, u8"width: auto",
       u8"<div style='columns: 2; column-gap: 10px; column-rule: 2px solid red'><p style='height: "
       u8"70px'>before</p>",
       u8"<p style='height: 40px'>after</p></div>"},
      {"in columns with layers", true, u8"width: auto; position: relative",
       u8"<style>#lb, #ld { position: relative; left: 8px; background: rgb(255 0 0 / .3) }</style><div "
       u8"style='columns: 2; column-gap: 10px'><p style='height: 90px'>before</p>",
       u8"<p style='height: 40px'>after</p></div>"},
      {"overlapped by a box", false, u8"", u8"",
       u8"<div style='margin-top: -20px; height: 30px; width: 60px; background: blue'></div>"},
      {"overlapped by text", false, u8"", u8"", u8"<p style='margin-top: -20px'>over it</p>"},
      {"overlapped by a float", false, u8"", u8"",
       u8"<div style='float: left; margin-top: -20px; width: 60px; height: 30px; background: pink'></div>"},
      {"in what clips and has layers", true, u8"",
       u8"<style>#lb, #ld { position: relative; left: 8px; background: rgb(255 0 0 / .3) } #lc { "
       u8"will-change: transform; background: aqua }</style><div id=clip style='width: 130px; height: "
       u8"80px; overflow: hidden; border: 4px solid'>",
       u8"<p style='height: 60px'>more</p></div><p>after</p>"},
      {"in what clips to round corners", true, u8"",
       u8"<style>#lb, #ld { position: relative; left: 8px; background: rgb(255 0 0 / .3) } #lc { "
       u8"will-change: "
       u8"transform; background: aqua }</style><div id=clip style='width: 130px; height: 80px; overflow: "
       u8"hidden; "
       u8"border: 4px solid; border-radius: 16px'>",
       u8"<p style='height: 60px'>more</p></div><p>after</p>"},
      {"in what clips in what clips", true, u8"",
       u8"<div style='width: 140px; height: 85px; overflow: hidden; background: silver'><div id=clip "
       u8"style='margin: 5px; width: 300px; height: 100px; overflow: hidden'><p>before</p>",
       u8"<p style='height: 60px'>more</p></div></div>"},
      {"in a layer that clips", true, u8"",
       u8"<div id=clip style='position: absolute; left: 30px; top: 20px; width: 130px; height: 80px; "
       u8"overflow: "
       u8"hidden; border: 3px solid'><p>before</p>",
       u8"<p style='height: 60px'>more</p></div>"},
      {"a scroller in an overlapped one", true, u8"",
       u8"<div id=clip style='width: 150px; height: 90px; overflow: auto'><p>before</p>",
       u8"<p style='height: 90px'>more</p></div><div style='margin-top: -12px; height: 30px; width: 60px; "
       u8"background: blue'></div>"},
      {"positioned in what clips", true, u8"position: relative",
       u8"<div id=clip style='width: 120px; height: 70px; overflow: hidden'>", u8"</div>"},
      {"positioned in what clips and has layers", true, u8"position: relative; left: 6px",
       u8"<style>#lb, #ld { position: relative; left: 8px; background: rgb(255 0 0 / .3) } #lc { "
       u8"will-change: "
       u8"transform; background: aqua } #lf { position: sticky; top: 3px; background: pink }</style><div "
       u8"id=clip "
       u8"style='width: 130px; height: 80px; overflow: hidden; border: 4px solid'><p>before</p>",
       u8"<p style='height: 60px'>more</p></div><p>after</p>"},
      {"below a positioned box in what clips", true, u8"",
       u8"<style>#lb { position: relative; background: lime }</style><div id=clip style='width: 130px; "
       u8"height: "
       u8"80px; overflow: hidden'><div style='position: relative; z-index: 1; left: 9px'><div "
       u8"style='width: 100px; "
       u8"height: 60px; overflow: hidden; position: relative'>",
       u8"</div></div><p style='height: 60px'>more</p></div>"},
      {"below a faded box in what clips", true, u8"",
       u8"<div id=clip style='width: 130px; height: 80px; overflow: hidden'><div style='opacity: .5'>",
       u8"</div><p style='height: 60px'>more</p></div>"},
      {"positioned out of what clips", true, u8"position: absolute; left: 60px; top: 30px",
       u8"<style>#lb { position: relative; background: lime }</style><div id=clip style='width: 90px; "
       u8"height: 50px; "
       u8"overflow: hidden; background: silver'><p>before</p>",
       u8"<p style='height: 90px'>more</p></div>"},
      {"in what clips under a box", false, u8"",
       u8"<div style='width: 120px; height: 70px; overflow: hidden'>",
       u8"</div><div style='margin-top: -20px; height: 30px; width: 60px; background: blue'></div>"},
      {"in what clips", true, u8"", u8"<div id=clip style='width: 120px; height: 70px; overflow: hidden'>",
       u8"</div>"},
      {"with an outline around it", true, u8"outline: 3px solid red; outline-offset: 2px", u8"<p>before</p>",
       u8"<p>after</p>"},
      {"with an outline in it", false, u8"outline: 3px solid red; outline-offset: -6px", u8"<p>before</p>",
       u8"<p>after</p>"},
      {"with columns in it", true, u8"columns: 2; column-gap: 8px", u8"<p>before</p>", u8"<p>after</p>"},
      {"with rules between its columns", false, u8"columns: 2; column-rule: 2px solid red", u8"<p>before</p>",
       u8"<p>after</p>"},
      {"cut by a clip", true, u8"position: absolute; clip: rect(5px, 130px, 70px, 8px)", u8"<p>under it</p>",
       u8""},
      {"in what a clip cuts", true, u8"",
       u8"<div style='position: absolute; left: 20px; top: 8px; clip: rect(5px, 130px, 90px, 8px); "
       u8"background: pink'><p>before</p>",
       u8"<p>after</p></div>"},
      {"in a masked box", true, u8"",
       u8"<div style='mask: linear-gradient(black, transparent); background: pink; padding: "
       u8"5px'><p>before</p>",
       u8"<p>after</p></div>"},
      {"in a masked box that's faded and moved", true, u8"",
       u8"<style>#lb { position: relative; background: lime }</style><div style='mask: "
       u8"linear-gradient(90deg, "
       u8"black, transparent); opacity: .7; transform: translate(8px, 4px); background: pink'>",
       u8"<p>after</p></div>"},
      {"in a clip path", true, u8"",
       u8"<div style='clip-path: inset(6px 20px 10px 4px); background: pink; padding: 5px'><p>before</p>",
       u8"<p>after</p></div>"},
      {"in an SVG clip path", true, u8"",
       u8"<svg width=0 height=0 style='position: absolute'><clipPath id=path "
       u8"clipPathUnits=objectBoundingBox><rect width=.5 height=.6 /><text x=.5 y=.5 "
       u8"font-size=.3>o</text></clipPath></svg><div style='clip-path: url(#path); background: pink'>",
       u8"</div>"},
      {"masked", true, u8"opacity: .99; mask: linear-gradient(black, black)", u8"", u8""},
      {"faded", true, u8"opacity: .5", u8"<p>before</p>", u8"<p>after</p>"},
      {"in a faded box", true, u8"",
       u8"<div style='opacity: .5; background: pink; padding: 5px'><p>before</p>", u8"<p>after</p></div>"},
      {"in a moved box", true, u8"",
       u8"<div style='transform: translate(9px, 4px); background: pink; padding: 5px'><p>before</p>",
       u8"<p>after</p></div>"},
      {"in a dialog that's faded and moved", true, u8"",
       u8"<style>#lb { position: relative; background: lime }</style><p>under it</p><div style='position: "
       u8"fixed; left: 20px; top: 15px; opacity: .8; transform: translateY(6px); background: white; border: "
       u8"2px solid; border-radius: 8px'><p>before</p>",
       u8"<p>after</p></div>"},
      {"in a positioned box in a faded one", true, u8"",
       u8"<div style='opacity: .5'><div style='position: relative; left: 7px; background: pink'>",
       u8"</div><p>after</p></div>"},
      {"in a faded box that's in one", true, u8"",
       u8"<div style='opacity: .8; background: pink'><div style='opacity: .5'><p>before</p>",
       u8"</div><p>after</p></div>"},
      {"in a faded box under a box", true, u8"", u8"<div style='opacity: .5'>",
       u8"</div><div style='position: relative; margin-top: -20px; height: 30px; width: 60px; background: "
       u8"blue'></div>"},
    }));
    // The larger one is a pixel's matter, not one of what's where.
    const auto scale = name == "rounded" || name == "in one" || name == "at a fraction"
                           || name == "in what clips and has layers"
                         ? 1.5f
                         : 1.f;
    INFO(name << " at " << scale);
    RepaintFixture fixture(static_cast<uint32>(300 * scale), static_cast<uint32>(200 * scale));
    View view({static_cast<int32>(300 * scale), static_cast<int32>(200 * scale)});
    view.SetDeviceScaleFactor(scale);
    auto restore =
      MakeScopeExit([&, was = view.Document().GetSettings().UsesBoxLayout] { view.SetUsesBoxLayout(was); });
    view.SetUsesBoxLayout(true);
    utf8_string page =
      u8"<!DOCTYPE html><style>body { margin: 6px; font: 16px/20px 'Liberation Sans' } p { margin: 0 } #s { "
      u8"width: 160px; height: 90px; background: linear-gradient(gold, tan); overflow: auto; "
      + style
      + u8" } i { float: right; width: 20px; height: 15px; background: teal } #wide { width: 260px }</style>"
      + before + u8"<div id=s><p id=wide>";
    for (auto line = 0; line < 16; ++line)
    {
      page += u8"<i></i><b id=l" + utf8_string(1, static_cast<char8_t>(u8'a' + line % 26))
              + (line < 26 ? u8"" : u8"x") + u8" style='display: block'>A line in it, that's long</b>";
    }
    view.LoadHTML(page + u8"</p></div>" + after);
    WaitForLoad(view);
    view.UpdateRendering();
    (void)fixture.Painted(view);
    auto &document = view.Document();
    const auto check = [&](const std::string &step)
    {
      INFO(step);
      view.UpdateRendering();
      const auto kept = fixture.Painted(view);
      const auto whole = fixture.PaintedWithoutLayers(view);
      const auto comparison = CompareImages(kept, whole, 2u);
      INFO(comparison.PixelsOver << " pixels differ, by up to " << comparison.LargestDifference);
      if (comparison.PixelsOver)
      {
        (void)SavePng(GoldenOutputDirectory() / ("box-scroll." + name + ".png"), kept);
        (void)SavePng(GoldenOutputDirectory() / ("box-scroll." + name + ".whole.png"), whole);
      }
      // What's in a layer is cut to a round corner together, rather than each thing in it by itself, which
      // the corner's soft edge shows.
      const auto isRound = name == "in what clips to round corners";
      CHECK(comparison.PixelsOver <= (isRound ? 30u : 0u));
      CHECK(comparison.LargestDifference <= (isRound ? 60u : 2u));
    };
    const auto set = [&](utf8_stringview id, const char8_t *value)
    {
      document.GetElementById(id)->SetAttribute(u8"style", value);
    };
    const auto scroller = document.GetElementById(u8"s");
    const auto across = name == "right to left" ? -20 : 20;
    check("first");
    for (const auto y : {8, 60, 200, 100'000, 0, 40})
    {
      scroller->ScrollTo(y % 40 ? across : 0, y);
      // Between the device's pixels it's rounded, which isn't what's painted without layers.
      scroller->ScrollTo(scroller->ScrollLeft(), static_cast<int32>(scroller->ScrollTop()) / 2 * 2);
      check("scrolled to " + std::to_string(y));
    }
    set(u8"lc", u8"display: block; color: red");
    check("a colour");
    set(u8"lc", u8"display: block; color: red; height: 44px");
    check("a height");
    // Out of its view, and scrolled to.
    set(u8"lm", u8"display: block; background: lime");
    check("something further down");
    scroller->ScrollTo(0, 220);
    check("scrolled to that");
    // Both in a frame, with what's asked for in between.
    set(u8"ll", u8"display: block; background: pink");
    scroller->ScrollTo(0, 200);
    (void)document.GetElementById(u8"ll")->GetBoundingClientRect();
    set(u8"ll", u8"display: block; background: aqua");
    (void)document.GetElementById(u8"ll")->GetBoundingClientRect();
    scroller->ScrollTo(0, 240);
    check("scrolled, changed and scrolled");
    if (const auto clipping = document.GetElementById(u8"clip"))
    {
      clipping->ScrollTo(0, 14);
      check("what clips it scrolled");
      scroller->ScrollTo(0, 100);
      check("it scrolled in that");
      clipping->ScrollTo(0, 6);
      scroller->ScrollTo(0, 60);
      check("each scrolled");
      clipping->ScrollTo(0, 0);
      check("what clips it scrolled back");
    }
    if (name == "on a page that scrolls")
    {
      document.View()->SetScrollPosition({0, 40});
      check("the page scrolled");
      document.View()->SetScrollPosition({0, 60});
      scroller->ScrollTo(0, 120);
      check("both scrolled");
    }
    if (name.starts_with("in one"))
    {
      const auto outer = document.GetElementById(u8"outer");
      outer->ScrollTo(0, 30);
      check("the outer one scrolled");
      outer->ScrollTo(0, 40);
      scroller->ScrollTo(0, 120);
      check("both scrolled");
    }

    // Scrolling by a little is all that changes.
    scroller->ScrollTo(0, 80);
    check("to 80");
    (void)document.View()->TakeChangedArea();
    // Columns that don't fit go on to the side.
    const auto goesAcross = name.ends_with("columns") || name == "with columns in it";
    scroller->ScrollTo(goesAcross ? 8 : 0, 88);
    view.UpdateRendering();
    CHECK(document.View()->TakeChangedArea().Scrolled().size() == (isLayered ? 1u : 0u));
    document.View()->RepaintEntireView();
    check("to 88");

    // It gets something over it, and then it's gone.
    scroller->SetAttribute(u8"style", u8"margin-bottom: -12px");
    check("overlapped");
    scroller->ScrollTo(0, 100);
    check("scrolled under that");
    scroller->SetAttribute(u8"style", u8"");
    check("not overlapped");
    scroller->ScrollTo(0, 60);
    check("scrolled again");
    // And something positioned in it, and nothing to scroll.
    set(u8"ld", u8"display: block; position: relative; background: gold");
    check("a layer in it");
    scroller->ScrollTo(0, 70);
    check("scrolled with that");
    set(u8"wide", u8"display: none");
    check("nothing to scroll");
  }

  TEST_CASE("View: backdrop filters are the layers' when painted from the box layout",
            "[UI][GPU][filter-effects-2:BackdropFilterProperty]")
  {
    auto
      [name, page] =
        GENERATE(
          values<Pair<std::string,
                      utf8_string>>({// Over what's in the page, without what's over
                                     // it: a blur, colours, corners and `clip`.
                                     {"over",
                                      u8R"html(<i class=g style="left: 10px; top: 10px; backdrop-filter: blur(4px)"></i><i class=g style="left: 90px; top: 10px; border-radius: 16px; background: rgb(255 255 255 / .3); backdrop-filter: brightness(.6) contrast(1.4)"></i><i class=g style="left: 170px; top: 10px; clip: rect(5px, 50px, 40px, 10px); backdrop-filter: invert(1)"></i><i class=g style="left: 30px; top: 100px; backdrop-filter: grayscale(1)"></i><i style="left: 60px; top: 120px; width: 50px; height: 50px; background: gold"></i>)html"},
                                     // In a translucent, a filtered and a masked
                                     // group, only what's in it shows.
                                     {"groups",
                                      u8R"html(<i style="left: 10px; top: 10px; width: 120px; height: 90px; opacity: .8"><i style="width: 40px; height: 60px; background: tomato"></i><i class=g style="left: 20px; top: 10px; backdrop-filter: hue-rotate(90deg)"></i></i><i style="left: 150px; top: 10px; width: 120px; height: 90px; filter: sepia(1)"><i style="width: 40px; height: 60px; background: tomato"></i><i class=g style="left: 20px; top: 10px; backdrop-filter: invert(1)"></i></i>)html"},
                                     // (By quarter turns: the edges of layers turned or scaled otherwise are
                                     // softer.)
                                     // Transformed, itself and in others, and
                                     // scrolled.
                                     {"transformed",
                                      u8R"html(<i class=g style="left: 30px; top: 30px; rotate: 90deg; backdrop-filter: invert(1)"></i><i style="left: 120px; top: 20px; width: 100px; height: 80px; transform: translate(20px, 10px) rotate(90deg)"><i style="width: 30px; height: 60px; background: teal"></i><i class=g style="left: 10px; top: 20px; backdrop-filter: invert(1)"></i></i>)html"},
                                     {"scrolled",
                                      u8R"html(<div id=s style="position: relative; width: 200px; height: 120px; overflow: hidden"><i style="top: 60px; width: 90px; height: 90px; background: teal"></i><i class=g style="left: 40px; top: 90px; backdrop-filter: invert(1)"></i><p style="height: 400px"></p></div>)html"},
                                     // Over the page's base, with nothing else behind it.
                                     {"base",
                                      u8R"html(<style>html { background: none }</style><i class=g style="left: 30px; top: 30px; rotate: 90deg; backdrop-filter: invert(1)"></i>)html"},
                                     // Under what it's behind, and faded itself.
                                     {"behind",
                                      u8R"html(<i class=g style="left: 10px; top: 10px; z-index: -1; backdrop-filter: invert(1)"></i><p style="margin: 30px; width: 90px; height: 20px; background: teal"></p><i class=g style="left: 120px; top: 60px; opacity: .5; backdrop-filter: invert(1)"></i>)html"}}));
    INFO(reinterpret_cast<const char *>(page.c_str()));
    RepaintFixture fixture(300u, 200u);
    View view({300, 200});
    auto restore =
      MakeScopeExit([&, was = view.Document().GetSettings().UsesBoxLayout] { view.SetUsesBoxLayout(was); });
    view.LoadHTML(
      u8R"html(<!DOCTYPE html><style>html { overflow: hidden; height: 100%; background: repeating-linear-gradient(45deg, #073b4c 0 6px, #ffd166 6px 12px, #ef476f 12px 18px) } body { margin: 0 } i { position: absolute } .g { width: 64px; height: 64px }</style>)html"
      + page);
    WaitForLoad(view);
    if (auto scrolled = view.Document().GetElementById(u8"s"))
    {
      scrolled->ScrollTo(0, 50);
    }
    CheckPaintsAlikeFromBoxLayout(fixture, view, "backdrop-" + name);
  }

  TEST_CASE("View: composed text and markers are the layers' when painted from the box layout", "[UI][GPU]")
  {
    static const auto fonts = View::AddFontDirectory(std::filesystem::path {KRYS_BOOEY_TESTS_FONTS_DIR});
    (void)fonts;
    RepaintFixture fixture(300u, 200u);
    View view({300, 200});
    auto restore =
      MakeScopeExit([&, was = view.Document().GetSettings().UsesBoxLayout] { view.SetUsesBoxLayout(was); });
    view.LoadHTML(
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } ol { margin: 0; padding: 0 40px }</style><div id=field contenteditable>typed then </div><ol dir=rtl start=8><li>eight<li style="list-style-type: hebrew">nine<li style="list-style-type: '-> '">ten</ol><ol><li style="list-style-type: hebrew">one<li>two</ol>)html");
    WaitForLoad(view);
    CheckPaintsAlikeFromBoxLayout(fixture, view, "markers");
    auto &document = view.Document();
    auto &field = Downcast<web::HTMLElement>(*document.GetElementById(u8"field"));
    field.Focus();
    auto compose = [&](const List<web::CompositionUnderline> &underlines, const std::string &step)
    {
      auto &text = Downcast<web::Text>(*field.FirstChild());
      document.Selection().MoveTo(
        web::CreateContainerOffsetPosition(ShareRefPtr(&text), static_cast<uint32>(text.Length())),
        web::Affinity::Downstream);
      document.GetEditor().SetComposition(u8"kanji henkan", underlines, 0, 5);
      view.UpdateRendering();
      CheckPaintsAlikeFromBoxLayout(fixture, view, step);
    };
    using web::CompositionUnderlineColor;
    compose({{0, 5, CompositionUnderlineColor::TextColor, {}, false},
             {5, 9, CompositionUnderlineColor::TextColor, {}, true},
             {9, 12, CompositionUnderlineColor::GivenColor, Colour(Colour::red), false}},
            "clauses");
    document.GetEditor().ConfirmComposition();
    compose({}, "composed");
  }

  TEST_CASE("View: the caret is the layers' when painted from the box layout", "[UI][GPU]")
  {
    static const auto fonts = View::AddFontDirectory(std::filesystem::path {KRYS_BOOEY_TESTS_FONTS_DIR});
    (void)fonts;
    RepaintFixture fixture(300u, 200u);
    View view({300, 200});
    auto restore =
      MakeScopeExit([&, was = view.Document().GetSettings().UsesBoxLayout] { view.SetUsesBoxLayout(was); });
    view.LoadHTML(
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } p { position: sticky; top: 0; margin: 0 }</style><p>Sticky</p><div id=text contenteditable style="caret-color: red; width: 90px">Text that wraps</div><div id=empty contenteditable style="padding: 3px; border: 2px solid"></div><div id=scrolled contenteditable style="height: 30px; overflow: hidden">one<br>two<br>three</div><div id=image contenteditable><img style="width: 30px; height: 20px"></div><div id=turned contenteditable style="transform: translate(100px, 5px) rotate(90deg); width: 50px">up</div><input id=field value="in a field">)html");
    WaitForLoad(view);
    auto &document = view.Document();
    document.GetElementById(u8"scrolled")->ScrollTo(0, 25);
    auto check = [&](const char8_t *id, web::Node *node, uint32 offset, const std::string &step)
    {
      Downcast<web::HTMLElement>(*document.GetElementById(utf8_string(id))).Focus();
      if (node)
      {
        document.Selection().MoveTo(web::CreateContainerOffsetPosition(ShareRefPtr(node), offset),
                                    web::Affinity::Downstream);
      }
      view.UpdateRendering();
      CheckPaintsAlikeFromBoxLayout(fixture, view, "caret-" + step);
      INFO(step);
      CHECK(!document.Selection().ShownCaret().IsNull());
    };
    auto inside = [&](const char8_t *id)
    {
      return document.GetElementById(utf8_string(id))->FirstChild();
    };
    check(u8"text", inside(u8"text"), 7, "text");
    check(u8"text", inside(u8"text"), 12, "wrapped");
    check(u8"empty", document.GetElementById(u8"empty").get(), 0, "empty");
    check(u8"scrolled", document.GetElementById(u8"scrolled")->LastChild(), 2, "scrolled");
    check(u8"image", document.GetElementById(u8"image").get(), 1, "image");
    check(u8"turned", inside(u8"turned"), 1, "turned");
    auto &field = Downcast<web::HTMLInputElement>(*document.GetElementById(u8"field"));
    field.Focus();
    (void)field.SetSelectionRange(4, 4);
    check(u8"field", nullptr, 0, "field");

    // Where a drag would drop.
    auto &dragCaret = document.Frame()->GetDragCaretController();
    // The render tree doesn't repaint for it until it's set again.
    for (int32 i = 0; i < 2; ++i)
    {
      dragCaret.SetCaretPosition(
        web::VisiblePosition(web::CreateContainerOffsetPosition(ShareRefPtr(inside(u8"text")), 3)));
    }
    view.UpdateRendering();
    CheckPaintsAlikeFromBoxLayout(fixture, view, "caret-drag");
    dragCaret.Clear();
  }

  TEST_CASE("View: a focused area of an image map has a focus ring", "[UI][GPU]")
  {
    RepaintFixture fixture(200u, 260u);
    View view({200, 260});
    auto restore =
      MakeScopeExit([&, was = view.Document().GetSettings().UsesBoxLayout] { view.SetUsesBoxLayout(was); });
    view.LoadHTML(
      u8R"html(<!DOCTYPE html><style>body { margin: 8px } img { display: block; background: #eee; margin-bottom: 10px } )html"
      u8R"html(area { outline: 3px solid red }</style>)html"
      u8R"html(<img usemap="#m" width=160 height=100><map name=m><area id=rect href="#" shape=rect coords="10,10,60,50">)html"
      u8R"html(<area id=circle href="#" shape=circle coords="110,50,30"><area id=poly href="#" shape=poly coords="20,90,60,60,90,95">)html"
      u8R"html(<area id=all href="#" shape=default></map>)html"
      u8R"html(<img usemap="#n" width=50 height=40 style="zoom: 2"><map name=n><area id=zoomed href="#" shape=rect coords="5,5,30,30"></map>)html");
    WaitForLoad(view);
    view.SetFocused(true);
    auto &document = view.Document();
    view.SetUsesBoxLayout(true);
    view.UpdateRendering();
    const auto unfocused = fixture.Painted(view);
    for (const auto *id : {u8"rect", u8"circle", u8"poly", u8"all", u8"zoomed"})
    {
      Downcast<web::HTMLElement>(*document.GetElementById(id)).Focus();
      view.UpdateRendering();
      INFO(reinterpret_cast<const char *>(id));
      // It's painted without anything else on the page changing.
      CHECK(CompareImages(fixture.Painted(view), unfocused, 2u).PixelsOver > 0u);
      CheckPaintsAlikeFromBoxLayout(fixture, view,
                                    std::string("area-ring-") + reinterpret_cast<const char *>(id));
    }
    // It goes when the window isn't the one in use, and with the focus.
    view.SetFocused(false);
    view.UpdateRendering();
    CHECK(CompareImages(fixture.Painted(view), unfocused, 2u).PixelsOver == 0u);
    view.SetFocused(true);
    view.UpdateRendering();
    CHECK(CompareImages(fixture.Painted(view), unfocused, 2u).PixelsOver > 0u);
    Downcast<web::HTMLElement>(*document.GetElementById(u8"zoomed")).Blur();
    view.UpdateRendering();
    CHECK(CompareImages(fixture.Painted(view), unfocused, 2u).PixelsOver == 0u);
  }

  TEST_CASE("View: pictures of part of a page show what the page does", "[UI][GPU][Snapshots]")
  {
    static const auto fonts = View::AddFontDirectory(std::filesystem::path {KRYS_BOOEY_TESTS_FONTS_DIR});
    (void)fonts;
    const auto [name, markup] = GENERATE(values<std::pair<std::string, utf8_string>>({
      {"a block with layers in it",
       u8"<p>before</p><div id=it style='width: 120px; border: 2px solid; background: gold'>some text<i "
       u8"style='position: absolute; left: 90px; top: 50px; background: lime'>in a layer</i><div "
       u8"style='opacity: .5; background: red'>faded</div></div><p style='margin-top: -20px; background: "
       u8"aqua'>over it</p>"},
      {"on a line", u8"<p>some <b id=it style='background: gold; border: 1px solid'>bold</b> text</p>"},
      {"a link around an image",
       u8"<p>some <a id=it href=x>link <span style='display: inline-block; width: 20px; height: 20px; "
       u8"background: teal'></span></a> text</p>"},
      {"off to the side",
       u8"<p>a page</p><div id=it style='position: absolute; left: -900px; top: -300px; width: 90px; "
       u8"background: gold'>hidden away</div>"},
      {"further down", u8"<div style='height: 700px'></div><div id=it style='width: 90px; background: "
                       u8"gold'>further down</div>"},
      {"in a group around it",
       u8"<div style='opacity: .6; transform: translate(20px, 9px); background: silver'>around<div id=it "
       u8"style='width: 90px; background: gold'>in it</div></div>"},
      {"in a scroller",
       u8"<div style='width: 120px; height: 50px; overflow: hidden; background: silver'><div id=it "
       u8"style='height: 90px; background: gold'>clipped</div></div>"},
      {"a list item", u8"<ul><li>one<li id=it style='background: gold'>two<li>three</ul>"},
      {"a table's cell",
       u8"<table border=1 style='background: silver'><tr><td>one<td id=it style='background: "
       u8"gold'>two<tr><td>three<td>four</table>"},
      {"controls", u8"<div id=it style='width: 160px'><input value=text size=5><button>press</button></div>"},
      {"SVG",
       u8"<svg id=it width=90 height=40><rect width=60 height=30 fill=gold /><text x=5 y=20>text</text></svg>"
       u8"<svg width=40 height=40><circle cx=20 cy=20 r=15 /></svg>"},
      {"HTML in SVG",
       u8"<svg id=it width=90 height=40><foreignObject width=80 height=30><p style='margin: 2px; "
       u8"background: gold'>in it</p></foreignObject></svg>"},
      {"SVG in a selection",
       u8"<p>before<svg id=it width=90 height=40><rect width=60 height=30 fill=gold /></svg>after</p>"},
      {"several lines",
       u8"<p id=it style='width: 110px; text-shadow: 1px 1px red'>some <u>words</u> that take <b>several</b> "
       u8"lines of this page</p>"},
    }));
    INFO(name);
    RepaintFixture fixture(300u, 200u);
    View view({300, 200});
    auto restore =
      MakeScopeExit([&, was = view.Document().GetSettings().UsesBoxLayout] { view.SetUsesBoxLayout(was); });
    const auto open = [&](bool usesBoxLayout, utf8_stringview style)
    {
      view.SetUsesBoxLayout(usesBoxLayout);
      view.LoadHTML(u8"<!DOCTYPE html><style>body { margin: 8px; font: 14px/18px 'Liberation Sans' } "
                    u8"::selection { background: blue; color: white } "
                    + utf8_string(style) + u8"</style>" + markup);
      WaitForLoad(view);
      view.UpdateRendering();
    };
    const auto take = [&](bool usesBoxLayout, bool ofSelection) -> Pair<SizeI, GoldenImage>
    {
      open(usesBoxLayout, {});
      auto &document = view.Document();
      auto &element = *document.GetElementById(u8"it");
      if (ofSelection)
      {
        document.Selection().MoveTo(web::PositionInParentBeforeNode(&element),
                                    web::PositionInParentAfterNode(&element), web::Affinity::Downstream);
      }
      const auto image = ofSelection ? web::CreateDragImageForSelection(view.Frame()).DragImage
                                     : web::CreateDragImageForNode(view.Frame(), element);
      web::DisplayListRecorder recorder(SizeF(300, 200));
      recorder.FillRect(RectF(0, 0, 300, 200), Colour::white);
      if (image)
      {
        static_cast<web::GraphicsContext &>(recorder).DrawImageBuffer(*image,
                                                                      RectF(PointF(), image->LogicalSize()));
      }
      return {web::DragImageSize(image), fixture.Replayed(view, *recorder.TakeDisplayList())};
    };
    const auto save = [&](const GoldenImage &actual, const GoldenImage &expected, const char *of)
    {
      (void)SavePng(GoldenOutputDirectory() / ("snapshot." + name + of + ".png"), actual);
      (void)SavePng(GoldenOutputDirectory() / ("snapshot." + name + of + ".old.png"), expected);
    };

    SECTION("An element, as the page shows it with the rest hidden")
    {
      const auto [size, actual] = take(true, false);
      REQUIRE_FALSE(size.IsEmpty());
      open(true, u8"body * { visibility: hidden } #it, #it * { visibility: visible }");
      // Its top left is its own, in these.
      auto rect = view.Document().GetElementById(u8"it")->GetBoundingClientRect();
      for (auto child = view.Document().GetElementById(u8"it")->FirstElementChild(); child;
           child = child->NextElementSibling())
      {
        const auto other = child->GetBoundingClientRect();
        rect = other->Top() < rect->Top() ? other : rect;
      }
      const auto left = static_cast<int32>(
        std::round(view.Document().GetElementById(u8"it")->GetBoundingClientRect()->Left()));
      const auto top = static_cast<int32>(std::round(rect->Top()));
      const auto isInView = left >= 0 && top >= 0 && top < 200;
      // What's out of view is as the render tree has it.
      auto expected = isInView ? fixture.Painted(view) : take(false, false).second;
      if (isInView)
      {
        auto moved = expected;
        for (int32 y = 0; y < 200; ++y)
        {
          for (int32 x = 0; x < 300; ++x)
          {
            const auto isIn = x < size.Width() && y < size.Height() && x + left < 300 && y + top < 200;
            moved.Pixels[static_cast<size_t>(y * 300 + x)] =
              isIn ? expected.Pixels[static_cast<size_t>((y + top) * 300 + x + left)]
                   : Array<uint8, 4> {255, 255, 255, 255};
          }
        }
        expected = krys::move(moved);
      }
      const auto comparison = CompareImages(actual, expected, 3u);
      INFO(size.Width() << "x" << size.Height() << " from " << left << ", " << top << ": "
                        << comparison.PixelsOver << " pixels differ, by up to "
                        << comparison.LargestDifference);
      CHECK(comparison.PixelsOver == 0u);
      if (comparison.PixelsOver)
      {
        save(actual, expected, "");
      }
    }

    SECTION("The selection")
    {
      const auto [oldSize, expected] = take(false, true);
      const auto [newSize, actual] = take(true, true);
      const auto comparison = CompareImages(actual, expected, 3u);
      INFO(oldSize.Width() << "x" << oldSize.Height() << ", now " << newSize.Width() << "x"
                           << newSize.Height() << ": " << comparison.PixelsOver << " pixels differ, by up to "
                           << comparison.LargestDifference);
      // The render tree draws none of what's selected in SVG, no lines on text, and not where a transform has
      // it.
      const auto isSameAsRenderTree =
        !std::ranges::contains(Array<std::string_view, 5> {"a link around an image", "in a group around it",
                                                           "SVG", "HTML in SVG", "several lines"},
                               std::string_view(name));
      const auto isBlank =
        std::ranges::all_of(actual.Pixels, [](const Array<uint8, 4> &pixel) { return pixel[0] == 255; });
      // What's out of view has none.
      CHECK(newSize.IsEmpty() == oldSize.IsEmpty());
      CHECK(isBlank == newSize.IsEmpty());
      CHECK((comparison.PixelsOver == 0u || !isSameAsRenderTree));
      if (comparison.PixelsOver && isSameAsRenderTree)
      {
        save(actual, expected, " selected");
      }
    }
  }
}
