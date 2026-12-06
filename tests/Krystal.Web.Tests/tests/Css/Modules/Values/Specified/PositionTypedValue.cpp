#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ValueTestUtils.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/Position.hpp"

namespace krys::web::css::tests
{
  namespace
  {
    KRYS_NODISCARD css::specified::Position
      TypedPositionTwoComponent(css::specified::TwoComponentPositionHorizontal x,
                                css::specified::TwoComponentPositionVertical y) noexcept
    {
      return css::specified::Position {
        css::specified::TwoComponentPositionHorizontalVertical {krys::move(x), krys::move(y)}};
    }
  }

  TEST_CASE_METHOD(ValueFixture, "TypedValue<Position>", "[CSS][Values][TypedValue]")
  {
    auto position =
      TypedPositionTwoComponent({keywords::Left {}}, {css::specified::LengthPercentage<> {10_css_px}});
    auto value = TypedValue<css::specified::Position>::Create(position);
    const Value &asValue = *value;
    CHECK(Is<TypedValue<css::specified::Position>>(asValue));
    CHECK_FALSE(Is<TypedValue<css::specified::PositionX>>(asValue));
    CHECK_FALSE(Is<TypedValue<css::specified::PositionY>>(asValue));
    CHECK(value->Get() == position);
    CHECK(CssText(*value) == "left 10px");

    CHECK(*value == *TypedValue<css::specified::Position>::Create(position));
    CHECK_FALSE(*value
                == *TypedValue<css::specified::Position>::Create(TypedPositionTwoComponent(
                  {keywords::Right {}}, {css::specified::LengthPercentage<> {10_css_px}})));

    CHECK(Children(*value).empty());
  }

  TEST_CASE_METHOD(ValueFixture, "TypedValue<PositionX>", "[CSS][Values][TypedValue]")
  {
    css::specified::PositionX position {css::specified::FourComponentPositionHorizontal {
      {keywords::Right {}, css::specified::LengthPercentage<> {5_css_px}}}};
    auto value = TypedValue<css::specified::PositionX>::Create(position);
    const Value &asValue = *value;
    CHECK(Is<TypedValue<css::specified::PositionX>>(asValue));
    CHECK_FALSE(Is<TypedValue<css::specified::Position>>(asValue));
    CHECK(value->Get() == position);
    CHECK(CssText(*value) == "right 5px");
    CHECK(CssText(*TypedValue<css::specified::PositionX>::Create(
            css::specified::PositionX {css::specified::TwoComponentPositionHorizontal {keywords::XStart {}}}))
          == "x-start");

    CHECK(*value == *TypedValue<css::specified::PositionX>::Create(position));
    CHECK_FALSE(*value
                == *TypedValue<css::specified::PositionX>::Create(css::specified::PositionX {
                  css::specified::TwoComponentPositionHorizontal {keywords::Center {}}}));

    CHECK(Children(*value).empty());
  }

  TEST_CASE_METHOD(ValueFixture, "TypedValue<PositionY>", "[CSS][Values][TypedValue]")
  {
    css::specified::PositionY position {css::specified::FourComponentPositionVertical {
      {keywords::Top {}, css::specified::LengthPercentage<> {1_css_em}}}};
    auto value = TypedValue<css::specified::PositionY>::Create(position);
    const Value &asValue = *value;
    CHECK(Is<TypedValue<css::specified::PositionY>>(asValue));
    CHECK_FALSE(Is<TypedValue<css::specified::Position>>(asValue));
    CHECK(value->Get() == position);
    CHECK(CssText(*value) == "top 1em");
    CHECK(CssText(*TypedValue<css::specified::PositionY>::Create(
            css::specified::PositionY {css::specified::TwoComponentPositionVertical {keywords::Center {}}}))
          == "center");

    CHECK(*value == *TypedValue<css::specified::PositionY>::Create(position));
    CHECK_FALSE(*value
                == *TypedValue<css::specified::PositionY>::Create(css::specified::PositionY {
                  css::specified::TwoComponentPositionVertical {keywords::Bottom {}}}));

    CHECK(Children(*value).empty());
  }

  TEST_CASE_METHOD(ValueFixture, "Typed position values don't compare equal to each other",
                   "[CSS][Values][TypedValue]")
  {
    auto x = TypedValue<css::specified::PositionX>::Create(
      css::specified::PositionX {css::specified::TwoComponentPositionHorizontal {keywords::Center {}}});
    auto y = TypedValue<css::specified::PositionY>::Create(
      css::specified::PositionY {css::specified::TwoComponentPositionVertical {keywords::Center {}}});
    CHECK_FALSE(*x == *y);
  }
}
