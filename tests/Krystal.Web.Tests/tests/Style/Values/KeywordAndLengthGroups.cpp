#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Style/BuilderTestUtils.hpp"
#include "Krystal.Web/Css/Modules/CounterStyles/Computed/CounterStyle.hpp"
#include "Krystal.Web/Css/Modules/Lists/Computed/ListStyleType.hpp"
#include "Krystal.Web/Css/Modules/MathML/Computed/MathDepth.hpp"
#include "Krystal.Web/Css/Modules/Overflow/Computed/BlockEllipsis.hpp"
#include "Krystal.Web/Css/Modules/Overflow/Computed/MaximumLines.hpp"
#include "Krystal.Web/Css/Modules/Overflow/Computed/ScrollbarGutter.hpp"
#include "Krystal.Web/Css/Modules/Overflow/Computed/ScrollBehavior.hpp"
#include "Krystal.Web/Css/Modules/PointerEvents/Computed/TouchAction.hpp"
#include "Krystal.Web/Css/Modules/Rhythm/Computed/BlockStepSize.hpp"
#include "Krystal.Web/Css/Modules/Scrollbars/Computed/ScrollbarColor.hpp"
#include "Krystal.Web/Css/Modules/Scrollbars/Computed/ScrollbarWidth.hpp"
#include "Krystal.Web/Css/Modules/Speech/Computed/SpeakAs.hpp"
#include "Krystal.Web/Css/Modules/Viewport/Computed/Zoom.hpp"
#include "Krystal.Web/Css/Modules/WillChange/Computed/WillChange.hpp"
#include "Krystal.Web/Css/Values/FunctionValue.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValueMappings.hpp"
#include "Krystal.Web/Css/Values/ValuePair.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"
#include "Krystal.Web/Style/Values/CSSValueConversion.hpp"
#include "Krystal.Web/Style/Values/FillStroke/StrokeMiterlimit.hpp"
#include "Krystal.Web/Style/Values/FillStroke/StrokeWidth.hpp"
#include "Krystal.Web/Style/Values/Multicol/ColumnCount.hpp"
#include "Krystal.Web/Style/Values/Multicol/ColumnWidth.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordCSSValueConversion.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordSerialisation.hpp"
#include "Krystal.Web/Style/Values/Primitives/LengthWrapperCSSValueConversion.hpp"
#include "Krystal.Web/Style/Values/Primitives/NumericTypesBlending.hpp"
#include "Krystal.Web/Style/Values/Primitives/NumericTypesCSSValueConversion.hpp"
#include "Krystal.Web/Style/Values/Primitives/NumericTypesSerialisation.hpp"

namespace krys::web::style::tests
{
  using css::PropertyId;
  using css::ValueId;
  using namespace css::literals;

  TEST_CASE_METHOD(BuilderFixture, "Style integers and their keywords",
                   "[Style][Values][KeywordAndLengthGroups]")
  {
    SECTION("column-count")
    {
      CHECK(Convert<ColumnCount>(PropertyId::ColumnCount, u8"auto").IsAuto());
      CHECK(Convert<ColumnCount>(PropertyId::ColumnCount, u8"3") == ColumnCount {ColumnCount::Value {3}});
      CHECK(Blending<ColumnCount> {}.Blend(ColumnCount {ColumnCount::Value {2}},
                                           ColumnCount {ColumnCount::Value {4}}, BlendingContext {0.5})
            == ColumnCount {ColumnCount::Value {3}});
    }

    SECTION("math-depth")
    {
      CHECK(Convert<css::computed::MathDepth>(PropertyId::MathDepth, u8"4") == css::computed::MathDepth {4});

      ParentStyle.SetMathDepth(css::computed::MathDepth {2});
      CHECK(Convert<css::computed::MathDepth>(PropertyId::MathDepth, u8"auto-add")
            == css::computed::MathDepth {2});
      ParentStyle.SetMathStyle(css::computed::MathStyle::Compact);
      CHECK(Convert<css::computed::MathDepth>(PropertyId::MathDepth, u8"auto-add")
            == css::computed::MathDepth {3});
      CHECK(Convert<css::computed::MathDepth>(PropertyId::MathDepth, u8"add(3)")
            == css::computed::MathDepth {5});
    }
  }

  TEST_CASE_METHOD(BuilderFixture, "Style lengths with keywords", "[Style][Values][KeywordAndLengthGroups]")
  {
    SECTION("column-width")
    {
      CHECK(Convert<ColumnWidth>(PropertyId::ColumnWidth, u8"auto").IsAuto());
      CHECK(Convert<ColumnWidth>(PropertyId::ColumnWidth, u8"2em").TryLength() == ColumnWidth::Length {32});
    }

    SECTION("block-step-size")
    {
      CHECK(Convert<css::computed::BlockStepSize>(PropertyId::BlockStepSize, u8"none").IsNone());
      CHECK(Convert<css::computed::BlockStepSize>(PropertyId::BlockStepSize, u8"10px").TryLength()
            == css::computed::BlockStepSize::Length {10});
    }

    SECTION("stroke-width converts numbers to pixels")
    {
      CHECK(Serialised(Convert<StrokeWidth>(PropertyId::StrokeWidth, u8"2")) == "2px");
      CHECK(Serialised(Convert<StrokeWidth>(PropertyId::StrokeWidth, u8"5%")) == "5%");
      CHECK(Convert<StrokeMiterlimit>(PropertyId::StrokeMiterlimit, u8"6").Value.Value == 6.f);
    }
  }

  TEST_CASE_METHOD(BuilderFixture, "Style keyword sets", "[Style][Values][KeywordAndLengthGroups]")
  {
    SECTION("speak-as")
    {
      CHECK(Convert<css::computed::SpeakAs>(PropertyId::SpeakAs, u8"normal").IsNormal());
      auto speakAs = Convert<css::computed::SpeakAs>(PropertyId::SpeakAs, u8"spell-out no-punctuation");
      CHECK(speakAs.ContainsOnly(
        {css::computed::SpeakAsValue::SpellOut, css::computed::SpeakAsValue::NoPunctuation}));
      CHECK(Serialised(speakAs) == "spell-out no-punctuation");
    }

    SECTION("touch-action")
    {
      CHECK(Convert<css::computed::TouchAction>(PropertyId::TouchAction, u8"auto").IsAuto());
      CHECK(Convert<css::computed::TouchAction>(PropertyId::TouchAction, u8"manipulation").IsManipulation());
      auto pans = Convert<css::computed::TouchAction>(PropertyId::TouchAction, u8"pan-x pinch-zoom");
      REQUIRE(pans.IsEnumSet());
      CHECK(Serialised(pans) == "pan-x pinch-zoom");
      CHECK(ConvertToPlatform(pans)
            == EnumSet<web::TouchAction> {web::TouchAction::PanX, web::TouchAction::PinchZoom});
      CHECK(ConvertToPlatform(css::computed::TouchAction {css::keywords::None {}})
            == EnumSet<web::TouchAction> {web::TouchAction::None});
    }

    SECTION("will-change")
    {
      CHECK(Convert<css::computed::WillChange>(PropertyId::WillChange, u8"auto").IsAuto());

      auto scroll = Convert<css::computed::WillChange>(PropertyId::WillChange, u8"scroll-position");
      CHECK(scroll.ContainsScrollPosition());
      CHECK_FALSE(scroll.CanCreateStackingContext());

      auto properties =
        Convert<css::computed::WillChange>(PropertyId::WillChange, u8"transform, opacity, contents");
      CHECK(properties.ContainsProperty(PropertyId::Transform));
      CHECK(properties.ContainsProperty(PropertyId::Opacity));
      CHECK(properties.ContainsContents());
      CHECK(properties.CanCreateStackingContext());
      CHECK(properties.CanTriggerCompositing());
      CHECK(properties.CanTriggerCompositingOnInline());
      CHECK(properties.CreatesContainingBlockForOutOfFlowPositioned(false));
      CHECK(Serialised(properties) == "transform, opacity, contents");

      CHECK(properties
            == Convert<css::computed::WillChange>(PropertyId::WillChange, u8"transform, opacity, contents"));
      CHECK_FALSE(properties == scroll);
    }
  }

  TEST_CASE_METHOD(BuilderFixture, "Style identifiers and strings", "[Style][Values][KeywordAndLengthGroups]")
  {
    SECTION("list-style-type")
    {
      auto disc = Convert<css::computed::ListStyleType>(PropertyId::ListStyleType, u8"disc");
      CHECK(disc.IsCounterStyle());
      CHECK(disc.IsDisc());
      CHECK(disc == css::computed::ListStyleType {css::keywords::Disc {}});
      CHECK(Convert<css::computed::ListStyleType>(PropertyId::ListStyleType, u8"none").IsNone());

      auto custom = Convert<css::computed::ListStyleType>(PropertyId::ListStyleType, u8"my-style");
      REQUIRE(custom.TryCounterStyle());
      CHECK(*custom.TryCounterStyle() == u8"my-style");

      auto string = Convert<css::computed::ListStyleType>(PropertyId::ListStyleType, u8"\"-\"");
      CHECK(string.TryString() == u8"-");
      CHECK(Created(string) == "\"-\"");
      CHECK(Created(disc) == "disc");
      CHECK(Created(css::computed::ListStyleType {css::keywords::None {}}) == "none");
    }

    SECTION("counter styles")
    {
      auto counter = ConvertCSSValueToStyle<css::computed::CounterStyle>(
        *State, *css::PrimitiveValue::Create(ValueId::Decimal));
      CHECK(counter == ValueId::Decimal);
    }

    SECTION("block-ellipsis")
    {
      CHECK(Convert<css::computed::BlockEllipsis>(PropertyId::BlockEllipsis, u8"none").IsNone());
      CHECK(Convert<css::computed::BlockEllipsis>(PropertyId::BlockEllipsis, u8"auto").IsAuto());
      auto string = Convert<css::computed::BlockEllipsis>(PropertyId::BlockEllipsis, u8"\"...\"");
      CHECK(string.IsString());
      CHECK(Serialised(string) == "\"...\"");
      CHECK(Convert<css::computed::MaximumLines>(PropertyId::MaxLines, u8"none").IsNone());
      CHECK(Convert<css::computed::MaximumLines>(PropertyId::MaxLines, u8"3")
            == css::computed::MaximumLines {css::computed::MaximumLines::Value {3}});
    }
  }

  TEST_CASE_METHOD(BuilderFixture, "Style scrolling values", "[Style][Values][KeywordAndLengthGroups]")
  {
    CHECK(Convert<css::computed::ScrollbarWidth>(PropertyId::ScrollbarWidth, u8"thin")
          == css::computed::ScrollbarWidth::Thin);
    CHECK(Serialised(css::computed::ScrollbarWidth::None) == "none");
    CHECK(Convert<css::computed::ScrollBehavior>(PropertyId::ScrollBehavior, u8"smooth")
          == css::computed::ScrollBehavior::Smooth);

    CHECK(Convert<css::computed::ScrollbarGutter>(PropertyId::ScrollbarGutter, u8"auto").IsAuto());
    CHECK(Convert<css::computed::ScrollbarGutter>(PropertyId::ScrollbarGutter, u8"stable").IsStable());
    auto bothEdges =
      Convert<css::computed::ScrollbarGutter>(PropertyId::ScrollbarGutter, u8"stable both-edges");
    CHECK(bothEdges.IsStableBothEdges());
    CHECK(Serialised(bothEdges) == "stable both-edges");

    CHECK(Convert<css::computed::ScrollbarColor>(PropertyId::ScrollbarColor, u8"auto").IsAuto());
    auto colors = Convert<css::computed::ScrollbarColor>(PropertyId::ScrollbarColor, u8"red blue");
    REQUIRE(colors.IsParts());
    CHECK(colors.TryValue().value().Thumb == css::computed::Color {Colour::red});
    CHECK(colors.TryValue().value().Track == css::computed::Color {Colour::blue});
    CHECK(Serialised(colors) == "rgb(255, 0, 0) rgb(0, 0, 255)");
    CHECK_FALSE(IsInvalid());
  }

  TEST_CASE("Style Zoom", "[Style][Values][KeywordAndLengthGroups]")
  {
    CHECK(css::computed::Zoom {1.5f} == 1.5f);
    CHECK(css::computed::Zoom {0.f}.IsZero());
    CHECK(css::computed::Zoom {50_css_percentage} == 0.5f);
  }
}
