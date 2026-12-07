#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ValueTestUtils.hpp"
#include "Krystal.Web/Css/Modules/Borders/Specified/LineWidth.hpp"
#include "Krystal.Web/Css/Modules/Inline/Specified/LineHeight.hpp"
#include "Krystal.Web/Css/Modules/Syntax/ParserContext.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParser.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValue.hpp"
#include "Krystal.Web/Css/Values/SpecifiedFrom.hpp"
#include "Krystal.Web/Css/Values/TypedValue.hpp"
#include "Krystal.Web/Css/Values/ValueList.hpp"

namespace krys::web::css::tests
{
  namespace
  {
    KRYS_NODISCARD RefPtr<Value> ParseTypedProperty(PropertyId property, utf8_stringview text) noexcept
    {
      return PropertyParser::ParseStylePropertyLonghand(property, CSSOMString {text}, StrictParserContext());
    }
  }

  TEST_CASE_METHOD(ValueFixture, "Properties parse into typed values", "[CSS][Parser][TypedValue]")
  {
    struct Case
    {
      PropertyId Property;
      utf8_stringview Text;
      std::string Serialised;
    };

    for (const auto &[property, text, serialised] : std::initializer_list<Case> {
           {PropertyId::BorderTopWidth, u8"thin", "thin"},
           {PropertyId::BorderInlineStartWidth, u8"2em", "2em"},
           {PropertyId::OutlineWidth, u8"medium", "medium"},
           {PropertyId::ColumnRuleWidth, u8"calc(1px + 1em)", "calc(1em + 1px)"},
           {PropertyId::ColumnGap, u8"normal", "normal"},
           {PropertyId::RowGap, u8"10%", "10%"},
           {PropertyId::BaselineShift, u8"super", "super"},
           {PropertyId::BaselineShift, u8"-2px", "-2px"},
           {PropertyId::ItemTolerance, u8"infinite", "infinite"},
           {PropertyId::ItemTolerance, u8"1em", "1em"},
           {PropertyId::LetterSpacing, u8"normal", "normal"},
           {PropertyId::LetterSpacing, u8"-0.1em", "-0.1em"},
           {PropertyId::WordSpacing, u8"10%", "10%"},
           {PropertyId::LineHeight, u8"normal", "normal"},
           {PropertyId::LineHeight, u8"1.5", "1.5"},
           {PropertyId::LineHeight, u8"150%", "150%"},
           {PropertyId::LineHeight, u8"0", "0"},
           {PropertyId::StrokeDashoffset, u8"-5", "-5"},
           {PropertyId::StrokeDashoffset, u8"0", "0px"},
           {PropertyId::StrokeWidth, u8"2px", "2px"},
           {PropertyId::StrokeWidth, u8"3", "3"},
           {PropertyId::StrokeDasharray, u8"none", "none"},
           {PropertyId::StrokeDasharray, u8"1 2px, 3%", "1, 2px, 3%"},
           {PropertyId::TabSize, u8"4", "4"},
           {PropertyId::TabSize, u8"10px", "10px"},
           {PropertyId::TabSize, u8"0", "0"},
           {PropertyId::TextDecorationThickness, u8"from-font", "from-font"},
           {PropertyId::TextDecorationThickness, u8"2px", "2px"},
           {PropertyId::TextIndent, u8"2em", "2em"},
           {PropertyId::TextIndent, u8"each-line 10% hanging", "10% hanging each-line"},
           {PropertyId::VerticalAlign, u8"text-bottom", "text-bottom"},
           {PropertyId::VerticalAlign, u8"-3px", "-3px"},
           {PropertyId::AnimationDelay, u8"-1s", "-1s"},
           {PropertyId::AnimationDuration, u8"auto", "auto"},
           {PropertyId::AnimationDuration, u8"250ms", "250ms"},
           {PropertyId::AnimationIterationCount, u8"infinite", "infinite"},
           {PropertyId::AnimationIterationCount, u8"2.5", "2.5"},
           {PropertyId::TransitionDelay, u8"1s", "1s"},
           {PropertyId::TransitionDuration, u8"0s", "0s"},
           {PropertyId::ColumnCount, u8"auto", "auto"},
           {PropertyId::ColumnCount, u8"100000", "100000"},
           {PropertyId::Orphans, u8"3", "3"},
           {PropertyId::Widows, u8"2", "2"},
           {PropertyId::FlexGrow, u8"0.1", "0.1"},
           {PropertyId::FlexShrink, u8"2", "2"},
           {PropertyId::StrokeMiterlimit, u8"4", "4"},
           {PropertyId::GlyphOrientationHorizontal, u8"90deg", "90deg"},
           {PropertyId::GlyphOrientationVertical, u8"auto", "auto"},
           {PropertyId::GlyphOrientationVertical, u8"0deg", "0deg"},
           {PropertyId::HyphenateLimitChars, u8"auto", "auto"},
           {PropertyId::HyphenateLimitChars, u8"5 auto 2", "5 auto 2"},
           {PropertyId::HyphenateLimitLines, u8"no-limit", "no-limit"},
           {PropertyId::HyphenateLimitLines, u8"2", "2"},
           {PropertyId::MathDepth, u8"auto-add", "auto-add"},
           {PropertyId::MathDepth, u8"add(2)", "add(2)"},
           {PropertyId::MathDepth, u8"-1", "-1"},
           {PropertyId::MaxLines, u8"none", "none"},
           {PropertyId::MaxLines, u8"3", "3"},
           {PropertyId::Opacity, u8"50%", "0.5"},
           {PropertyId::Opacity, u8"2", "2"},
           {PropertyId::FillOpacity, u8"0.25", "0.25"},
           {PropertyId::StopOpacity, u8"calc(20% + 30%)", "calc(50%)"},
           {PropertyId::Order, u8"-2", "-2"},
           {PropertyId::ShapeImageThreshold, u8"1.5", "1.5"},
           {PropertyId::ZIndex, u8"auto", "auto"},
           {PropertyId::ZIndex, u8"-1", "-1"},
           {PropertyId::Zoom, u8"normal", "normal"},
           {PropertyId::Zoom, u8"150%", "150%"},
           {PropertyId::Zoom, u8"2", "2"},
           {PropertyId::AnimationComposition, u8"accumulate", "accumulate"},
           {PropertyId::AnimationDirection, u8"alternate-reverse", "alternate-reverse"},
           {PropertyId::AnimationFillMode, u8"both", "both"},
           {PropertyId::AnimationPlayState, u8"paused", "paused"},
           {PropertyId::AnimationTimeline, u8"auto", "auto"},
           {PropertyId::AnimationTimeline, u8"none", "none"},
           {PropertyId::AnimationTimeline, u8"--t", "--t"},
           {PropertyId::AnimationTimeline, u8"scroll(x root)", "scroll(root x)"},
           {PropertyId::AnimationTimeline, u8"scroll(nearest block)", "scroll()"},
           {PropertyId::AnimationTimeline, u8"view(auto inline)", "view(inline)"},
           {PropertyId::AnimationTimeline, u8"view(1px 1px)", "view(1px)"},
           {PropertyId::BackgroundAttachment, u8"local", "local"},
           {PropertyId::BackgroundBlendMode, u8"color-dodge", "color-dodge"},
           {PropertyId::BackgroundClip, u8"border-area", "border-area"},
           {PropertyId::BackgroundClip, u8"text", "text"},
           {PropertyId::BackgroundOrigin, u8"content-box", "content-box"},
           {PropertyId::MaskClip, u8"no-clip", "no-clip"},
           {PropertyId::MaskComposite, u8"exclude", "exclude"},
           {PropertyId::MaskMode, u8"match-source", "match-source"},
           {PropertyId::MaskOrigin, u8"padding-box", "padding-box"},
           {PropertyId::ScrollTimelineAxis, u8"x", "x"},
           {PropertyId::ViewTimelineAxis, u8"inline", "inline"},
           {PropertyId::TransitionBehavior, u8"allow-discrete", "allow-discrete"},
           {PropertyId::ContainerName, u8"none", "none"},
           {PropertyId::ContainerName, u8"a b", "a b"},
           {PropertyId::PositionVisibility, u8"always", "always"},
           {PropertyId::PositionVisibility, u8"no-overflow anchors-valid", "anchors-valid no-overflow"},
           {PropertyId::CornerTopLeftShape, u8"squircle", "squircle"},
           {PropertyId::CornerTopLeftShape, u8"superellipse(1.5)", "superellipse(1.5)"},
           {PropertyId::CornerTopLeftShape, u8"superellipse(infinity)", "superellipse(infinity)"},
           {PropertyId::CornerBottomRightShape, u8"superellipse(calc(1 + 1))", "superellipse(calc(2))"},
           {PropertyId::Display, u8"none", "none"},
           {PropertyId::Display, u8"flow", "block"},
           {PropertyId::Display, u8"inline flow-root", "inline-block"},
           {PropertyId::Display, u8"grid block", "grid"},
           {PropertyId::Display, u8"inline-grid-lanes", "inline-grid-lanes"},
           {PropertyId::BlockEllipsis, u8"auto", "auto"},
           {PropertyId::BlockEllipsis, u8"\"x\"", "\"x\""},
           {PropertyId::HyphenateCharacter, u8"auto", "auto"},
           {PropertyId::HyphenateCharacter, u8"\"-\"", "\"-\""},
           {PropertyId::TextEmphasisStyle, u8"none", "none"},
           {PropertyId::TextEmphasisStyle, u8"open", "open"},
           {PropertyId::TextEmphasisStyle, u8"sesame", "sesame"},
           {PropertyId::TextEmphasisStyle, u8"dot open", "open dot"},
           {PropertyId::TextEmphasisStyle, u8"\"x\"", "\"x\""},
           {PropertyId::AccentColor, u8"auto", "auto"},
           {PropertyId::AccentColor, u8"red", "red"},
           {PropertyId::CaretColor, u8"auto", "auto"},
           {PropertyId::CaretColor, u8"#f00", "rgb(255, 0, 0)"},
           {PropertyId::Content, u8"normal", "normal"},
           {PropertyId::Content, u8"\"a\" counter(b)", "\"a\" counter(b)"},
           {PropertyId::FontFamily, u8"serif", "serif"},
           {PropertyId::FontFamily, u8"system-ui, \"Times New Roman\", A B",
            "system-ui, \"Times New Roman\", \"A B\""},
           {PropertyId::FontFeatureSettings, u8"\"liga\" off, \"kern\"", "\"liga\" 0, \"kern\""},
           {PropertyId::FontPalette, u8"dark", "dark"},
           {PropertyId::FontPalette, u8"--mine", "--mine"},
           {PropertyId::FontSize, u8"medium", "medium"},
           {PropertyId::FontSize, u8"larger", "larger"},
           {PropertyId::FontSize, u8"120%", "120%"},
           {PropertyId::FontSize, u8"calc(1em + 2px)", "calc(1em + 2px)"},
           {PropertyId::FontStyle, u8"oblique 10deg", "oblique 10deg"},
           {PropertyId::FontVariantAlternates, u8"swash(b) stylistic(a)", "stylistic(a) swash(b)"},
           {PropertyId::FontVariationSettings, u8"\"wght\" 700, \"slnt\" 1", "\"wght\" 700, \"slnt\" 1"},
           {PropertyId::FontWeight, u8"bolder", "bolder"},
           {PropertyId::FontWeight, u8"450", "450"},
           {PropertyId::FontWidth, u8"semi-condensed", "semi-condensed"},
           {PropertyId::FontWidth, u8"62.5%", "62.5%"},
           {PropertyId::GridAutoColumns, u8"auto", "auto"},
           {PropertyId::GridAutoRows, u8"10px minmax(min-content, 1fr) fit-content(20%)",
            "10px minmax(min-content, 1fr) fit-content(20%)"},
           {PropertyId::GridColumnStart, u8"auto", "auto"},
           {PropertyId::GridColumnEnd, u8"a", "a"},
           {PropertyId::GridRowStart, u8"span 2 a", "span 2 a"},
           {PropertyId::GridRowEnd, u8"a -1", "-1 a"},
           {PropertyId::GridTemplateColumns, u8"none", "none"},
           {PropertyId::GridTemplateColumns, u8"[a b] 1fr repeat(2, [c] 10px) [d]",
            "[a b] 1fr repeat(2, [c] 10px) [d]"},
           {PropertyId::GridTemplateRows, u8"subgrid [a] repeat(auto-fill, [b] [])",
            "subgrid [a] repeat(auto-fill, [b] [])"},
           {PropertyId::GridTemplateRows, u8"subgrid", "subgrid"},
           {PropertyId::Rotate, u8"y 10deg", "y 10deg"},
           {PropertyId::Scale, u8"2 3", "2 3"},
           {PropertyId::Translate, u8"1px 2%", "1px 2%"},
           {PropertyId::Transform, u8"translateX(1px) rotate(2deg)", "translateX(1px) rotate(2deg)"},
           {PropertyId::Transform, u8"none", "none"},
           {PropertyId::PositionTryFallbacks, u8"none", "none"},
           {PropertyId::PositionTryFallbacks, u8"flip-block, --a", "flip-block, --a"},
         })
    {
      INFO(ToNarrow(css::ToString(property)) << ": " << ToNarrow(text));
      auto value = ParseTypedProperty(property, text);
      REQUIRE(value);
      if (const auto *list = DynamicDowncast<ValueList>(*value))
      {
        // The coordinated lists hold typed items.
        CHECK(std::ranges::all_of(*list, [](const Value &item) { return Is<TypedValueBase>(item); }));
      }
      else
      {
        CHECK(Is<TypedValueBase>(*value));
      }
      CHECK(ToNarrow(value->CssText(DefaultSerialisationContext())) == serialised);
    }
  }

  TEST_CASE_METHOD(ValueFixture, "Properties reject what their grammars don't take",
                   "[CSS][Parser][TypedValue]")
  {
    struct Case
    {
      PropertyId Property;
      utf8_stringview Text;
    };

    for (const auto &[property, text] : std::initializer_list<Case> {
           {PropertyId::BorderTopWidth, u8"-1px"},
           {PropertyId::ColumnGap, u8"-1px"},
           {PropertyId::ItemTolerance, u8"-1px"},
           {PropertyId::LineHeight, u8"-1"},
           {PropertyId::StrokeWidth, u8"-1"},
           {PropertyId::StrokeDasharray, u8"1,"},
           {PropertyId::TabSize, u8"50%"},
           {PropertyId::TextIndent, u8"hanging"},
           {PropertyId::TextIndent, u8"1px 2px"},
           {PropertyId::VerticalAlign, u8"-internal-baseline-middle"},
           {PropertyId::AnimationDuration, u8"-1s"},
           {PropertyId::TransitionDuration, u8"-1s"},
           {PropertyId::TransitionDelay, u8"auto"},
           {PropertyId::ColumnCount, u8"0"},
           {PropertyId::Orphans, u8"auto"},
           {PropertyId::Widows, u8"0"},
           {PropertyId::FlexGrow, u8"-1"},
           {PropertyId::HyphenateLimitChars, u8"1 2 3 4"},
           {PropertyId::MathDepth, u8"add()"},
           {PropertyId::MathDepth, u8"add(1 2)"},
           {PropertyId::MaxLines, u8"0"},
           {PropertyId::Order, u8"1.5"},
           {PropertyId::ZIndex, u8"1.5"},
           {PropertyId::Zoom, u8"-1"},
           {PropertyId::AnimationDirection, u8"both"},
           {PropertyId::AnimationTimeline, u8"t"},
           {PropertyId::AnimationTimeline, u8"scroll(root self)"},
           {PropertyId::AnimationTimeline, u8"view(1px 2px 3px)"},
           {PropertyId::BackgroundOrigin, u8"text"},
           {PropertyId::BackgroundClip, u8"no-clip"},
           {PropertyId::MaskClip, u8"border-area"},
           {PropertyId::MaskOrigin, u8"border"},
           {PropertyId::MaskOrigin, u8"no-clip"},
           {PropertyId::MaskMode, u8"auto"},
           {PropertyId::ContainerName, u8"none a"},
           {PropertyId::ContainerName, u8"a and"},
           {PropertyId::PositionVisibility, u8"always no-overflow"},
           {PropertyId::PositionVisibility, u8"no-overflow no-overflow"},
           {PropertyId::CornerTopLeftShape, u8"superellipse()"},
           {PropertyId::CornerTopLeftShape, u8"superellipse(-1)"},
           {PropertyId::Display, u8"inline block"},
           {PropertyId::Display, u8"ruby"},
           {PropertyId::BlockEllipsis, u8"x"},
           {PropertyId::HyphenateCharacter, u8"none"},
           {PropertyId::TextEmphasisStyle, u8"open filled"},
           {PropertyId::TextEmphasisStyle, u8"none dot"},
           {PropertyId::AccentColor, u8"none"},
           {PropertyId::CaretColor, u8"auto red"},
           {PropertyId::FontFamily, u8"a,"},
           {PropertyId::FontFeatureSettings, u8"\"lig\""},
           {PropertyId::FontPalette, u8"mine"},
           {PropertyId::FontSize, u8"-1px"},
           {PropertyId::FontSize, u8"10"},
           {PropertyId::FontStyle, u8"oblique 100deg"},
           {PropertyId::FontVariantAlternates, u8"swash(a, b)"},
           {PropertyId::FontVariationSettings, u8"\"wght\""},
           {PropertyId::FontWeight, u8"1001"},
           {PropertyId::FontWidth, u8"-1%"},
           {PropertyId::GridAutoColumns, u8"[a] 10px"},
           {PropertyId::GridAutoRows, u8"repeat(2, 10px)"},
           {PropertyId::GridColumnStart, u8"span"},
           {PropertyId::GridRowEnd, u8"0"},
           {PropertyId::GridTemplateColumns, u8"repeat(auto-fill, 1fr)"},
           {PropertyId::GridTemplateRows, u8"subgrid 10px"},
           {PropertyId::Rotate, u8"x"},
           {PropertyId::Rotate, u8"1deg 2deg"},
           {PropertyId::Scale, u8"1 2 3 4"},
           {PropertyId::Translate, u8"1px 2px 3%"},
           {PropertyId::Transform, u8"perspective(100)"},
           {PropertyId::Transform, u8"none scale(2)"},
           {PropertyId::PositionTryFallbacks, u8"none, --a"},
         })
    {
      INFO(ToNarrow(css::ToString(property)) << ": " << ToNarrow(text));
      CHECK_FALSE(ParseTypedProperty(property, text));
    }
  }

  TEST_CASE_METHOD(ValueFixture, "SpecifiedFrom reads typed and primitive values",
                   "[CSS][Values][TypedValue]")
  {
    using css::specified::LineHeight;
    using css::specified::LineWidth;

    auto width = SpecifiedFrom<LineWidth>(*ParseTypedProperty(PropertyId::BorderTopWidth, u8"2em"));
    REQUIRE(width);
    CHECK(SpecifiedFrom<LineWidth>(*PrimitiveValue::Create(2, UnitType::em)) == width);
    CHECK(SpecifiedFrom<LineWidth>(*PrimitiveValue::Create(ValueId::Thin)) == LineWidth {keywords::Thin {}});
    CHECK_FALSE(SpecifiedFrom<LineWidth>(*PrimitiveValue::Create(ValueId::Auto)));
    CHECK_FALSE(SpecifiedFrom<LineWidth>(*PrimitiveValue::Create(2, UnitType::Percentage)));

    // The alternative of a variant the number's unit belongs to.
    for (utf8_stringview text :
         {u8"normal", u8"1.5", u8"20px", u8"150%", u8"calc(1px + 20%)", u8"calc(1 + 1)"})
    {
      INFO(ToNarrow(text));
      auto typed = ParseTypedProperty(PropertyId::LineHeight, text);
      REQUIRE(typed);
      auto primitive = typed->IsValueId() ? RefPtr<PrimitiveValue> {PrimitiveValue::Create(typed->ValueId())}
                                          : typed->AsPrimitive();
      REQUIRE(primitive);
      CHECK(SpecifiedFrom<LineHeight>(*primitive) == SpecifiedFrom<LineHeight>(*typed));
    }
  }

  TEST_CASE_METHOD(ValueFixture, "A typed value's keyword", "[CSS][Values][TypedValue]")
  {
    CHECK(ParseTypedProperty(PropertyId::TextEmphasisStyle, u8"dot")->ValueId() == ValueId::Dot);
    CHECK(ParseTypedProperty(PropertyId::Display, u8"inline flow")->ValueId() == ValueId::Inline);
    CHECK(ParseTypedProperty(PropertyId::CaretColor, u8"auto")->ValueId() == ValueId::Auto);

    // A function isn't the keyword it's given.
    auto superellipse = ParseTypedProperty(PropertyId::CornerTopLeftShape, u8"superellipse(infinity)");
    REQUIRE(superellipse);
    CHECK_FALSE(superellipse->IsValueId());
  }

  TEST_CASE_METHOD(ValueFixture, "The fast paths make the parser's values", "[CSS][Parser][TypedValue]")
  {
    for (const auto &[property, text] : std::initializer_list<std::pair<PropertyId, utf8_stringview>> {
           {PropertyId::Display, u8"inline-block"},
           {PropertyId::Display, u8"list-item"},
           {PropertyId::AccentColor, u8"auto"},
           {PropertyId::CaretColor, u8"red"},
           {PropertyId::CaretColor, u8"#f00"},
           {PropertyId::FontSize, u8"12px"},
           {PropertyId::FontSize, u8"50%"},
           {PropertyId::Transform, u8"translate(1px, 2%)"},
           {PropertyId::Transform, u8"translate(1px, 0)"},
           {PropertyId::Transform, u8"translateX(1%) translateY(2px) translateZ(0)"},
           {PropertyId::Transform, u8"translate3d(1px, 0, 3px)"},
           {PropertyId::Transform, u8"scale3d(1, 2, 3)"},
           {PropertyId::Transform, u8"rotate(45deg) rotateZ(1turn)"},
           {PropertyId::Transform, u8"matrix3d(1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1)"},
         })
    {
      INFO(ToNarrow(text));
      // A comment keeps the value off the fast path.
      auto slow = ParseTypedProperty(property, utf8_string {text} + u8"/**/");
      auto fast = ParseTypedProperty(property, text);
      REQUIRE(slow);
      REQUIRE(fast);
      CHECK(*fast == *slow);
    }
  }
}
