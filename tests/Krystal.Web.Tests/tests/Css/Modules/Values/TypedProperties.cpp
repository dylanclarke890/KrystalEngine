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

  TEST_CASE_METHOD(ValueFixture, "Numeric properties parse into typed values", "[CSS][Parser][TypedValue]")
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
         })
    {
      INFO(ToNarrow(css::ToString(property)) << ": " << ToNarrow(text));
      auto value = ParseTypedProperty(property, text);
      REQUIRE(value);
      if (const auto *list = DynamicDowncast<ValueList>(*value))
      {
        // The coordinated lists hold typed items.
        REQUIRE(list->size() == 1);
        CHECK(Is<TypedValueBase>((*list)[0]));
      }
      else
      {
        CHECK(Is<TypedValueBase>(*value));
      }
      CHECK(ToNarrow(value->CssText(DefaultSerialisationContext())) == serialised);
    }
  }

  TEST_CASE_METHOD(ValueFixture, "Numeric properties reject what their grammars don't take",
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
}
