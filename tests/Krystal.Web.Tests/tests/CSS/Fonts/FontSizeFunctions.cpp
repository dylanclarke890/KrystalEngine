#include "Krystal.Web/CSS/Fonts/FontSizeFunctions.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+SettersInlines.hpp"
#include "Krystal.Web/CSS/Fonts/FontSizeFunctions.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/DOM/Nodes/HTMLDocument.hpp"
#include "Krystal.Web/Page/Settings.hpp"

namespace krys::web::css::tests
{
  TEST_CASE("FontSizeFunctions: keyword sizes", "[Style][FontSizeFunctions]")
  {
    const SettingsValues settings {};

    SECTION("Standards mode uses the strict table for the default size")
    {
      CHECK(FontSizeForKeyword(css::KeywordId::XxSmall, false, settings) == 9);
      CHECK(FontSizeForKeyword(css::KeywordId::XSmall, false, settings) == 10);
      CHECK(FontSizeForKeyword(css::KeywordId::Small, false, settings) == 13);
      CHECK(FontSizeForKeyword(css::KeywordId::Medium, false, settings) == 16);
      CHECK(FontSizeForKeyword(css::KeywordId::Large, false, settings) == 18);
      CHECK(FontSizeForKeyword(css::KeywordId::XLarge, false, settings) == 24);
      CHECK(FontSizeForKeyword(css::KeywordId::XxLarge, false, settings) == 32);
      CHECK(FontSizeForKeyword(css::KeywordId::XxxLarge, false, settings) == 48);
    }

    SECTION("Quirks mode uses the quirks table")
    {
      CHECK(FontSizeForKeyword(css::KeywordId::XSmall, false, settings, true) == 10);
      CHECK(FontSizeForKeyword(css::KeywordId::Medium, false, settings, true) == 16);
      // The fixed default size (13) picks a different row.
      CHECK(FontSizeForKeyword(css::KeywordId::XxxLarge, true, settings, true) == 40);
      CHECK(FontSizeForKeyword(css::KeywordId::XxxLarge, true, settings) == 39);
    }

    SECTION("Monospace uses the fixed default size")
    {
      CHECK(FontSizeForKeyword(css::KeywordId::Medium, true, settings) == 13);
    }

    SECTION("Sizes outside the table are scaled, but not below the minimum logical size")
    {
      SettingsValues large {.DefaultFontSize = 20};
      CHECK(FontSizeForKeyword(css::KeywordId::Medium, false, large) == 20);
      CHECK(FontSizeForKeyword(css::KeywordId::XxxLarge, false, large) == 60);
      CHECK(FontSizeForKeyword(css::KeywordId::XxSmall, false, large) == 12);

      large.MinimumLogicalFontSize = 14;
      CHECK(FontSizeForKeyword(css::KeywordId::XxSmall, false, large) == 14);
    }

    SECTION("From the document")
    {
      auto document = CreateRef<HTMLDocument>();
      CHECK(FontSizeForKeyword(css::KeywordId::Small, false, *document) == 13);
    }
  }

  TEST_CASE("FontSizeFunctions: computed sizes", "[Style][FontSizeFunctions]")
  {
    SettingsValues settings {.MinimumFontSize = 6, .MinimumLogicalFontSize = 9};

    SECTION("A zero size stays zero")
    {
      CHECK(ComputedFontSizeFromSpecifiedSize(0, false, 2, MinimumFontSizeRule::AbsoluteAndRelative, settings)
            == 0);
    }

    SECTION("Without a rule the size isn't zoomed")
    {
      CHECK(ComputedFontSizeFromSpecifiedSize(4, false, 2, MinimumFontSizeRule::None, settings) == 4);
    }

    SECTION("The hard minimum applies to every size")
    {
      CHECK(ComputedFontSizeFromSpecifiedSize(2, true, 2, MinimumFontSizeRule::Absolute, settings) == 6);
      CHECK(ComputedFontSizeFromSpecifiedSize(10, true, 2, MinimumFontSizeRule::Absolute, settings) == 20);
    }

    SECTION("The smart minimum applies only to relative or acceptable sizes")
    {
      // An explicit small size is allowed.
      CHECK(ComputedFontSizeFromSpecifiedSize(3, true, 2, MinimumFontSizeRule::AbsoluteAndRelative, settings)
            == 6);
      CHECK(ComputedFontSizeFromSpecifiedSize(3, false, 2, MinimumFontSizeRule::AbsoluteAndRelative, settings)
            == 9);
    }

    SECTION("Sizes are clamped")
    {
      CHECK(ComputedFontSizeFromSpecifiedSize(css::MaximumAllowedFontSize, false, 2,
                                              MinimumFontSizeRule::None, settings)
            == css::MaximumAllowedFontSize);
      CHECK(ComputedFontSizeFromSpecifiedSize(css::MaximumAllowedFontSize, false, 2,
                                              MinimumFontSizeRule::Absolute, settings)
            == css::MaximumAllowedFontSize);
    }

    SECTION("From a style and document")
    {
      auto document = CreateRef<HTMLDocument>();
      auto style = ComputedStyle::Create();
      std::ignore = style.SetUsedZoom(2);

      auto computed = ComputedFontSizeFromSpecifiedSize(10, false, false, style, *document);
      CHECK(computed.Size == 20);
      CHECK(computed.UsedZoomFactor == 2);

      // SVG ignores the zoom.
      computed = ComputedFontSizeFromSpecifiedSize(10, false, true, style, *document);
      CHECK(computed.Size == 10);
      CHECK(computed.UsedZoomFactor == 1);

      CHECK(ComputedFontSizeFromSpecifiedSizeForSVGInlineText(10, false, 3, *document) == 30);
    }
  }

  TEST_CASE("FontSizeFunctions: legacy sizes", "[Style][FontSizeFunctions]")
  {
    auto document = CreateRef<HTMLDocument>();
    CHECK(LegacyFontSizeForPixelSize(10, false, *document) == 1);
    CHECK(LegacyFontSizeForPixelSize(13, false, *document) == 2);
    CHECK(LegacyFontSizeForPixelSize(16, false, *document) == 3);
    CHECK(LegacyFontSizeForPixelSize(18, false, *document) == 4);
    CHECK(LegacyFontSizeForPixelSize(24, false, *document) == 5);
    CHECK(LegacyFontSizeForPixelSize(32, false, *document) == 6);
    CHECK(LegacyFontSizeForPixelSize(100, false, *document) == 7);

    // Halfway between two sizes is the larger one, and monospace text has smaller sizes.
    CHECK(LegacyFontSizeForPixelSize(17, false, *document) == 4);
    CHECK(LegacyFontSizeForPixelSize(16, true, *document) == 4);
  }
}
