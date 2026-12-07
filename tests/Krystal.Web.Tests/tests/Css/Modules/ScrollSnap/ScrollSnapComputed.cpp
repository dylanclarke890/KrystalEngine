#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/BuilderTestUtils.hpp"
#include "Krystal.Web/Css/Modules/ScrollSnap/Computed/ScrollMargin.hpp"
#include "Krystal.Web/Css/Modules/ScrollSnap/Computed/ScrollPadding.hpp"
#include "Krystal.Web/Css/Modules/ScrollSnap/Computed/ScrollSnapAlign.hpp"
#include "Krystal.Web/Css/Modules/ScrollSnap/Computed/ScrollSnapType.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/LengthWrapperSpecifiedConversion.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesSpecifiedConversion.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/ValueIdMappings.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordSerialisation.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordSpecifiedConversion.hpp"
#include "Krystal.Web/Style/Values/SpecifiedConversion.hpp"

namespace krys::web::style::tests
{
  using css::PropertyId;

  namespace
  {
    template <typename T, PropertyId Property>
    std::string ScrollSnapRoundTrip(BuilderFixture &fixture, utf8_stringview value) noexcept
    {
      return fixture.Serialised(fixture.Convert<T, Property>(value));
    }
  }

  TEST_CASE_METHOD(BuilderFixture, "Style scroll snap values", "[Style][Values][ScrollSnap]")
  {
    CHECK(Convert<css::computed::ScrollSnapType, PropertyId::ScrollSnapType>(u8"none").IsNone());
    CHECK(
      ScrollSnapRoundTrip<css::computed::ScrollSnapType, PropertyId::ScrollSnapType>(*this, u8"x mandatory")
      == "x mandatory");
    CHECK(ScrollSnapRoundTrip<css::computed::ScrollSnapType, PropertyId::ScrollSnapType>(*this,
                                                                                         u8"both proximity")
          == "both");
    CHECK(
      ScrollSnapRoundTrip<css::computed::ScrollSnapAlign, PropertyId::ScrollSnapAlign>(*this, u8"start end")
      == "start end");
    CHECK(ScrollSnapRoundTrip<css::computed::ScrollSnapAlign, PropertyId::ScrollSnapAlign>(*this,
                                                                                           u8"center center")
          == "center");

    CHECK(ScrollSnapRoundTrip<css::computed::ScrollMarginEdge, PropertyId::ScrollMarginTop>(*this, u8"4px")
          == "4px");
    CHECK(
      ScrollSnapRoundTrip<css::computed::ScrollPaddingEdge, PropertyId::ScrollPaddingLeft>(*this, u8"auto")
      == "auto");
    CHECK(ScrollSnapRoundTrip<css::computed::ScrollPaddingEdge, PropertyId::ScrollPaddingLeft>(*this, u8"10%")
          == "10%");
  }
}
