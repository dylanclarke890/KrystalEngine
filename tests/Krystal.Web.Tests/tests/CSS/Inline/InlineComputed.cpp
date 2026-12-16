#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/CSS/BuilderTestUtils.hpp"
#include "Krystal.Web.Tests/CSS/ResolverTestUtils.hpp"
#include "Krystal.Web/CSS/Inline/Computed/AlignmentBaseline.hpp"
#include "Krystal.Web/CSS/Inline/Computed/BaselineShift.hpp"
#include "Krystal.Web/CSS/Inline/Computed/DominantBaseline.hpp"
#include "Krystal.Web/CSS/Inline/Computed/LineFitEdge.hpp"
#include "Krystal.Web/CSS/Inline/Computed/LineHeight.hpp"
#include "Krystal.Web/CSS/Inline/Computed/TextBoxEdge.hpp"
#include "Krystal.Web/CSS/Inline/Computed/VerticalAlign.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/LengthPercentageConversion.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberConversion.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberSerialisation.hpp"
#include "Krystal.Web/CSS/Values/Generic/ValueOrKeywordConversion.hpp"

namespace krys::web::css::tests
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
    CHECK(Serialised(css::computed::InitialBaselineShift()) == "0px");
    CHECK(Convert<css::computed::BaselineShift, PropertyId::BaselineShift>(u8"sub").IsSub());
    CHECK(Convert<css::computed::BaselineShift, PropertyId::BaselineShift>(u8"super").IsSuper());
    CHECK(Serialised(Convert<css::computed::BaselineShift, PropertyId::BaselineShift>(u8"10px")) == "10px");
  }

  TEST_CASE("The dominant baseline is inherited, and how a box is aligned isn't", "[Style][Values][Inline]")
  {
    ResolverFixture fixture {u8R"html(<!DOCTYPE html>
    <div style="dominant-baseline: middle; alignment-baseline: central; baseline-shift: 5px"><div id=child></div></div>)html"};
    fixture.Document->UpdateStyleIfNeeded();

    const auto &child = *fixture.ById(u8"child").BoxStyle();
    CHECK(child.DominantBaseline() == css::computed::DominantBaseline::Middle);
    CHECK(child.AlignmentBaseline() == css::computed::InitialAlignmentBaseline());
    CHECK(child.BaselineShift() == css::computed::InitialBaselineShift());
  }
}
