#include "Krystal.Web/Graphics/Fonts/FontDescription.hpp"
#include "catch2/catch_approx.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.I18n/Language.hpp"
#include "Krystal.Text/Script.hpp"
#include "Krystal.Web/Css/Font/GenericFontFamilyNames.hpp"
#include "Krystal.Web/Graphics/Fonts/FontCascade.hpp"
#include "Krystal.Web/Graphics/Fonts/FontCascadeDescription.hpp"
#include "Krystal.Web/Graphics/Fonts/FontMetrics.hpp"
#include "Krystal.Web/Graphics/Fonts/FontPalette.hpp"
#include "Krystal.Web/Graphics/Fonts/FontSizeAdjust.hpp"

namespace krys::web::tests
{
  TEST_CASE("FontMetrics", "[Graphics][FontDescription]")
  {
    FontMetrics metrics;
    CHECK(metrics.UnitsPerEm == 1'000);
    CHECK(metrics.Ascent == 0.f);
    CHECK_FALSE(metrics.XHeight);

    metrics.Ascent = 12.6f;
    metrics.Descent = 3.4f;
    metrics.LineGap = 1.5f;
    metrics.CapHeight = 9.f;
    CHECK(metrics.RoundedAscent() == 13);
    CHECK(metrics.RoundedDescent() == 3);
    CHECK(metrics.RoundedLineGap() == 2);
    CHECK(metrics.Height() == 16.f);
    CHECK(metrics.RoundedHeight() == 16);
    CHECK(*metrics.CapHeight == 9.f);

    // Ideographic and central baselines centre the em box.
    CHECK(metrics.AscentAbove(FontBaseline::Ideographic) == 8.f);
    CHECK(metrics.RoundedAscent(FontBaseline::Central) == 8);
    CHECK(metrics.RoundedDescent(FontBaseline::Central) == 8);

    metrics.Ascent = -2.f;
    CHECK(metrics.RoundedAscent() == 0);

    FontMetrics other;
    other.Ascent = 13.f;
    other.Descent = 3.f;
    other.LineGap = 2.f;
    metrics.Ascent = 12.6f;
    CHECK(metrics.HasSameRoundedLineMetrics(other));
  }

  TEST_CASE("FontSizeAdjust", "[Graphics][FontDescription]")
  {
    FontSizeAdjust none;
    CHECK(none.IsNone());
    CHECK_FALSE(none.ShouldResolveFromFont());

    FontSizeAdjust fromFont {FontSizeAdjust::Metric::CapHeight, FontSizeAdjust::ValueType::FromFont,
                             std::nullopt};
    CHECK_FALSE(fromFont.IsNone());
    CHECK(fromFont.ShouldResolveFromFont());

    FontMetrics metrics;
    CHECK_FALSE(fromFont.Resolve(16.f, metrics));
    metrics.CapHeight = 12.f;
    metrics.XHeight = 8.f;
    CHECK(fromFont.Resolve(16.f, metrics) == 0.75f);
    CHECK(FontSizeAdjust {}.Resolve(16.f, metrics) == 0.5f);
    CHECK_FALSE(fromFont.Resolve(0.f, metrics));

    FontSizeAdjust number {FontSizeAdjust::Metric::ExHeight, FontSizeAdjust::ValueType::Number, 0.5f};
    CHECK_FALSE(number.IsNone());
    CHECK(number != none);
  }

  TEST_CASE("FontPalette", "[Graphics][FontDescription]")
  {
    FontPalette normal;
    FontPalette dark {FontPalette::Type::Dark, u8"ignored"};
    CHECK(normal == FontPalette {FontPalette::Type::Normal, u8"other"});
    CHECK(dark == FontPalette {FontPalette::Type::Dark, null});
    CHECK(FontPalette {FontPalette::Type::Custom, u8"--a"}
          != FontPalette {FontPalette::Type::Custom, u8"--b"});
    CHECK(FastHash<FontPalette> {}(dark) == FastHash<FontPalette> {}({FontPalette::Type::Dark, null}));
  }

  TEST_CASE("FontDescription", "[Graphics][FontDescription]")
  {
    FontDescription description;
    CHECK(description.Weight() == NormalWeightValue());
    CHECK(description.Width() == NormalWidthValue());
    CHECK_FALSE(description.FontStyleSlope());
    CHECK(description.Script() == text::Script::Common);
    CHECK(description.ComputedLocale() == null);
    CHECK(description.GetFontPalette().PaletteType == FontPalette::Type::Normal);
    CHECK(description.VariantAlternates().IsNormal());
    CHECK(description.VariantSettings().IsAllNormal());
    CHECK(description.GetFontStyleAxis() == FontStyleAxis::slnt);
    CHECK(description.OpticalSizing() == FontOpticalSizing::Auto);
    CHECK(description.HasAutoFontSynthesisWeight());

    SECTION("sizes")
    {
      description.SetComputedSize(32.f, 2.f);
      CHECK(description.ComputedSize() == 32.f);
      CHECK(description.UnzoomedComputedSize() == 16.f);
      CHECK(description.ComputedSizeForRangeZoomOption(css::RangeZoomOptions::Unzoomed) == 32.f);
      description.SetEvaluationTimeZoomEnabled(true);
      CHECK(description.ComputedSizeForRangeZoomOption(css::RangeZoomOptions::Unzoomed) == 16.f);
      CHECK(description.ComputedSizeForRangeZoomOption(css::RangeZoomOptions::Default) == 32.f);

      CHECK(description.AdjustedSizeForFontFace(0.5f) == 16.f);
      description.SetFontSizeAdjust(
        {FontSizeAdjust::Metric::ExHeight, FontSizeAdjust::ValueType::Number, 0.5f});
      CHECK(description.AdjustedSizeForFontFace(0.5f) == 32.f);
    }

    SECTION("style")
    {
      description.SetIsItalic(true);
      CHECK(description.FontStyleSlope() == ItalicValue());
      description.SetIsItalic(false);
      CHECK_FALSE(description.FontStyleSlope());
      description.SetWeight(BoldWeightValue());
      CHECK(description.GetFontSelectionRequest().Weight == BoldWeightValue());
    }

    SECTION("variants")
    {
      description.SetVariantNumeric({FontVariantNumericFigure::OldStyleNumbers,
                                     FontVariantNumericSpacing::Normal,
                                     FontVariantNumericFraction::StackedFractions,
                                     FontVariantNumericOrdinal::Yes, FontVariantNumericSlashedZero::Yes});
      CHECK(description.VariantNumericFigure() == FontVariantNumericFigure::OldStyleNumbers);
      CHECK(description.VariantNumericFraction() == FontVariantNumericFraction::StackedFractions);
      CHECK(description.VariantNumeric().SlashedZero == FontVariantNumericSlashedZero::Yes);

      description.SetVariantLigatures({FontVariantLigatures::No, FontVariantLigatures::Yes,
                                       FontVariantLigatures::Normal, FontVariantLigatures::No});
      CHECK(description.VariantLigatures().Discretionary == FontVariantLigatures::Yes);
      CHECK(description.VariantContextualAlternates() == FontVariantLigatures::No);

      description.SetVariantEastAsian({FontVariantEastAsianVariant::Traditional,
                                       FontVariantEastAsianWidth::Full, FontVariantEastAsianRuby::Yes});
      CHECK(description.VariantEastAsianVariant() == FontVariantEastAsianVariant::Traditional);
      CHECK(description.VariantEastAsian().Ruby == FontVariantEastAsianRuby::Yes);

      description.SetVariantCaps(FontVariantCaps::AllSmall);
      description.SetVariantEmoji(FontVariantEmoji::Emoji);
      auto settings = description.VariantSettings();
      CHECK_FALSE(settings.IsAllNormal());
      CHECK(settings.Caps == FontVariantCaps::AllSmall);
      CHECK(settings.Emoji == FontVariantEmoji::Emoji);
      CHECK(settings.NumericOrdinal == FontVariantNumericOrdinal::Yes);
    }

    SECTION("locale")
    {
      description.SetSpecifiedLocale(u8"ja-JP");
      CHECK(description.Script() == text::Script::KatakanaOrHiragana);
      CHECK(description.ComputedLocale() == u8"ja-JP");
      CHECK(description.SpecifiedLocale() == u8"ja-JP");

      // Han locales compute to a specialised Chinese locale.
      description.SetSpecifiedLocale(u8"zh");
      CHECK(description.Script() == text::Script::Han);
      CHECK(description.ComputedLocale() == u8"zh-hans");
      CHECK(description.SpecifiedLocale() == u8"zh");

      description.SetSpecifiedLocale(u8"zh-TW");
      CHECK(description.Script() == text::Script::TraditionalHan);
      CHECK(description.ComputedLocale() == u8"zh-TW");

      // The specialised locale is the first Chinese language the user prefers.
      i18n::OverrideUserPreferredLanguages({u8"en-GB", u8"zh-Hant-HK"});
      description.SetSpecifiedLocale(u8"zh");
      CHECK(description.ComputedLocale() == u8"zh-Hant-HK");
      i18n::OverrideUserPreferredLanguages({});
      description.SetSpecifiedLocale(u8"zh");
      CHECK(description.ComputedLocale() == u8"zh-hans");
    }

    SECTION("equality")
    {
      FontDescription other;
      CHECK(description == other);
      other.SetTextRenderingMode(TextRenderingMode::OptimizeLegibility);
      CHECK(description != other);
      CHECK(other.GetTextRenderingMode() == TextRenderingMode::OptimizeLegibility);
    }
  }

  TEST_CASE("FontCascadeDescription", "[Graphics][FontDescription]")
  {
    FontCascadeDescription description;
    CHECK(description.FamilyCount() == 1);
    CHECK(description.FirstFamily() == null);
    CHECK(description.KeywordSize() == 0);
    CHECK(description.KeywordSizeAsIdentifier() == css::ValueId::Invalid);
    CHECK(description.GetKerning() == Kerning::Auto);
    CHECK(description.UsedFontSmoothing() == FontSmoothingMode::Auto);

    SECTION("relative weights")
    {
      CHECK(FontCascadeDescription::LighterWeight(FontSelectionValue {50}) == FontSelectionValue {50});
      CHECK(FontCascadeDescription::LighterWeight(FontSelectionValue {500}) == FontSelectionValue {100});
      CHECK(FontCascadeDescription::LighterWeight(FontSelectionValue {700}) == FontSelectionValue {400});
      CHECK(FontCascadeDescription::LighterWeight(FontSelectionValue {900}) == FontSelectionValue {700});
      CHECK(FontCascadeDescription::BolderWeight(FontSelectionValue {300}) == FontSelectionValue {400});
      CHECK(FontCascadeDescription::BolderWeight(FontSelectionValue {400}) == FontSelectionValue {700});
      CHECK(FontCascadeDescription::BolderWeight(FontSelectionValue {700}) == FontSelectionValue {900});
      CHECK(FontCascadeDescription::BolderWeight(FontSelectionValue {950}) == FontSelectionValue {950});
      CHECK(description.BolderWeight() == BoldWeightValue());
    }

    SECTION("keyword sizes")
    {
      description.SetKeywordSizeFromIdentifier(css::ValueId::XxSmall);
      CHECK(description.KeywordSize() == 1);
      description.SetKeywordSizeFromIdentifier(css::ValueId::XxxLarge);
      CHECK(description.KeywordSize() == 8);
      CHECK(description.KeywordSizeAsIdentifier() == css::ValueId::XxxLarge);
      description.SetKeywordSizeFromIdentifier(css::ValueId::Invalid);
      CHECK(description.KeywordSize() == 0);
    }

    SECTION("families")
    {
      description.SetOneFamily(css::generic_font_family_names::MonospaceFamily());
      CHECK(description.UseFixedDefaultSize());
      description.SetFamilies(
        List<StringAtom> {StringAtom {u8"Arial"}, css::generic_font_family_names::SerifFamily()});
      CHECK_FALSE(description.UseFixedDefaultSize());
      CHECK(description.FamilyCount() == 2);
      CHECK(description.FamilyAt(1) == css::generic_font_family_names::SerifFamily());

      CHECK(FontCascadeDescription::FamilyNamesAreEqual(u8"Arial", u8"aRIAL"));
      CHECK_FALSE(FontCascadeDescription::FamilyNamesAreEqual(u8"Arial", u8"Arial2"));
      CHECK(FontCascadeDescription::FamilyNameHash(u8"Arial")
            == FontCascadeDescription::FamilyNameHash(u8"ARIAL"));
      CHECK(FontCascadeDescription::FoldedFamilyName(u8"Times New Roman") == u8"times new roman");
    }

    SECTION("equality")
    {
      FontCascadeDescription other;
      CHECK(description == other);
      other.SetSpecifiedSize(12.f);
      CHECK(description != other);
      other = description;
      other.SetIsSpecifiedFont(true);
      CHECK(description != other);
      other = description;
      other.SetFamilies(List<StringAtom> {StringAtom {u8"Arial"}});
      CHECK(description != other);
    }
  }

  TEST_CASE("FontCascade", "[Graphics][FontDescription]")
  {
    FontCascadeDescription description;
    description.SetComputedSize(20.f);
    description.SetShouldDisableLigaturesForSpacing(true);
    description.SetKerning(Kerning::NoShift);
    FontCascade cascade {krys::move(description)};

    CHECK(cascade.Size() == 20.f);
    CHECK_FALSE(cascade.GetFontDescription().ShouldDisableLigaturesForSpacing());
    CHECK_FALSE(cascade.EnableKerning());
    // `text-rendering: auto` is advanced text rendering.
    CHECK(cascade.RequiresShaping());
    CHECK(cascade.Generation() != 0);

    SECTION("primary font metrics")
    {
      // No family is given, so the primary font is the bundled Liberation Sans.
      cascade.Update();
      const auto &metrics = cascade.MetricsOfPrimaryFont();
      CHECK(metrics.RoundedAscent() == 18);
      CHECK(metrics.RoundedLineSpacing() == 23);
      CHECK(*metrics.IdeogramWidth == 20.f);
      CHECK(*metrics.XHeight == Catch::Approx(10.56640625f));
      CHECK(*metrics.CapHeight == Catch::Approx(13.759765625f));
      CHECK(cascade.ZeroWidth() == Catch::Approx(11.123046875f));
      CHECK(cascade.PrimaryFont()->Instance().FamilyName() == u8"Liberation Sans");
    }

    SECTION("spacing and equality")
    {
      // Cascades without fonts are never equal.
      FontCascade unresolved = cascade;
      CHECK_FALSE(unresolved == cascade);

      cascade.Update();
      FontCascade copy = cascade;
      CHECK(copy == cascade);
      copy.SetLetterSpacing(2.f);
      CHECK(copy.LetterSpacing() == 2.f);
      CHECK(copy != cascade);

      FontCascadeDescription bold = cascade.GetFontDescription();
      bold.SetWeight(BoldWeightValue());
      FontCascade withSpacing {krys::move(bold), copy};
      CHECK(withSpacing.LetterSpacing() == 2.f);
      CHECK(withSpacing.Weight() == BoldWeightValue());
      CHECK(withSpacing.Generation() > cascade.Generation());
    }

    SECTION("kerning")
    {
      cascade.MutableFontDescription().SetKerning(Kerning::Normal);
      cascade.UpdateEnableKerning();
      CHECK(cascade.EnableKerning());
      cascade.MutableFontDescription().SetKerning(Kerning::Auto);
      cascade.MutableFontDescription().SetTextRenderingMode(TextRenderingMode::OptimizeSpeed);
      cascade.UpdateEnableKerning();
      cascade.UpdateRequiresShaping();
      CHECK_FALSE(cascade.EnableKerning());
      CHECK_FALSE(cascade.RequiresShaping());
      cascade.MutableFontDescription().SetVariantCaps(FontVariantCaps::Small);
      cascade.UpdateRequiresShaping();
      CHECK(cascade.RequiresShaping());
      CHECK(cascade.IsSmallCaps());
    }
  }
}
