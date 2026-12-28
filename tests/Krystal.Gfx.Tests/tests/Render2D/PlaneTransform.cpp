#include "Krystal.Gfx/Render2D/PlaneTransform.hpp"
#include "catch2/catch_approx.hpp"
#include "catch2/catch_test_macros.hpp"

namespace krys::gfx::tests
{
  namespace
  {
    /// @brief A turn about the y axis by @p degrees, seen from @p distance in front of the origin.
    KRYS_NODISCARD TransformationMatrix Turned(double degrees, double distance)
    {
      TransformationMatrix matrix;
      matrix.ApplyPerspective(distance);
      matrix.Rotate3d(0, degrees, 0);
      return matrix;
    }
  }

  TEST_CASE("PlaneTransform: maps a plane in perspective and back", "[Gfx][Render2D]")
  {
    const auto matrix = Turned(50, 150);
    const auto plane = PlaneTransform::Of(matrix);
    CHECK(plane.HasPerspective());
    const auto inverse = plane.Inverse();
    REQUIRE(inverse);
    const auto map = [](const PlaneTransform &by, PointF point)
    {
      const auto depth = by.Perspective[0] * point.X() + by.Perspective[1] * point.Y() + by.Perspective[2];
      const auto at = MapPoint(by.Affine, {point.X(), point.Y()});
      return PointF(static_cast<float>(at.x / depth), static_cast<float>(at.y / depth));
    };
    for (const auto point : {PointF(-50, -40), PointF(50, -40), PointF(0, 0), PointF(30, 25)})
    {
      const auto seen = map(plane, point);
      const auto expected = matrix.MapPoint(point);
      CHECK(seen.X() == Catch::Approx(expected.X()).margin(1e-3));
      CHECK(seen.Y() == Catch::Approx(expected.Y()).margin(1e-3));
      const auto back = map(*inverse, seen);
      CHECK(back.X() == Catch::Approx(point.X()).margin(1e-3));
      CHECK(back.Y() == Catch::Approx(point.Y()).margin(1e-3));
    }
  }

  TEST_CASE("PlaneTransform: a plane as deep all over has no perspective", "[Gfx][Render2D]")
  {
    TransformationMatrix matrix;
    matrix.ApplyPerspective(100);
    matrix.Translate3d(10, 0, 50);
    const auto plane = PlaneTransform::Of(matrix);
    CHECK_FALSE(plane.HasPerspective());
    CHECK(plane.Affine.A() == Catch::Approx(2));
    CHECK(plane.Affine.E() == Catch::Approx(20));
    CHECK_FALSE(PlaneTransform::Of(TransformationMatrix {}).HasPerspective());
  }

  TEST_CASE("PlaneTransform: what's behind the viewer isn't seen", "[Gfx][Render2D]")
  {
    // Turned until its right half comes past the viewer.
    const auto plane = PlaneTransform::Of(Turned(-80, 100));
    const auto whole = plane.SeenBounds(RectF(-200, -50, 400, 100));
    REQUIRE(whole);
    CHECK(whole->MaxX() > 1'000.f);
    CHECK_FALSE(plane.SeenBounds(RectF(150, -50, 50, 100)));
    CHECK(plane.SeenBounds(RectF(-200, -50, 100, 100)));
    CHECK_FALSE(PlaneTransform::Of(Turned(90, 100)).Inverse());
  }
}
