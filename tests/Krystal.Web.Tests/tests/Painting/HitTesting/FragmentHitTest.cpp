#include "catch2/catch_test_macros.hpp"
#include "Krystal.Core/Containers/Array.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Utils/ScopeExit.hpp"
#include "Krystal.Web.Tests/Loader/PageInFrameFixture.hpp"
#include "Krystal.Web.Tests/Painting/PlacementPages.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/DOM/Trees/TreeQueries.hpp"
#include "Krystal.Web/Geometry/DOMRect.hpp"
#include "Krystal.Web/Geometry/DOMRectList.hpp"
#include "Krystal.Web/Page/FrameView.hpp"
#include "Krystal.Web/Page/Settings.hpp"
#include <algorithm>
#include <format>
#include <string>

namespace krys::web::painting::tests
{
  using web::tests::PageInFrameFixture;

  TEST_CASE("Box layout answers what's at a point as the render tree does", "[Painting][HitTesting]")
  {
    constexpr auto extraPages = std::to_array<PlacementPage>({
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
    auto pages = List<PlacementPage>(std::begin(PlacementPages), std::end(PlacementPages));
    pages.insert(pages.end(), extraPages.begin(), extraPages.end());
    for (const auto &page : pages)
    {
      PageInFrameFixture fixture(u8"<body style='margin:8px;font:16px Ahem'>" + utf8_string(page.Body));
      auto &document = *fixture.Document;
      auto &settings = document.GetSettings();
      auto restore = MakeScopeExit([&, was = settings.UsesBoxLayout] { settings.UsesBoxLayout = was; });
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
    auto restore = MakeScopeExit([&, was = settings.UsesBoxLayout] { settings.UsesBoxLayout = was; });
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
    auto restore = MakeScopeExit([&, was = settings.UsesBoxLayout] { settings.UsesBoxLayout = was; });
    settings.UsesBoxLayout = true;
    // Halfway to the viewer, it's twice as large from the middle: its right edge, 10px past that, is at 70px.
    CHECK(document.ElementFromPoint(68, 40).get() == &fixture.ById(u8"near"));
    CHECK(document.ElementFromPoint(72, 40).get() != &fixture.ById(u8"near"));
    CHECK(document.ElementFromPoint(120, 20).get() == &fixture.ById(u8"front"));
    CHECK(document.ElementFromPoint(120, 80).get() != &fixture.ById(u8"turned"));
  }
}
