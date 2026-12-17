#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputedStyleBuilderCustom.hpp"
#include "catch2/catch_approx.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/CSS/BuilderTestUtils.hpp"
#include "Krystal.Web.Tests/CSS/RuleTestUtils.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputedStyleBuilder.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputedStyleBuilderLonghands.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyleBase+GettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/MatchResult.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberSerialisation.hpp"

namespace krys::web::css::tests
{
  using css::PropertyId;

  namespace
  {
    /// @brief Applies property values with ApplyLonghand, which calls the custom functions.
    struct BuilderCustomFixture : BuilderFixture
    {
      void Apply(PropertyId property, utf8_stringview value) noexcept
      {
        Apply(Parse(property, value), ApplyValueType::Value);
      }

      void Apply(const css::Property &property, ApplyValueType valueType) noexcept
      {
        ApplyLonghand(property.Id(), *Context, property, valueType);
      }

      void ApplyInitial(PropertyId property) noexcept
      {
        Apply(css::Property(property, css::GlobalKeyword::Initial), ApplyValueType::Initial);
      }

      void ApplyInherit(PropertyId property) noexcept
      {
        Apply(css::Property(property, css::GlobalKeyword::Inherit), ApplyValueType::Inherit);
      }

      /// @brief Builds the style from author declarations, so their origin is the author's.
      void BuildAuthor(utf8_stringview css) noexcept
      {
        auto matched = MatchResult::Create();
        matched->AuthorDeclarations.push_back(
          MatchedProperties {.Properties = css::tests::ImmutableDeclarations(css)});
        ComputedStyleBuilder builder {
          Style, ComputationInputs {.Document = Document, .ParentStyle = &ParentStyle}, *matched};
        builder.ApplyAllProperties();
      }

      KRYS_NODISCARD css::computed::CounterEffects Counter(utf8_stringview name) const noexcept
      {
        return Style.GetCounters().EffectsOn(name);
      }
    };
  }

  TEST_CASE_METHOD(BuilderCustomFixture, "ComputedStyleBuilderCustom: colours",
                   "[Style][ComputedStyleBuilderCustom]")
  {
    SECTION("currentcolor resolves to the parent's colour")
    {
      ParentStyle.SetColor(Colour {Colour::blue});
      Apply(PropertyId::Color, u8"currentcolor");
      CHECK(Style.Color() == Colour {Colour::blue});
      CHECK(Style.DisallowsInheritanceFastPath());
    }

    SECTION("Author colours are explicitly set")
    {
      Apply(PropertyId::Color, u8"red");
      CHECK(Style.Color() == Colour {Colour::red});
      // Without a current property, the origin isn't the author's.
      CHECK_FALSE(Style.HasExplicitlySetColor());

      BuildAuthor(u8"color: initial");
      CHECK(Style.Color() == css::computed::InitialColor());
      CHECK(Style.HasExplicitlySetColor());
    }

    SECTION("Inherited")
    {
      ParentStyle.SetColor(Colour {Colour::blue});
      ApplyInherit(PropertyId::Color);
      CHECK(Style.Color() == Colour {Colour::blue});
    }

    SECTION("caret-color: auto")
    {
      Apply(PropertyId::CaretColor, u8"red");
      CHECK(Serialised(Style.CaretColor()) == "rgb(255, 0, 0)");

      Apply(PropertyId::CaretColor, u8"auto");
      CHECK(Style.CaretColor().IsAuto());

      ParentStyle.SetCaretColor(css::computed::Color {Colour {Colour::blue}});
      ApplyInherit(PropertyId::CaretColor);
      CHECK(Serialised(Style.CaretColor()) == "rgb(0, 0, 255)");
    }

    SECTION("stroke-color is explicitly set")
    {
      Apply(PropertyId::StrokeColor, u8"red");
      CHECK(Serialised(Style.StrokeColor()) == "rgb(255, 0, 0)");
      CHECK(Style.HasExplicitlySetStrokeColor());
    }

    SECTION("fill and stroke")
    {
      Apply(PropertyId::Fill, u8"red");
      CHECK(Serialised(Style.Fill()) == "rgb(255, 0, 0)");

      ApplyInherit(PropertyId::Stroke);
      CHECK(Style.Stroke() == ParentStyle.Stroke());
    }
  }

  TEST_CASE_METHOD(BuilderCustomFixture, "ComputedStyleBuilderCustom: explicitly set flags",
                   "[Style][ComputedStyleBuilderCustom]")
  {
    SECTION("Border radii")
    {
      Apply(PropertyId::BorderTopLeftRadius, u8"4px");
      CHECK(Style.HasExplicitlySetBorderTopLeftRadius());
      ApplyInitial(PropertyId::BorderTopLeftRadius);
      CHECK_FALSE(Style.HasExplicitlySetBorderTopLeftRadius());

      ParentStyle.SetHasExplicitlySetBorderTopLeftRadius(true);
      ApplyInherit(PropertyId::BorderTopLeftRadius);
      CHECK(Style.HasExplicitlySetBorderTopLeftRadius());
    }

    SECTION("Direction and writing mode")
    {
      Apply(PropertyId::Direction, u8"rtl");
      CHECK(Style.HasExplicitlySetDirection());
      Apply(PropertyId::WritingMode, u8"vertical-rl");
      CHECK(Style.HasExplicitlySetWritingMode());
      CHECK(Style.GetWritingMode().IsVertical());
    }

    SECTION("stroke-width")
    {
      Apply(PropertyId::StrokeWidth, u8"2px");
      CHECK(Style.HasExplicitlySetStrokeWidth());
    }
  }

  TEST_CASE_METHOD(BuilderCustomFixture,
                   "ComputedStyleBuilderCustom: line widths are zoomed when they're used",
                   "[Style][ComputedStyleBuilderCustom]")
  {
    // Widths are zero without a style.
    Apply(PropertyId::BorderTopStyle, u8"solid");
    Apply(PropertyId::OutlineStyle, u8"solid");
    std::ignore = Style.SetUsedZoom(2);
    ApplyInitial(PropertyId::BorderTopWidth);
    CHECK(Style.BorderTopWidth().Value.UnresolvedValue() == 3);
    CHECK(css::ToUsed<float>(Style.BorderTopWidth(), Style.UsedZoomForLength()) == 6);
    ApplyInitial(PropertyId::OutlineWidth);
    CHECK(Style.OutlineWidth().Value.UnresolvedValue() == 3);
    CHECK(css::ToUsed<float>(Style.OutlineWidth(), Style.UsedZoomForLength()) == 6);
  }

  TEST_CASE_METHOD(BuilderCustomFixture, "ComputedStyleBuilderCustom: counters",
                   "[Style][ComputedStyleBuilderCustom]")
  {
    SECTION("Increments add up")
    {
      Apply(PropertyId::CounterIncrement, u8"a 2 a 3 b");
      CHECK(Counter(u8"a").Increment == 5);
      CHECK(Counter(u8"b").Increment == 1);
      CHECK_FALSE(Counter(u8"a").Reset);
    }

    SECTION("The last reset or set of a counter wins")
    {
      Apply(PropertyId::CounterReset, u8"a 2 b a 3");
      CHECK(Serialised(Style.CounterReset()) == "a 3 b 0");
      Apply(PropertyId::CounterSet, u8"a 2 a 4");
      CHECK(Counter(u8"a").Set == 4);
    }

    SECTION("Increments stop at the biggest integer")
    {
      Apply(PropertyId::CounterIncrement, u8"a 2147483646 a 5");
      CHECK(Serialised(Style.CounterIncrement()) == "a 2147483647");
    }

    SECTION("A new value replaces the previous one")
    {
      Apply(PropertyId::CounterReset, u8"a 2");
      Apply(PropertyId::CounterReset, u8"b");
      CHECK_FALSE(Counter(u8"a").Reset);
      CHECK(Counter(u8"b").Reset == 0);
      Apply(PropertyId::CounterReset, u8"none");
      CHECK_FALSE(Counter(u8"b").Reset);
      Apply(PropertyId::CounterSet, u8"c 3");
      ApplyInitial(PropertyId::CounterSet);
      CHECK_FALSE(Counter(u8"c").Set);
    }

    SECTION("Each property keeps its own value")
    {
      Apply(PropertyId::CounterReset, u8"a 2");
      Apply(PropertyId::CounterSet, u8"a 7");
      Apply(PropertyId::CounterIncrement, u8"none");
      CHECK(Counter(u8"a").Reset == 2);
      CHECK(Counter(u8"a").Set == 7);
      CHECK_FALSE(Counter(u8"a").Increment);
    }

    SECTION("Inherited")
    {
      ParentStyle.SetCounterReset({{{.Name = CSSOMStringAtom {u8"c"}, .Value = 1}}});
      ParentStyle.SetCounterSet({{{.Name = CSSOMStringAtom {u8"c"}, .Value = 4}}});
      ApplyInherit(PropertyId::CounterSet);
      CHECK(Counter(u8"c").Set == 4);
      CHECK_FALSE(Counter(u8"c").Reset);
    }
  }

  TEST_CASE_METHOD(BuilderCustomFixture, "ComputedStyleBuilderCustom: font size",
                   "[Style][ComputedStyleBuilderCustom]")
  {
    auto specifiedSize = [&]
    {
      return Style.GetFontDescription().SpecifiedSize;
    };

    SECTION("Lengths")
    {
      Apply(PropertyId::FontSize, u8"20px");
      CHECK(specifiedSize() == 20);
      CHECK(Style.GetFontDescription().IsAbsoluteSize);
    }

    SECTION("Relative to the parent")
    {
      Apply(PropertyId::FontSize, u8"150%");
      CHECK(specifiedSize() == 24);
      Apply(PropertyId::FontSize, u8"larger");
      CHECK(specifiedSize() == Catch::Approx(16 * 1.2f));
      Apply(PropertyId::FontSize, u8"smaller");
      CHECK(specifiedSize() == Catch::Approx(16 / 1.2f));
      Apply(PropertyId::FontSize, u8"calc(50% + 2px)");
      CHECK(specifiedSize() == 10);
    }

    SECTION("Keywords")
    {
      Apply(PropertyId::FontSize, u8"x-large");
      CHECK(specifiedSize() == 24);
      CHECK(Style.GetFontDescription().KeywordSizeAsIdentifier() == css::KeywordId::XLarge);

      ApplyInitial(PropertyId::FontSize);
      CHECK(specifiedSize() == 16);
      CHECK(Style.GetFontDescription().KeywordSizeAsIdentifier() == css::KeywordId::Medium);
    }

    SECTION("Inherited")
    {
      Apply(PropertyId::FontSize, u8"30px");
      ApplyInherit(PropertyId::FontSize);
      CHECK(specifiedSize() == 16);
    }

    SECTION("A monospace family changes the keyword size")
    {
      Apply(PropertyId::FontSize, u8"medium");
      Apply(PropertyId::FontFamily, u8"monospace");
      Context->Font().Update();
      CHECK(specifiedSize() == 13);
      Apply(PropertyId::FontFamily, u8"serif");
      Context->Font().Update();
      CHECK(specifiedSize() == 16);
    }
  }

  TEST_CASE_METHOD(BuilderCustomFixture, "ComputedStyleBuilderCustom: zoom",
                   "[Style][ComputedStyleBuilderCustom]")
  {
    std::ignore = ParentStyle.SetUsedZoom(1.5f);

    SECTION("The used zoom is the parent's times the zoom")
    {
      Apply(PropertyId::Zoom, u8"2");
      CHECK(Style.UsedZoom() == 3);
      CHECK(Context->Font().IsOutOfDate());

      Apply(PropertyId::Zoom, u8"1");
      CHECK(Style.UsedZoom() == 1.5f);
      CHECK(Style.Zoom() == css::computed::InitialZoom());
    }

    SECTION("Zero is 1")
    {
      for (auto zero : {u8"0", u8"0%"})
      {
        Apply(PropertyId::Zoom, u8"2");
        Apply(PropertyId::Zoom, zero);
        CHECK(Style.Zoom() == css::computed::InitialZoom());
        CHECK(Style.UsedZoom() == 1.5f);
      }
    }

    SECTION("Initial and inherited")
    {
      // Setting the zoom multiplies the used zoom.
      std::ignore = ParentStyle.SetZoom(css::computed::Zoom {3.f});
      std::ignore = ParentStyle.SetUsedZoom(1.5f);
      ApplyInherit(PropertyId::Zoom);
      CHECK(css::ToUsed<float>(Style.Zoom()) == 3);
      CHECK(Style.UsedZoom() == 4.5f);

      ApplyInitial(PropertyId::Zoom);
      CHECK(Style.UsedZoom() == 1.5f);
    }
  }

  TEST_CASE_METHOD(BuilderCustomFixture, "ComputedStyleBuilderCustom: spacing dirties the font",
                   "[Style][ComputedStyleBuilderCustom]")
  {
    CHECK_FALSE(Context->Font().IsOutOfDate());
    Apply(PropertyId::LetterSpacing, u8"2px");
    CHECK(Serialised(Style.ComputedLetterSpacing()) == "2px");
    CHECK(Context->Font().IsOutOfDate());

    Apply(PropertyId::WordSpacing, u8"1em");
    CHECK(Serialised(Style.ComputedWordSpacing()) == "16px");
  }

  TEST_CASE_METHOD(BuilderCustomFixture,
                   "ComputedStyleBuilderCustom: the writing mode dirties the font if it changes",
                   "[Style][ComputedStyleBuilderCustom]")
  {
    SECTION("A value")
    {
      Apply(PropertyId::WritingMode, u8"horizontal-tb");
      CHECK_FALSE(Context->Font().IsOutOfDate());
      Apply(PropertyId::WritingMode, u8"vertical-rl");
      CHECK(Context->Font().IsOutOfDate());
    }

    SECTION("Initial")
    {
      std::ignore = Style.SetWritingMode(StyleWritingMode::VerticalRl);
      ApplyInitial(PropertyId::WritingMode);
      CHECK(Context->Font().IsOutOfDate());
    }

    SECTION("Inherited")
    {
      std::ignore = ParentStyle.SetTextOrientation(TextOrientation::Upright);
      ApplyInherit(PropertyId::TextOrientation);
      CHECK(Context->Font().IsOutOfDate());
    }

    SECTION("The direction doesn't")
    {
      Apply(PropertyId::Direction, u8"rtl");
      CHECK_FALSE(Context->Font().IsOutOfDate());
    }
  }
}
