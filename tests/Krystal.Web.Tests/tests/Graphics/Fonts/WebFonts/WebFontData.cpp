#include "Krystal.Web/Graphics/Fonts/WebFonts/WebFontData.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web/Css/Modules/Fonts/FontTechnology.hpp"

namespace krys::web::tests
{
  TEST_CASE("WebFontData::SupportsFormat", "[Graphics][WebFontData]")
  {
    for (auto format : {u8"truetype", u8"OpenType", u8"woff", u8"woff2", u8"woff-variations",
                        u8"woff2-variations", u8"truetype-variations", u8"opentype-variations"})
    {
      CHECK(WebFontData::SupportsFormat(format));
    }

    CHECK_FALSE(WebFontData::SupportsFormat(u8"collection"));
    CHECK_FALSE(WebFontData::SupportsFormat(u8"svg"));
    CHECK_FALSE(WebFontData::SupportsFormat(u8"embedded-opentype"));
    CHECK_FALSE(WebFontData::SupportsFormat(u8""));
  }

  TEST_CASE("WebFontData::SupportsTechnology", "[Graphics][WebFontData]")
  {
    using enum css::FontTechnology;

    for (auto technology : {ColorCbdt, ColorColrv0, ColorColrv1, ColorSbix, ColorSvg, FeaturesAat,
                            FeaturesOpentype, Palettes, Variations})
    {
      CHECK(WebFontData::SupportsTechnology(technology));
    }

    CHECK_FALSE(WebFontData::SupportsTechnology(FeaturesGraphite));
    CHECK_FALSE(WebFontData::SupportsTechnology(Incremental));
    CHECK_FALSE(WebFontData::SupportsTechnology(Invalid));
  }
}
