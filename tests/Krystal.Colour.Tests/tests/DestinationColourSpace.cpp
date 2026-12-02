#include "Krystal.Colour/DestinationColourSpace.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Colour/ColourTextStream.hpp"
#include "Krystal.Core/Strings/TextStream.hpp"

namespace krys::tests
{
  TEST_CASE("DestinationColourSpace", "[Colour]")
  {
    STATIC_CHECK(ToColourSpace(DestinationColourSpace::SRGB) == ColourSpace::SRGB);
    STATIC_CHECK(ToColourSpace(DestinationColourSpace::LinearSRGB) == ColourSpace::LinearSRGB);
    STATIC_CHECK(ToColourSpace(DestinationColourSpace::DisplayP3) == ColourSpace::DisplayP3);

    TextStream ts;
    ts << DestinationColourSpace::SRGB << u8" " << DestinationColourSpace::LinearSRGB << u8" "
       << DestinationColourSpace::DisplayP3;
    CHECK(ts.Release() == u8"sRGB LinearSRGB DisplayP3");
  }
}
