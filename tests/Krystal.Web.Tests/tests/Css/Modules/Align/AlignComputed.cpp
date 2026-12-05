#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Style/BuilderTestUtils.hpp"
#include "Krystal.Web/Css/Modules/Align/Computed/AlignContent.hpp"
#include "Krystal.Web/Css/Modules/Align/Computed/AlignItems.hpp"
#include "Krystal.Web/Css/Modules/Align/Computed/AlignSelf.hpp"
#include "Krystal.Web/Css/Modules/Align/Computed/GapGutter.hpp"
#include "Krystal.Web/Css/Modules/Align/Computed/JustifyContent.hpp"
#include "Krystal.Web/Css/Modules/Align/Computed/JustifyItems.hpp"
#include "Krystal.Web/Css/Modules/Align/Computed/JustifySelf.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/LengthWrapperCSSValueConversion.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesCSSValueConversion.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Style/Values/CSSValueConversion.hpp"

namespace krys::web::style::tests
{
  using css::PropertyId;

  namespace
  {
    template <typename T>
    std::string RoundTripAlignment(BuilderFixture &fixture, PropertyId property,
                                   utf8_stringview value) noexcept
    {
      return fixture.Serialised(fixture.Convert<T>(property, value));
    }
  }

  TEST_CASE_METHOD(BuilderFixture, "Style alignment values", "[Style][Values][Align]")
  {
    SECTION("align-items and justify-items")
    {
      CHECK(Convert<css::computed::AlignItems>(PropertyId::AlignItems, u8"normal").IsNormal());
      CHECK(RoundTripAlignment<css::computed::AlignItems>(*this, PropertyId::AlignItems, u8"center")
            == "center");
      CHECK(RoundTripAlignment<css::computed::AlignItems>(*this, PropertyId::AlignItems, u8"last baseline")
            == "last baseline");
      CHECK(RoundTripAlignment<css::computed::AlignItems>(*this, PropertyId::AlignItems, u8"unsafe end")
            == "unsafe end");
      CHECK(RoundTripAlignment<css::computed::JustifyItems>(*this, PropertyId::JustifyItems, u8"legacy left")
            == "legacy left");
      CHECK(RoundTripAlignment<css::computed::JustifyItems>(*this, PropertyId::JustifyItems, u8"stretch")
            == "stretch");
    }

    SECTION("align-self and justify-self")
    {
      CHECK(RoundTripAlignment<css::computed::AlignSelf>(*this, PropertyId::AlignSelf, u8"auto") == "auto");
      CHECK(RoundTripAlignment<css::computed::AlignSelf>(*this, PropertyId::AlignSelf, u8"safe flex-start")
            == "safe flex-start");
      CHECK(RoundTripAlignment<css::computed::JustifySelf>(*this, PropertyId::JustifySelf, u8"self-end")
            == "self-end");
      CHECK(RoundTripAlignment<css::computed::JustifySelf>(*this, PropertyId::JustifySelf, u8"anchor-center")
            == "anchor-center");
    }

    SECTION("align-content and justify-content")
    {
      CHECK(
        RoundTripAlignment<css::computed::AlignContent>(*this, PropertyId::AlignContent, u8"space-between")
        == "space-between");
      CHECK(
        RoundTripAlignment<css::computed::AlignContent>(*this, PropertyId::AlignContent, u8"first baseline")
        == "baseline");
      CHECK(
        RoundTripAlignment<css::computed::JustifyContent>(*this, PropertyId::JustifyContent, u8"safe center")
        == "safe center");
      CHECK(RoundTripAlignment<css::computed::JustifyContent>(*this, PropertyId::JustifyContent, u8"normal")
            == "normal");
    }

    SECTION("gaps")
    {
      CHECK(Convert<css::computed::GapGutter>(PropertyId::ColumnGap, u8"normal").IsNormal());
      CHECK(RoundTripAlignment<css::computed::GapGutter>(*this, PropertyId::RowGap, u8"12px") == "12px");
      CHECK(RoundTripAlignment<css::computed::GapGutter>(*this, PropertyId::RowGap, u8"10%") == "10%");
    }
  }
}
