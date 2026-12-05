#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Style/BuilderTestUtils.hpp"
#include "Krystal.Web/Css/Modules/ScrollSnap/Computed/ScrollMargin.hpp"
#include "Krystal.Web/Css/Modules/ScrollSnap/Computed/ScrollPadding.hpp"
#include "Krystal.Web/Css/Modules/ScrollSnap/Computed/ScrollSnapAlign.hpp"
#include "Krystal.Web/Css/Modules/ScrollSnap/Computed/ScrollSnapType.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/LengthWrapperCSSValueConversion.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesCSSValueConversion.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValueMappings.hpp"
#include "Krystal.Web/Style/Values/CSSValueConversion.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordCSSValueConversion.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordSerialisation.hpp"

namespace krys::web::style::tests
{
  using css::PropertyId;

  namespace
  {
    template <typename T>
    std::string ScrollSnapRoundTrip(BuilderFixture &fixture, PropertyId property,
                                    utf8_stringview value) noexcept
    {
      return fixture.Serialised(fixture.Convert<T>(property, value));
    }
  }

  TEST_CASE_METHOD(BuilderFixture, "Style scroll snap values", "[Style][Values][ScrollSnap]")
  {
    CHECK(Convert<css::computed::ScrollSnapType>(PropertyId::ScrollSnapType, u8"none").IsNone());
    CHECK(
      ScrollSnapRoundTrip<css::computed::ScrollSnapType>(*this, PropertyId::ScrollSnapType, u8"x mandatory")
      == "x mandatory");
    CHECK(ScrollSnapRoundTrip<css::computed::ScrollSnapType>(*this, PropertyId::ScrollSnapType,
                                                             u8"both proximity")
          == "both");
    CHECK(
      ScrollSnapRoundTrip<css::computed::ScrollSnapAlign>(*this, PropertyId::ScrollSnapAlign, u8"start end")
      == "start end");
    CHECK(ScrollSnapRoundTrip<css::computed::ScrollSnapAlign>(*this, PropertyId::ScrollSnapAlign,
                                                              u8"center center")
          == "center");

    CHECK(ScrollSnapRoundTrip<css::computed::ScrollMarginEdge>(*this, PropertyId::ScrollMarginTop, u8"4px")
          == "4px");
    CHECK(
      ScrollSnapRoundTrip<css::computed::ScrollPaddingEdge>(*this, PropertyId::ScrollPaddingLeft, u8"auto")
      == "auto");
    CHECK(ScrollSnapRoundTrip<css::computed::ScrollPaddingEdge>(*this, PropertyId::ScrollPaddingLeft, u8"10%")
          == "10%");
  }
}
