#include "Krystal.Maths/Extras.hpp"
#include "catch2/catch_test_macros.hpp"
#include <limits>

namespace krys::tests
{
  TEST_CASE("AreEssentiallyEqual", "[Maths][Extras]")
  {
    STATIC_CHECK(AreEssentiallyEqual(1.0f, 1.0f));
    STATIC_CHECK(AreEssentiallyEqual(0.0, 0.0));
    CHECK(AreEssentiallyEqual(1.0f, 1.0f + std::numeric_limits<float>::epsilon()));
    CHECK_FALSE(AreEssentiallyEqual(1.0f, 1.001f));
    CHECK(AreEssentiallyEqual(1.0f, 1.001f, 0.01f));
    CHECK_FALSE(AreEssentiallyEqual(0.0f, 1e-30f));
    CHECK_FALSE(AreEssentiallyEqual(1.0f, std::numeric_limits<float>::quiet_NaN()));
  }

  TEST_CASE("SafeFPDivision", "[Maths][Extras]")
  {
    STATIC_CHECK(SafeFPDivision(1.0, 2.0) == 0.5);
    CHECK(SafeFPDivision(1.0f, 0.0f) == std::numeric_limits<float>::max());
    CHECK(SafeFPDivision(std::numeric_limits<float>::min(), 4.0f) == 0.0f);
  }
}
