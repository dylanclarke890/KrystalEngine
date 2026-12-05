#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Style/BuilderTestUtils.hpp"
#include "Krystal.Web/Css/Modules/TextDecoration/Computed/TextDecorationLine.hpp"
#include "Krystal.Web/Css/Modules/TextDecoration/Computed/TextDecorationThickness.hpp"
#include "Krystal.Web/Css/Modules/TextDecoration/Computed/TextEmphasisPosition.hpp"
#include "Krystal.Web/Css/Modules/TextDecoration/Computed/TextEmphasisStyle.hpp"
#include "Krystal.Web/Css/Modules/TextDecoration/Computed/TextShadow.hpp"
#include "Krystal.Web/Css/Modules/TextDecoration/Computed/TextUnderlineOffset.hpp"
#include "Krystal.Web/Css/Modules/TextDecoration/Computed/TextUnderlinePosition.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/LengthWrapperCSSValueConversion.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesCSSValueConversion.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesCSSValueCreation.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"
#include "Krystal.Web/Style/Values/CSSValueConversion.hpp"
#include "Krystal.Web/Style/Values/NonStandard/WebKitLineBoxContain.hpp"
#include "Krystal.Web/Style/Values/NonStandard/WebKitLocale.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordCSSValueConversion.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordCSSValueCreation.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordSerialisation.hpp"

namespace krys::web::style::tests
{
  using css::PropertyId;
  using namespace css::literals;
  using Flag = css::computed::TextDecorationLine::Flag;

  TEST_CASE("Style TextDecorationLine packing", "[Style][Values][TextDecoration]")
  {
    css::computed::TextDecorationLine none {css::keywords::None {}};
    CHECK(none.IsNone());
    CHECK_FALSE(none);

    css::computed::TextDecorationLine lines {EnumSet<Flag> {Flag::Underline, Flag::LineThrough}};
    CHECK(lines.IsFlags());
    CHECK(lines.HasUnderline());
    CHECK(lines.HasLineThrough());
    CHECK_FALSE(lines.HasOverline());
    CHECK(lines.ContainsAny({Flag::Overline, Flag::LineThrough}));
    // The packed form is the type bit, then the flags.
    CHECK(lines.ToRaw() == ((1 << 4) | 0x1 | 0x4));
    CHECK(css::computed::TextDecorationLine::FromRaw(lines.ToRaw()) == lines);

    lines.Remove(Flag::Underline);
    lines.Remove(Flag::LineThrough);
    CHECK(lines.IsNone());

    css::computed::TextDecorationLine spelling {css::keywords::SpellingError {}};
    CHECK(spelling.IsSpellingError());
    css::computed::TextDecorationLine combined {Flag::Overline};
    (void)combined.AddOrReplaceIfNotNone(css::computed::TextDecorationLine {Flag::Blink});
    CHECK(combined.HasOverline());
    CHECK(combined.HasBlink());
    (void)combined.AddOrReplaceIfNotNone(spelling);
    CHECK(combined.IsSpellingError());
  }

  TEST_CASE_METHOD(BuilderFixture, "Style text decoration", "[Style][Values][TextDecoration]")
  {
    SECTION("text-decoration-line")
    {
      auto lines = Convert<css::computed::TextDecorationLine>(PropertyId::TextDecorationLine,
                                                              u8"line-through underline");
      CHECK(lines.HasUnderline());
      CHECK(lines.HasLineThrough());
      CHECK(Serialised(lines) == "underline line-through");
      CHECK(Created(lines) == "underline line-through");
      CHECK(Serialised(Convert<css::computed::TextDecorationLine>(PropertyId::TextDecorationLine, u8"none"))
            == "none");
      CHECK(Serialised(
              Convert<css::computed::TextDecorationLine>(PropertyId::TextDecorationLine, u8"grammar-error"))
            == "grammar-error");
    }

    SECTION("text-decoration-thickness")
    {
      CHECK(Convert<css::computed::TextDecorationThickness>(PropertyId::TextDecorationThickness, u8"auto")
              .IsAuto());
      CHECK(
        Convert<css::computed::TextDecorationThickness>(PropertyId::TextDecorationThickness, u8"from-font")
          .IsFromFont());
      auto thickness =
        Convert<css::computed::TextDecorationThickness>(PropertyId::TextDecorationThickness, u8"3px");
      CHECK(thickness.IsLength());
      CHECK(Serialised(thickness) == "3px");
      CHECK(Serialised(
              Convert<css::computed::TextDecorationThickness>(PropertyId::TextDecorationThickness, u8"10%"))
            == "10%");
    }

    SECTION("text-underline-offset and position")
    {
      CHECK(Convert<css::computed::TextUnderlineOffset>(PropertyId::TextUnderlineOffset, u8"auto").IsAuto());
      CHECK(Serialised(Convert<css::computed::TextUnderlineOffset>(PropertyId::TextUnderlineOffset, u8"2px"))
            == "2px");

      CHECK(
        Convert<css::computed::TextUnderlinePosition>(PropertyId::TextUnderlinePosition, u8"auto").IsAuto());
      CHECK(Convert<css::computed::TextUnderlinePosition>(PropertyId::TextUnderlinePosition, u8"from-font")
              .IsFromFont());
      auto under =
        Convert<css::computed::TextUnderlinePosition>(PropertyId::TextUnderlinePosition, u8"under left");
      CHECK(under.IsUnder());
      CHECK(Serialised(under) == "under left");
    }

    SECTION("text-emphasis")
    {
      auto filled = Convert<css::computed::TextEmphasisStyle>(PropertyId::TextEmphasisStyle, u8"filled");
      // `filled` alone is a circle in horizontal writing.
      CHECK(Serialised(filled) == "circle");
      CHECK(filled.MarkString() == u8"●");

      auto open = Convert<css::computed::TextEmphasisStyle>(PropertyId::TextEmphasisStyle, u8"open triangle");
      CHECK(Serialised(open) == "open triangle");
      CHECK(open.MarkString() == u8"△");

      auto custom = Convert<css::computed::TextEmphasisStyle>(PropertyId::TextEmphasisStyle, u8"\"x\"");
      CHECK(custom.MarkString() == u8"x");
      CHECK(Convert<css::computed::TextEmphasisStyle>(PropertyId::TextEmphasisStyle, u8"none").IsNone());

      CHECK(Serialised(
              Convert<css::computed::TextEmphasisPosition>(PropertyId::TextEmphasisPosition, u8"under left"))
            == "under left");
      CHECK(
        Serialised(Convert<css::computed::TextEmphasisPosition>(PropertyId::TextEmphasisPosition, u8"over"))
        == "over");
    }

    SECTION("text-shadow")
    {
      auto shadows =
        Convert<css::computed::TextShadows>(PropertyId::TextShadow, u8"1px 2px 3px red, 0 0 blue");
      CHECK(Serialised(shadows) == "rgb(255, 0, 0) 1px 2px 3px, rgb(0, 0, 255) 0px 0px 0px");
      CHECK(Created(shadows) == "rgb(255, 0, 0) 1px 2px 3px, rgb(0, 0, 255) 0px 0px 0px");

      auto from = Convert<css::computed::TextShadows>(PropertyId::TextShadow, u8"0 0 0 black");
      auto to = Convert<css::computed::TextShadows>(PropertyId::TextShadow, u8"4px 8px 2px black");
      CHECK(Serialised(
              Blending<css::computed::TextShadows> {}.Blend(from, to, Style, Style, BlendingContext {0.5}))
            == "rgb(0, 0, 0) 2px 4px 1px");
    }
  }

  TEST_CASE_METHOD(BuilderFixture, "Style non-standard values", "[Style][Values][NonStandard]")
  {
    CHECK(Convert<WebkitLocale>(PropertyId::InternalLocale, u8"auto").IsAuto());
    auto locale = Convert<WebkitLocale>(PropertyId::InternalLocale, u8"\"en-GB\"");
    CHECK_FALSE(locale.IsAuto());
    CHECK(ConvertToPlatform(locale) == u8"en-GB");
    // Serialised as a custom ident, although it parses as a string.
    CHECK(Serialised(locale) == "en-GB");

    CHECK(Convert<WebkitLineBoxContain>(PropertyId::InternalLineBoxContain, u8"none").IsNone());
    CHECK(Serialised(Convert<WebkitLineBoxContain>(PropertyId::InternalLineBoxContain, u8"block inline"))
          == "block inline");
  }
}
