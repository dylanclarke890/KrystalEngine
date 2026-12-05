#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Style/BuilderTestUtils.hpp"
#include "Krystal.Web/Css/Modules/UI/Computed/AccentColor.hpp"
#include "Krystal.Web/Css/Modules/UI/Computed/Resize.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValueMappings.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"
#include "Krystal.Web/Style/Values/CSSValueConversion.hpp"
#include "Krystal.Web/Style/Values/Inline/LineFitEdge.hpp"
#include "Krystal.Web/Style/Values/Inline/LineHeight.hpp"
#include "Krystal.Web/Style/Values/Inline/TextBoxEdge.hpp"
#include "Krystal.Web/Style/Values/Inline/TextEdgeCSSValueConversion.hpp"
#include "Krystal.Web/Style/Values/Inline/VerticalAlign.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordCSSValueConversion.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordSerialisation.hpp"
#include "Krystal.Web/Style/Values/Primitives/LengthWrapperCSSValueConversion.hpp"
#include "Krystal.Web/Style/Values/Primitives/NumericTypesBlending.hpp"
#include "Krystal.Web/Style/Values/Primitives/NumericTypesCSSValueConversion.hpp"
#include "Krystal.Web/Style/Values/Primitives/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Style/Values/ScrollSnap/ScrollMargin.hpp"
#include "Krystal.Web/Style/Values/ScrollSnap/ScrollPadding.hpp"
#include "Krystal.Web/Style/Values/ScrollSnap/ScrollSnapAlign.hpp"
#include "Krystal.Web/Style/Values/ScrollSnap/ScrollSnapType.hpp"

namespace krys::web::style::tests
{
  using css::PropertyId;
  using namespace css::literals;

  namespace
  {
    template <typename T>
    std::string RoundTrip(BuilderFixture &fixture, PropertyId property, utf8_stringview value) noexcept
    {
      return fixture.Serialised(fixture.Convert<T>(property, value));
    }
  }

  TEST_CASE_METHOD(BuilderFixture, "Style inline layout values", "[Style][Values][AlignInlineTextGroups]")
  {
    SECTION("line-height")
    {
      CHECK(Convert<LineHeight>(PropertyId::LineHeight, u8"normal").IsNormal());
      CHECK(RoundTrip<LineHeight>(*this, PropertyId::LineHeight, u8"20px") == "20px");
      // Numbers are stored as percentages, and percentages are resolved against the font size.
      CHECK(RoundTrip<LineHeight>(*this, PropertyId::LineHeight, u8"1.5") == "150%");
      CHECK(Convert<LineHeight>(PropertyId::LineHeight, u8"150%").IsFixed());
    }

    SECTION("vertical-align")
    {
      CHECK(Convert<VerticalAlign>(PropertyId::VerticalAlign, u8"text-top").IsTextTop());
      CHECK(RoundTrip<VerticalAlign>(*this, PropertyId::VerticalAlign, u8"middle") == "middle");
      CHECK(RoundTrip<VerticalAlign>(*this, PropertyId::VerticalAlign, u8"-3px") == "-3px");
      CHECK(RoundTrip<VerticalAlign>(*this, PropertyId::VerticalAlign, u8"25%") == "25%");
    }

    SECTION("text-box-edge and line-fit-edge")
    {
      CHECK(RoundTrip<TextBoxEdge>(*this, PropertyId::TextBoxEdge, u8"auto") == "auto");
      CHECK(RoundTrip<TextBoxEdge>(*this, PropertyId::TextBoxEdge, u8"cap alphabetic") == "cap alphabetic");
      CHECK(RoundTrip<TextBoxEdge>(*this, PropertyId::TextBoxEdge, u8"text text") == "text");
      CHECK(RoundTrip<LineFitEdge>(*this, PropertyId::LineFitEdge, u8"leading") == "leading");
      CHECK(RoundTrip<LineFitEdge>(*this, PropertyId::LineFitEdge, u8"ex") == "ex");
    }
  }

  TEST_CASE_METHOD(BuilderFixture, "Style scroll snap and UI values",
                   "[Style][Values][AlignInlineTextGroups]")
  {
    SECTION("scroll-snap-type and scroll-snap-align")
    {
      CHECK(Convert<ScrollSnapType>(PropertyId::ScrollSnapType, u8"none").IsNone());
      CHECK(RoundTrip<ScrollSnapType>(*this, PropertyId::ScrollSnapType, u8"x mandatory") == "x mandatory");
      CHECK(RoundTrip<ScrollSnapType>(*this, PropertyId::ScrollSnapType, u8"both proximity") == "both");
      CHECK(RoundTrip<ScrollSnapAlign>(*this, PropertyId::ScrollSnapAlign, u8"start end") == "start end");
      CHECK(RoundTrip<ScrollSnapAlign>(*this, PropertyId::ScrollSnapAlign, u8"center center") == "center");
    }

    SECTION("scroll-margin and scroll-padding")
    {
      CHECK(RoundTrip<ScrollMarginEdge>(*this, PropertyId::ScrollMarginTop, u8"4px") == "4px");
      CHECK(RoundTrip<ScrollPaddingEdge>(*this, PropertyId::ScrollPaddingLeft, u8"auto") == "auto");
      CHECK(RoundTrip<ScrollPaddingEdge>(*this, PropertyId::ScrollPaddingLeft, u8"10%") == "10%");
    }

    SECTION("resize")
    {
      CHECK(Convert<css::computed::Resize>(PropertyId::Resize, u8"both") == css::computed::Resize::Both);
      CHECK(Convert<css::computed::Resize>(PropertyId::Resize, u8"block") == css::computed::Resize::Block);
      CHECK(Serialised(css::computed::Resize::Horizontal) == "horizontal");
    }

    SECTION("accent-color")
    {
      CHECK(Convert<css::computed::AccentColor>(PropertyId::AccentColor, u8"auto").IsAuto());
      CHECK(RoundTrip<css::computed::AccentColor>(*this, PropertyId::AccentColor, u8"red")
            == "rgb(255, 0, 0)");
      CHECK(css::computed::AccentColor {css::keywords::Auto {}}.ColorOrCurrentColor().IsCurrentColor());
    }
  }
}
