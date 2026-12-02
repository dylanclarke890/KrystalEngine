#include "Krystal.Colour/ColourBlending.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Colour/Colour.hpp"
#include "Krystal.Colour/ColourSerialisation.hpp"

namespace krys::tests
{
  TEST_CASE("BlendSourceOver", "[Colour][Blending]")
  {
    // Opaque sources and invisible backdrops return the source.
    CHECK(BlendSourceOver(Colour::white, Colour::red) == Colour {Colour::red});
    CHECK(BlendSourceOver(Colour {}, SRGBA<uint8> {255, 0, 0, 128})
          == Colour {SRGBA<uint8> {255, 0, 0, 128}});

    // Invisible sources return the backdrop.
    CHECK(BlendSourceOver(Colour::white, SRGBA<uint8> {255, 0, 0, 0}) == Colour {Colour::white});

    CHECK(SerialisationForCss(BlendSourceOver(Colour::white, SRGBA<uint8> {255, 0, 0, 128}))
          == u8"rgb(255, 127, 127)");
    CHECK(SerialisationForCss(BlendSourceOver(SRGBA<uint8> {0, 0, 255, 128}, SRGBA<uint8> {255, 0, 0, 128}))
          == u8"rgba(170, 0, 84, 0.75)");
  }
}
