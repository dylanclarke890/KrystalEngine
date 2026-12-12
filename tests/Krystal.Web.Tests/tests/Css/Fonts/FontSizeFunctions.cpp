#include "Krystal.Web/Css/Fonts/FontSizeFunctions.hpp"
#include "catch2/catch_approx.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+SettersInlines.hpp"
#include "Krystal.Web/Css/Fonts/FontSizeFunctions.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Dom/Nodes/HTMLDocument.hpp"
#include "Krystal.Web/Graphics/Fonts/FontMetrics.hpp"
#include "Krystal.Web/Graphics/Fonts/FontSizeAdjust.hpp"
#include "Krystal.Web/Page/Settings.hpp"

namespace krys::web::css::tests
{
  namespace
  {
    KRYS_NODISCARD uint32 Keyword(css::KeywordId id) noexcept
    {
      return static_cast<uint32>(id);
    }
  }

  TEST_CASE("FontSizeFunctions: keyword sizes", "[Style][FontSizeFunctions]")
  {
    const SettingsValues settings {};

    SECTION("Standards mode uses the strict table for the default size")
    {
      CHECK(FontSizeForKeyword(Keyword(css::KeywordId::XxSmall), false, settings) == 9);
      CHECK(FontSizeForKeyword(Keyword(css::KeywordId::XSmall), false, settings) == 10);
      CHECK(FontSizeForKeyword(Keyword(css::KeywordId::Small), false, settings) == 13);
      CHECK(FontSizeForKeyword(Keyword(css::KeywordId::Medium), false, settings) == 16);
      CHECK(FontSizeForKeyword(Keyword(css::KeywordId::Large), false, settings) == 18);
      CHECK(FontSizeForKeyword(Keyword(css::KeywordId::XLarge), false, settings) == 24);
      CHECK(FontSizeForKeyword(Keyword(css::KeywordId::XxLarge), false, settings) == 32);
      CHECK(FontSizeForKeyword(Keyword(css::KeywordId::XxxLarge), false, settings) == 48);
    }

    SECTION("Quirks mode uses the quirks table")
    {
      CHECK(FontSizeForKeyword(Keyword(css::KeywordId::XSmall), false, settings, true) == 10);
      CHECK(FontSizeForKeyword(Keyword(css::KeywordId::Medium), false, settings, true) == 16);
      // The fixed default size (13) picks a different row.
      CHECK(FontSizeForKeyword(Keyword(css::KeywordId::XxxLarge), true, settings, true) == 40);
      CHECK(FontSizeForKeyword(Keyword(css::KeywordId::XxxLarge), true, settings) == 39);
    }

    SECTION("Monospace uses the fixed default size")
    {
      CHECK(FontSizeForKeyword(Keyword(css::KeywordId::Medium), true, settings) == 13);
    }

    SECTION("Sizes outside the table are scaled, but not below the minimum logical size")
    {
      SettingsValues large {.DefaultFontSize = 20};
      CHECK(FontSizeForKeyword(Keyword(css::KeywordId::Medium), false, large) == 20);
      CHECK(FontSizeForKeyword(Keyword(css::KeywordId::XxxLarge), false, large) == 60);
      CHECK(FontSizeForKeyword(Keyword(css::KeywordId::XxSmall), false, large) == 12);

      large.MinimumLogicalFontSize = 14;
      CHECK(FontSizeForKeyword(Keyword(css::KeywordId::XxSmall), false, large) == 14);
    }

    SECTION("From the document")
    {
      auto document = CreateRef<HTMLDocument>();
      CHECK(FontSizeForKeyword(Keyword(css::KeywordId::Small), false, *document) == 13);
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

      auto computed = ComputedFontSizeFromSpecifiedSize(10, false, false, &style, *document);
      CHECK(computed.Size == 20);
      CHECK(computed.UsedZoomFactor == 2);

      // SVG ignores the zoom.
      computed = ComputedFontSizeFromSpecifiedSize(10, false, true, &style, *document);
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
  }

  TEST_CASE("FontSizeFunctions: size adjustment", "[Style][FontSizeFunctions]")
  {
    FontMetrics metrics;
    metrics.XHeight = 8.f;
    metrics.CapHeight = 12.f;

    web::FontSizeAdjust adjust {.MetricType = web::FontSizeAdjust::Metric::ExHeight, .Value = 0.5f};
    // The x-height is half the size.
    CHECK(AdjustedFontSize(16, adjust, metrics) == Catch::Approx(16));
    CHECK(AdjustedFontSize(0, adjust, metrics) == 0);

    adjust.MetricType = web::FontSizeAdjust::Metric::CapHeight;
    CHECK(AdjustedFontSize(16, adjust, metrics) == Catch::Approx(16 * 0.5f / 0.75f));

    // Without the metric the size is kept.
    adjust.MetricType = web::FontSizeAdjust::Metric::ChWidth;
    CHECK(AdjustedFontSize(16, adjust, metrics) == 16);
  }
}
