#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/BuilderTestUtils.hpp"
#include "Krystal.Web/Css/Modules/Align/Computed/AlignContent.hpp"
#include "Krystal.Web/Css/Modules/Align/Computed/AlignItems.hpp"
#include "Krystal.Web/Css/Modules/Align/Computed/AlignSelf.hpp"
#include "Krystal.Web/Css/Modules/Align/Computed/GapGutter.hpp"
#include "Krystal.Web/Css/Modules/Align/Computed/JustifyContent.hpp"
#include "Krystal.Web/Css/Modules/Align/Computed/JustifyItems.hpp"
#include "Krystal.Web/Css/Modules/Align/Computed/JustifySelf.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/LengthWrapperSpecifiedConversion.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesSpecifiedConversion.hpp"
#include "Krystal.Web/Style/Values/SpecifiedConversion.hpp"

namespace krys::web::style::tests
{
  using css::PropertyId;

  namespace
  {
    template <typename T, PropertyId Property>
    std::string RoundTripAlignment(BuilderFixture &fixture, utf8_stringview value) noexcept
    {
      return fixture.Serialised(fixture.Convert<T, Property>(value));
    }
  }

  TEST_CASE_METHOD(BuilderFixture, "Style alignment values", "[Style][Values][Align]")
  {
    SECTION("align-items and justify-items")
    {
      CHECK(Convert<css::computed::AlignItems, PropertyId::AlignItems>(u8"normal").IsNormal());
      CHECK(RoundTripAlignment<css::computed::AlignItems, PropertyId::AlignItems>(*this, u8"center")
            == "center");
      CHECK(RoundTripAlignment<css::computed::AlignItems, PropertyId::AlignItems>(*this, u8"last baseline")
            == "last baseline");
      CHECK(RoundTripAlignment<css::computed::AlignItems, PropertyId::AlignItems>(*this, u8"unsafe end")
            == "unsafe end");
      CHECK(RoundTripAlignment<css::computed::JustifyItems, PropertyId::JustifyItems>(*this, u8"legacy left")
            == "legacy left");
      CHECK(RoundTripAlignment<css::computed::JustifyItems, PropertyId::JustifyItems>(*this, u8"stretch")
            == "stretch");
    }

    SECTION("align-self and justify-self")
    {
      CHECK(RoundTripAlignment<css::computed::AlignSelf, PropertyId::AlignSelf>(*this, u8"auto") == "auto");
      CHECK(RoundTripAlignment<css::computed::AlignSelf, PropertyId::AlignSelf>(*this, u8"safe flex-start")
            == "safe flex-start");
      CHECK(RoundTripAlignment<css::computed::JustifySelf, PropertyId::JustifySelf>(*this, u8"self-end")
            == "self-end");
      CHECK(RoundTripAlignment<css::computed::JustifySelf, PropertyId::JustifySelf>(*this, u8"anchor-center")
            == "anchor-center");
    }

    SECTION("align-content and justify-content")
    {
      CHECK(
        RoundTripAlignment<css::computed::AlignContent, PropertyId::AlignContent>(*this, u8"space-between")
        == "space-between");
      CHECK(
        RoundTripAlignment<css::computed::AlignContent, PropertyId::AlignContent>(*this, u8"first baseline")
        == "baseline");
      CHECK(
        RoundTripAlignment<css::computed::JustifyContent, PropertyId::JustifyContent>(*this, u8"safe center")
        == "safe center");
      CHECK(RoundTripAlignment<css::computed::JustifyContent, PropertyId::JustifyContent>(*this, u8"normal")
            == "normal");
    }

    SECTION("gaps")
    {
      CHECK(Convert<css::computed::GapGutter, PropertyId::ColumnGap>(u8"normal").IsNormal());
      CHECK(RoundTripAlignment<css::computed::GapGutter, PropertyId::RowGap>(*this, u8"12px") == "12px");
      CHECK(RoundTripAlignment<css::computed::GapGutter, PropertyId::RowGap>(*this, u8"10%") == "10%");
    }
  }
}
