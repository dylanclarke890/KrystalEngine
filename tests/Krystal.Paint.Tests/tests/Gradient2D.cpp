#include "Krystal.Paint/Gradient2D.hpp"
#include "catch2/catch_test_macros.hpp"

namespace krys::tests
{
  TEST_CASE("Gradient2D: knows when it has no size", "[Paint]")
  {
    CHECK(Gradient2D {.Shape = LinearGradient2D {{1.f, 2.f}, {1.f, 2.f}}}.IsZeroSize());
    CHECK_FALSE(Gradient2D {.Shape = LinearGradient2D {{1.f, 2.f}, {1.f, 3.f}}}.IsZeroSize());
    CHECK(Gradient2D {.Shape = RadialGradient2D {{1.f, 2.f}, {1.f, 2.f}, 3.f, 3.f}}.IsZeroSize());
    CHECK_FALSE(Gradient2D {.Shape = RadialGradient2D {{1.f, 2.f}, {1.f, 2.f}, 0.f, 3.f}}.IsZeroSize());
    CHECK_FALSE(Gradient2D {.Shape = ConicGradient2D {}}.IsZeroSize());
  }
}
