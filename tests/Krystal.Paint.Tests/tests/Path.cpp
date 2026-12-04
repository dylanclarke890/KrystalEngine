#include "Krystal.Paint/Path.hpp"
#include "catch2/catch_approx.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Maths/Geometry/AffineTransform.hpp"

namespace krys::tests
{
  namespace
  {
    KRYS_NODISCARD List<PathVerb> VerbsOf(const Path &path)
    {
      return {path.Verbs().begin(), path.Verbs().end()};
    }

    KRYS_NODISCARD bool Same(Vec2f a, Vec2f b) noexcept
    {
      return a.x == b.x && a.y == b.y;
    }
  }

  TEST_CASE("Path: records segments and their points", "[Paint]")
  {
    Path path;
    CHECK(path.IsEmpty());
    path.MoveTo({0.f, 0.f});
    path.LineTo({1.f, 0.f});
    path.QuadTo({2.f, 0.f}, {2.f, 1.f});
    path.CubicTo({2.f, 2.f}, {1.f, 3.f}, {0.f, 3.f});
    path.Close();

    CHECK(VerbsOf(path)
          == List<PathVerb> {PathVerb::MoveTo, PathVerb::LineTo, PathVerb::QuadTo, PathVerb::CubicTo,
                             PathVerb::Close});
    REQUIRE(path.Points().size() == 7u);
    CHECK(Same(path.Points()[2], {2.f, 0.f}));
    CHECK(Same(path.Points()[6], {0.f, 3.f}));

    path.Clear();
    CHECK(path.IsEmpty());
  }

  TEST_CASE("Path: starts contours where segments need them", "[Paint]")
  {
    // A line without a current point starts a contour at its point.
    Path path;
    path.LineTo({1.f, 1.f});
    CHECK(VerbsOf(path) == List<PathVerb> {PathVerb::MoveTo, PathVerb::LineTo});
    CHECK(Same(path.Points()[0], {1.f, 1.f}));

    // After a close, the next segment continues from the closed contour's start.
    path.LineTo({4.f, 1.f});
    path.Close();
    path.LineTo({4.f, 4.f});
    CHECK(VerbsOf(path)
          == List<PathVerb> {PathVerb::MoveTo, PathVerb::LineTo, PathVerb::LineTo, PathVerb::Close,
                             PathVerb::MoveTo, PathVerb::LineTo});
    CHECK(Same(path.Points()[3], {1.f, 1.f}));

    // Closing twice, or with nothing open, adds nothing.
    path.Close();
    path.Close();
    CHECK(VerbsOf(path).back() == PathVerb::Close);
    CHECK(VerbsOf(path).size() == 7u);
  }

  TEST_CASE("Path: builds shapes", "[Paint]")
  {
    Path rect;
    rect.AddRect({1.f, 2.f, 3.f, 4.f});
    CHECK(VerbsOf(rect)
          == List<PathVerb> {PathVerb::MoveTo, PathVerb::LineTo, PathVerb::LineTo, PathVerb::LineTo,
                             PathVerb::Close});
    CHECK(Same(rect.Points()[2], {4.f, 6.f}));

    // Square corners need no curves; radii that don't fit are scaled down together.
    Path square;
    square.AddRoundedRect({0.f, 0.f, 10.f, 10.f}, {});
    CHECK(VerbsOf(square).size() == 6u);

    Path pill;
    pill.AddRoundedRect({0.f, 0.f, 20.f, 10.f},
                        {Vec2f {50.f, 50.f}, Vec2f {50.f, 50.f}, Vec2f {50.f, 50.f}, Vec2f {50.f, 50.f}});
    // The height limits the radii: two 50s across 10 pixels scale every radius to 5.
    CHECK(Same(pill.Points()[0], {5.f, 0.f}));
    CHECK(Same(pill.Points()[1], {15.f, 0.f}));

    Path ellipse;
    ellipse.AddEllipse({0.f, 0.f}, {2.f, 1.f});
    CHECK(VerbsOf(ellipse).size() == 6u);
    CHECK(Same(ellipse.Points()[0], {2.f, 0.f}));
    CHECK(Same(ellipse.Points()[3], {0.f, 1.f}));
  }

  TEST_CASE("Path: compares by its segments", "[Paint]")
  {
    Path a;
    a.AddRect({0.f, 0.f, 1.f, 1.f});
    Path b;
    b.AddRect({0.f, 0.f, 1.f, 1.f});
    CHECK(a == b);
    b.LineTo({2.f, 2.f});
    CHECK_FALSE(a == b);
  }

  TEST_CASE("Path: hit tests, bounds and transforms", "[Paint][Path]")
  {
    // Two nested squares: inside both winds twice, which the even-odd rule leaves out.
    Path path;
    path.AddRect({0.f, 0.f, 10.f, 10.f});
    path.AddRect({2.f, 2.f, 6.f, 6.f});
    CHECK(path.Contains({1.f, 1.f}));
    CHECK(path.Contains({5.f, 5.f}));
    CHECK_FALSE(path.Contains({5.f, 5.f}, WindRule::EvenOdd));
    CHECK_FALSE(path.Contains({11.f, 5.f}));
    CHECK(path.FastBoundingRect() == RectF(0.f, 0.f, 10.f, 10.f));

    // After a close, the current point is the contour's start.
    CHECK(path.CurrentPoint() == Vec2f {2.f, 2.f});
    CHECK_FALSE(Path().CurrentPoint());

    path.Transform(AffineTransform::CreateTranslation({5.f, 0.f}));
    CHECK(path.FastBoundingRect() == RectF(5.f, 0.f, 10.f, 10.f));
    CHECK(path.CurrentPoint() == Vec2f {7.f, 2.f});

    // Curves are flattened: a point just inside a circle's edge is in, one just outside is out.
    Path circle;
    circle.AddEllipse({0.f, 0.f}, {10.f, 10.f});
    CHECK(circle.Contains({7.f, 7.f}));
    CHECK_FALSE(circle.Contains({7.2f, 7.2f}));
  }

  TEST_CASE("Path: exact bounds reach the curves' extents, not their control points", "[Paint][Path]")
  {
    // A cubic whose control points stick out well past the curve: its peak is at t = 1/2, 3/4 of the way up.
    Path arch;
    arch.MoveTo({0.f, 0.f});
    arch.CubicTo({0.f, -100.f}, {100.f, -100.f}, {100.f, 0.f});
    CHECK(arch.FastBoundingRect() == RectF(0.f, -100.f, 100.f, 100.f));
    CHECK(arch.BoundingRect() == RectF(0.f, -75.f, 100.f, 75.f));

    // A quadratic peaks halfway up to its control point.
    Path hump;
    hump.MoveTo({0.f, 0.f});
    hump.QuadTo({50.f, 80.f}, {100.f, 0.f});
    CHECK(hump.BoundingRect() == RectF(0.f, 0.f, 100.f, 40.f));

    // A small curve's extent is found as exactly as a large one's.
    Path tiny;
    tiny.MoveTo({0.f, 0.f});
    tiny.CubicTo({0.f, 0.04f}, {0.04f, 0.04f}, {0.04f, 0.f});
    CHECK(tiny.BoundingRect().Height() == Catch::Approx(0.03f));

    // An ellipse is bounded by its radii, rotated or not.
    Path ellipse;
    ellipse.AddEllipse({50.f, 20.f}, {30.f, 10.f});
    const auto bounds = ellipse.BoundingRect();
    CHECK(bounds.X() == Catch::Approx(20.f));
    CHECK(bounds.Y() == Catch::Approx(10.f));
    CHECK(bounds.Width() == Catch::Approx(60.f));
    CHECK(bounds.Height() == Catch::Approx(20.f));

    // Moves that nothing's drawn from don't count, unless nothing's drawn at all.
    Path moves;
    moves.MoveTo({-50.f, -50.f});
    moves.MoveTo({10.f, 10.f});
    moves.LineTo({20.f, 10.f});
    moves.MoveTo({90.f, 90.f});
    CHECK(moves.BoundingRect() == RectF(10.f, 10.f, 10.f, 0.f));
    Path point;
    point.MoveTo({3.f, 4.f});
    CHECK(point.BoundingRect() == RectF(3.f, 4.f, 0.f, 0.f));
    CHECK(Path().BoundingRect() == RectF());
  }

  TEST_CASE("Path: adding another path", "[Paint][Path]")
  {
    Path square;
    square.AddRect({0.f, 0.f, 2.f, 2.f});
    Path both;
    both.AddPath(square);
    both.AddPath(square, {10.f, 0.f});
    CHECK(both.Verbs().size() == 2u * square.Verbs().size());
    CHECK(both.FastBoundingRect() == RectF(0.f, 0.f, 12.f, 2.f));
    CHECK(both.Contains({11.f, 1.f}));
    CHECK_FALSE(both.Contains({5.f, 1.f}));
  }
}
