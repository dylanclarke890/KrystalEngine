#include "Krystal.Web/Css/Values/PositionValue.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ValueTestUtils.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/Position.hpp"

namespace krys::web::css::tests
{
  namespace
  {
    KRYS_NODISCARD css::specified::Position
      TwoComponent(css::specified::TwoComponentPositionHorizontal x,
                   css::specified::TwoComponentPositionVertical y) noexcept
    {
      return css::specified::Position {
        css::specified::TwoComponentPositionHorizontalVertical {krys::move(x), krys::move(y)}};
    }
  }

  TEST_CASE_METHOD(ValueFixture, "PositionValue", "[CSS][Values][PositionValue]")
  {
    auto position = TwoComponent({keywords::Left {}}, {css::specified::LengthPercentage<> {10_css_px}});
    auto value = PositionValue::Create(position);
    const Value &asValue = *value;
    CHECK(Is<PositionValue>(asValue));
    CHECK_FALSE(Is<PositionXValue>(asValue));
    CHECK_FALSE(Is<PositionYValue>(asValue));
    CHECK(value->GetPosition() == position);
    CHECK(CssText(*value) == "left 10px");

    CHECK(*value == *PositionValue::Create(position));
    CHECK_FALSE(*value
                == *PositionValue::Create(
                  TwoComponent({keywords::Right {}}, {css::specified::LengthPercentage<> {10_css_px}})));

    CHECK(Children(*value).empty());
  }

  TEST_CASE_METHOD(ValueFixture, "PositionXValue", "[CSS][Values][PositionValue]")
  {
    css::specified::PositionX position {css::specified::FourComponentPositionHorizontal {
      {keywords::Right {}, css::specified::LengthPercentage<> {5_css_px}}}};
    auto value = PositionXValue::Create(position);
    const Value &asValue = *value;
    CHECK(Is<PositionXValue>(asValue));
    CHECK_FALSE(Is<PositionValue>(asValue));
    CHECK(value->GetPosition() == position);
    CHECK(CssText(*value) == "right 5px");
    CHECK(CssText(*PositionXValue::Create(
            css::specified::PositionX {css::specified::TwoComponentPositionHorizontal {keywords::XStart {}}}))
          == "x-start");

    CHECK(*value == *PositionXValue::Create(position));
    CHECK_FALSE(*value
                == *PositionXValue::Create(css::specified::PositionX {
                  css::specified::TwoComponentPositionHorizontal {keywords::Center {}}}));

    CHECK(Children(*value).empty());
  }

  TEST_CASE_METHOD(ValueFixture, "PositionYValue", "[CSS][Values][PositionValue]")
  {
    css::specified::PositionY position {css::specified::FourComponentPositionVertical {
      {keywords::Top {}, css::specified::LengthPercentage<> {1_css_em}}}};
    auto value = PositionYValue::Create(position);
    const Value &asValue = *value;
    CHECK(Is<PositionYValue>(asValue));
    CHECK_FALSE(Is<PositionValue>(asValue));
    CHECK(value->GetPosition() == position);
    CHECK(CssText(*value) == "top 1em");
    CHECK(CssText(*PositionYValue::Create(
            css::specified::PositionY {css::specified::TwoComponentPositionVertical {keywords::Center {}}}))
          == "center");

    CHECK(*value == *PositionYValue::Create(position));
    CHECK_FALSE(*value
                == *PositionYValue::Create(css::specified::PositionY {
                  css::specified::TwoComponentPositionVertical {keywords::Bottom {}}}));

    CHECK(Children(*value).empty());
  }

  TEST_CASE_METHOD(ValueFixture, "PositionValue types don't compare equal to each other",
                   "[CSS][Values][PositionValue]")
  {
    auto x = PositionXValue::Create(
      css::specified::PositionX {css::specified::TwoComponentPositionHorizontal {keywords::Center {}}});
    auto y = PositionYValue::Create(
      css::specified::PositionY {css::specified::TwoComponentPositionVertical {keywords::Center {}}});
    CHECK_FALSE(*x == *y);
  }
}
