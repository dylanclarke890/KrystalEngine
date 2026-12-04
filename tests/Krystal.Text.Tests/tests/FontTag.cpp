#include "Krystal.Text/FontTag.hpp"
#include "catch2/catch_test_macros.hpp"

namespace krys::text::tests
{
  TEST_CASE("FontTag", "[FontTag]")
  {
    CHECK(ToFontTag("liga") == FontTag {'l', 'i', 'g', 'a'});

    // As OpenType, FreeType and HarfBuzz hold it: the characters in order, the first in the high byte.
    CHECK(FontTagValue("wght") == 0x77'67'68'74u);
    CHECK(FontTagValue(ToFontTag("wght")) == FontTagValue("wght"));

    CHECK(FontTagHash::Hash(ToFontTag("liga")) == FontTagHash::Hash(ToFontTag("liga")));
    CHECK(FontTagHash::Hash(ToFontTag("liga")) != FontTagHash::Hash(ToFontTag("kern")));
  }
}
