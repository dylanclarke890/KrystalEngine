#include "Krystal.Maths/Compare.hpp"
#include "catch2/catch_test_macros.hpp"

namespace krys::tests
{
  TEST_CASE("Compare: component-wise comparisons of vectors and matrices", "[Compare]")
  {
    CHECK(LessThan(Vec4i(1), Vec4i(2)) == Vec4b(true));
    CHECK(LessThan(Vec4i(2), Vec4i(1)) == Vec4b(false));
    CHECK(LessThan(Mat4x4i(1), Mat4x4i(1)) == Mat4x4b(false));
    CHECK(LessThan(Mat4x4i(1), Mat4x4i(2)) == Mat4x4b(true));

    CHECK(LessThanOrEqual(Vec4i(1), Vec4i(2)) == Vec4b(true));
    CHECK(LessThanOrEqual(Vec4i(2), Vec4i(1)) == Vec4b(false));
    CHECK(LessThanOrEqual(Mat4x4i(1), Mat4x4i(1)) == Mat4x4b(true));
    CHECK(LessThanOrEqual(Mat4x4i(1), Mat4x4i(2)) == Mat4x4b(true));

    CHECK(Equal(Vec4i(1), Vec4i(1)) == Vec4b(true));
    CHECK(Equal(Vec4i(1), Vec4i(2)) == Vec4b(false));
    CHECK(Equal(Mat4x4i(1), Mat4x4i(1)) == Mat4x4b(true));
    CHECK(Equal(Mat4x4i(1), Mat4x4i(2)) == Mat4x4b(false));

    CHECK(NotEqual(Vec4i(1), Vec4i(1)) == Vec4b(false));
    CHECK(NotEqual(Vec4i(1), Vec4i(2)) == Vec4b(true));
    CHECK(NotEqual(Mat4x4i(1), Mat4x4i(1)) == Mat4x4b(false));
    CHECK(NotEqual(Mat4x4i(1), Mat4x4i(2)) == Mat4x4b(true));

    CHECK(GreaterThan(Vec4i(2), Vec4i(1)) == Vec4b(true));
    CHECK(GreaterThan(Vec4i(1), Vec4i(2)) == Vec4b(false));
    CHECK(GreaterThan(Mat4x4i(2), Mat4x4i(1)) == Mat4x4b(true));
    CHECK(GreaterThan(Mat4x4i(1), Mat4x4i(1)) == Mat4x4b(false));

    CHECK(GreaterThanOrEqual(Vec4i(2), Vec4i(1)) == Vec4b(true));
    CHECK(GreaterThanOrEqual(Vec4i(1), Vec4i(2)) == Vec4b(false));
    CHECK(GreaterThanOrEqual(Mat4x4i(2), Mat4x4i(1)) == Mat4x4b(true));
    CHECK(GreaterThanOrEqual(Mat4x4i(1), Mat4x4i(1)) == Mat4x4b(true));
  }
}
