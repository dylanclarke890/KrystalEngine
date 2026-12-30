#include "catch2/catch_approx.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Core/Containers/Array.hpp"
#include "Krystal.Core/Utils/ScopeExit.hpp"
#include "Krystal.Web.Tests/BoxLayout/LayoutTestUtils.hpp"
#include "Krystal.Web.Tests/CSS/ResolverTestUtils.hpp"
#include "Krystal.Web.Tests/Loader/PageInFrameFixture.hpp"
#include "Krystal.Web.Tests/Painting/PlacementPages.hpp"
#include "Krystal.Web.Tests/StringTestUtils.hpp"
#include "Krystal.Web/BoxLayout/LayoutBoxTree.hpp"
#include "Krystal.Web/BoxLayout/Tree/BoxTree.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutInitialContainingBlock.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Extractor/ComputedStyleExtractor.hpp"
#include "Krystal.Web/CSS/Properties/PropertyId.hpp"
#include "Krystal.Web/DOM/Collections/NodeList.hpp"
#include "Krystal.Web/DOM/Nodes/ContainerNode.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/DOM/Ranges/Range.hpp"
#include "Krystal.Web/DOM/Trees/TreeQueries.hpp"
#include "Krystal.Web/Geometry/DOMRect.hpp"
#include "Krystal.Web/Geometry/DOMRectList.hpp"
#include "Krystal.Web/HTML/Elements/HTMLElement.hpp"
#include "Krystal.Web/Page/FrameView.hpp"
#include "Krystal.Web/Page/Settings.hpp"
#include "Krystal.Web/Painting/Placement/FragmentPlacement.hpp"
#include "Krystal.Web/Rendering/RenderElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGForeignObjectElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGSvgElement.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <format>
#include <ranges>
#include <string>

namespace krys::web::painting::tests
{
  using web::tests::PageInFrameFixture;

  namespace
  {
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
    for (const auto &page : PlacementPages)
    {
      PageInFrameFixture fixture(u8"<body style='margin:8px;font:16px Ahem'>" + utf8_string(page.Body));
      auto &document = *fixture.Document;
      auto &settings = document.GetSettings();
      auto restore = MakeScopeExit([&, was = settings.UsesBoxLayout] { settings.UsesBoxLayout = was; });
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
      std::to_array<PlacementPage>(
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
    auto pages = List<PlacementPage>(std::begin(PlacementPages), std::end(PlacementPages));
    pages.insert(pages.end(), extraPages.begin(), extraPages.end());
    for (const auto &page : pages)
    {
      PageInFrameFixture fixture(u8"<body style='margin:8px;font:16px Ahem'>" + utf8_string(page.Body));
      auto &document = *fixture.Document;
      auto &settings = document.GetSettings();
      auto restore = MakeScopeExit([&, was = settings.UsesBoxLayout] { settings.UsesBoxLayout = was; });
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

  TEST_CASE("Box layout answers what's around boxes that columns break", "[Painting][Placement]")
  {
    PageInFrameFixture fixture(
      u8"<body style='margin:0'><div id=columns "
      u8"style='columns:2;width:210px;column-gap:10px;position:relative'>"
      u8"<div style='height:20px'></div><div style='position:relative;margin-left:5px'>"
      u8"<div style='column-span:all;height:20px;margin-left:7px'><i id=in "
      u8"style='display:block;width:9px'>a</i>"
      u8"</div><i id=after style='position:absolute'>b</i></div></div>"
      u8"<div style='columns:3;writing-mode:vertical-rl;width:60px;height:330px'><div id=broken "
      u8"style='width:60px;height:50px'><div style='width:150px;height:50px'></div></div></div>");
    auto &settings = fixture.Document->GetSettings();
    auto restore = MakeScopeExit([&, was = settings.UsesBoxLayout] { settings.UsesBoxLayout = was; });
    settings.UsesBoxLayout = true;
    // What the spanner is in, between the columns and it, isn't around it.
    auto &in = fixture.ById(u8"in");
    CHECK(in.OffsetParent() == &fixture.ById(u8"columns"));
    CHECK(in.OffsetLeft() == 7);
    CHECK(in.OffsetTop() == 10);
    // What's after it is in the same box as what's before, which starts in the second column.
    CHECK(fixture.ById(u8"after").OffsetLeft() == 0);
    CHECK(fixture.ById(u8"after").OffsetTop() == 0);
    // Its overflow goes on in the third column.
    CHECK(fixture.ById(u8"broken").ScrollWidth() == 150);
    CHECK(fixture.ById(u8"broken").ScrollHeight() == 50);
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
    auto restore = MakeScopeExit([&, was = settings.UsesBoxLayout] { settings.UsesBoxLayout = was; });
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
      auto restore = MakeScopeExit([&, was = settings.UsesBoxLayout] { settings.UsesBoxLayout = was; });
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
    auto restore = MakeScopeExit([&, was = settings.UsesBoxLayout] { settings.UsesBoxLayout = was; });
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

  TEST_CASE("Box layout answers where ranges in SVG text are", "[Painting][Placement]")
  {
    layout::tests::RegisterAhem();
    PageInFrameFixture fixture(u8"<body style='margin:0'><svg style='display:block;font:10px Ahem'>"
                               u8"<text id=t x=20 y=30>ab<tspan>cde</tspan></text></svg>");
    auto &document = *fixture.Document;
    auto &settings = document.GetSettings();
    auto restore = MakeScopeExit([&, was = settings.UsesBoxLayout] { settings.UsesBoxLayout = was; });
    settings.UsesBoxLayout = true;
    auto &first = *fixture.ById(u8"t").FirstChild();
    auto &second = *first.NextSibling()->FirstChild();
    auto range = document.CreateRange();
    const auto check = [&](Node &text, uint32 start, uint32 end, double x, double width)
    {
      REQUIRE_FALSE(range->SetStart(text, start).HasException());
      REQUIRE_FALSE(range->SetEnd(text, end).HasException());
      auto rects = range->GetClientRects();
      REQUIRE(rects->Length() == 1u);
      CHECK(rects->Item(0)->X() == Catch::Approx(x));
      CHECK(rects->Item(0)->Y() == Catch::Approx(22));
      CHECK(rects->Item(0)->Width() == Catch::Approx(width));
      CHECK(rects->Item(0)->Height() == Catch::Approx(10));
    };
    check(first, 0, 2, 20, 20);
    check(first, 1, 2, 30, 10);
    check(second, 0, 3, 40, 30);
    check(second, 1, 2, 50, 10);
  }

  TEST_CASE("Element geometry: hidden controls take no space in the box layout", "[Painting][Placement]")
  {
    web::tests::PageInFrameFixture fixture(
      u8"<!DOCTYPE html><style>.h{display:none}</style><div id=d><select class=h><option>o</select>"
      u8"<select class=h multiple><option>o</select><button class=h>b</button><input class=h>"
      u8"<input class=h type=range><input class=h type=file><textarea class=h></textarea>"
      u8"<progress class=h></progress><img class=h width=9 height=9><canvas class=h></canvas></div>",
      {400, 300});
    auto &settings = fixture.Document->GetSettings();
    auto restore = MakeScopeExit([&, was = settings.UsesBoxLayout] { settings.UsesBoxLayout = was; });
    settings.UsesBoxLayout = true;
    (void)fixture.Document->UpdateLayout();
    auto &container = fixture.ById(u8"d");
    REQUIRE(painting::PlacementOf(container));
    CHECK(container.OffsetHeight() == 0);
    for (auto child = container.FirstElementChild(); child; child = child->NextElementSibling())
    {
      INFO(web::tests::Narrow(child->TagName()));
      CHECK(child->OffsetWidth() == 0);
      CHECK(child->GetClientRects()->Length() == 0u);
    }
  }

  TEST_CASE("Element geometry: SVG intersection and enclosure lists are the same from the box layout",
            "[Painting][Placement]")
  {
    web::tests::PageInFrameFixture fixture(
      u8"<!DOCTYPE html><svg id=svg width=200 height=100><rect id=a width=20 height=20 />"
      u8"<g transform='translate(50,10) scale(2)'><circle id=b cx=10 cy=10 r=8 stroke=red stroke-width=4 />"
      u8"<rect id=c x=30 width=5 height=5 pointer-events=none /></g><g display=none><rect id=d width=9 "
      u8"height=9 /></g><text id=e x=120 y=60>text</text><line id=f x1=0 y1=90 x2=100 y2=90 stroke=red />"
      u8"<use id=g href=#a x=150 /></svg>",
      {400, 300});
    auto &settings = fixture.Document->GetSettings();
    auto restore = MakeScopeExit([&, was = settings.UsesBoxLayout] { settings.UsesBoxLayout = was; });
    auto &svg = Downcast<SVGSvgElement>(Downcast<SVGElement>(fixture.ById(u8"svg")));
    auto lists = [&](bool usesBoxLayout)
    {
      settings.UsesBoxLayout = usesBoxLayout;
      (void)fixture.Document->UpdateLayout();
      REQUIRE((painting::PlacementOf(svg) != nullptr) == usesBoxLayout);
      std::string found;
      for (auto [x, y, width, height] : {std::array {0., 0., 200., 100.}, std::array {10., 10., 5., 5.},
                                         std::array {50., 10., 45., 45.}, std::array {90., 40., 60., 30.},
                                         std::array {0., 80., 300., 40.}, std::array {150., 0., 30., 30.}})
      {
        auto rect = DOMRect::Create(x, y, width, height);
        auto add = [&](const auto &nodes)
        {
          for (uint32 index = 0; index < nodes->Length(); ++index)
          {
            const auto &element = Downcast<Element>(*nodes->Item(index));
            found += web::tests::Narrow(element.GetAttribute(u8"id").value_or(DOMString()));
          }
          found += "/";
        };
        add(svg.GetIntersectionList(*rect, nullptr));
        add(svg.GetEnclosureList(*rect, nullptr));
        found += " ";
      }
      return found;
    };
    auto expected = lists(false);
    CHECK(expected.starts_with("a"));
    CHECK(lists(true) == expected);
  }

  TEST_CASE("FragmentPlacement: fragments are where they are however they're asked for",
            "[Painting][Placement]")
  {
    auto cells = utf8_string {};
    for (auto index = 0; index < 40; ++index)
    {
      cells += u8"<i>cell</i> ";
    }
    css::tests::ResolverFixture page {
      u8"<!DOCTYPE html><style>.t { transform: rotate(9deg) scale(1.1) } .s { overflow: auto; height: 40px } "
      u8".p "
      u8"{ position: absolute; left: 9px; top: 7px }</style><body><p>one <b>two <u>three</u></b></p><div "
      u8"class=t>four<div class=s><p>five<span class=p>six</span></p><div "
      u8"class=t>seven</div></div></div><div "
      u8"style='columns: 2'>eight<br>nine<p>ten<br>eleven</p></div><table><col><tr><td>twelve<td "
      u8"class=t>thirteen</table><div style='position: relative; clip-path: none' class=s><span "
      u8"class=p>fourteen</span></div><svg width=20 height=20><g transform='scale(2)'><rect width=5 "
      u8"height=5></rect></g></svg><svg width=90 height=60 style='margin: 3px'><defs><symbol id=m viewBox='0 "
      u8"0 4 "
      u8"4'><rect width=4 height=4></rect></symbol></defs><g transform='rotate(20)'><use href='#m' x=5 "
      u8"width=8 "
      u8"height=8></use><svg x=6 y=7><circle r=3></circle></svg></g><text y=20>twenty-six <tspan "
      u8"x=9>twenty-seven</tspan></text><foreignObject x=4 y=30 width=40 "
      u8"height=20><b>twenty-eight</b></foreignObject></svg><div style='columns: 2'><div "
      u8"class=t><p>fifteen<p style='column-span: "
      u8"all'>"
      u8"sixteen <i>seventeen</i><p>eighteen</div><div><p>nineteen<div style='column-span: all'><p>twenty"
      u8"</div></div></div><div class=s><div style='position: sticky; top: 3px'>twenty-one<div "
      u8"style='position: "
      u8"fixed; top: 4px'>twenty-two <b>twenty-three</b></div></div><p>twenty-four<div style='clip: "
      u8"rect(1px, 9px, "
      u8"9px, 1px); position: absolute'>twenty-five</div></div><p>"
      + cells + u8"</p>"};
    (void)page.Document->UpdateLayout();
    auto tree = layout::BoxTree::Build(*page.Document);
    auto root = layout::LayoutBoxTree(tree, LayoutSize(400, 300));
    auto scrolled = painting::FragmentScrollStates {};
    scrolled[&tree.Root()].Position = {2, 11};
    List<const Node *> nodes;
    const auto list = [&](const auto &self, const Node &node) -> void
    {
      nodes.push_back(&node);
      if (const auto *element = DynamicDowncast<Element>(node);
          element && element->GetAttribute(u8"class") == u8"s" && tree.BoxOf(node))
      {
        scrolled[tree.BoxOf(node)].Position = {3, 5};
      }
      const auto *container = DynamicDowncast<ContainerNode>(node);
      for (const auto *child = container ? container->FirstChild() : nullptr; child;
           child = child->NextSibling())
      {
        self(self, *child);
      }
    };
    list(list, *page.Document->Body());
    // What a `<use>` shows is in a shadow tree.
    for (const auto *node : List<const Node *>(nodes))
    {
      const auto *element = DynamicDowncast<Element>(*node);
      if (const auto *shadowRoot = element ? element->UserAgentShadowRoot() : nullptr)
      {
        list(list, *shadowRoot);
      }
    }
    // What's in a `<foreignObject>` has all of them placed at once.
    const auto all = painting::FragmentPlacement(tree, root, scrolled);
    const auto oneByOne = painting::FragmentPlacement(tree, root, scrolled);
    const auto isInForeignObject = [](const Node &node)
    {
      for (const auto *parent = node.ParentElement(); parent; parent = parent->ParentElement())
      {
        if (const auto *svg = DynamicDowncast<SVGElement>(*parent); svg && Is<SVGForeignObjectElement>(*svg))
        {
          return true;
        }
      }
      return false;
    };
    const auto foreign =
      std::ranges::find_if(nodes, [&](const Node *node) { return isInForeignObject(*node); });
    REQUIRE(foreign != nodes.end());
    CHECK(!all.FragmentsOf(**foreign).empty());
    size_t inSVG = 0;
    const auto clipRect = [](const painting::FragmentOverflowClip &)
    {
      return RectF(0, 0, 60, 30);
    };
    for (const auto *node : nodes)
    {
      if (isInForeignObject(*node))
      {
        continue;
      }
      const auto expected = all.FragmentsOf(*node);
      const auto placed = oneByOne.FragmentsOf(*node);
      REQUIRE(placed.size() == expected.size());
      inSVG += !placed.empty() && placed.front().SVG;
      for (size_t index = 0; index < placed.size(); ++index)
      {
        CHECK(placed[index].Fragment == expected[index].Fragment);
        CHECK(placed[index].Parent == expected[index].Parent);
        CHECK(placed[index].Item == expected[index].Item);
        CHECK(placed[index].Rect == expected[index].Rect);
        CHECK(placed[index].LayoutLocation == expected[index].LayoutLocation);
        CHECK(placed[index].StickyOffset == expected[index].StickyOffset);
        CHECK(oneByOne.ToView(placed[index], placed[index].Rect).BoundingBox()
              == all.ToView(expected[index], expected[index].Rect).BoundingBox());
        CHECK(oneByOne.ClippedRectOf(placed[index], placed[index].Rect, nullptr, clipRect)
              == all.ClippedRectOf(expected[index], expected[index].Rect, nullptr, clipRect));
      }
    }
    CHECK(inSVG >= 9);
    REQUIRE(nodes.size() > 64);
    const auto forwards = painting::FragmentPlacement(tree, root, {});
    const auto backwards = painting::FragmentPlacement(tree, root, {});
    for (const auto *node : nodes)
    {
      (void)forwards.FragmentsOf(*node);
    }
    for (const auto *node : nodes | std::views::reverse)
    {
      (void)backwards.FragmentsOf(*node);
    }
    size_t count = 0;
    for (const auto *node : nodes)
    {
      const auto one = forwards.FragmentsOf(*node);
      const auto other = backwards.FragmentsOf(*node);
      REQUIRE(one.size() == other.size());
      for (size_t index = 0; index < one.size(); ++index)
      {
        CHECK(one[index].Fragment == other[index].Fragment);
        CHECK(one[index].Item == other[index].Item);
        CHECK(one[index].Rect == other[index].Rect);
        CHECK(one[index].LayoutLocation == other[index].LayoutLocation);
        CHECK(forwards.ToView(one[index], one[index].Rect).BoundingBox()
              == backwards.ToView(other[index], other[index].Rect).BoundingBox());
        ++count;
      }
      // Each by itself.
      const auto alone = painting::FragmentPlacement(tree, root, {});
      const auto placed = alone.FragmentsOf(*node);
      REQUIRE(placed.size() == one.size());
      for (size_t index = 0; index < placed.size(); ++index)
      {
        CHECK(placed[index].Rect == one[index].Rect);
        CHECK(alone.ToView(placed[index], placed[index].Rect).BoundingBox()
              == forwards.ToView(one[index], one[index].Rect).BoundingBox());
      }
    }
    CHECK(count > 80);

    // What was placed before, scrolled otherwise, leaves nothing behind.
    auto again = painting::FragmentPlacement(tree, root, scrolled);
    for (const auto *node : nodes)
    {
      (void)again.FragmentsOf(*node);
    }
    again.PlaceAgain(root, {});
    for (const auto *node : nodes)
    {
      const auto placed = again.FragmentsOf(*node);
      const auto expected = forwards.FragmentsOf(*node);
      REQUIRE(placed.size() == expected.size());
      for (size_t index = 0; index < placed.size(); ++index)
      {
        CHECK(placed[index].Fragment == expected[index].Fragment);
        CHECK(placed[index].Item == expected[index].Item);
        CHECK(placed[index].Rect == expected[index].Rect);
        CHECK(placed[index].StickyOffset == expected[index].StickyOffset);
        CHECK(again.ToView(placed[index], placed[index].Rect).BoundingBox()
              == forwards.ToView(expected[index], expected[index].Rect).BoundingBox());
      }
    }
  }
}
