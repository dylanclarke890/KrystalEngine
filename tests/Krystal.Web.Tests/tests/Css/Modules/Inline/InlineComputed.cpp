#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/BuilderTestUtils.hpp"
#include "Krystal.Web/Css/Modules/Inline/Computed/LineFitEdge.hpp"
#include "Krystal.Web/Css/Modules/Inline/Computed/LineHeight.hpp"
#include "Krystal.Web/Css/Modules/Inline/Computed/SVGBaselineShift.hpp"
#include "Krystal.Web/Css/Modules/Inline/Computed/TextBoxEdge.hpp"
#include "Krystal.Web/Css/Modules/Inline/Computed/VerticalAlign.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/LengthWrapperSpecifiedConversion.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesSpecifiedConversion.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordSerialisation.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordSpecifiedConversion.hpp"
#include "Krystal.Web/Style/Values/SpecifiedConversion.hpp"

namespace krys::web::style::tests
{
  using css::PropertyId;

  namespace
  {
    template <typename T, PropertyId Property>
    std::string InlineRoundTrip(BuilderFixture &fixture, utf8_stringview value) noexcept
    {
      return fixture.Serialised(fixture.Convert<T, Property>(value));
    }
  }

  TEST_CASE_METHOD(BuilderFixture, "Style inline layout values", "[Style][Values][Inline]")
  {
    SECTION("line-height")
    {
      CHECK(Convert<css::computed::LineHeight, PropertyId::LineHeight>(u8"normal").IsNormal());
      CHECK(InlineRoundTrip<css::computed::LineHeight, PropertyId::LineHeight>(*this, u8"20px") == "20px");
      // Numbers are stored as percentages, and percentages are resolved against the font size.
      CHECK(InlineRoundTrip<css::computed::LineHeight, PropertyId::LineHeight>(*this, u8"1.5") == "150%");
      CHECK(Convert<css::computed::LineHeight, PropertyId::LineHeight>(u8"150%").IsFixed());
    }

    SECTION("vertical-align")
    {
      CHECK(Convert<css::computed::VerticalAlign, PropertyId::VerticalAlign>(u8"text-top").IsTextTop());
      CHECK(InlineRoundTrip<css::computed::VerticalAlign, PropertyId::VerticalAlign>(*this, u8"middle")
            == "middle");
      CHECK(InlineRoundTrip<css::computed::VerticalAlign, PropertyId::VerticalAlign>(*this, u8"-3px")
            == "-3px");
      CHECK(InlineRoundTrip<css::computed::VerticalAlign, PropertyId::VerticalAlign>(*this, u8"25%")
            == "25%");
    }

    SECTION("text-box-edge and line-fit-edge")
    {
      CHECK(InlineRoundTrip<css::computed::TextBoxEdge, PropertyId::TextBoxEdge>(*this, u8"auto") == "auto");
      CHECK(InlineRoundTrip<css::computed::TextBoxEdge, PropertyId::TextBoxEdge>(*this, u8"cap alphabetic")
            == "cap alphabetic");
      CHECK(InlineRoundTrip<css::computed::TextBoxEdge, PropertyId::TextBoxEdge>(*this, u8"text text")
            == "text");
      CHECK(InlineRoundTrip<css::computed::LineFitEdge, PropertyId::LineFitEdge>(*this, u8"leading")
            == "leading");
      CHECK(InlineRoundTrip<css::computed::LineFitEdge, PropertyId::LineFitEdge>(*this, u8"ex") == "ex");
    }
  }

  TEST_CASE_METHOD(BuilderFixture, "Style baseline-shift", "[Style][Values][Inline]")
  {
    CHECK(Serialised(style::ComputedStyle::InitialBaselineShift()) == "0px");
    CHECK(Convert<css::computed::SVGBaselineShift, PropertyId::BaselineShift>(u8"sub").IsSub());
    CHECK(Convert<css::computed::SVGBaselineShift, PropertyId::BaselineShift>(u8"super").IsSuper());
    CHECK(Serialised(Convert<css::computed::SVGBaselineShift, PropertyId::BaselineShift>(u8"10px"))
          == "10px");
  }
}
