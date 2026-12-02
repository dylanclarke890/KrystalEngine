#include "Krystal.Paint/Gradient.hpp"
#include "catch2/catch_test_macros.hpp"

namespace krys::tests
{
  TEST_CASE("Gradient: knows when it has no size", "[Paint]")
  {
    CHECK(Gradient {.Shape = LinearGradient {{1.f, 2.f}, {1.f, 2.f}}}.IsZeroSize());
    CHECK_FALSE(Gradient {.Shape = LinearGradient {{1.f, 2.f}, {1.f, 3.f}}}.IsZeroSize());
    CHECK(Gradient {.Shape = RadialGradient {{1.f, 2.f}, {1.f, 2.f}, 3.f, 3.f}}.IsZeroSize());
    CHECK_FALSE(Gradient {.Shape = RadialGradient {{1.f, 2.f}, {1.f, 2.f}, 0.f, 3.f}}.IsZeroSize());
    CHECK_FALSE(Gradient {.Shape = ConicGradient {}}.IsZeroSize());
  }
}
