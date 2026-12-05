#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Style/BuilderTestUtils.hpp"
#include "Krystal.Web/Css/Modules/Inline/Computed/LineFitEdge.hpp"
#include "Krystal.Web/Css/Modules/Inline/Computed/LineHeight.hpp"
#include "Krystal.Web/Css/Modules/Inline/Computed/SVGBaselineShift.hpp"
#include "Krystal.Web/Css/Modules/Inline/Computed/TextBoxEdge.hpp"
#include "Krystal.Web/Css/Modules/Inline/Computed/VerticalAlign.hpp"
#include "Krystal.Web/Css/Modules/Inline/TextEdgeCSSValueConversion.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/LengthWrapperCSSValueConversion.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesCSSValueConversion.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Style/Values/CSSValueConversion.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordCSSValueConversion.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordSerialisation.hpp"

namespace krys::web::style::tests
{
  using css::PropertyId;

  namespace
  {
    template <typename T>
    std::string InlineRoundTrip(BuilderFixture &fixture, PropertyId property, utf8_stringview value) noexcept
    {
      return fixture.Serialised(fixture.Convert<T>(property, value));
    }
  }

  TEST_CASE_METHOD(BuilderFixture, "Style inline layout values", "[Style][Values][Inline]")
  {
    SECTION("line-height")
    {
      CHECK(Convert<css::computed::LineHeight>(PropertyId::LineHeight, u8"normal").IsNormal());
      CHECK(InlineRoundTrip<css::computed::LineHeight>(*this, PropertyId::LineHeight, u8"20px") == "20px");
      // Numbers are stored as percentages, and percentages are resolved against the font size.
      CHECK(InlineRoundTrip<css::computed::LineHeight>(*this, PropertyId::LineHeight, u8"1.5") == "150%");
      CHECK(Convert<css::computed::LineHeight>(PropertyId::LineHeight, u8"150%").IsFixed());
    }

    SECTION("vertical-align")
    {
      CHECK(Convert<css::computed::VerticalAlign>(PropertyId::VerticalAlign, u8"text-top").IsTextTop());
      CHECK(InlineRoundTrip<css::computed::VerticalAlign>(*this, PropertyId::VerticalAlign, u8"middle")
            == "middle");
      CHECK(InlineRoundTrip<css::computed::VerticalAlign>(*this, PropertyId::VerticalAlign, u8"-3px")
            == "-3px");
      CHECK(InlineRoundTrip<css::computed::VerticalAlign>(*this, PropertyId::VerticalAlign, u8"25%")
            == "25%");
    }

    SECTION("text-box-edge and line-fit-edge")
    {
      CHECK(InlineRoundTrip<css::computed::TextBoxEdge>(*this, PropertyId::TextBoxEdge, u8"auto") == "auto");
      CHECK(InlineRoundTrip<css::computed::TextBoxEdge>(*this, PropertyId::TextBoxEdge, u8"cap alphabetic")
            == "cap alphabetic");
      CHECK(InlineRoundTrip<css::computed::TextBoxEdge>(*this, PropertyId::TextBoxEdge, u8"text text")
            == "text");
      CHECK(InlineRoundTrip<css::computed::LineFitEdge>(*this, PropertyId::LineFitEdge, u8"leading")
            == "leading");
      CHECK(InlineRoundTrip<css::computed::LineFitEdge>(*this, PropertyId::LineFitEdge, u8"ex") == "ex");
    }
  }

  TEST_CASE_METHOD(BuilderFixture, "Style baseline-shift", "[Style][Values][Inline]")
  {
    CHECK(Convert<css::computed::SVGBaselineShift>(PropertyId::BaselineShift, u8"sub").IsSub());
    CHECK(Convert<css::computed::SVGBaselineShift>(PropertyId::BaselineShift, u8"super").IsSuper());
    CHECK(Serialised(Convert<css::computed::SVGBaselineShift>(PropertyId::BaselineShift, u8"10px"))
          == "10px");
  }
}
