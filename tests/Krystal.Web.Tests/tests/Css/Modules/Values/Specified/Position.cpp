#include "Krystal.Web/Css/Modules/Values/Specified/Position.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ValueTestUtils.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesComputedStyleDependencies.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesValueVisitation.hpp"
#include "Krystal.Web/Css/Values/SerialisationContext.hpp"

namespace krys::web::css::tests
{
  namespace
  {
    css::specified::Position TwoComponent(css::specified::TwoComponentPositionHorizontal x,
                                          css::specified::TwoComponentPositionVertical y)
    {
      return css::specified::Position {
        css::specified::TwoComponentPositionHorizontalVertical {krys::move(x), krys::move(y)}};
    }
  }

  TEST_CASE("Position(IsCenterPosition)", "[CSS][Primitives][Position]")
  {
    CHECK(specified::IsCenterPosition(TwoComponent({keywords::Center {}}, {keywords::Center {}})));
    CHECK(
      specified::IsCenterPosition(TwoComponent({css::specified::LengthPercentage<> {50_css_percentage}},
                                               {css::specified::LengthPercentage<> {50_css_percentage}})));
    CHECK(specified::IsCenterPosition(
      TwoComponent({keywords::Center {}}, {css::specified::LengthPercentage<> {50_css_percentage}})));

    CHECK_FALSE(specified::IsCenterPosition(TwoComponent({keywords::Left {}}, {keywords::Center {}})));
    CHECK_FALSE(specified::IsCenterPosition(
      TwoComponent({keywords::Center {}}, {css::specified::LengthPercentage<> {50_css_px}})));
    CHECK_FALSE(specified::IsCenterPosition(
      TwoComponent({css::specified::LengthPercentage<> {25_css_percentage}}, {keywords::Center {}})));

    // Only the two-component form is checked.
    css::specified::Position fourComponent {css::specified::FourComponentPositionHorizontalVertical {
      css::specified::FourComponentPositionHorizontal {
        {keywords::Left {}, css::specified::LengthPercentage<> {50_css_percentage}}},
      css::specified::FourComponentPositionVertical {
        {keywords::Top {}, css::specified::LengthPercentage<> {50_css_percentage}}}}};
    CHECK_FALSE(specified::IsCenterPosition(fourComponent));
  }

  TEST_CASE("Position(Split)", "[CSS][Primitives][Position]")
  {
    SECTION("two components")
    {
      auto [x, y] =
        specified::Split(TwoComponent({keywords::Left {}}, {css::specified::LengthPercentage<> {10_css_px}}));
      CHECK(
        x == css::specified::PositionX {css::specified::TwoComponentPositionHorizontal {keywords::Left {}}});
      CHECK(y
            == css::specified::PositionY {
              css::specified::TwoComponentPositionVertical {css::specified::LengthPercentage<> {10_css_px}}});
    }

    SECTION("three components, length first")
    {
      css::specified::FourComponentPositionHorizontal horizontal {
        {keywords::Right {}, css::specified::LengthPercentage<> {5_css_px}}};
      css::specified::Position position {css::specified::ThreeComponentPositionHorizontalVerticalLengthFirst {
        horizontal, css::specified::ThreeComponentPositionVertical {keywords::Bottom {}}}};

      auto [x, y] = specified::Split(krys::move(position));
      CHECK(x == css::specified::PositionX {horizontal});
      // The keyword-only half becomes its two-component form.
      CHECK(
        y == css::specified::PositionY {css::specified::TwoComponentPositionVertical {keywords::Bottom {}}});
    }

    SECTION("three components, length second")
    {
      css::specified::FourComponentPositionVertical vertical {
        {keywords::Top {}, css::specified::LengthPercentage<> {20_css_percentage}}};
      css::specified::Position position {
        css::specified::ThreeComponentPositionHorizontalVerticalLengthSecond {
          css::specified::ThreeComponentPositionHorizontal {keywords::Center {}}, vertical}};

      auto [x, y] = specified::Split(krys::move(position));
      CHECK(
        x
        == css::specified::PositionX {css::specified::TwoComponentPositionHorizontal {keywords::Center {}}});
      CHECK(y == css::specified::PositionY {vertical});
    }

    SECTION("four components")
    {
      css::specified::FourComponentPositionHorizontal horizontal {
        {keywords::XStart {}, css::specified::LengthPercentage<> {1_css_px}}};
      css::specified::FourComponentPositionVertical vertical {
        {keywords::YEnd {}, css::specified::LengthPercentage<> {2_css_px}}};

      auto [x, y] = specified::Split(css::specified::Position {
        css::specified::FourComponentPositionHorizontalVertical {horizontal, vertical}});
      CHECK(x == css::specified::PositionX {horizontal});
      CHECK(y == css::specified::PositionY {vertical});
    }
  }

  TEST_CASE("Position(equality)", "[CSS][Primitives][Position]")
  {
    CHECK(TwoComponent({keywords::Left {}}, {keywords::Top {}})
          == TwoComponent({keywords::Left {}}, {keywords::Top {}}));
    CHECK_FALSE(TwoComponent({keywords::Left {}}, {keywords::Top {}})
                == TwoComponent({keywords::Right {}}, {keywords::Top {}}));
  }

  TEST_CASE("Position(Serialise)", "[CSS][Primitives][Position]")
  {
    CHECK(SerialiseForTest(TwoComponent({keywords::Left {}}, {keywords::Top {}})) == u8"left top");
    CHECK(SerialiseForTest(TwoComponent({css::specified::LengthPercentage<> {10_css_px}},
                                        {css::specified::LengthPercentage<> {50_css_percentage}}))
          == u8"10px 50%");
    CHECK(SerialiseForTest(css::specified::Position {css::specified::FourComponentPositionHorizontalVertical {
            css::specified::FourComponentPositionHorizontal {
              {keywords::Right {}, css::specified::LengthPercentage<> {5_css_px}}},
            css::specified::FourComponentPositionVertical {
              {keywords::Bottom {}, css::specified::LengthPercentage<> {10_css_percentage}}}}})
          == u8"right 5px bottom 10%");
    CHECK(SerialiseForTest(
            css::specified::PositionX {css::specified::TwoComponentPositionHorizontal {keywords::XStart {}}})
          == u8"x-start");
    CHECK(SerialiseForTest(css::specified::PositionY {css::specified::FourComponentPositionVertical {
            {keywords::Top {}, css::specified::LengthPercentage<> {1_css_em}}}})
          == u8"top 1em");
  }

  TEST_CASE("Position(dependencies and visitation)", "[CSS][Primitives][Position]")
  {
    auto position = TwoComponent({css::specified::LengthPercentage<> {1_css_em}}, {keywords::Center {}});
    CHECK(CollectComputedStyleDependencies(position).Properties == List<PropertyId> {PropertyId::FontSize});

    size_t visited = 0;
    Func<IterationStatus(Value &)> visitor = [&](Value &)
    {
      ++visited;
      return IterationStatus::Continue;
    };
    CHECK(VisitValueChildren(visitor, position) == IterationStatus::Continue);
    CHECK(visited == 0);
  }
}
