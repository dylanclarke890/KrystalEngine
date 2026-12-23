#include "Krystal.Web/SVG/Elements/SVGViewElement.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Core/TypeCast.hpp"
#include "Krystal.Web.Tests/CSS/ResolverTestUtils.hpp"
#include "Krystal.Web.Tests/SVG/SVGTestUtils.hpp"
#include "Krystal.Web/DOM/Nodes/Algorithms/TextAlgorithms.hpp"
#include "Krystal.Web/Infra/Namespaces.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGRoot.hpp"
#include "Krystal.Web/SVG/Elements/SVGSvgElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGTitleElement.hpp"
#include "Krystal.Web/SVG/SVGTransformList.hpp"

namespace krys::web::svg::tests
{
  using css::tests::ResolverFixture;

  namespace
  {
    // Makes an <svg> parsed from @p markup the document element, as in an SVG document.
    void MakeSVGTheDocumentElement(Document &document, DOMStringView id) noexcept
    {
      Ref<Element> svg = ShareRef(*document.GetElementById(id));
      Ref<Element> html = ShareRef(*document.DocumentElement());
      krys_assert(!document.ReplaceChild(*svg, *html).HasException());
    }
  }

  TEST_CASE("SVGViewElement: svgView fragments", "[SVG][SVGViewElement][svg:SVGFragmentIdentifiers]")
  {
    ResolverFixture fixture {
      u8R"html(<!DOCTYPE html><body style="margin: 0"><svg id=s width=200 height=100 viewBox="0 0 100 50">)html"
      u8R"html(</svg><svg id=t viewBox="0 0 10 10"><g id=target /></svg></body>)html"};
    (void)fixture.Document->UpdateLayout();
    auto &svg = ById<SVGSvgElement>(*fixture.Document, u8"s");
    auto &root = Downcast<LegacyRenderSVGRoot>(*svg.Renderer());
    CHECK(root.LocalToBorderBoxTransform() == AffineTransform(2, 0, 0, 2, 0, 0));

    // A view specification replaces the view box and aspect ratio, and adds a transform. The deprecated
    // zoomAndPan() is parsed and ignored.
    CHECK(svg.ScrollToFragment(u8"svgView(viewBox(0,0,50,25);preserveAspectRatio(none);zoomAndPan(disable);"
                               u8"transform(translate(5 5)))"));
    CHECK(svg.UseCurrentView());
    CHECK(svg.CurrentViewBoxRect() == RectF(0, 0, 50, 25));
    REQUIRE(svg.CurrentView());
    CHECK(svg.CurrentView()->Transform == AffineTransform(1, 0, 0, 1, 5, 5));
    (void)fixture.Document->UpdateLayout();
    CHECK(root.LocalToBorderBoxTransform() == AffineTransform(4, 0, 0, 4, 20, 20));

    // Parameters the view leaves out are the <svg>'s own.
    CHECK(svg.ScrollToFragment(u8"svgView(transform(scale(2)))"));
    CHECK_FALSE(svg.CurrentView()->ViewBox);
    CHECK(svg.CurrentViewBoxRect() == RectF(0, 0, 100, 50));
    (void)fixture.Document->UpdateLayout();
    CHECK(root.LocalToBorderBoxTransform() == AffineTransform(4, 0, 0, 4, 0, 0));

    // SVG 2 removed viewTarget().
    auto &other = ById<SVGSvgElement>(*fixture.Document, u8"t");
    CHECK_FALSE(other.ScrollToFragment(u8"svgView(viewTarget(target))"));

    // A view specification that doesn't parse resets the view.
    CHECK_FALSE(svg.ScrollToFragment(u8"svgView(scale(2))"));
    CHECK_FALSE(svg.UseCurrentView());
    CHECK(svg.CurrentViewBoxRect() == RectF(0, 0, 100, 50));
    (void)fixture.Document->UpdateLayout();
    CHECK(root.LocalToBorderBoxTransform() == AffineTransform(2, 0, 0, 2, 0, 0));

    // Neither does anything other than a view specification or a <view>.
    CHECK_FALSE(svg.ScrollToFragment(u8"other"));
  }

  TEST_CASE("SVGViewElement: views of the document's <svg>", "[SVG][SVGViewElement]")
  {
    auto document = ResolverFixture::Parse(
      u8R"html(<svg id=s viewBox="0 0 100 50" preserveAspectRatio="xMinYMin"><view id=v viewBox="0 0 20 10" />)html"
      u8R"html(<view id=w /></svg>)html");
    MakeSVGTheDocumentElement(*document, u8"s");
    auto &svg = ById<SVGSvgElement>(*document, u8"s");
    auto &view = ById<SVGViewElement>(*document, u8"v");

    // A <view> overrides the view attributes it has on the document's <svg>.
    CHECK(svg.ScrollToFragment(u8"v"));
    CHECK(svg.UseCurrentView());
    CHECK(svg.CurrentViewBoxRect() == RectF(0, 0, 20, 10));
    // The <view> has no preserveAspectRatio, so the <svg>'s is used.
    CHECK_FALSE(svg.CurrentView()->PreserveAspectRatio);
    CHECK(svg.PreserveAspectRatio().Align() == svg::Alignment::XMinYMin);
    CHECK(view.TargetElement() == &svg);

    // Changes to the view's attributes follow.
    REQUIRE_FALSE(view.SetAttribute(u8"viewBox", u8"0 0 40 20").HasException());
    CHECK(svg.CurrentViewBoxRect() == RectF(0, 0, 40, 20));

    // Another view replaces it.
    auto &other = ById<SVGViewElement>(*document, u8"w");
    CHECK(svg.ScrollToFragment(u8"w"));
    CHECK(svg.CurrentViewBoxRect() == RectF(0, 0, 100, 50));
    CHECK(other.TargetElement() == &svg);
    CHECK(view.TargetElement() == nullptr);

    // Resetting the scroll anchor goes back to the <svg>'s own view.
    svg.ResetScrollAnchor();
    CHECK_FALSE(svg.UseCurrentView());
    CHECK(svg.CurrentViewBoxRect() == RectF(0, 0, 100, 50));

    // A <view> is never rendered.
    CHECK(view.Renderer() == nullptr);
  }

  TEST_CASE("SVGViewElement: media fragments", "[SVG][SVGViewElement][svg:SVGFragmentIdentifiersDefinitions]")
  {
    auto document = ResolverFixture::Parse(
      u8R"html(<svg id=s width=200 height=100 viewBox="0 0 100 50" preserveAspectRatio="xMinYMin">)html"
      u8R"html(<view id=v viewBox="0 0 20 10" /></svg>)html");
    MakeSVGTheDocumentElement(*document, u8"s");
    auto &svg = ById<SVGSvgElement>(*document, u8"s");
    auto viewBoxAt = [&](DOMStringView fragment)
    {
      svg.ResetScrollAnchor();
      (void)svg.ScrollToFragment(fragment);
      return svg.CurrentViewBoxRect();
    };

    // A rectangle replaces the view box, and nothing else.
    CHECK(viewBoxAt(u8"xywh=10,5,40,20") == RectF(10, 5, 40, 20));
    REQUIRE(svg.CurrentView());
    CHECK_FALSE(svg.CurrentView()->PreserveAspectRatio);
    // Percentages are of its size.
    CHECK(viewBoxAt(u8"xywh=percent:50,50,50,50") == RectF(100, 50, 100, 50));
    CHECK(viewBoxAt(u8"xywh=0,0,0,0") == RectF(0, 0, 100, 50));
    CHECK_FALSE(svg.UseCurrentView());

    // A time can come with any view, and before a rectangle.
    CHECK(viewBoxAt(u8"xywh=10,5,40,20&t=5") == RectF(10, 5, 40, 20));
    CHECK(viewBoxAt(u8"t=5&xywh=10,5,40,20") == RectF(10, 5, 40, 20));
    CHECK(viewBoxAt(u8"v&t=5") == RectF(0, 0, 20, 10));
    CHECK(viewBoxAt(u8"svgView(viewBox(0,0,30,30))&t=5,10") == RectF(0, 0, 30, 30));
    CHECK(viewBoxAt(u8"t=5") == RectF(0, 0, 100, 50));
    CHECK_FALSE(svg.UseCurrentView());
  }

  TEST_CASE("SVGTitleElement: the document's title", "[SVG][SVGTitleElement]")
  {
    auto document = ResolverFixture::Parse(u8R"html(<svg id=s><g><title>Not this</title></g></svg>)html");
    MakeSVGTheDocumentElement(*document, u8"s");

    // Only a <title> that's a child of the document's <svg> counts.
    CHECK(document->Title().empty());

    // Setting the title inserts one as its first child.
    REQUIRE_FALSE(document->Title(u8"  A   title ").HasException());
    auto first = document->DocumentElement()->FirstElementChild();
    REQUIRE(first);
    CHECK(Is<SVGTitleElement>(Downcast<SVGElement>(*first)));
    CHECK(document->Title() == u8"A title");

    // And replaces its text after that.
    REQUIRE_FALSE(document->Title(u8"Another").HasException());
    CHECK(dom::TextAlgorithms::ChildTextContent(*first) == u8"Another");
    CHECK(document->DocumentElement()->ChildElementCount() == 2);
  }
}
