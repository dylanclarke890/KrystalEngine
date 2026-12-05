#include "Krystal.Web/Css/Modules/Values/Computed/Position.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Style/BuilderTestUtils.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesCSSValueCreation.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesEvaluation.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesSerialisation.hpp"

namespace krys::web::style::tests
{
  using css::PropertyId;
  using namespace css::literals;

  TEST_CASE_METHOD(BuilderFixture, "Style Position", "[Style][Values][Position]")
  {
    SECTION("Two components")
    {
      auto position = Convert<css::computed::Position>(PropertyId::ObjectPosition, u8"left 10px top 20%");
      CHECK(Serialised(position) == "10px 20%");
      CHECK(position
            == css::computed::Position {css::computed::PositionX {10_css_px},
                                        css::computed::PositionY {20_css_percentage}});
    }

    SECTION("Keywords resolve to percentages")
    {
      CHECK(Serialised(Convert<css::computed::Position>(PropertyId::ObjectPosition, u8"center"))
            == "50% 50%");
      CHECK(Serialised(Convert<css::computed::Position>(PropertyId::ObjectPosition, u8"right bottom"))
            == "100% 100%");
      CHECK(Serialised(Convert<css::computed::Position>(PropertyId::ObjectPosition, u8"left top"))
            == "0% 0%");
    }

    SECTION("Offsets from the right and bottom are reflected")
    {
      CHECK(
        Serialised(Convert<css::computed::Position>(PropertyId::ObjectPosition, u8"right 10px bottom 20%"))
        == "calc(100% - 10px) 80%");
    }

    SECTION("Logical keywords follow the writing mode")
    {
      auto horizontal =
        ConvertToStyle(css::Position {css::FourComponentPositionHorizontalVertical {
                         css::FourComponentPositionHorizontal {{css::keywords::XStart {}, 10_css_px}},
                         css::FourComponentPositionVertical {{css::keywords::YEnd {}, 5_css_px}}}},
                       *State);
      CHECK(Serialised(horizontal) == "10px calc(100% - 5px)");

      Style.SetDirection(text::TextDirection::RTL);
      auto rtl =
        ConvertToStyle(css::Position {css::ThreeComponentPositionHorizontalVerticalLengthFirst {
                         css::FourComponentPositionHorizontal {{css::keywords::XStart {}, 10_css_px}},
                         css::ThreeComponentPositionVertical {css::keywords::YStart {}}}},
                       *State);
      CHECK(Serialised(rtl) == "calc(100% - 10px) 0%");
    }

    SECTION("Single axes")
    {
      CHECK(Serialised(Convert<css::computed::PositionX>(PropertyId::BackgroundPositionX, u8"right 20px"))
            == "calc(100% - 20px)");
      CHECK(Serialised(Convert<css::computed::PositionY>(PropertyId::BackgroundPositionY, u8"30%")) == "30%");
      CHECK(Serialised(Convert<css::computed::PositionY>(PropertyId::BackgroundPositionY, u8"bottom"))
            == "100%");
    }

    SECTION("A non-position value is invalid at computed-value time")
    {
      CHECK(ConvertCSSValueToStyle<css::computed::Position>(*State,
                                                            *css::PrimitiveValue::Create(css::ValueId::Auto))
            == css::computed::Position {0_css_px, 0_css_px});
      CHECK(IsInvalid());
    }

    SECTION("Creation")
    {
      CHECK(Created(css::computed::Position {css::computed::PositionX {10_css_px},
                                             css::computed::PositionY {20_css_percentage}})
            == "10px 20%");
    }

    SECTION("Evaluation")
    {
      auto point = Evaluate<PointF>(css::computed::Position {css::computed::PositionX {10_css_px},
                                                             css::computed::PositionY {50_css_percentage}},
                                    SizeF {200, 100}, ZoomNeeded {});
      CHECK(point == PointF {10, 50});
    }

    SECTION("Construction from a point")
    {
      CHECK(css::computed::Position {PointF {3, 4}} == css::computed::Position {3_css_px, 4_css_px});
    }
  }
}
