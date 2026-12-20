#include "Krystal.Web/SVG/PathData.hpp"
#include "catch2/catch_approx.hpp"
#include "catch2/catch_test_macros.hpp"
#include <cmath>

namespace krys::web::svg::tests
{
  namespace
  {
    struct PathDataParseResult
    {
      bool Complete;
      DOMString Path;
    };

    // Parses `d` and writes it back out.
    PathDataParseResult ParsePathDataForTest(DOMStringView d,
                                             PathSerialisation serialisation = PathSerialisation::AsGiven)
    {
      PathData data;
      bool complete = PathData::Parse(d, data);
      return {complete, data.ToString(serialisation)};
    }

    DOMString PathDataAsGiven(DOMStringView d)
    {
      auto result = ParsePathDataForTest(d);
      CHECK(result.Complete);
      return result.Path;
    }

    DOMString PathDataNormalised(DOMStringView d)
    {
      auto result = ParsePathDataForTest(d, PathSerialisation::Normalised);
      CHECK(result.Complete);
      return result.Path;
    }

    // Whether two path data strings have the same commands and, within rounding, the same parameters.
    bool PathDataNear(DOMStringView actual, DOMStringView expected)
    {
      PathData a(actual);
      PathData b(expected);
      if (a.Segments().size() != b.Segments().size())
      {
        return false;
      }
      auto near = [](PointF p, PointF q)
      {
        return std::abs(p.X() - q.X()) < 1e-4f && std::abs(p.Y() - q.Y()) < 1e-4f;
      };
      for (size_t i = 0; i < a.Segments().size(); ++i)
      {
        const auto &x = a.Segments()[i];
        const auto &y = b.Segments()[i];
        if (x.Command != y.Command || !near(x.Point, y.Point) || !near(x.Control1, y.Control1)
            || !near(x.Control2, y.Control2))
        {
          return false;
        }
      }
      return true;
    }
  }

  TEST_CASE("PathData: parsing", "[SVG][PathData][svg:PathDataBNF]")
  {
    // The grammar allows an empty path, or only whitespace.
    CHECK(PathDataAsGiven(u8"").empty());
    CHECK(PathDataAsGiven(u8" \t\n\f\r").empty());
    CHECK(PathDataAsGiven(u8"M 10 20 L 30 40 Z") == u8"M 10 20 L 30 40 Z");
    // A closepath is written `Z` either way.
    CHECK(PathDataAsGiven(u8"m 10 20 l 30 40 z") == u8"m 10 20 l 30 40 Z");
    CHECK(PathDataAsGiven(u8"  M 0.1 0.25  ") == u8"M 0.1 0.25");

    CHECK(PathDataAsGiven(u8"M 0 0 H 10 h 5 V 10 v 5") == u8"M 0 0 H 10 h 5 V 10 v 5");
    CHECK(PathDataAsGiven(u8"M 0 0 C 1 2 3 4 5 6 c 1 2 3 4 5 6") == u8"M 0 0 C 1 2 3 4 5 6 c 1 2 3 4 5 6");
    CHECK(PathDataAsGiven(u8"M 0 0 S 1 2 3 4 s 1 2 3 4") == u8"M 0 0 S 1 2 3 4 s 1 2 3 4");
    CHECK(PathDataAsGiven(u8"M 0 0 Q 1 2 3 4 q 1 2 3 4") == u8"M 0 0 Q 1 2 3 4 q 1 2 3 4");
    CHECK(PathDataAsGiven(u8"M 0 0 T 1 2 t 3 4") == u8"M 0 0 T 1 2 t 3 4");
    CHECK(PathDataAsGiven(u8"M 0 0 A 10 20 30 1 0 40 50 a 1 2 3 0 1 4 5")
          == u8"M 0 0 A 10 20 30 1 0 40 50 a 1 2 3 0 1 4 5");

    // comma_wsp is optional between coordinates, and a command can follow a number directly.
    CHECK(PathDataAsGiven(u8"M10,20L30-40") == u8"M 10 20 L 30 -40");
    CHECK(PathDataAsGiven(u8"M 10 , 20") == u8"M 10 20");
    // As much of a number is read as the grammar allows: the spec's examples.
    CHECK(PathDataAsGiven(u8"M 100-200") == u8"M 100 -200");
    CHECK(PathDataAsGiven(u8"M 0.6.5") == u8"M 0.6 0.5");
    // Flags are a single digit, so they need no separators.
    CHECK(PathDataAsGiven(u8"M0 0a10 10 0 0110 10") == u8"M 0 0 a 10 10 0 0 1 10 10");

    // More coordinates repeat the command; after a moveto they're linetos.
    CHECK(PathDataAsGiven(u8"M 0 0 10 10 20 20") == u8"M 0 0 L 10 10 L 20 20");
    CHECK(PathDataAsGiven(u8"m 0 0 10 10") == u8"m 0 0 l 10 10");
    CHECK(PathDataAsGiven(u8"M 0 0 L 1 1 2 2") == u8"M 0 0 L 1 1 L 2 2");
    CHECK(PathDataAsGiven(u8"M 0 0 Z M 1 1 Z") == u8"M 0 0 Z M 1 1 Z");

    // Numbers are written with six significant figures.
    CHECK(PathDataAsGiven(u8"M 1.23456789 1e10") == u8"M 1.23457 1e+10");
  }

  TEST_CASE("PathData: error handling", "[SVG][PathData][svg:PathDataErrorHandling]")
  {
    // Path data must start with a moveto.
    auto noMove = ParsePathDataForTest(u8"L 10 10");
    CHECK_FALSE(noMove.Complete);
    CHECK(noMove.Path.empty());

    // The path is kept up to, but not including, the command containing the error; a compound command is
    // kept up to its last whole segment, as in the spec's example.
    auto oddParameters = ParsePathDataForTest(u8"M 10,10 L 20,20,30");
    CHECK_FALSE(oddParameters.Complete);
    CHECK(oddParameters.Path == u8"M 10 10 L 20 20");

    auto unknown = ParsePathDataForTest(u8"M 0 0 X 1 1");
    CHECK_FALSE(unknown.Complete);
    CHECK(unknown.Path == u8"M 0 0");

    auto badFlag = ParsePathDataForTest(u8"M 0 0 A 1 1 0 2 0 1 1");
    CHECK_FALSE(badFlag.Complete);
    CHECK(badFlag.Path == u8"M 0 0");

    // A closepath takes no parameters.
    auto closeThenNumber = ParsePathDataForTest(u8"M 0 0 Z 10 10");
    CHECK_FALSE(closeThenNumber.Complete);
    CHECK(closeThenNumber.Path == u8"M 0 0 Z");

    // A trailing decimal point isn't a number (SVG 2 follows CSS).
    auto trailingPoint = ParsePathDataForTest(u8"M 1. 2");
    CHECK_FALSE(trailingPoint.Complete);
    CHECK(trailingPoint.Path.empty());

    // Without the moveto requirement, path data can start with any command.
    PathData data;
    CHECK(PathData::Parse(u8"L 1 2", data, /* requireInitialMoveTo */ false));
    CHECK(data.ToString() == u8"L 1 2");
  }

  TEST_CASE("PathData: normalising", "[SVG][PathData][svg:ReflectedControlPoints]")
  {
    // Relative commands become absolute, and horizontal and vertical lines become lines.
    CHECK(PathDataNormalised(u8"m 10 10 l 5 5 h 10 v 10 z") == u8"M 10 10 L 15 15 L 25 15 L 25 25 Z");
    // A closepath ends at the start of the subpath, and the next subpath starts there.
    CHECK(PathDataNormalised(u8"M 10 10 L 20 20 Z l 5 5") == u8"M 10 10 L 20 20 Z L 15 15");

    // Quadratic curves become cubics, their control points two thirds of the way to the quadratic one.
    CHECK(PathDataNormalised(u8"M 0 0 Q 3 3 6 0") == u8"M 0 0 C 2 2 4 2 6 0");
    CHECK(PathDataNormalised(u8"M 0 0 q 3 3 6 0") == u8"M 0 0 C 2 2 4 2 6 0");

    // Smooth curves reflect the previous segment's last control point about the current point.
    CHECK(PathDataNormalised(u8"M 0 0 C 0 10 10 10 10 0 S 20 -10 20 0")
          == u8"M 0 0 C 0 10 10 10 10 0 C 10 -10 20 -10 20 0");
    CHECK(PathDataNormalised(u8"M 0 0 Q 3 3 6 0 T 12 0") == u8"M 0 0 C 2 2 4 2 6 0 C 8 -2 10 -2 12 0");
    // Without a previous curve of the same kind, the control point is the current point.
    CHECK(PathDataNormalised(u8"M 0 0 S 10 10 20 0") == u8"M 0 0 C 0 0 10 10 20 0");
    CHECK(PathDataNormalised(u8"M 0 0 Q 3 3 6 0 S 10 10 12 0") == u8"M 0 0 C 2 2 4 2 6 0 C 6 0 10 10 12 0");
    CHECK(PathDataNormalised(u8"M 0 0 C 0 10 10 10 10 0 T 16 0")
          == u8"M 0 0 C 0 10 10 10 10 0 C 10 0 12 0 16 0");
  }

  TEST_CASE("PathData: arcs", "[SVG][PathData][svg:ArcOutOfRangeParameters]")
  {
    // An arc with a zero radius is a line.
    CHECK(PathDataNormalised(u8"M 0 0 A 0 10 0 0 1 20 0") == u8"M 0 0 L 20 0");
    // One that ends where it starts is left out; as in Chrome, it's a zero-length line.
    CHECK(PathDataNormalised(u8"M 5 5 A 10 10 0 0 1 5 5") == u8"M 5 5 L 5 5");
    CHECK(PathDataNormalised(u8"M 5 5 a 10 10 0 0 1 0 0") == u8"M 5 5 L 5 5");

    // A half circle of radius 10 from (0, 0) to (20, 0) is two quarter circles, through (10, -10) with the
    // sweep flag set (clockwise, as y points down) and (10, 10) without. 5.52285 is the quarter circle cubic
    // constant (0.552285) times the radius.
    auto clockwise = PathDataNormalised(u8"M 0 0 A 10 10 0 0 1 20 0");
    CHECK(PathDataNear(clockwise, u8"M 0 0 C 0 -5.52285 4.47715 -10 10 -10 C 15.5228 -10 20 -5.52285 20 0"));
    auto anticlockwise = PathDataNormalised(u8"M 0 0 A 10 10 0 0 0 20 0");
    CHECK(PathDataNear(anticlockwise, u8"M 0 0 C 0 5.52285 4.47715 10 10 10 C 15.5228 10 20 5.52285 20 0"));

    // Radii too small to reach are scaled up until they do, negative radii are made positive, and relative
    // arcs made absolute: each of these is the same half circle.
    CHECK(PathDataNear(PathDataNormalised(u8"M 0 0 A 1 1 0 0 1 20 0"), clockwise));
    CHECK(PathDataNear(PathDataNormalised(u8"M 0 0 A -10 -10 0 0 1 20 0"), clockwise));
    CHECK(PathDataNear(PathDataNormalised(u8"M 0 0 a 10 10 0 0 1 20 0"), clockwise));

    // A large arc on a circle bigger than it needs is 300 degrees here, so four curves.
    auto large = PathDataNormalised(u8"M 0 0 A 20 20 0 1 1 20 0");
    size_t curves = 0;
    for (size_t at = large.find(u8'C'); at != DOMString::npos; at = large.find(u8'C', at + 1))
    {
      ++curves;
    }
    CHECK(curves == 4);
    CHECK(large.ends_with(u8" 20 0"));

    // The x-axis rotation turns the ellipse: half an ellipse twice as wide as it's tall, turned a quarter, is
    // four times as tall as it's wide.
    auto turned = PathData(u8"M 0 0 A 20 10 90 0 1 0 40").ToPath();
    auto bounds = turned.BoundingRect();
    CHECK(bounds.Width() == Catch::Approx(10).margin(0.01));
    CHECK(bounds.Height() == Catch::Approx(40).margin(0.01));
  }

  TEST_CASE("PathData: copies, appending and the path", "[SVG][PathData]")
  {
    PathData original(u8"M 1 2 L 3 4");
    CHECK(original.Segments().size() == 2);
    CHECK(original == PathData(u8"M1,2L3,4"));
    CHECK(original != PathData(u8"M 1 2 L 3 5"));
    CHECK(PathData(u8"").IsEmpty());
    CHECK(PathData(u8"") == PathData());

    // The path is built once for every copy sharing the segments.
    PathData copy = original;
    CHECK_FALSE(original.HasCachedPath());
    const auto &path = original.ToPath();
    CHECK(copy.HasCachedPath());
    CHECK(copy.ToPath().DefinitelyEqual(path));

    // Changing a copy gives it its own segments and leaves the original as it was.
    copy.Append(PathData(u8"M 3 4 L 5 6"));
    CHECK_FALSE(copy.HasCachedPath());
    CHECK(original.HasCachedPath());
    CHECK(original == PathData(u8"M 1 2 L 3 4"));
    CHECK(copy.ToString() == u8"M 1 2 L 3 4 M 3 4 L 5 6");
    CHECK(copy.ToPath().BoundingRect() == RectF(1, 2, 4, 4));

    // A path can be appended to itself.
    PathData doubled(u8"M 1 2");
    doubled.Append(doubled);
    CHECK(doubled == PathData(u8"M 1 2 M 1 2"));

    // A moved-from path is empty.
    PathData moved = krys::move(original);
    CHECK(moved == PathData(u8"M 1 2 L 3 4"));
    CHECK(original.IsEmpty());

    moved.Clear();
    CHECK(moved.IsEmpty());
    CHECK(moved.ToPath().IsEmpty());

    CHECK(PathData(u8"M 0 0 L 10 0 L 10 10 Z").ToPath().IsClosed());
    CHECK(PathData(u8"M 0 0 h 30 v 40").ToPath().BoundingRect() == RectF(0, 0, 30, 40));
  }

  TEST_CASE("PathData: absolute coordinates", "[SVG][PathData]")
  {
    CHECK(PathData(u8"m 1 2 l 3 4 h 5 v 6 z l 1 1").ToAbsolute().ToString()
          == u8"M 1 2 L 4 6 H 9 V 12 Z L 2 3");
    CHECK(PathData(u8"M 1 1 c 1 2 3 4 5 6 s 1 1 2 2 q 1 1 2 2 t 1 1 a 1 1 0 0 1 2 2").ToAbsolute().ToString()
          == u8"M 1 1 C 2 3 4 5 6 7 S 7 8 8 9 Q 9 10 10 11 T 11 12 A 1 1 0 0 1 13 14");
  }

  TEST_CASE("PathData: distance along a path", "[SVG][PathData][svg:DistanceAlongAPath]")
  {
    PathData data(u8"M 0 0 h 30 v 40");
    CHECK(data.TotalLength() == Catch::Approx(70));
    auto point = data.PointAtLength(35);
    CHECK(point.X() == Catch::Approx(30));
    CHECK(point.Y() == Catch::Approx(5));
    CHECK(PathData().TotalLength() == 0);
  }

  TEST_CASE("PathData: interpolation", "[SVG][PathData][svg:TheDProperty]")
  {
    PathData from(u8"M 0 0 L 10 10");
    PathData to(u8"M 10 20 L 30 50");
    CHECK(PathData::CanBlend(from, to));
    CHECK_FALSE(PathData::CanBlend(from, PathData(u8"M 0 0 C 1 1 2 2 3 3")));
    CHECK_FALSE(PathData::CanBlend(from, PathData(u8"M 0 0 L 1 1 L 2 2")));
    CHECK_FALSE(PathData::Blend(from, PathData(u8"M 0 0"), 0.5f));
    CHECK(PathData::Blend(PathData(), PathData(), 0.5f) == PathData());

    auto halfway = PathData::Blend(from, to, 0.5f);
    REQUIRE(halfway);
    CHECK(halfway->ToString() == u8"M 5 10 L 20 30");

    // Absolute and relative commands interpolate, the result taking the first's kind before halfway and the
    // second's after.
    PathData absolute(u8"M 10 10 L 20 20");
    PathData relative(u8"M 20 20 l 10 10");
    CHECK(PathData::Blend(absolute, relative, 0.25f)->ToString() == u8"M 12.5 12.5 L 22.5 22.5");
    CHECK(PathData::Blend(absolute, relative, 0.5f)->ToString() == u8"M 15 15 l 10 10");
    CHECK(PathData::Blend(PathData(u8"m 0 0 h 10"), PathData(u8"M 0 0 H 30"), 0.5f)->ToString()
          == u8"M 0 0 H 20");

    // Flags interpolate as numbers, any non-zero value being true.
    PathData smallArc(u8"M 0 0 A 10 10 0 0 0 20 0");
    PathData largeArc(u8"M 0 0 A 10 10 0 1 1 20 0");
    CHECK(PathData::Blend(smallArc, largeArc, 0)->ToString() == u8"M 0 0 A 10 10 0 0 0 20 0");
    CHECK(PathData::Blend(smallArc, largeArc, 0.1f)->ToString() == u8"M 0 0 A 10 10 0 1 1 20 0");
    CHECK(PathData::Blend(largeArc, smallArc, 0.9f)->ToString() == u8"M 0 0 A 10 10 0 1 1 20 0");
    CHECK(PathData::Blend(largeArc, smallArc, 1)->ToString() == u8"M 0 0 A 10 10 0 0 0 20 0");
  }

  TEST_CASE("PathData: adding", "[SVG][PathData]")
  {
    PathData data(u8"M 1 2 L 3 4");
    CHECK(data.Add(PathData(u8"M 1 1 L 1 1"), 2));
    CHECK(data.ToString() == u8"M 3 4 L 5 6");

    // Paths with different commands, or kinds of coordinates, aren't added.
    CHECK_FALSE(data.Add(PathData(u8"M 1 1 l 1 1")));
    CHECK_FALSE(data.Add(PathData(u8"M 1 1")));
    CHECK(data.ToString() == u8"M 3 4 L 5 6");

    // Flags are true if either is.
    PathData arc(u8"M 0 0 A 1 1 0 0 1 2 2");
    CHECK(arc.Add(PathData(u8"M 0 0 A 1 1 0 1 0 2 2")));
    CHECK(arc.ToString() == u8"M 0 0 A 2 2 0 1 1 4 4");
  }
}
