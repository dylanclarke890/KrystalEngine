#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/CSS/BuilderTestUtils.hpp"
#include "Krystal.Web/CSS/Text/Computed/HangingPunctuation.hpp"
#include "Krystal.Web/CSS/Text/Computed/HyphenateCharacter.hpp"
#include "Krystal.Web/CSS/Text/Computed/HyphenateLimitEdge.hpp"
#include "Krystal.Web/CSS/Text/Computed/HyphenateLimitLines.hpp"
#include "Krystal.Web/CSS/Text/Computed/LetterSpacing.hpp"
#include "Krystal.Web/CSS/Text/Computed/TabSize.hpp"
#include "Krystal.Web/CSS/Text/Computed/TextAlign.hpp"
#include "Krystal.Web/CSS/Text/Computed/TextAlignLast.hpp"
#include "Krystal.Web/CSS/Text/Computed/TextAutospace.hpp"
#include "Krystal.Web/CSS/Text/Computed/TextIndent.hpp"
#include "Krystal.Web/CSS/Text/Computed/TextSpacingTrim.hpp"
#include "Krystal.Web/CSS/Text/Computed/TextTransform.hpp"
#include "Krystal.Web/CSS/Text/Computed/WordSpacing.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/LengthPercentageConversion.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberConversion.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberSerialisation.hpp"
#include "Krystal.Web/CSS/Values/Generic/ValueOrKeywordConversion.hpp"
#include "Krystal.Web/CSS/Values/Keywords/PlatformKeywords.hpp"
#include "Krystal.Web/Graphics/TextRuns/TabSize.hpp"

namespace krys::web::css::tests
{
  using css::PropertyId;
  using namespace css::literals;

  namespace
  {
    template <typename T, PropertyId Property>
    std::string TextRoundTrip(BuilderFixture &fixture, utf8_stringview value) noexcept
    {
      return fixture.Serialised(fixture.Convert<T, Property>(value));
    }
  }

  TEST_CASE_METHOD(BuilderFixture, "Style text values", "[Style][Values][Text]")
  {
    SECTION("text-align")
    {
      CHECK(Convert<css::computed::TextAlign, PropertyId::TextAlign>(u8"justify")
            == css::computed::TextAlign::Justify);
      CHECK(Convert<css::computed::TextAlign, PropertyId::TextAlign>(u8"start")
            == css::computed::TextAlign::Start);
      CHECK(Serialised(css::computed::TextAlign::Center) == "center");

      // `match-parent` resolves the parent's `start`/`end` against its direction.
      CHECK(Convert<css::computed::TextAlign, PropertyId::TextAlign>(u8"match-parent")
            == css::computed::TextAlign::Left);
      ParentStyle.SetTextAlign(css::computed::TextAlign::End);
      CHECK(Convert<css::computed::TextAlign, PropertyId::TextAlign>(u8"match-parent")
            == css::computed::TextAlign::Right);
      ParentStyle.SetTextAlign(css::computed::TextAlign::Justify);
      CHECK(Convert<css::computed::TextAlign, PropertyId::TextAlign>(u8"match-parent")
            == css::computed::TextAlign::Justify);
    }

    SECTION("text-align-last")
    {
      CHECK(Convert<css::computed::TextAlignLast, PropertyId::TextAlignLast>(u8"auto")
            == css::computed::TextAlignLast::Auto);
      ParentStyle.SetTextAlignLast(css::computed::TextAlignLast::Start);
      CHECK(Convert<css::computed::TextAlignLast, PropertyId::TextAlignLast>(u8"match-parent")
            == css::computed::TextAlignLast::Left);
      CHECK(Serialised(css::computed::TextAlignLast::Justify) == "justify");
    }

    SECTION("text-indent")
    {
      CHECK(TextRoundTrip<css::computed::TextIndent, PropertyId::TextIndent>(*this, u8"10px") == "10px");
      CHECK(TextRoundTrip<css::computed::TextIndent, PropertyId::TextIndent>(*this, u8"5% hanging")
            == "5% hanging");
      CHECK(TextRoundTrip<css::computed::TextIndent, PropertyId::TextIndent>(*this, u8"each-line 2px")
            == "2px each-line");
    }

    SECTION("text-transform and hanging-punctuation")
    {
      CHECK(TextRoundTrip<css::computed::TextTransform, PropertyId::TextTransform>(*this, u8"none")
            == "none");
      CHECK(TextRoundTrip<css::computed::TextTransform, PropertyId::TextTransform>(*this,
                                                                                   u8"full-width uppercase")
            == "uppercase full-width");
      CHECK(TextRoundTrip<css::computed::HangingPunctuation, PropertyId::HangingPunctuation>(*this,
                                                                                             u8"last first")
            == "first last");
      CHECK(
        TextRoundTrip<css::computed::HangingPunctuation, PropertyId::HangingPunctuation>(*this, u8"allow-end")
        == "allow-end");
    }

    SECTION("spacing")
    {
      // `normal` computes to zero.
      CHECK(TextRoundTrip<css::computed::LetterSpacing, PropertyId::LetterSpacing>(*this, u8"normal")
            == "0px");
      CHECK(TextRoundTrip<css::computed::LetterSpacing, PropertyId::LetterSpacing>(*this, u8"2px") == "2px");
      CHECK(TextRoundTrip<css::computed::WordSpacing, PropertyId::WordSpacing>(*this, u8"10%") == "10%");
      CHECK(TextRoundTrip<css::computed::TextAutospace, PropertyId::TextAutospace>(
              *this, u8"ideograph-numeric ideograph-alpha")
            == "ideograph-alpha ideograph-numeric");
      CHECK(TextRoundTrip<css::computed::TextSpacingTrim, PropertyId::TextSpacingTrim>(*this, u8"trim-all")
            == "trim-all");
    }

    SECTION("tab-size and hyphenation")
    {
      CHECK(TextRoundTrip<css::computed::TabSize, PropertyId::TabSize>(*this, u8"4") == "4");
      CHECK(TextRoundTrip<css::computed::TabSize, PropertyId::TabSize>(*this, u8"20px") == "20px");
      // Text is measured with tab stops where white space is preserved.
      auto noZoom = css::ZoomFactor {1.0f, 1.0f};
      CHECK(UsedTabSize(css::computed::TabSize {4_css_number}, false, noZoom) == web::TabSize::Spaces(4));
      CHECK(UsedTabSize(css::computed::TabSize {20_css_px}, false, noZoom) == web::TabSize::Pixels(20));
      CHECK_FALSE(UsedTabSize(css::computed::TabSize {4_css_number}, true, noZoom));
      // A length is used at the zoom, and a number of spaces is the font's.
      CHECK(UsedTabSize(css::computed::TabSize {20_css_px}, false, css::ZoomFactor {2.0f, 1.0f})
            == web::TabSize::Pixels(40));
      CHECK(UsedTabSize(css::computed::TabSize {4_css_number}, false, css::ZoomFactor {2.0f, 1.0f})
            == web::TabSize::Spaces(4));
      CHECK(TextRoundTrip<css::computed::HyphenateCharacter, PropertyId::HyphenateCharacter>(*this, u8"auto")
            == "auto");
      CHECK(TextRoundTrip<css::computed::HyphenateCharacter, PropertyId::HyphenateCharacter>(*this, u8"\"-\"")
            == "\"-\"");
      // A missing third value is the second, and a missing second value is `auto`.
      CHECK(
        TextRoundTrip<css::computed::HyphenateLimitChars, PropertyId::HyphenateLimitChars>(*this, u8"auto")
        == "auto");
      CHECK(TextRoundTrip<css::computed::HyphenateLimitChars, PropertyId::HyphenateLimitChars>(*this, u8"6")
            == "6");
      CHECK(TextRoundTrip<css::computed::HyphenateLimitChars, PropertyId::HyphenateLimitChars>(
              *this, u8"6 auto auto")
            == "6");
      CHECK(TextRoundTrip<css::computed::HyphenateLimitChars, PropertyId::HyphenateLimitChars>(*this, u8"6 3")
            == "6 3");
      CHECK(
        TextRoundTrip<css::computed::HyphenateLimitChars, PropertyId::HyphenateLimitChars>(*this, u8"6 3 3")
        == "6 3");
      CHECK(TextRoundTrip<css::computed::HyphenateLimitChars, PropertyId::HyphenateLimitChars>(*this,
                                                                                               u8"auto 3 2")
            == "auto 3 2");
      CHECK(TextRoundTrip<css::computed::HyphenateLimitLines, PropertyId::HyphenateLimitLines>(*this,
                                                                                               u8"no-limit")
            == "no-limit");
      CHECK(TextRoundTrip<css::computed::HyphenateLimitLines, PropertyId::HyphenateLimitLines>(*this, u8"2")
            == "2");
    }
  }
}
