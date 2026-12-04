#include "Krystal.Web/Graphics/Paths/Path.hpp"
#include "catch2/catch_approx.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Maths/Geometry/AffineTransform.hpp"
#include "Krystal.Maths/Geometry/RoundedRect.hpp"
#include "Krystal.Paint/Path.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContext.hpp"
#include "Krystal.Web/Graphics/Paths/PathMeasure.hpp"
#include <cmath>
#include <numbers>

namespace krys::web::tests
{
  using Catch::Approx;
  using ElementType = PathElement::Type;

  namespace
  {
    KRYS_NODISCARD List<ElementType> ElementTypes(const Path &path) noexcept
    {
      List<ElementType> types;
      path.ApplyElements([&](const PathElement &element) { types.push_back(element.ElementType); });
      return types;
    }
  }

  TEST_CASE("Path", "[Graphics][Path]")
  {
    Path empty;
    CHECK(empty.IsEmpty());
    CHECK(empty.BoundingRect() == RectF {});
    CHECK(empty.CurrentPoint() == PointF {0, 0});
    CHECK_FALSE(empty.IsClosed());

    SECTION("a single line")
    {
      Path line;
      line.MoveTo({0, 0});
      line.AddLineTo({30, 40});
      CHECK_FALSE(line.IsEmpty());
      CHECK(line.DefinitelySingleLine());
      CHECK(line.CurrentPoint() == PointF {30, 40});
      CHECK(line.Length() == Approx(50));
      CHECK(line.PointAtLength(25).X() == Approx(15));
      CHECK(line.PointAtLength(25).Y() == Approx(20));
      CHECK(line.BoundingRect() == RectF {0, 0, 30, 40});
      CHECK(ElementTypes(line) == List<ElementType> {ElementType::MoveToPoint, ElementType::AddLineToPoint});
    }

    SECTION("a closed polyline")
    {
      Path triangle;
      triangle.MoveTo({0, 0});
      triangle.AddLineTo({10, 0});
      triangle.AddLineTo({10, 10});
      triangle.CloseSubpath();
      CHECK(triangle.IsClosed());
      CHECK_FALSE(triangle.DefinitelySingleLine());
      CHECK(triangle.BoundingRect() == RectF {0, 0, 10, 10});
      CHECK(triangle.FastBoundingRect() == RectF {0, 0, 10, 10});
      CHECK(ElementTypes(triangle)
            == List<ElementType> {ElementType::MoveToPoint, ElementType::AddLineToPoint,
                                  ElementType::AddLineToPoint, ElementType::CloseSubpath});
      // Around the three sides: 10 + 10 + sqrt(200).
      CHECK(triangle.Length() == Approx(20 + std::sqrt(200.0)));

      // The same polygon from points.
      Path polygon {List<PointF> {{0, 0}, {10, 0}, {10, 10}}};
      CHECK(polygon.IsClosed());
      CHECK(polygon.BoundingRect() == RectF {0, 0, 10, 10});
      CHECK(polygon.DefinitelyEqual(triangle));
    }

    SECTION("curves")
    {
      Path quad;
      quad.MoveTo({0, 0});
      quad.AddQuadCurveTo({50, 100}, {100, 0});
      // The curve peaks at half its control point's height.
      CHECK(quad.BoundingRect().Height() == Approx(50));
      // The fast bounding rect includes the control point.
      CHECK(quad.FastBoundingRect().Height() == Approx(100));

      Path cubic;
      cubic.MoveTo({0, 0});
      cubic.AddBezierCurveTo({0, 100}, {100, 100}, {100, 0});
      CHECK(cubic.BoundingRect().Height() == Approx(75));
      CHECK(ElementTypes(cubic)
            == List<ElementType> {ElementType::MoveToPoint, ElementType::AddCurveToPoint});
    }

    SECTION("shapes")
    {
      Path rect;
      rect.AddRect({5, 5, 20, 10});
      CHECK(rect.BoundingRect() == RectF {5, 5, 20, 10});

      Path ellipse;
      ellipse.AddEllipseInRect({0, 0, 20, 10});
      CHECK(ellipse.BoundingRect() == RectF {0, 0, 20, 10});

      Path rounded;
      rounded.AddRoundedRect(RoundedRect {RectF {0, 0, 40, 20}, RoundedRect::Radii {5}});
      CHECK(rounded.BoundingRect() == RectF {0, 0, 40, 20});

      // Radii that don't fit make a plain rect.
      Path oversized;
      oversized.AddRoundedRect(RoundedRect {RectF {0, 0, 10, 10}, RoundedRect::Radii {20}});
      Path plain;
      plain.AddRect({0, 0, 10, 10});
      CHECK(oversized.DefinitelyEqual(plain));

      Path arc;
      arc.AddArc({0, 0}, 10, 0, std::numbers::pi_v<float>, RotationDirection::Clockwise);
      CHECK(arc.BoundingRect().Width() == Approx(20));
    }

    SECTION("transforms")
    {
      Path path;
      path.MoveTo({0, 0});
      path.AddLineTo({10, 10});
      path.AddLineTo({20, 0});

      auto copy = path;
      path.Translate({5, 5});
      CHECK(path.BoundingRect() == RectF {5, 5, 20, 10});
      // Copies don't see each other's changes.
      CHECK(copy.BoundingRect() == RectF {0, 0, 20, 10});

      path.Transform(AffineTransform().Scale(2));
      CHECK(path.BoundingRect() == RectF {10, 10, 40, 20});

      Path combined;
      combined.AddRect({0, 0, 1, 1});
      combined.AddPath(copy, AffineTransform::CreateTranslation({100, 0}));
      CHECK(combined.BoundingRect() == RectF {0, 0, 120, 10});

      combined.Clear();
      CHECK(combined.IsEmpty());
    }
  }

  TEST_CASE("Path: contains", "[Graphics][Path]")
  {
    CHECK_FALSE(Path().Contains({0, 0}));

    Path rect;
    rect.AddRect({10, 10, 20, 20});
    CHECK(rect.Contains({15, 15}));
    CHECK_FALSE(rect.Contains({5, 15}));
    CHECK_FALSE(rect.Contains({35, 15}));

    SECTION("an open subpath is filled as if closed")
    {
      Path triangle;
      triangle.MoveTo({0, 0});
      triangle.AddLineTo({40, 0});
      triangle.AddLineTo({0, 40});
      CHECK(triangle.Contains({10, 10}));
      CHECK_FALSE(triangle.Contains({30, 30}));
    }

    SECTION("wind rules")
    {
      // Two rects wound the same way: the inner one is filled with nonzero, a hole with evenodd.
      Path nested;
      nested.AddRect({0, 0, 40, 40});
      nested.AddRect({10, 10, 20, 20});
      CHECK(nested.Contains({20, 20}));
      CHECK_FALSE(nested.Contains({20, 20}, WindRule::EvenOdd));
      CHECK(nested.Contains({5, 5}, WindRule::EvenOdd));
    }

    SECTION("curves")
    {
      Path ellipse;
      ellipse.AddEllipseInRect({0, 0, 40, 20});
      CHECK(ellipse.Contains({20, 10}));
      CHECK(ellipse.Contains({2, 10}));
      CHECK_FALSE(ellipse.Contains({2, 2}));

      Path rounded;
      rounded.AddRoundedRect(RoundedRect({0, 0, 40, 40}, RoundedRect::Radii(10)));
      CHECK(rounded.Contains({20, 1}));
      CHECK_FALSE(rounded.Contains({1, 1}));
    }
  }

  TEST_CASE("Path: strokes", "[Graphics][Path]")
  {
    Path line;
    line.MoveTo({10, 10});
    line.AddLineTo({50, 10});

    auto applier = [](GraphicsContext &context)
    {
      context.SetStrokeThickness(4);
      context.SetLineCap(LineCap::Round);
      context.SetLineJoin(LineJoin::Bevel);
      context.SetMiterLimit(2);
      context.SetLineDash({3, 1}, 2);
    };

    // The applier's style is the one stroked: 4 wide, dashed 3 on and 1 off from 2 in, with round caps.
    CHECK(line.StrokeContains({30, 11}, applier));
    CHECK_FALSE(line.StrokeContains({30, 13}, applier));
    const auto bounds = line.StrokeBoundingRect(applier);
    CHECK(bounds.X() == Catch::Approx(8).margin(0.05));
    CHECK(bounds.Y() == Catch::Approx(8).margin(0.05));
    CHECK(bounds.MaxX() == Catch::Approx(52).margin(0.05));
    CHECK(bounds.MaxY() == Catch::Approx(12).margin(0.05));

    // Without an applier, the stroke is a solid one 1 wide, with butt caps.
    auto nothing = [](GraphicsContext &) {};
    CHECK(line.StrokeContains({30, 10.4f}, nothing));
    CHECK_FALSE(line.StrokeContains({30, 10.6f}, nothing));
    CHECK(line.StrokeBoundingRect() == RectF(10, 9.5f, 40, 1));

    // An empty path has no stroke.
    CHECK_FALSE(Path().StrokeContains({0, 0}, applier));
    CHECK(Path().StrokeBoundingRect(applier) == RectF());
  }

  TEST_CASE("Path: transforming shapes", "[Graphics][Path]")
  {
    // A rect under a transform isn't a rect, but its lines transform exactly.
    Path rect;
    rect.AddRect({10, 8, 20, 48});
    rect.Transform(AffineTransform().Scale(3, 1));
    CHECK(rect.BoundingRect() == RectF(30, 8, 60, 48));
    CHECK(ElementTypes(rect)
          == List<ElementType> {ElementType::MoveToPoint, ElementType::AddLineToPoint,
                                ElementType::AddLineToPoint, ElementType::AddLineToPoint,
                                ElementType::CloseSubpath});

    Path ellipse;
    ellipse.MoveTo({0, 0});
    ellipse.AddEllipseInRect({0, 0, 10, 10});
    ellipse.Transform(AffineTransform::CreateTranslation({5, 5}));
    CHECK(ellipse.BoundingRect() == RectF(5, 5, 10, 10));
  }

  TEST_CASE("Path: arcs", "[Graphics][Path]")
  {
    constexpr float pi = std::numbers::pi_v<float>;

    SECTION("an arc is a move and beziers of at most a quarter turn")
    {
      Path circle;
      circle.AddArc({50, 50}, 10, 0, 2 * pi, RotationDirection::Clockwise);
      CHECK(ElementTypes(circle)
            == List<ElementType> {ElementType::MoveToPoint, ElementType::AddCurveToPoint,
                                  ElementType::AddCurveToPoint, ElementType::AddCurveToPoint,
                                  ElementType::AddCurveToPoint});
      CHECK(circle.Contains({50, 50}));
      CHECK(circle.Contains({59, 50}));
      CHECK_FALSE(circle.Contains({59, 59}));

      // The end point is y-down: a quarter turn clockwise from the right is at the bottom.
      Path quarter;
      quarter.AddArc({0, 0}, 10, 0, pi / 2, RotationDirection::Clockwise);
      CHECK(quarter.CurrentPoint().X() == Approx(0).margin(1e-4));
      CHECK(quarter.CurrentPoint().Y() == Approx(10));
    }

    SECTION("after a current point, an arc starts with a line")
    {
      Path path;
      path.MoveTo({0, 0});
      path.AddArc({20, 0}, 5, pi, 0, RotationDirection::Counterclockwise);
      auto types = ElementTypes(path);
      REQUIRE(types.size() >= 3u);
      CHECK(types[0] == ElementType::MoveToPoint);
      CHECK(types[1] == ElementType::AddLineToPoint);
      CHECK(types[2] == ElementType::AddCurveToPoint);
      // With y down, anticlockwise from the left to the right goes under the bottom.
      CHECK(path.Contains({20, 3}));
      CHECK_FALSE(path.Contains({20, -3}));
    }

    SECTION("arcTo rounds the corner between its lines")
    {
      Path path;
      path.MoveTo({0, 0});
      path.AddLineTo({20, 0});
      path.AddArcTo({40, 0}, {40, 40}, 10);
      CHECK(path.CurrentPoint().X() == Approx(40));
      CHECK(path.CurrentPoint().Y() == Approx(10));
      path.AddLineTo({40, 40});
      path.AddLineTo({0, 40});
      path.CloseSubpath();
      // The corner is cut off.
      CHECK(path.Contains({35, 5}));
      CHECK_FALSE(path.Contains({39.5f, 0.5f}));

      // Parallel lines make a line to the corner.
      Path straight;
      straight.MoveTo({0, 0});
      straight.AddArcTo({10, 0}, {20, 0}, 5);
      CHECK(straight.CurrentPoint() == PointF(10, 0));
    }

    SECTION("rotated ellipses rotate about their centres, in radians")
    {
      Path ellipse;
      ellipse.AddEllipse({50, 50}, 20, 5, pi / 2, 0, 2 * pi, RotationDirection::Clockwise);
      CHECK(ellipse.Contains({50, 65}));
      CHECK_FALSE(ellipse.Contains({65, 50}));
      CHECK(ellipse.CurrentPoint().X() == Approx(50).margin(1e-3));
      CHECK(ellipse.CurrentPoint().Y() == Approx(70));
    }

    SECTION("transforming an arc keeps it")
    {
      Path circle;
      circle.AddArc({0, 0}, 10, 0, 2 * pi, RotationDirection::Clockwise);
      circle.Transform(AffineTransform::CreateTranslation({100, 0}));
      CHECK(circle.Contains({100, 0}));
      CHECK_FALSE(circle.Contains({0, 0}));
    }

    SECTION("adding a path to an empty one")
    {
      Path rect;
      rect.AddRect({0, 0, 10, 10});
      Path path;
      path.AddPath(rect, AffineTransform::CreateTranslation({5, 0}));
      CHECK(path.FastBoundingRect() == RectF(5, 0, 10, 10));
    }
  }

  TEST_CASE("Path: shapes start where SVG and CSS shapes start, and close", "[Graphics][Path]")
  {
    // https://svgwg.org/svg2-draft/shapes.html#CircleElement
    // https://drafts.csswg.org/motion-1/#offset-path-property
    SECTION("an ellipse at its rightmost point, clockwise")
    {
      Path ellipse;
      ellipse.AddEllipseInRect({10, 10, 80, 40});
      CHECK(ellipse.PointAtLength(0) == PointF(90, 30));
      // A quarter of the way round, clockwise with y down, is the bottom.
      const auto quarter = ellipse.PointAtLength(ellipse.Length() / 4);
      CHECK(quarter.X() == Approx(50).margin(0.1));
      CHECK(quarter.Y() == Approx(50).margin(0.1));
      CHECK(ellipse.IsClosed());
      CHECK(ellipse.CurrentPoint() == PointF(90, 30));
    }

    SECTION("a rect or rounded rect at the left end of its top edge, clockwise")
    {
      Path rect;
      rect.AddRect({5, 5, 30, 20});
      CHECK(rect.PointAtLength(0) == PointF(5, 5));
      CHECK(rect.PointAtLength(10) == PointF(15, 5));
      CHECK(rect.IsClosed());

      Path rounded;
      rounded.AddRoundedRect(RoundedRect {RectF {0, 0, 100, 50}, RoundedRect::Radii {10}});
      CHECK(rounded.PointAtLength(0) == PointF(10, 0));
      CHECK(rounded.PointAtLength(5) == PointF(15, 0));
      CHECK(rounded.IsClosed());
    }

    SECTION("a corner rounded on one axis only is square")
    {
      Path path;
      path.AddRoundedRect(RoundedRect {RectF {0, 0, 100, 50}, RoundedRect::Radii {SizeF {0, 10}, SizeF {0, 10}, SizeF {0, 10}, SizeF {0, 10}}});
      CHECK(ElementTypes(path)
            == List<ElementType> {ElementType::MoveToPoint, ElementType::AddLineToPoint,
                                  ElementType::AddLineToPoint, ElementType::AddLineToPoint,
                                  ElementType::AddLineToPoint, ElementType::CloseSubpath});
    }

    SECTION("bounds reach an ellipse's extent, rotated or not")
    {
      constexpr float pi = std::numbers::pi_v<float>;
      Path ellipse;
      ellipse.AddEllipse({0, 0}, 30, 10, 0, 0, 2 * pi, RotationDirection::Clockwise);
      const auto bounds = ellipse.BoundingRect();
      CHECK(bounds.X() == Approx(-30).margin(1e-3));
      CHECK(bounds.Width() == Approx(60).margin(1e-3));
      CHECK(bounds.Height() == Approx(20).margin(1e-3));

      Path turned;
      turned.AddEllipse({0, 0}, 30, 10, pi / 2, 0, 2 * pi, RotationDirection::Clockwise);
      CHECK(turned.BoundingRect().Width() == Approx(20).margin(1e-3));
      CHECK(turned.BoundingRect().Height() == Approx(60).margin(1e-3));
    }
  }

  namespace
  {
    KRYS_NODISCARD bool PaintPointNear(Vec2f a, Vec2f b, float tolerance = 1e-3f)
    {
      return std::abs(a.x - b.x) <= tolerance && std::abs(a.y - b.y) <= tolerance;
    }
  }

  TEST_CASE("Path: as Krystal.Paint's path", "[Graphics][Path]")
  {
    SECTION("Lines and curves keep their points")
    {
      Path path;
      path.MoveTo({1, 2});
      path.AddLineTo({10, 2});
      path.AddQuadCurveTo({10, 10}, {1, 10});
      path.AddBezierCurveTo({0, 8}, {0, 4}, {1, 2});
      path.CloseSubpath();
      const auto converted = path.PaintPath();
      CHECK(converted.Verbs().size() == 5u);
      CHECK(converted.Verbs()[2] == PathVerb::QuadTo);
      CHECK(converted.Verbs()[4] == PathVerb::Close);
      CHECK(converted.Points()[0] == Vec2f {1, 2});
      CHECK(converted.Points()[1] == Vec2f {10, 2});
    }

    SECTION("An arc to a corner turns at the corner, tangent to both lines")
    {
      Path path;
      path.MoveTo({0, 0});
      path.AddArcTo({10, 0}, {10, 10}, 4);
      const auto converted = path.PaintPath();
      // A line to the first tangent point, then the quarter circle to the second.
      REQUIRE(converted.Verbs()[1] == PathVerb::LineTo);
      CHECK(PaintPointNear(converted.Points()[1], {6, 0}));
      CHECK(PaintPointNear(converted.Points().back(), {10, 4}));
    }

    SECTION("An arc to a straight line is a line to the corner")
    {
      Path path;
      path.MoveTo({0, 0});
      path.AddArcTo({10, 0}, {20, 0}, 4);
      const auto converted = path.PaintPath();
      REQUIRE(converted.Verbs().size() == 2u);
      CHECK(converted.Points()[1] == Vec2f {10, 0});
    }

    SECTION("Arcs run clockwise or anticlockwise from their start angle")
    {
      Path clockwise;
      clockwise.AddArc({10, 10}, 5, 0, std::numbers::pi_v<float> / 2, RotationDirection::Clockwise);
      auto converted = clockwise.PaintPath();
      CHECK(PaintPointNear(converted.Points().front(), {15, 10}));
      CHECK(PaintPointNear(converted.Points().back(), {10, 15}));

      Path anticlockwise;
      anticlockwise.AddArc({10, 10}, 5, 0, std::numbers::pi_v<float> / 2,
                           RotationDirection::Counterclockwise);
      converted = anticlockwise.PaintPath();
      CHECK(PaintPointNear(converted.Points().back(), {10, 15}));
      // The long way round passes through the top.
      bool passesTop = false;
      for (const auto point : converted.Points())
      {
        passesTop = passesTop || point.y < 6.f;
      }
      CHECK(passesTop);
    }

    SECTION("A rotated ellipse is rotated about its centre")
    {
      Path path;
      path.AddEllipse({10, 10}, 8, 2, std::numbers::pi_v<float> / 2, 0, 2 * std::numbers::pi_v<float>,
                      RotationDirection::Clockwise);
      const auto converted = path.PaintPath();
      // The long axis is now vertical: it starts 8 below the centre.
      CHECK(PaintPointNear(converted.Points().front(), {10, 18}));
    }

    SECTION("Rects and rounded rects become closed contours")
    {
      Path path;
      path.AddRect({0, 0, 10, 10});
      path.AddRoundedRect(RoundedRect({20, 0, 10, 10}, {2, 4}, {2, 4}, {2, 4}, {2, 4}));
      const auto converted = path.PaintPath();
      size_t closes = 0;
      for (const auto verb : converted.Verbs())
      {
        closes += verb == PathVerb::Close ? 1u : 0u;
      }
      CHECK(closes == 2u);
    }
  }
}
