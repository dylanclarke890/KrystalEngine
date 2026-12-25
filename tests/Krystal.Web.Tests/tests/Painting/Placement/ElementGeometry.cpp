#include "catch2/catch_approx.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Core/Containers/Array.hpp"
#include "Krystal.Core/Utils/ScopeExit.hpp"
#include "Krystal.Web.Tests/Loader/PageInFrameFixture.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Extractor/ComputedStyleExtractor.hpp"
#include "Krystal.Web/CSS/Properties/PropertyId.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/DOM/Ranges/Range.hpp"
#include "Krystal.Web/DOM/Trees/TreeQueries.hpp"
#include "Krystal.Web/Geometry/DOMRect.hpp"
#include "Krystal.Web/Geometry/DOMRectList.hpp"
#include "Krystal.Web/Page/FrameView.hpp"
#include "Krystal.Web/Page/Settings.hpp"
#include "Krystal.Web/Rendering/RenderElement.hpp"
#include <algorithm>
#include <cmath>
#include <format>
#include <string>

namespace krys::web::painting::tests
{
  using web::tests::PageInFrameFixture;

  namespace
  {
    struct Page
    {
      utf8_stringview Name;
      utf8_stringview Body;
    };

    constexpr Page Pages[] =
      {
        Page {
          u8"blocks and inlines",
          u8R"html(<div style='margin:7px;border:3px solid;padding:5px;width:150px'>some <span>inline text that <b>wraps</b></span> here<br>more</div>)html"},
        Page {
          u8"relative and absolute",
          u8R"html(<div style='position:relative;border:4px solid;margin:10px;height:90px'><p>in flow</p><i style='position:absolute;right:5px;bottom:6px;width:20px;height:10px'></i><b style='position:relative;left:9px;top:3px'>moved</b></div>)html"},
        Page {
          u8"a scrolled box",
          u8R"html(<div class=scroll style='width:100px;height:60px;overflow:auto;border:2px solid'><div style='width:200px;height:50px'></div><span>text</span><u style='position:absolute;top:40px;left:30px;width:9px;height:9px'></u><div style='height:100px'></div></div>)html"},
        Page {
          u8"a scrolled containing block",
          u8R"html(<div class=scroll style='position:relative;width:100px;height:60px;overflow:auto;border:2px solid'><div style='width:200px;height:150px'></div><u style='position:absolute;top:40px;left:30px;width:9px;height:9px'></u></div>)html"},
        Page {
          u8"what a scrolled box does not contain",
          u8R"html(<div class=scroll style='width:100px;height:60px;overflow:auto'><div style='opacity:.5;height:150px'><u style='position:absolute;top:40px;left:30px;width:9px;height:9px'></u></div></div>)html"},
        Page {
          u8"fixed boxes in a scrolled page",
          u8R"html(<div style='height:900px'><u style='position:fixed;top:10px;left:12px;width:9px;height:9px'></u></div>)html"},
        Page {
          u8"sticky boxes",
          u8R"html(<div style='height:900px'><div style='height:30px'></div><div style='position:sticky;top:5px;height:20px'><b>stuck</b></div></div>)html"},
        Page {
          u8"transforms",
          u8R"html(<div style='width:80px;height:40px;transform:rotate(30deg) scale(1.5);margin:40px'><div style='margin:5px;width:10px;height:10px;transform:translate(7px,3px)'></div><span>text</span></div>)html"},
        Page {
          u8"a transformed scroller",
          u8R"html(<div style='transform:scale(2);transform-origin:0 0;width:90px'><div class=scroll style='height:40px;overflow:auto'><div style='height:20px'></div><p style='margin:0'>aa</p><div style='height:90px'></div></div></div>)html"},
        Page {
          u8"a motion path",
          u8R"html(<div style='width:150px;height:100px;position:relative'><div style='width:20px;height:10px;offset-path:path(&quot;M0 0L100 50&quot;);offset-distance:40%'></div></div>)html"},
        Page {
          u8"tables",
          u8R"html(<table style='border:3px solid;border-spacing:4px;margin:6px'><caption>title</caption><colgroup><col><col></colgroup><tbody><tr><td>one</td><td rowspan=2 style='padding:5px'>two</td></tr><tr><td><b>three</b></td></tr></tbody></table>)html"},
        Page {
          u8"collapsed tables",
          u8R"html(<table style='border-collapse:collapse;border:5px solid'><tr><td style='border:3px solid'>one</td><td>two</td></tr></table>)html"},
        Page {
          u8"flex and grid",
          u8R"html(<div style='display:flex;gap:5px;padding:4px'><b>a</b><b style='flex:1'>b</b></div><div style='display:grid;grid-template-columns:1fr 2fr;border:1px solid'><i>c</i><i>d</i></div>)html"},
        Page {
          u8"floats",
          u8R"html(<div style='width:100px'><div style='float:left;width:30px;height:30px;margin:2px'></div>text around it that wraps<div style='clear:left;height:5px'></div></div>)html"},
        Page {
          u8"columns", u8R"html(<div style='columns:2;column-gap:10px;width:210px;height:60px;column-fill:auto'><div style='height:20px'></div><div style='height:30px;margin:3px'></div><div style='height:20px;break-inside:avoid'><b>text</b></div></div>)html"},
        Page {
          u8"vertical text",
          u8R"html(<div style='writing-mode:vertical-rl;height:90px;border:2px solid;padding:3px'>some <span>vertical text</span><p>and more</p></div>)html"},
        Page {
          u8"right to left",
          u8R"html(<div dir=rtl class=scroll style='width:90px;height:40px;overflow:auto;border:1px solid'><div style='width:150px;height:60px'></div><span>text</span></div>)html"},
        Page {
          u8"form controls",
          u8R"html(<fieldset style='width:160px'><legend>legend</legend><input value=text><button>push</button><textarea rows=2 cols=8></textarea><select><option>one</select><input type=checkbox><progress></progress></fieldset>)html"},
        Page {
          u8"overflow in columns",
          u8R"html(<div style='columns:3;width:330px;height:60px'><div style='width:50px;height:60px'><div style='width:50px;height:150px'></div></div></div>)html"},
        Page {u8"lists and generated content",
              u8R"html(<style>q::before { content: 'xx' }</style><ul><li>one<li><q>two</q></ul>)html"},
        Page {
          u8"zoom",
          u8R"html(<div style='zoom:1.5;width:60px;border:3px solid'><p style='margin:4px'>zoomed</p><div style='position:relative;left:3px;zoom:2;width:10px;height:10px'></div></div>)html"},
        Page {
          u8"images",
          u8R"html(<img width=30 height=20 style='border:2px solid;vertical-align:middle'><canvas width=20 height=10></canvas>)html"},
        Page {
          u8"SVG",
          u8R"html(<svg width=100 height=80 viewBox='0 0 50 40' style='border:2px solid'><g transform='translate(5 3)'><rect x=2 y=4 width=10 height=8 /><circle cx=20 cy=10 r=5 transform='rotate(20)' /></g><foreignObject x=10 y=20 width=30 height=15><div style='height:5px;margin:2px'></div></foreignObject></svg>)html"},
    };

    /// @brief What @p element answers about its box: its client rects, then its bounding rect, offsets and
    /// client and scroll sizes.
    KRYS_NODISCARD List<double> GeometryOf(Element &element)
    {
      auto values = List<double> {};
      auto add = [&](const DOMRectReadOnly &rect)
      {
        values.insert(values.end(), {rect.X(), rect.Y(), rect.Width(), rect.Height()});
      };
      add(*element.GetBoundingClientRect());
      for (auto value :
           {element.OffsetLeft(), element.OffsetTop(), element.OffsetWidth(), element.OffsetHeight(),
            element.ClientLeft(), element.ClientTop(), element.ClientWidth(), element.ClientHeight(),
            element.ScrollWidth(), element.ScrollHeight()})
      {
        values.push_back(value);
      }
      auto rects = element.GetClientRects();
      for (uint32 index = 0; index < rects->Length(); ++index)
      {
        add(*rects->Item(index));
      }
      return values;
    }

    KRYS_NODISCARD std::string Describe(const List<double> &values)
    {
      auto text = std::string {};
      for (size_t index = 0; index < values.size(); ++index)
      {
        text += std::format("{}{:.2f}", index == 4 || index == 14 ? " | " : " ", values[index]);
      }
      return text;
    }

    KRYS_NODISCARD bool AreClose(const List<double> &a, const List<double> &b)
    {
      return a.size() == b.size()
             && std::ranges::equal(a, b, [](double x, double y) { return std::abs(x - y) <= 0.05; });
    }
  }

  TEST_CASE("Box layout answers where elements are as the render tree does", "[Painting][Placement]")
  {
    for (const auto &page : Pages)
    {
      PageInFrameFixture fixture(u8"<body style='margin:8px;font:16px Ahem'>" + utf8_string(page.Body));
      auto &document = *fixture.Document;
      auto &settings = document.GetSettings();
      auto restore = MakeScopeExit([&] { settings.UsesBoxLayout = false; });
      (void)document.UpdateLayout();
      document.View()->SetScrollPosition({0, 50});
      auto elements = List<Ref<Element>> {};
      for (auto *node = dom::TreeQueries::Next(document, &document); node;
           node = dom::TreeQueries::Next(*node, &document))
      {
        auto *found = DynamicDowncast<Element>(node);
        if (!found)
        {
          continue;
        }
        auto &element = *found;
        if (element.GetAttribute(u8"class") == u8"scroll")
        {
          element.ScrollTo(12, 25);
          element.ScrollBy(-20, 0);
        }
        elements.push_back(ShareRef(element));
      }
      for (auto &element : elements)
      {
        settings.UsesBoxLayout = false;
        auto expected = GeometryOf(*element);
        auto *expectedParent = element->OffsetParent();
        settings.UsesBoxLayout = true;
        auto actual = GeometryOf(*element);
        auto tagName = element->TagName();
        // An inline box's size is rounded, where the render tree takes in the pixels around it.
        if (element->Renderer() && element->Renderer()->IsRenderInline())
        {
          expected[6] = actual[6];
          expected[7] = actual[7];
        }
        // The render tree has no place for a line break or table column but its table's, and leaves a table's
        // borders, and what overflows a row, out of their scrolling areas.
        if (tagName == u8"BR" || tagName == u8"COL" || tagName == u8"COLGROUP")
        {
          continue;
        }
        if (tagName == u8"foreignObject")
        {
          std::copy_n(actual.begin() + 4, 4, expected.begin() + 4);
        }
        if (tagName == u8"TABLE" || tagName == u8"TR")
        {
          expected[12] = actual[12];
          expected[13] = actual[13];
        }
        INFO(std::string(page.Name.begin(), page.Name.end())
             << ": " << std::string(tagName.begin(), tagName.end())
             << "\n  render tree:" << Describe(expected) << "\n  box layout: " << Describe(actual));
        CHECK(AreClose(actual, expected));
        CHECK(element->OffsetParent() == expectedParent);
      }
    }
  }

  TEST_CASE("Box layout gives the used values the render tree does", "[Painting][Placement]")
  {
    using enum css::PropertyId;
    constexpr auto extraPages =
      std::to_array<Page>(
        {
          {u8"insets",
           u8R"html(<div style='position:relative;border:4px solid;padding:3px;height:90px;width:200px'><i style='position:absolute;right:5%;bottom:6px;width:20px;height:10px;margin:2px'></i><i style='position:absolute;left:10%;top:calc(1px + 10%)'>x</i><b style='position:relative;left:9px;bottom:10%'>moved</b><p style='position:relative;left:9px;bottom:10%'>moved</p><p style='position:sticky;top:10%'>stuck</p></div>)html"},
          {u8"insets in vertical flows",
           u8R"html(<div style='writing-mode:vertical-rl;position:relative;border:4px solid;padding:3px 9px;height:90px;width:200px'><i style='position:absolute;right:5%;bottom:6px;width:20px;height:10px;margin:2px 7px 1px 3px'></i><i style='position:absolute;left:10%;top:calc(1px + 10%)'>x</i><p style='position:relative;left:9px;margin:1px 2px 3px 4px'>moved</p></div>)html"},
          {u8"percentages",
           u8R"html(<div style='width:200px;height:100px'><div style='margin:1% 2% 3% 4%;padding:5% 6% 7% 8%;width:50%;height:20%'></div><div style='margin:0 auto;width:50px'>x</div><div style='box-sizing:border-box;padding:5px;border:1px solid;width:80px;height:30px;overflow:scroll'></div></div>)html"},
          {u8"transform boxes",
           u8R"html(<div style='width:50px;height:40px;padding:10px;transform:translate(50%,50%);perspective-origin:20% 30%'></div><div style='width:50px;height:40px;padding:10px;transform:translate(50%,50%);transform-box:fill-box;transform-origin:20% 30%'></div>)html"},
          {u8"trimmed and auto margins", u8R"html(<style>.t>*{margin:1px 2px 3px 4px}</style><div class=t style='display:flex;margin-trim:inline;width:100px'><i>a</i><i>b</i></div><div class=t style='display:flex;flex-direction:column;margin-trim:block;height:100px'><i>a</i><i>b</i></div><div class=t style='display:grid;margin-trim:block inline;width:100px'><i>a</i><i>b</i></div><div style='display:flex;width:100px'><i style='margin-left:auto'>a</i></div><div style='display:grid;width:100px'><i style='margin:auto;width:20px'>a</i></div><div class=t style='margin-trim:block'><p>a</p><p>b</p></div>)html"},
          {u8"grids",
           u8R"html(<div style='display:grid;width:300px;height:100px;gap:5px;grid-template-columns:[a] 1fr [b] 30px repeat(auto-fill,[c] 40px [d]);grid-template-rows:20px auto'><i>a</i><i style='grid-column:-9'>b</i><i style='grid-row:4'>c</i><b style='display:grid;grid-column:1/4;grid-template-columns:subgrid [x] [y]'><u>d</u></b></div><div style='display:grid;width:300px;gap:5px;grid-template-columns:repeat(auto-fit,40px)'><i>a</i><i style='grid-column:4'>b</i></div><div style='display:grid'></div>)html"},
        });
    auto pages = List<Page>(std::begin(Pages), std::end(Pages));
    pages.insert(pages.end(), extraPages.begin(), extraPages.end());
    for (const auto &page : pages)
    {
      PageInFrameFixture fixture(u8"<body style='margin:8px;font:16px Ahem'>" + utf8_string(page.Body));
      auto &document = *fixture.Document;
      auto &settings = document.GetSettings();
      auto restore = MakeScopeExit([&] { settings.UsesBoxLayout = false; });
      for (auto *node = dom::TreeQueries::Next(document, &document); node;
           node = dom::TreeQueries::Next(*node, &document))
      {
        auto *element = DynamicDowncast<Element>(node);
        // The render tree takes a `<foreignObject>`'s own box for its view box.
        if (!element || element->TagName() == u8"foreignObject")
        {
          continue;
        }
        for (auto id : {Top, Right, Bottom, Left, MarginTop, MarginRight, MarginBottom, MarginLeft,
                        PaddingTop, PaddingRight, PaddingBottom, PaddingLeft, Width, Height, Transform,
                        TransformOrigin, PerspectiveOrigin, GridTemplateColumns, GridTemplateRows})
        {
          auto valueIn = [&](bool usesBoxLayout)
          {
            settings.UsesBoxLayout = usesBoxLayout;
            auto value = css::ComputedStyleExtractor(element).PropertyValueSerialisation(id);
            return std::string(value.begin(), value.end());
          };
          auto expected = valueIn(false);
          auto actual = valueIn(true);
          auto tagName = element->TagName();
          auto name = css::ToString(id);
          INFO(std::string(page.Name.begin(), page.Name.end())
               << ": " << std::string(tagName.begin(), tagName.end()) << " "
               << std::string(name.begin(), name.end()));
          CHECK(actual == expected);
        }
      }
    }
  }

  TEST_CASE("Box layout answers what's at a point as the render tree does", "[Painting][HitTesting]")
  {
    constexpr auto extraPages = std::to_array<Page>({
      {u8"stacking order",
       u8R"html(<div style='position:relative;z-index:1;width:60px;height:60px'><b style='position:absolute;inset:0 30px 0 0;z-index:-1'></b><i style='position:absolute;left:10px;top:20px;width:50px;height:30px'></i><u style='position:absolute;left:20px;top:10px;width:50px;height:30px;z-index:2'></u></div><p style='position:relative;top:-40px;width:80px;height:60px;opacity:.5'></p>)html"},
      {u8"clips",
       u8R"html(<div style='width:60px;height:40px;overflow:hidden'><p style='margin:0;width:90px;height:90px'></p></div><div style='clip-path:circle(20px at 30px 30px);width:60px;height:60px'><b>text</b></div><div style='position:absolute;left:90px;top:10px;clip:rect(5px,20px,30px,3px);width:50px;height:50px'><i>a</i></div>)html"},
      {u8"pointer-events and visibility",
       u8R"html(<div style='width:90px;height:90px'><p style='margin:0;height:20px;pointer-events:none'>through</p><p style='margin:0;height:20px;visibility:hidden'>hidden <b style='visibility:visible'>shown</b></p><p style='margin:0;height:20px;pointer-events:none'><b style='pointer-events:auto'>back</b> gone</p></div>)html"},
      {u8"inline boxes in layers",
       u8R"html(<div style='width:120px'>some <b style='position:relative;top:3px'>moved <i>text</i></b> and <u style='opacity:.5'>faded <s style='position:relative'>in it</s></u> then <q style='position:relative;z-index:-1'>under</q></div>)html"},
      {u8"blocks in inline boxes",
       u8R"html(<span style='padding:4px'>before<div style='height:20px;width:50px;margin:5px'>block</div>after</span>)html"},
      {u8"overlapping floats and blocks",
       u8R"html(<div style='float:left;width:40px;height:40px;margin-right:-20px'></div><p style='margin:0;height:30px'>text over</p><div style='height:20px;margin-top:-10px'></div>)html"},
      {u8"SVG pointer events",
       u8R"html(<svg width=160 height=100><g><rect x=5 y=5 width=30 height=30 fill=none stroke=red stroke-width=6 /><rect x=50 y=5 width=30 height=30 fill=none pointer-events=all /><circle cx=110 cy=20 r=15 /></g><g transform='translate(0 45)'><path d='M5 5h40v40h-40zM15 15v20h20v-20z' /><text x=60 y=30 font-size=20>text</text></g><defs><clipPath id=c><circle cx=140 cy=70 r=10 /></clipPath></defs><rect clip-path='url(#c)' x=120 y=50 width=40 height=40 /></svg>)html"},
      {u8"list boxes and image maps", u8R"html(<select size=3><option id=x>one<option id=y>two<option id=z>three<option>four</select><map name=m><area shape=rect coords='5,5,20,20'></map><img usemap='#m' width=40 height=30>)html"},
    });
    auto pages = List<Page>(std::begin(Pages), std::end(Pages));
    pages.insert(pages.end(), extraPages.begin(), extraPages.end());
    for (const auto &page : pages)
    {
      PageInFrameFixture fixture(u8"<body style='margin:8px;font:16px Ahem'>" + utf8_string(page.Body));
      auto &document = *fixture.Document;
      auto &settings = document.GetSettings();
      auto restore = MakeScopeExit([&] { settings.UsesBoxLayout = false; });
      (void)document.UpdateLayout();
      document.View()->SetScrollPosition({0, 10});
      for (auto *node = dom::TreeQueries::Next(document, &document); node;
           node = dom::TreeQueries::Next(*node, &document))
      {
        if (auto *element = DynamicDowncast<Element>(node);
            element && element->GetAttribute(u8"class") == u8"scroll")
        {
          element->ScrollTo(12, 25);
          element->ScrollBy(-20, 0);
        }
      }
      auto describe = [](const Element *element) -> std::string
      {
        if (!element)
        {
          return "nothing";
        }
        auto name = element->TagName();
        return std::format("{}@{}", std::string(name.begin(), name.end()),
                           static_cast<const void *>(element));
      };
      auto everythingAt = [&](double x, double y)
      {
        auto text = std::string {};
        for (const auto &element : document.ElementsFromPoint(x, y))
        {
          text += describe(element.get()) + " ";
        }
        return text;
      };
      // It hits inline boxes where they were before they moved, `<foreignObject>`'s content a unit away and
      // what's under a scaled scroller's scrollbar, and leaves list markers' items and what's behind a float
      // out of everything at a point. There, what's hit has to be at the point at least.
      constexpr static auto wrongPages = std::to_array<utf8_stringview>(
        {u8"relative and absolute", u8"a transformed scroller", u8"SVG", u8"lists and generated content",
         u8"inline boxes in layers", u8"overlapping floats and blocks"});
      auto isRenderTreeWrong = std::ranges::contains(wrongPages, page.Name);
      auto isThere = [&](double x, double y)
      {
        auto element = document.ElementFromPoint(x, y);
        if (!element || element->TagName() == u8"HTML" || element->TagName() == u8"LI")
        {
          return true;
        }
        auto rects = element->GetClientRects();
        for (uint32 index = 0; index < rects->Length(); ++index)
        {
          const auto &rect = *rects->Item(index);
          if (x >= rect.X() - 1 && x <= rect.Right() + 1 && y >= rect.Y() - 1 && y <= rect.Bottom() + 1)
          {
            return true;
          }
        }
        return false;
      };
      auto differences = 0;
      auto listed = std::string {};
      for (auto y = 1; y < 150; y += 4)
      {
        for (auto x = 1; x < 200; x += 4)
        {
          settings.UsesBoxLayout = false;
          auto expected = describe(document.ElementFromPoint(x, y).get());
          auto expectedAll = everythingAt(x, y);
          settings.UsesBoxLayout = true;
          auto actual = describe(document.ElementFromPoint(x, y).get());
          auto actualAll = everythingAt(x, y);
          if (isRenderTreeWrong ? isThere(x, y) : actual == expected && actualAll == expectedAll)
          {
            continue;
          }
          if (++differences <= 5)
          {
            listed += std::format("\n  ({},{}) {} not {}; all {}\n    not {}", x, y, actual, expected,
                                  actualAll, expectedAll);
          }
        }
      }
      INFO(std::string(page.Name.begin(), page.Name.end()) << listed);
      CHECK(differences == 0);
    }
  }

  TEST_CASE("Box layout answers what's around boxes that columns break", "[Painting][Placement]")
  {
    PageInFrameFixture fixture(
      u8"<body style='margin:0'><div id=columns "
      u8"style='columns:2;width:210px;column-gap:10px;position:relative'>"
      u8"<div style='height:20px'></div><div style='position:relative;margin-left:5px'>"
      u8"<div style='column-span:all;height:20px;margin-left:7px'><i id=in "
      u8"style='display:block;width:9px'>a</i>"
      u8"</div></div></div>"
      u8"<div style='columns:3;writing-mode:vertical-rl;width:60px;height:330px'><div id=broken "
      u8"style='width:60px;height:50px'><div style='width:150px;height:50px'></div></div></div>");
    auto &settings = fixture.Document->GetSettings();
    auto restore = MakeScopeExit([&] { settings.UsesBoxLayout = false; });
    settings.UsesBoxLayout = true;
    // What the spanner is in, between the columns and it, isn't around it.
    auto &in = fixture.ById(u8"in");
    CHECK(in.OffsetParent() == &fixture.ById(u8"columns"));
    CHECK(in.OffsetLeft() == 7);
    CHECK(in.OffsetTop() == 10);
    // Its overflow goes on in the third column.
    CHECK(fixture.ById(u8"broken").ScrollWidth() == 150);
    CHECK(fixture.ById(u8"broken").ScrollHeight() == 50);
  }

  TEST_CASE("Box layout hits boxes where they're drawn", "[Painting][HitTesting]")
  {
    PageInFrameFixture fixture(
      u8"<body style='margin:0;font:10px Ahem'>"
      u8"<div style='width:60px;height:60px;overflow:hidden;border-radius:30px'><p id=round "
      u8"style='margin:0;height:60px'></p></div>"
      u8"<div style='height:60px'><b id=moved style='position:relative;top:30px'>moved</b></div>"
      u8"<ul style='margin:0;position:absolute;left:80px;top:0;padding-left:40px;list-style:decimal'><li "
      u8"id=item>item</ul>");
    auto &document = *fixture.Document;
    auto &settings = document.GetSettings();
    auto restore = MakeScopeExit([&] { settings.UsesBoxLayout = false; });
    settings.UsesBoxLayout = true;
    CHECK(document.ElementFromPoint(30, 30).get() == &fixture.ById(u8"round"));
    CHECK(document.ElementFromPoint(3, 3).get() != &fixture.ById(u8"round"));
    auto &moved = fixture.ById(u8"moved");
    CHECK(document.ElementFromPoint(5, 95).get() == &moved);
    CHECK(document.ElementFromPoint(5, 65).get() != &moved);
    CHECK(document.ElementFromPoint(112, 5).get() == &fixture.ById(u8"item"));
  }

  TEST_CASE("Box layout answers what's nearest at a point in 3D", "[Painting][HitTesting]")
  {
    PageInFrameFixture fixture(
      u8"<body style='margin:0'><div style='perspective:200px;width:100px;height:100px'>"
      u8"<div id=near style='transform:translateZ(100px);width:60px;height:60px'></div></div>"
      u8"<div style='position:absolute;left:100px;top:0;transform-style:preserve-3d'>"
      u8"<div id=front style='position:absolute;width:50px;height:50px;transform:translateZ(10px)'></div>"
      u8"<div id=back style='position:absolute;width:50px;height:50px;transform:translateZ(5px)'></div>"
      u8"<div id=turned style='position:absolute;top:60px;width:50px;height:50px;transform:rotateY(180deg);"
      u8"backface-visibility:hidden'></div></div>");
    auto &document = *fixture.Document;
    auto &settings = document.GetSettings();
    auto restore = MakeScopeExit([&] { settings.UsesBoxLayout = false; });
    settings.UsesBoxLayout = true;
    // Halfway to the viewer, it's twice as large from the middle: its right edge, 10px past that, is at 70px.
    CHECK(document.ElementFromPoint(68, 40).get() == &fixture.ById(u8"near"));
    CHECK(document.ElementFromPoint(72, 40).get() != &fixture.ById(u8"near"));
    CHECK(document.ElementFromPoint(120, 20).get() == &fixture.ById(u8"front"));
    CHECK(document.ElementFromPoint(120, 80).get() != &fixture.ById(u8"turned"));
  }

  // The render tree leaves out the perspective.
  TEST_CASE("Box layout puts boxes in perspective", "[Painting][Placement]")
  {
    PageInFrameFixture fixture(
      u8"<body style='margin:0'><div style='perspective:200px;width:100px;height:80px'>"
      u8"<div id=turned style='width:50px;height:50px;transform:rotateY(40deg)'></div></div>"
      u8"<div style='perspective:200px;width:100px;height:100px'><div style='transform-style:preserve-3d;"
      u8"transform:rotateY(0deg);height:100px'><div id=near style='transform:translateZ(100px);width:20px;"
      u8"height:20px'></div></div></div>"
      u8"<table><colgroup><col id=column></colgroup><tr><td style='width:30px;height:20px;padding:0'>"
      u8"<td>b</table>");
    auto &settings = fixture.Document->GetSettings();
    auto restore = MakeScopeExit([&] { settings.UsesBoxLayout = false; });
    settings.UsesBoxLayout = true;

    // Its left edge is 50px * sin(40deg) / 2 = 16.07px nearer than the middle, and its right one as much
    // further: seen from 200px, 50px across and 40px down.
    auto turned = fixture.ById(u8"turned").GetBoundingClientRect();
    CHECK(turned->X() == Catch::Approx(50 - (50 - 5.849) / (1 - 16.07 / 200)).margin(0.02));
    CHECK(turned->Y() == Catch::Approx(40 - 40 / (1 - 16.07 / 200)).margin(0.02));
    CHECK(turned->Right() == Catch::Approx(50 - (50 - 44.151) / (1 + 16.07 / 200)).margin(0.02));

    // Halfway to the viewer, it's twice as large.
    auto nearer = fixture.ById(u8"near").GetBoundingClientRect();
    CHECK(nearer->X() == Catch::Approx(-50));
    CHECK(nearer->Y() == Catch::Approx(80 - 50));
    CHECK(nearer->Width() == Catch::Approx(40));

    auto &column = fixture.ById(u8"column");
    CHECK(column.OffsetWidth() == 30);
    CHECK(column.OffsetHeight() == 20);
    CHECK(column.ClientWidth() == 0);
  }

  TEST_CASE("Box layout answers where ranges are as the render tree does", "[Painting][Placement]")
  {
    for (auto style : {u8"width:100px", u8"width:100px;text-align:justify", u8"direction:rtl;width:90px",
                       u8"writing-mode:vertical-rl;height:90px", u8"writing-mode:sideways-lr;height:90px",
                       u8"zoom:1.5;width:150px", u8"transform:scale(2);width:100px"})
    {
      PageInFrameFixture fixture(u8"<p id=p style='" + utf8_string(style)
                                 + u8"'>some text   that <b id=b>is on</b> lines</p>");
      auto &document = *fixture.Document;
      auto &settings = document.GetSettings();
      auto restore = MakeScopeExit([&] { settings.UsesBoxLayout = false; });
      auto *first = fixture.ById(u8"p").FirstChild();
      auto *second = fixture.ById(u8"b").FirstChild();
      REQUIRE(first);
      REQUIRE(second);
      auto check = [&](Node &startNode, uint32 start, Node &endNode, uint32 end)
      {
        auto range = document.CreateRange();
        REQUIRE_FALSE(range->SetStart(startNode, start).HasException());
        REQUIRE_FALSE(range->SetEnd(endNode, end).HasException());
        auto rects = [&](bool usesBoxLayout)
        {
          settings.UsesBoxLayout = usesBoxLayout;
          auto values = List<double> {};
          auto list = range->GetClientRects();
          for (uint32 index = 0; index < list->Length(); ++index)
          {
            const auto &rect = *list->Item(index);
            values.insert(values.end(), {rect.X(), rect.Y(), rect.Width(), rect.Height()});
          }
          return values;
        };
        auto expected = rects(false);
        auto actual = rects(true);
        INFO(std::string(reinterpret_cast<const char *>(style))
             << " " << start << " to " << end << "\n  render tree:" << Describe(expected)
             << "\n  box layout: " << Describe(actual));
        // The render tree rounds parts of text out to whole pixels.
        CHECK(actual.size() == expected.size());
        CHECK(
          std::ranges::equal(actual, expected, [](double x, double y) { return std::abs(x - y) <= 2.0; }));
      };
      check(*first, 0, *first, 4);
      check(*first, 2, *first, 7);
      check(*first, 5, *first, 17);
      check(*first, 6, *second, 3);
      check(*second, 1, *second, 5);
    }
  }

  // The render tree counts the text after a first letter from there.
  TEST_CASE("Box layout answers where ranges with first letters are", "[Painting][Placement]")
  {
    PageInFrameFixture fixture(u8"<style>p::first-letter { font-size: 20px }</style>"
                               u8"<body style='margin:0'><p id=p style='margin:0;font:10px Ahem'>abcde</p>");
    auto &document = *fixture.Document;
    auto &settings = document.GetSettings();
    auto restore = MakeScopeExit([&] { settings.UsesBoxLayout = false; });
    settings.UsesBoxLayout = true;
    auto &text = *fixture.ById(u8"p").FirstChild();
    auto range = document.CreateRange();
    REQUIRE_FALSE(range->SetStart(text, 0).HasException());
    REQUIRE_FALSE(range->SetEnd(text, 3).HasException());
    auto rects = range->GetClientRects();
    REQUIRE(rects->Length() == 2u);
    auto letterWidth = rects->Item(0)->Width();
    CHECK(rects->Item(0)->X() == 0);
    CHECK(rects->Item(1)->X() == Catch::Approx(letterWidth).margin(0.02));
    REQUIRE_FALSE(range->SetStart(text, 2).HasException());
    rects = range->GetClientRects();
    REQUIRE(rects->Length() == 1u);
    CHECK(rects->Item(0)->X() > letterWidth);
  }
}
