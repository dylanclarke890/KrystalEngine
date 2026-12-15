#include "Krystal.Web/CSS/Fonts/FontsParsing.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/CSS/ConsumerTestUtils.hpp"
#include "Krystal.Web/CSS/Fonts/FontTechnology.hpp"
#include "Krystal.Web/CSS/Fonts/GenericFontFamilyNames.hpp"
#include "Krystal.Web/CSS/Fonts/Specified/FontFaceSources.hpp"
#include "Krystal.Web/CSS/Fonts/Specified/FontFaceStyle.hpp"
#include "Krystal.Web/CSS/Fonts/Specified/FontFaceWeight.hpp"
#include "Krystal.Web/CSS/Fonts/Specified/FontFaceWidth.hpp"
#include "Krystal.Web/CSS/Fonts/Specified/FontFamily.hpp"
#include "Krystal.Web/CSS/Fonts/Specified/FontFeatureSettings.hpp"
#include "Krystal.Web/CSS/Fonts/Specified/FontPaletteFamilies.hpp"
#include "Krystal.Web/CSS/Fonts/Specified/FontSizeAdjust.hpp"
#include "Krystal.Web/CSS/Fonts/Specified/FontStyle.hpp"
#include "Krystal.Web/CSS/Fonts/Specified/FontVariantAlternates.hpp"
#include "Krystal.Web/CSS/Fonts/Specified/FontVariationSettings.hpp"
#include "Krystal.Web/CSS/Fonts/Specified/Types/FontFamilyName.hpp"
#include "Krystal.Web/CSS/Fonts/Specified/UnicodeRanges.hpp"

namespace krys::web::css::parse_property::tests
{
  using css::tests::ConsumeToText;
  using css::tests::ContextWithBaseUrl;
  using css::tests::ParseToText;
  using css::tests::Tokens;

  namespace
  {
    Maybe<UnresolvedFont> ConsumeFont(utf8_stringview css)
    {
      ParserContext context {ParserMode::HTMLStandard};
      PropertyParserState state {.Context = context};
      Tokens tokens {css};
      auto range = tokens.Tokenizer.Tokens();
      auto font = ConsumeUnresolvedFont(range, state);
      // The consumer only succeeds when it reaches the end.
      CHECK((!font || range.IsAtEnd()));
      return font;
    }

    Maybe<CSSOMString> ConsumeFormat(utf8_stringview css, bool rejectStringValues = false)
    {
      ParserContext context {ParserMode::HTMLStandard};
      PropertyParserState state {.Context = context};
      Tokens tokens {css};
      auto range = tokens.Tokenizer.Tokens();
      return ConsumeFontFormat(range, state, rejectStringValues);
    }

    List<FontTechnology> ConsumeTech(utf8_stringview css, bool singleValue = false)
    {
      ParserContext context {ParserMode::HTMLStandard};
      PropertyParserState state {.Context = context};
      Tokens tokens {css};
      auto range = tokens.Tokenizer.Tokens();
      return ConsumeFontTech(range, state, singleValue);
    }

    List<CSSOMStringAtom> ConsumePreludeNames(utf8_stringview css)
    {
      ParserContext context {ParserMode::HTMLStandard};
      Tokens tokens {css};
      auto range = tokens.Tokenizer.Tokens();
      return ConsumeFontFeatureValuesPreludeFamilyNameList(range, context);
    }
  }

  TEST_CASE("font-style: parsing", "[CSS][Properties][Consumers]")
  {
    CHECK(ParseToText<specified::FontStyle>(u8"normal") == "normal");
    CHECK(ParseToText<specified::FontStyle>(u8"italic") == "italic");
    CHECK(ParseToText<specified::FontStyle>(u8"oblique") == "oblique");
    CHECK(ParseToText<specified::FontStyle>(u8"oblique 10deg") == "oblique 10deg");
    CHECK(ParseToText<specified::FontStyle>(u8"oblique -90deg") == "oblique -90deg");
    // Without a slope, it is normal.
    CHECK(ParseToText<specified::FontStyle>(u8"oblique 0deg") == "normal");

    // The angle is limited to [-90deg, 90deg], and only follows `oblique`.
    CHECK(ParseToText<specified::FontStyle>(u8"oblique 91deg") == "<partial>");
    CHECK(ParseToText<specified::FontStyle>(u8"italic 10deg") == "<partial>");
    CHECK(ParseToText<specified::FontStyle>(u8"bold") == "<null>");
    CHECK(ParseToText<specified::FontStyle>(u8"10deg") == "<null>");
  }

  TEST_CASE("GenericFontFamily: parsing", "[CSS][Properties][Consumers]")
  {
    CHECK(GenericFontFamily(KeywordId::Serif) == generic_font_family_names::SerifFamily());
    CHECK(GenericFontFamily(KeywordId::SansSerif).View() == u8"-internal-sans-serif");
    CHECK(GenericFontFamily(KeywordId::Math).View() == u8"-internal-math");
    CHECK(GenericFontFamily(KeywordId::Bold) == null);

    CHECK(GenericFontFamilyIndex(KeywordId::Monospace)
          == generic_font_family_names::FamilyNamesIndex::MonospaceFamily);
    CHECK(GenericFontFamilyIndex(KeywordId::SystemUi)
          == generic_font_family_names::FamilyNamesIndex::SystemUiFamily);
    CHECK(generic_font_family_names::FamilyName(generic_font_family_names::FamilyNamesIndex::StandardFamily)
            .View()
          == u8"-internal-standard");
  }

  TEST_CASE("font-face-font-family: parsing", "[CSS][Properties][Consumers]")
  {
    CHECK(ParseToText<specified::FontFamilyName>(u8"Arial") == "Arial");
    CHECK(ParseToText<specified::FontFamilyName>(u8"\"Times New Roman\"") == "\"Times New Roman\"");
    CHECK(ParseToText<specified::FontFamilyName>(u8"Times   New Roman") == "\"Times New Roman\"");

    // An unquoted generic family or CSS-wide keyword isn't a <family-name> on its own...
    CHECK(ParseToText<specified::FontFamilyName>(u8"serif") == "<null>");
    CHECK(ParseToText<specified::FontFamilyName>(u8"inherit") == "<null>");
    // ...but can be part of a longer one, or quoted.
    CHECK(ParseToText<specified::FontFamilyName>(u8"serif x") == "\"serif x\"");
    // A family name is only quoted when it isn't an identifier, so a quoted generic family loses its quotes.
    CHECK(ParseToText<specified::FontFamilyName>(u8"\"serif\"") == "serif");

    CHECK(ParseToText<specified::FontFamilyName>(u8"10px") == "<null>");
  }

  TEST_CASE("font-family: parsing", "[CSS][Properties][Consumers]")
  {
    CHECK(ParseToText<specified::FontFamily>(u8"serif") == "serif");
    CHECK(ParseToText<specified::FontFamily>(u8"Arial, \"Times New Roman\", sans-serif")
          == "Arial, \"Times New Roman\", sans-serif");
    // There are no prefixed generic families: these are family names.
    CHECK(ParseToText<specified::FontFamily>(u8"-webkit-body, -webkit-pictograph, math")
          == "-webkit-body, -webkit-pictograph, math");
    CHECK(ParseToText<specified::FontFamily>(u8"system-ui") == "system-ui");

    CHECK(ParseToText<specified::FontFamily>(u8"Arial,") == "<null>");
    CHECK(ParseToText<specified::FontFamily>(u8"Arial, 10px") == "<null>");
    CHECK(ParseToText<specified::FontFamily>(u8"initial") == "<null>");
  }

  TEST_CASE("font-size-adjust: parsing", "[CSS][Properties][Consumers]")
  {
    CHECK(ParseToText<specified::FontSizeAdjust>(u8"none") == "none");
    CHECK(ParseToText<specified::FontSizeAdjust>(u8"from-font") == "from-font");
    CHECK(ParseToText<specified::FontSizeAdjust>(u8"0.5") == "0.5");
    CHECK(ParseToText<specified::FontSizeAdjust>(u8"ex-height 0.5") == "0.5");
    CHECK(ParseToText<specified::FontSizeAdjust>(u8"cap-height 0.5") == "cap-height 0.5");
    CHECK(ParseToText<specified::FontSizeAdjust>(u8"ic-width from-font") == "ic-width from-font");

    CHECK(ParseToText<specified::FontSizeAdjust>(u8"-1") == "<null>");
    CHECK(ParseToText<specified::FontSizeAdjust>(u8"cap-height") == "<null>");
    CHECK(ParseToText<specified::FontSizeAdjust>(u8"0.5 cap-height") == "<partial>");
  }

  TEST_CASE("ConsumeUnresolvedFont: parsing", "[CSS][Properties][Consumers]")
  {
    SECTION("Size and family only")
    {
      auto font = ConsumeFont(u8"12px serif");
      REQUIRE(font);
      CHECK(font->Style == UnresolvedFontStyle {KeywordId::Normal});
      CHECK(font->VariantCaps == KeywordId::Normal);
      CHECK(font->Weight == UnresolvedFontWeight {KeywordId::Normal});
      CHECK(font->Width == UnresolvedFontWidth {KeywordId::Normal});
      CHECK(std::holds_alternative<css::specified::LengthPercentage<NonNegative>>(font->Size));
      CHECK(font->LineHeight == UnresolvedFontLineHeight {KeywordId::Normal});
      REQUIRE(font->Family.size() == 1);
      CHECK(font->Family[0] == UnresolvedFontFamilyName {KeywordId::Serif});
    }

    SECTION("Every component")
    {
      auto font =
        ConsumeFont(u8"italic small-caps bold condensed larger/1.5 \"Helvetica Neue\", Times New Roman, "
                    u8"sans-serif");
      REQUIRE(font);
      CHECK(font->Style == UnresolvedFontStyle {KeywordId::Italic});
      CHECK(font->VariantCaps == KeywordId::SmallCaps);
      CHECK(font->Weight == UnresolvedFontWeight {KeywordId::Bold});
      CHECK(font->Width == UnresolvedFontWidth {KeywordId::Condensed});
      CHECK(font->Size == UnresolvedFontSize {KeywordId::Larger});
      CHECK(std::holds_alternative<css::specified::Number<NonNegative>>(font->LineHeight));
      REQUIRE(font->Family.size() == 3);
      CHECK(font->Family[0] == UnresolvedFontFamilyName {CSSOMStringAtom {u8"Helvetica Neue"}});
      CHECK(font->Family[1] == UnresolvedFontFamilyName {CSSOMStringAtom {u8"Times New Roman"}});
      CHECK(font->Family[2] == UnresolvedFontFamilyName {KeywordId::SansSerif});
    }

    SECTION("Optional components in any order, with `normal` placeholders")
    {
      auto font = ConsumeFont(u8"500 normal oblique 20deg 10% a");
      REQUIRE(font);
      CHECK(std::holds_alternative<UnresolvedFontStyleObliqueAngle>(font->Style));
      CHECK(std::holds_alternative<UnresolvedFontWeightNumber>(font->Weight));
      CHECK(std::holds_alternative<css::specified::LengthPercentage<NonNegative>>(font->Size));

      CHECK(ConsumeFont(u8"normal normal normal normal 12px a"));
      CHECK(ConsumeFont(u8"bold 12px/normal a"));
      CHECK(ConsumeFont(u8"12px/20px a"));
    }

    SECTION("Font size keywords")
    {
      auto font = ConsumeFont(u8"xxx-large a");
      REQUIRE(font);
      CHECK(font->Size == UnresolvedFontSize {KeywordId::XxxLarge});

      font = ConsumeFont(u8"math a");
      REQUIRE(font);
      CHECK(font->Size == UnresolvedFontSize {KeywordId::Math});
    }

    SECTION("Invalid")
    {
      CHECK_FALSE(ConsumeFont(u8"bold"));
      CHECK_FALSE(ConsumeFont(u8"12px"));
      CHECK_FALSE(ConsumeFont(u8"12px/ a"));
      CHECK_FALSE(ConsumeFont(u8"12px a,"));
      CHECK_FALSE(ConsumeFont(u8"-1px a"));
      CHECK_FALSE(ConsumeFont(u8"bold bold 12px a"));
      CHECK_FALSE(ConsumeFont(u8"italic bold small-caps condensed normal 12px a"));
      // The font weight number is limited to [1, 1000].
      CHECK_FALSE(ConsumeFont(u8"1001 12px a"));
    }
  }

  TEST_CASE("ConsumeFontFormat: parsing", "[CSS][Properties][Consumers]")
  {
    CHECK(ConsumeFormat(u8"format(woff2)") == CSSOMString {u8"woff2"});
    CHECK(ConsumeFormat(u8"format(embedded-opentype)") == CSSOMString {u8"embedded-opentype"});
    CHECK(ConsumeFormat(u8"format(\"truetype-aat\")") == CSSOMString {u8"truetype-aat"});
    // An empty string is still a format.
    CHECK(ConsumeFormat(u8"format(\"\")") == CSSOMString {});

    CHECK_FALSE(ConsumeFormat(u8"format(\"woff\")", true));
    CHECK_FALSE(ConsumeFormat(u8"format(foo)"));
    CHECK_FALSE(ConsumeFormat(u8"format(woff, woff2)"));
    CHECK_FALSE(ConsumeFormat(u8"format()"));
  }

  TEST_CASE("ConsumeFontTech: parsing", "[CSS][Properties][Consumers]")
  {
    CHECK(ConsumeTech(u8"tech(variations)") == List<FontTechnology> {FontTechnology::Variations});
    CHECK(ConsumeTech(u8"tech(color-COLRv1, features-opentype, palettes)")
          == List<FontTechnology> {FontTechnology::ColorColrv1, FontTechnology::FeaturesOpentype,
                                   FontTechnology::Palettes});

    CHECK(ConsumeTech(u8"tech(variations, palettes)", true).empty());
    CHECK(ConsumeTech(u8"tech(foo)").empty());
    CHECK(ConsumeTech(u8"tech(\"variations\")").empty());
    CHECK(ConsumeTech(u8"tech(variations,)").empty());
  }

  TEST_CASE("font-face-src: parsing", "[CSS][Properties][Consumers]")
  {
    auto context = ContextWithBaseUrl();

    CHECK(ParseToText<specified::FontFaceSources>(u8"url(a.woff2)", context) == "url(\"a.woff2\")");
    CHECK(ParseToText<specified::FontFaceSources>(u8"url(a.woff2) format(woff2)", context)
          == "url(\"a.woff2\") format(\"woff2\")");
    CHECK(ParseToText<specified::FontFaceSources>(
            u8"url(a.otf) format(\"opentype\") tech(variations, color-svg)", context)
          == "url(\"a.otf\") format(\"opentype\") tech(variations, color-svg)");
    CHECK(ParseToText<specified::FontFaceSources>(u8"local(Foo  Bar), local(\"Baz\")", context)
          == "local(\"Foo Bar\"), local(\"Baz\")");

    // Invalid components are dropped from the list.
    CHECK(ParseToText<specified::FontFaceSources>(u8"foo, url(a.woff) format(foo), local(serif), url(b.woff)",
                                                  context)
          == "url(\"b.woff\")");
    CHECK(ParseToText<specified::FontFaceSources>(u8"url(a.woff) tech(), url(b.woff) bar", context)
          == "<null>");
    CHECK(ParseToText<specified::FontFaceSources>(u8"local(a, b)", context) == "<null>");
  }

  TEST_CASE("font-face-font-style: parsing", "[CSS][Properties][Consumers]")
  {
    CHECK(ParseToText<specified::FontFaceStyle>(u8"normal") == "normal");
    CHECK(ParseToText<specified::FontFaceStyle>(u8"italic") == "italic");
    CHECK(ParseToText<specified::FontFaceStyle>(u8"oblique") == "oblique");
    CHECK(ParseToText<specified::FontFaceStyle>(u8"oblique 10deg") == "oblique 10deg");
    CHECK(ParseToText<specified::FontFaceStyle>(u8"oblique 10deg 20deg") == "oblique 10deg 20deg");

    CHECK(ParseToText<specified::FontFaceStyle>(u8"oblique 100deg") == "<partial>");
    CHECK(ParseToText<specified::FontFaceStyle>(u8"oblique 10deg 100deg") == "<partial>");
    CHECK(ParseToText<specified::FontFaceStyle>(u8"oblique 10deg 20deg 30deg") == "<partial>");
    CHECK(ParseToText<specified::FontFaceStyle>(u8"auto") == "<null>");
  }

  TEST_CASE("font-face-font-weight: parsing", "[CSS][Properties][Consumers]")
  {
    CHECK(ParseToText<specified::FontFaceWeight>(u8"normal") == "normal");
    CHECK(ParseToText<specified::FontFaceWeight>(u8"bold") == "bold");
    CHECK(ParseToText<specified::FontFaceWeight>(u8"350") == "350");
    CHECK(ParseToText<specified::FontFaceWeight>(u8"100 900") == "100 900");
    CHECK(ParseToText<specified::FontFaceWeight>(u8"400 400") == "400 400");

    CHECK(ParseToText<specified::FontFaceWeight>(u8"0") == "<null>");
    CHECK(ParseToText<specified::FontFaceWeight>(u8"lighter") == "<null>");
    CHECK(ParseToText<specified::FontFaceWeight>(u8"100 200 300") == "<partial>");
  }

  TEST_CASE("font-face-font-width: parsing", "[CSS][Properties][Consumers]")
  {
    CHECK(ParseToText<specified::FontFaceWidth>(u8"semi-condensed") == "semi-condensed");
    CHECK(ParseToText<specified::FontFaceWidth>(u8"75%") == "75%");
    CHECK(ParseToText<specified::FontFaceWidth>(u8"50% 200%") == "50% 200%");

    CHECK(ParseToText<specified::FontFaceWidth>(u8"-5%") == "<null>");
    CHECK(ParseToText<specified::FontFaceWidth>(u8"50% condensed") == "<partial>");
  }

  TEST_CASE("font-face-unicode-range: parsing", "[CSS][Properties][Consumers]")
  {
    CHECK(ParseToText<specified::UnicodeRanges>(u8"U+25") == "U+25");
    CHECK(ParseToText<specified::UnicodeRanges>(u8"U+0025-00FF, u+4??") == "U+25-ff, U+400-4ff");
    CHECK(ParseToText<specified::UnicodeRanges>(u8"U+0-10FFFF") == "U+0-10ffff");

    CHECK(ParseToText<specified::UnicodeRanges>(u8"U+25,") == "<null>");
    CHECK(ParseToText<specified::UnicodeRanges>(u8"25") == "<null>");
  }

  TEST_CASE("font-palette-values-font-family: parsing", "[CSS][Properties][Consumers]")
  {
    CHECK(ParseToText<specified::FontPaletteFamilies>(u8"Arial, \"Times New Roman\"")
          == "Arial, \"Times New Roman\"");
    // Generic families have no palettes.
    CHECK(ParseToText<specified::FontPaletteFamilies>(u8"Arial, serif") == "<null>");
  }

  TEST_CASE("font-feature-settings: parsing", "[CSS][Properties][Consumers]")
  {
    CHECK(ParseToText<specified::FontFeatureSettings>(u8"normal") == "normal");
    CHECK(ParseToText<specified::FontFeatureSettings>(u8"\"liga\"") == "\"liga\"");
    CHECK(ParseToText<specified::FontFeatureSettings>(u8"\"liga\" 1, \"kern\" off")
          == "\"liga\", \"kern\" 0");
    CHECK(ParseToText<specified::FontFeatureSettings>(u8"\"liga\",") == "<null>");
    CHECK(ParseToText<specified::FontFeatureSettings>(u8"\"liga\" on") == "\"liga\"");
    CHECK(ParseToText<specified::FontFeatureSettings>(u8"\"liga\" off") == "\"liga\" 0");
    CHECK(ParseToText<specified::FontFeatureSettings>(u8"\"liga\" 0") == "\"liga\" 0");
    CHECK(ParseToText<specified::FontFeatureSettings>(u8"\"swsh\" 2") == "\"swsh\" 2");
    CHECK(ParseToText<specified::FontFeatureSettings>(u8"\"a b \"") == "\"a b \"");

    CHECK(ParseToText<specified::FontFeatureSettings>(u8"\"lig\"") == "<null>");
    CHECK(ParseToText<specified::FontFeatureSettings>(u8"\"ligat\"") == "<null>");
    CHECK(ParseToText<specified::FontFeatureSettings>(u8"\"ligé\"") == "<null>");
    CHECK(ParseToText<specified::FontFeatureSettings>(u8"liga") == "<null>");
    CHECK(ParseToText<specified::FontFeatureSettings>(u8"\"liga\" -1") == "<partial>");
    CHECK(ParseToText<specified::FontFeatureSettings>(u8"\"liga\" 1.5") == "<partial>");
  }

  TEST_CASE("font-variation-settings: parsing", "[CSS][Properties][Consumers]")
  {
    CHECK(ParseToText<specified::FontVariationSettings>(u8"\"wght\" 400") == "\"wght\" 400");
    CHECK(ParseToText<specified::FontVariationSettings>(u8"\"wdth\" -1.5") == "\"wdth\" -1.5");

    CHECK(ParseToText<specified::FontVariationSettings>(u8"\"wght\"") == "<null>");
    CHECK(ParseToText<specified::FontVariationSettings>(u8"\"wght\" on") == "<null>");
  }

  TEST_CASE("ConsumeFontFeatureValuesPreludeFamilyNameList: parsing", "[CSS][Properties][Consumers]")
  {
    CHECK(ConsumePreludeNames(u8"Foo, \"Bar Baz\", Qux  Quux")
          == List<CSSOMStringAtom> {CSSOMStringAtom {u8"Foo"}, u8"Bar Baz", u8"Qux Quux"});

    CHECK(ConsumePreludeNames(u8"serif").empty());
    CHECK(ConsumePreludeNames(u8"Foo, serif").empty());
    CHECK(ConsumePreludeNames(u8"Foo,").empty());
  }

  TEST_CASE("IsSystemFontShorthand: parsing", "[CSS][Properties][Consumers]")
  {
    CHECK(IsSystemFontShorthand(KeywordId::Caption));
    CHECK(IsSystemFontShorthand(KeywordId::StatusBar));
    CHECK_FALSE(IsSystemFontShorthand(KeywordId::Serif));
  }

  TEST_CASE("font-variant-alternates: parsing", "[CSS][Properties][Consumers]")
  {
    CHECK(ParseToText<specified::FontVariantAlternates>(u8"normal") == "normal");
    CHECK(ParseToText<specified::FontVariantAlternates>(u8"historical-forms") == "historical-forms");
    CHECK(ParseToText<specified::FontVariantAlternates>(
            u8"annotation(a) ornaments(b) swash(c) character-variant(d, e) styleset(f) "
            u8"historical-forms stylistic(g)")
          == "stylistic(g) historical-forms styleset(f) character-variant(d, e) swash(c) ornaments(b) "
             "annotation(a)");

    CHECK(ParseToText<specified::FontVariantAlternates>(u8"swash()") == "<null>");
    CHECK(ParseToText<specified::FontVariantAlternates>(u8"swash(a, b)") == "<null>");
    CHECK(ParseToText<specified::FontVariantAlternates>(u8"styleset(a,)") == "<null>");
    CHECK(ParseToText<specified::FontVariantAlternates>(u8"swash(a) swash(b)") == "<partial>");
  }
}
