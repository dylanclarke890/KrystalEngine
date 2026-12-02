#include "Krystal.Gfx/Render2D/Paint2D.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Colour/Colour.hpp"

namespace krys::gfx::tests
{
  TEST_CASE("Paint2D: colours", "[Gfx][Render2D]")
  {
    CHECK(Paint2D(Colour(Colour::red)).GetColour() == SRGBA<uint8> {255, 0, 0, 255});
    CHECK(Paint2D(Colour(SRGBA<uint8> {0, 0, 255, 200}), 0.5f).GetColour() == SRGBA<uint8> {0, 0, 255, 100});
    // An invalid colour is transparent.
    CHECK(Paint2D(Colour()).GetColour() == SRGBA<uint8> {});
    // Other spaces are converted to sRGB.
    CHECK(Paint2D(Colour(SRGBA<float> {1.f, 0.5f, 0.f, 1.f})).GetColour() == SRGBA<uint8> {255, 128, 0, 255});
  }
}
