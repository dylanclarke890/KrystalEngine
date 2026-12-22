#include "Krystal.Web/SVG/Elements/SVGGeometryElement.hpp"
#include "catch2/catch_approx.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Core/TypeCast.hpp"
#include "Krystal.Web.Tests/CSS/ResolverTestUtils.hpp"
#include "Krystal.Web.Tests/SVG/SVGTestUtils.hpp"
#include "Krystal.Web/Rendering/RenderElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGCircleElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGEllipseElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGLineElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGPolygonElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGPolylineElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGRectElement.hpp"
#include "Krystal.Web/SVG/SVGNames.hpp"
#include "Krystal.Web/SVG/SVGPoint.hpp"
#include "Krystal.Web/SVG/SVGPointList.hpp"
#include "Krystal.Web/SVG/SVGRect.hpp"
#include <limits>
#include <numbers>

namespace krys::web::svg::tests
{
  using Catch::Approx;
  using css::tests::ResolverFixture;

  TEST_CASE("SVGGeometryElement: the shapes' attributes", "[SVG][SVGGeometryElement]")
  {
    auto document = ResolverFixture::Parse(
      u8R"html(<svg><rect id=rect x=1 y=2 width=30% height=4 rx=5 ry=-6 /><circle id=circle cx=1 cy=2 r=3 />)html"
      u8R"html(<ellipse id=ellipse cx=1 cy=2 rx=3 ry=4 /><line id=line x1=1 y1=2 x2=3 y2=4em />)html"
      u8R"html(<polygon id=polygon points="0,0 10,0 10 10" /><polyline id=polyline points="1 2 3" /></svg>)html");

    auto &rect = ById<SVGRectElement>(*document, u8"rect");
    CHECK(rect.X().ToString() == u8"1");
    CHECK(rect.Width().ToString() == u8"30%");
    CHECK(rect.Rx().ToString() == u8"5");
    // Negative radii are reported as errors, but kept (the ry property ignores them).
    CHECK(rect.Ry().ToString() == u8"-6");
    CHECK(rect.IsAnimatedPropertyAttribute(SVGNames::WidthAttr()));
    CHECK_FALSE(rect.IsAnimatedPropertyAttribute(SVGNames::CxAttr()));

    auto &circle = ById<SVGCircleElement>(*document, u8"circle");
    CHECK(circle.R().ToString() == u8"3");

    auto &ellipse = ById<SVGEllipseElement>(*document, u8"ellipse");
    CHECK(ellipse.Ry().ToString() == u8"4");

    // A line has relative lengths only when its coordinates do.
    auto &line = ById<SVGLineElement>(*document, u8"line");
    CHECK(line.Y2().ToString() == u8"4em");
    CHECK(line.HasRelativeLengths());
    REQUIRE_FALSE(line.SetAttribute(u8"y2", u8"4").HasException());
    CHECK_FALSE(line.HasRelativeLengths());

    // An odd number of coordinates drops the last; the points are kept up to an error.
    auto &polygon = ById<SVGPolygonElement>(*document, u8"polygon");
    CHECK(polygon.Points().NumberOfItems() == 3);
    CHECK(polygon.Points().ValueAsString() == u8"0 0 10 0 10 10");
    auto &polyline = ById<SVGPolylineElement>(*document, u8"polyline");
    CHECK(polyline.Points().ValueAsString() == u8"1 2");
    REQUIRE_FALSE(polyline.SetAttribute(u8"points", u8"5,6 7,8").HasException());
    CHECK(polyline.Points().NumberOfItems() == 2);

    auto &pathLength = rect.PathLengthAnimated();
    CHECK(pathLength.BaseVal() == 0);
    CHECK_FALSE(rect.PathLength());
    REQUIRE_FALSE(rect.SetAttribute(u8"pathLength", u8" 12.5 ").HasException());
    CHECK(rect.PathLength() == 12.5f);
    // pathLength is a <number>: anything else is an error, which leaves it as if it were absent.
    REQUIRE_FALSE(rect.SetAttribute(u8"pathLength", u8"12.5px").HasException());
    CHECK_FALSE(rect.PathLength());
    CHECK(pathLength.BaseVal() == 0);
  }

  TEST_CASE("SVGGeometryElement: lengths and points",
            "[SVG][SVGGeometryElement][svg:InterfaceSVGGeometryElement]")
  {
    ResolverFixture fixture {
      u8R"html(<!DOCTYPE html><body><svg width=200 height=100><rect id=rect x=10 y=10 width=30 height=40 />)html"
      u8R"html(<circle id=circle cx=50 cy=50 r=10 /><line id=line x1=0 y1=0 x2=30 y2=40 stroke=black />)html"
      u8R"html(<polyline id=polyline points="0,0 10,0 10,10" fill=none stroke=black stroke-width=2 />)html"
      u8R"html(<ellipse id=ellipse cx=50 cy=50 rx=10 />)html"
      u8R"html(</svg><svg style="display: none"><rect id=unrendered width=10 height=10 /></svg></body>)html"};

    // The perimeter of the shape's path.
    CHECK(ById<SVGRectElement>(*fixture.Document, u8"rect").GetTotalLength().Value() == Approx(140));
    CHECK(ById<SVGCircleElement>(*fixture.Document, u8"circle").GetTotalLength().Value()
          == Approx(20 * std::numbers::pi_v<float>).epsilon(0.01));
    auto &line = ById<SVGLineElement>(*fixture.Document, u8"line");
    CHECK(line.GetTotalLength().Value() == Approx(50));

    // An ellipse's auto radius is its other one.
    auto &ellipse = ById<SVGEllipseElement>(*fixture.Document, u8"ellipse");
    CHECK(ellipse.GetTotalLength().Value() == Approx(20 * std::numbers::pi_v<float>).epsilon(0.01));

    // Points along it, clamped to its length.
    auto point = line.GetPointAtLength(25);
    REQUIRE_FALSE(point.HasException());
    CHECK(point.Value()->Value().X() == Approx(15));
    CHECK(point.Value()->Value().Y() == Approx(20));
    auto end = line.GetPointAtLength(100);
    REQUIRE_FALSE(end.HasException());
    CHECK(end.Value()->Value() == PointF(30, 40));
    auto start = line.GetPointAtLength(-5);
    REQUIRE_FALSE(start.HasException());
    CHECK(start.Value()->Value() == PointF(0, 0));

    // A non-rendered shape's geometry isn't computed, so the queries throw.
    auto &unrendered = ById<SVGRectElement>(*fixture.Document, u8"unrendered");
    CHECK(unrendered.GetTotalLength().HasException());
    CHECK(unrendered.GetPointAtLength(1).HasException());
    CHECK(unrendered.IsPointInFill({5, 5}).HasException());
    CHECK(unrendered.IsPointInStroke({5, 5}).HasException());

    // Hit testing in the shape's own coordinates, whatever its fill and stroke.
    auto &rect = ById<SVGRectElement>(*fixture.Document, u8"rect");
    CHECK(rect.IsPointInFill({20, 20}).Value());
    CHECK_FALSE(rect.IsPointInFill({5, 20}).Value());
    CHECK_FALSE(rect.IsPointInStroke({10, 20}).Value());

    auto &polyline = ById<SVGPolylineElement>(*fixture.Document, u8"polyline");
    CHECK(polyline.IsPointInFill({8, 2}).Value());
    CHECK(polyline.IsPointInStroke({5, 0.5f}).Value());
    CHECK_FALSE(polyline.IsPointInStroke({5, 2}).Value());

    // A point that isn't finite is in neither.
    CHECK_FALSE(rect.IsPointInFill({std::numeric_limits<double>::infinity(), 20}).Value());
    CHECK_FALSE(rect.IsPointInStroke({10, std::numeric_limits<double>::quiet_NaN()}).Value());

    // getBBox is the object bounding box, in the element's coordinates.
    auto bbox = rect.GetBBox();
    CHECK(bbox == RectF(10, 10, 30, 40));
    CHECK(unrendered.GetBBox() == RectF());
  }

  TEST_CASE("SVGGeometryElement: changes", "[SVG][SVGGeometryElement]")
  {
    ResolverFixture fixture {
      u8R"html(<!DOCTYPE html><body><svg width=200 height=100><rect id=rect x=10 y=10 width=30 height=40 />)html"
      u8R"html(<line id=line x1=0 y1=0 x2=30 y2=40 stroke=black />)html"
      u8R"html(<polygon id=polygon points="0,0 10,0 10,10" />)html"
      u8R"html(<path id=path d="M 0 0 L 100 0" stroke=black stroke-dasharray="10 5" pathLength=10 /></svg></body>)html"};

    // Presentation attributes change the style, and the shape follows.
    auto &rect = ById<SVGRectElement>(*fixture.Document, u8"rect");
    REQUIRE_FALSE(rect.SetAttribute(u8"width", u8"50").HasException());
    CHECK(rect.GetBBox() == RectF(10, 10, 50, 40));
    REQUIRE_FALSE(rect.SetAttribute(u8"style", u8"x: 20px").HasException());
    CHECK(rect.GetBBox() == RectF(20, 10, 50, 40));

    // Other attributes update the shape directly.
    auto &line = ById<SVGLineElement>(*fixture.Document, u8"line");
    REQUIRE_FALSE(line.SetAttribute(u8"x2", u8"60").HasException());
    CHECK(line.GetBBox() == RectF(0, 0, 60, 40));
    auto &polygon = ById<SVGPolygonElement>(*fixture.Document, u8"polygon");
    REQUIRE_FALSE(polygon.SetAttribute(u8"points", u8"0,0 20,0 20,30").HasException());
    CHECK(polygon.GetBBox() == RectF(0, 0, 20, 30));

    // pathLength scales the dashes by the path's length over it: 100 on and 50 off rather than 10 and 5.
    auto &path = ById<SVGGeometryElement>(*fixture.Document, u8"path");
    CHECK(path.IsPointInStroke({12, 0}).Value());
    CHECK_FALSE(path.IsPointInStroke({120, 0}).Value());
    CHECK(path.PathLength() == 10);

    // A pathLength of 0 scales them infinitely, so the first dash covers the whole path; a negative one is an
    // error, as if it were absent.
    REQUIRE_FALSE(path.SetAttribute(u8"pathLength", u8"0").HasException());
    CHECK(path.PathLength() == 0);
    CHECK(path.IsPointInStroke({60, 0}).Value());
    REQUIRE_FALSE(path.SetAttribute(u8"pathLength", u8"-1").HasException());
    CHECK_FALSE(path.PathLength());
    CHECK(path.PathLengthAnimated().BaseVal() == 0);
    CHECK_FALSE(path.IsPointInStroke({12, 0}).Value());
  }
}
