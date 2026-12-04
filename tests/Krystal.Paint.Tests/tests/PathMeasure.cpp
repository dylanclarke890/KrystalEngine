#include "Krystal.Paint/PathMeasure.hpp"
#include "catch2/catch_approx.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Paint/Path.hpp"
#include <numbers>

namespace krys::tests
{
  using Catch::Approx;

  TEST_CASE("PathMeasure: length", "[Paint][PathMeasure]")
  {
    SECTION("lines and closes add their lengths; moves don't")
    {
      Path path;
      path.MoveTo({0, 0});
      path.LineTo({30, 40});
      path.MoveTo({100, 100});
      path.LineTo({100, 110});
      path.LineTo({110, 110});
      path.Close();
      PathMeasure measure;
      CHECK_FALSE(measure.Add(path));
      CHECK(measure.Length() == Approx(50 + 10 + 10 + std::numbers::sqrt2_v<float> * 10));
    }

    SECTION("curves are measured along the curve, not their control points")
    {
      // A circle drawn as four cubics.
      Path circle;
      circle.AddEllipse({0, 0}, {10, 10});
      PathMeasure measure;
      (void)measure.Add(circle);
      CHECK(measure.Length() == Approx(2 * std::numbers::pi_v<float> * 10).epsilon(1e-3));

      // A quadratic whose control point is on its chord is a straight line.
      PathMeasure quad;
      (void)quad.MoveTo({0, 0});
      (void)quad.QuadTo({5, 0}, {10, 0});
      CHECK(quad.Length() == Approx(10));
    }
  }

  TEST_CASE("PathMeasure: the point at a distance", "[Paint][PathMeasure]")
  {
    Path path;
    path.MoveTo({0, 0});
    path.LineTo({10, 0});
    path.LineTo({10, 10});

    SECTION("along a segment, with its direction")
    {
      PathMeasure measure(15);
      CHECK(measure.Add(path));
      CHECK(measure.Found());
      CHECK(measure.Point().x == Approx(10));
      CHECK(measure.Point().y == Approx(5));
      CHECK(measure.Angle() == Approx(90));
    }

    SECTION("at the start, the direction is the first segment's")
    {
      Path down;
      down.MoveTo({0, 0});
      down.LineTo({0, 10});
      PathMeasure measure(0);
      CHECK(measure.Add(down));
      CHECK(measure.Point().x == Approx(0));
      CHECK(measure.Point().y == Approx(0));
      CHECK(measure.Angle() == Approx(90));
    }

    SECTION("before the start, on the line back from it")
    {
      PathMeasure measure(-5);
      CHECK(measure.Add(path));
      CHECK(measure.Point().x == Approx(-5));
      CHECK(measure.Point().y == Approx(0).margin(1e-5));
    }

    SECTION("past the end, not found")
    {
      PathMeasure measure(25);
      CHECK_FALSE(measure.Add(path));
      CHECK_FALSE(measure.Found());
      CHECK(measure.Length() == Approx(20));
    }

    SECTION("segments after the point is found are ignored")
    {
      PathMeasure measure(5);
      CHECK(measure.Add(path));
      CHECK(measure.LineTo({1'000, 1'000}));
      CHECK(measure.Point().x == Approx(5));
    }
  }
}
