#include "Krystal.Booey/Render2DConversions.hpp"
#include "catch2/catch_approx.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web/Graphics/Gradient.hpp"

namespace krys::boo::tests
{
  TEST_CASE("Render2D conversions: colours", "[UI]")
  {
    CHECK(ToColour(Colour(Colour::red)) == SRGBA<uint8> {255, 0, 0, 255});
    CHECK(ToColour(Colour(SRGBA<uint8> {0, 0, 255, 200}), 0.5f) == SRGBA<uint8> {0, 0, 255, 100});
    // An invalid colour is transparent.
    CHECK(ToColour(Colour()) == SRGBA<uint8> {});
    // Other spaces are converted to sRGB.
    CHECK(ToColour(Colour(SRGBA<float> {1.f, 0.5f, 0.f, 1.f})) == SRGBA<uint8> {255, 128, 0, 255});
  }
}
