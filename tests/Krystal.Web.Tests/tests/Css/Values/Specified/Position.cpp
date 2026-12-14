#include "Krystal.Web/Css/Values/Specified/Position.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ConsumerTestUtils.hpp"
#include "Krystal.Web.Tests/Css/ValueTestUtils.hpp"
#include "Krystal.Web/Css/Syntax/ParserContext.hpp"
#include "Krystal.Web/Css/Values/Parsing/PropertyParserState.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Specified/NumberSerialisation.hpp"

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
        keywords::Left {}, css::specified::LengthPercentage<> {50_css_percentage}},
      css::specified::FourComponentPositionVertical {
        keywords::Top {}, css::specified::LengthPercentage<> {50_css_percentage}}}};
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
        keywords::Right {}, css::specified::LengthPercentage<> {5_css_px}};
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
        keywords::Top {}, css::specified::LengthPercentage<> {20_css_percentage}};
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
        keywords::XStart {}, css::specified::LengthPercentage<> {1_css_px}};
      css::specified::FourComponentPositionVertical vertical {keywords::YEnd {},
                                                              css::specified::LengthPercentage<> {2_css_px}};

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
            css::specified::FourComponentPositionHorizontal {keywords::Right {},
                                                             css::specified::LengthPercentage<> {5_css_px}},
            css::specified::FourComponentPositionVertical {
              keywords::Bottom {}, css::specified::LengthPercentage<> {10_css_percentage}}}})
          == u8"right 5px bottom 10%");
    CHECK(SerialiseForTest(
            css::specified::PositionX {css::specified::TwoComponentPositionHorizontal {keywords::XStart {}}})
          == u8"x-start");
    CHECK(SerialiseForTest(css::specified::PositionY {css::specified::FourComponentPositionVertical {
            keywords::Top {}, css::specified::LengthPercentage<> {1_css_em}}})
          == u8"top 1em");
  }

  TEST_CASE("Position(dependencies)", "[CSS][Primitives][Position]")
  {
    auto position = TwoComponent({css::specified::LengthPercentage<> {1_css_em}}, {keywords::Center {}});
    CHECK(CollectDependencies(position).Properties == List<PropertyId> {PropertyId::FontSize});
  }

  TEST_CASE("<position>: parsing", "[CSS][Properties][Consumers]")
  {
    // One component: the other axis is center.
    CHECK(ParseToText<specified::Position>(u8"left") == "left center");
    CHECK(ParseToText<specified::Position>(u8"top") == "center top");
    CHECK(ParseToText<specified::Position>(u8"center") == "center center");
    CHECK(ParseToText<specified::Position>(u8"10px") == "10px center");

    // Two components: keywords may come in either order; lengths are horizontal then vertical.
    CHECK(ParseToText<specified::Position>(u8"left top") == "left top");
    CHECK(ParseToText<specified::Position>(u8"top left") == "left top");
    CHECK(ParseToText<specified::Position>(u8"bottom center") == "center bottom");
    CHECK(ParseToText<specified::Position>(u8"10px 20%") == "10px 20%");
    CHECK(ParseToText<specified::Position>(u8"left 20%") == "left 20%");
    CHECK(ParseToText<specified::Position>(u8"center 5px") == "center 5px");

    // Four components.
    CHECK(ParseToText<specified::Position>(u8"left 10px top 20px") == "left 10px top 20px");
    CHECK(ParseToText<specified::Position>(u8"bottom 5% right 1em") == "right 1em bottom 5%");

    CHECK(ParseToText<specified::Position>(u8"left right") == "<null>");
    CHECK(ParseToText<specified::Position>(u8"top 10px") == "<null>");
    CHECK(ParseToText<specified::Position>(u8"10px left") == "<null>");
    CHECK(ParseToText<specified::Position>(u8"left 10px top") == "<null>");
    CHECK(ParseToText<specified::Position>(u8"center 10px top 20px") == "<null>");
    CHECK(ParseToText<specified::Position>(u8"left 10px right 20px") == "<null>");
    CHECK(ParseToText<specified::Position>(u8"auto") == "<null>");
    CHECK(ParseToText<specified::Position>(u8"left top 5px 5px") == "<null>");
  }

  TEST_CASE("<bg-position>: parsing", "[CSS][Properties][Consumers]")
  {
    CHECK(ParseToText<specified::BackgroundPosition>(u8"right top") == "right top");

    // Three components are allowed for <bg-position>.
    CHECK(ParseToText<specified::BackgroundPosition>(u8"left 10px top") == "left 10px top");
    CHECK(ParseToText<specified::BackgroundPosition>(u8"left 10px center") == "left 10px center");
    CHECK(ParseToText<specified::BackgroundPosition>(u8"top left 10px") == "left 10px top");
    CHECK(ParseToText<specified::BackgroundPosition>(u8"center bottom 10px") == "center bottom 10px");
    CHECK(ParseToText<specified::BackgroundPosition>(u8"center right 10px") == "right 10px center");
    CHECK(ParseToText<specified::BackgroundPosition>(u8"bottom 10px center") == "center bottom 10px");
    CHECK(ParseToText<specified::BackgroundPosition>(u8"left 10px top 5px") == "left 10px top 5px");

    CHECK(ParseToText<specified::BackgroundPosition>(u8"10px left top") == "<null>");
    CHECK(ParseToText<specified::BackgroundPosition>(u8"left top 10px 10px") == "<null>");
    CHECK(ParseToText<specified::BackgroundPosition>(u8"center center 10px") == "<null>");
    CHECK(ParseToText<specified::BackgroundPosition>(u8"left 10px 20px") == "<null>");
  }

  TEST_CASE("<position>: parsing one or two components", "[CSS][Properties][Consumers]")
  {
    CHECK(ParseToText<specified::TwoComponentPositionHorizontalVertical>(u8"right") == "right center");
    CHECK(ParseToText<specified::TwoComponentPositionHorizontalVertical>(u8"top right") == "right top");

    // Only up to two components are consumed.
    CHECK(ParseToText<specified::TwoComponentPositionHorizontalVertical>(u8"left 10px top 20px")
          == "<partial>");
  }

  TEST_CASE("<position>: parsing axis-relative keywords", "[CSS][Properties][Consumers]")
  {
    ParserContext context {ParserMode::HTMLStandard};

    CHECK(ParseToText<specified::Position>(u8"x-start", context) == "x-start center");
    CHECK(ParseToText<specified::Position>(u8"y-end x-end", context) == "x-end y-end");
    CHECK(ParseToText<specified::Position>(u8"x-start 5px y-start 5px", context)
          == "x-start 5px y-start 5px");
    CHECK(ParseToText<specified::PositionX>(u8"x-end 1px", context) == "x-end 1px");
    CHECK(ParseToText<specified::PositionY>(u8"y-start", context) == "y-start");
  }

  TEST_CASE("background-position-x and background-position-y: parsing", "[CSS][Properties][Consumers]")
  {
    CHECK(ParseToText<specified::PositionX>(u8"left") == "left");
    CHECK(ParseToText<specified::PositionX>(u8"right 10px") == "right 10px");
    CHECK(ParseToText<specified::PositionX>(u8"center") == "center");
    CHECK(ParseToText<specified::PositionX>(u8"25%") == "25%");
    CHECK(ParseToText<specified::PositionX>(u8"top") == "<null>");
    CHECK(ParseToText<specified::PositionX>(u8"center 10px") == "<partial>");

    CHECK(ParseToText<specified::PositionY>(u8"bottom 5px") == "bottom 5px");
    CHECK(ParseToText<specified::PositionY>(u8"top") == "top");
    CHECK(ParseToText<specified::PositionY>(u8"0") == "0px");
    CHECK(ParseToText<specified::PositionY>(u8"left") == "<null>");
  }

  TEST_CASE("<position>: parsing the halves", "[CSS][Properties][Consumers]")
  {
    ParserContext context {ParserMode::HTMLStandard};
    PropertyParserState state {.Context = context};

    Tokens tokens {u8"left 5px top bottom"};
    auto range = tokens.Tokenizer.Tokens();
    CHECK(Parse<css::specified::TwoComponentPositionHorizontal>(range, state)
          == css::specified::TwoComponentPositionHorizontal {keywords::Left {}});
    CHECK(Parse<css::specified::TwoComponentPositionHorizontal>(range, state)
          == css::specified::TwoComponentPositionHorizontal {
            css::specified::LengthPercentage<> {LengthPercentageLiteral<> {LengthPercentageUnit::Px, 5}}});
    CHECK_FALSE(Parse<css::specified::TwoComponentPositionHorizontal>(range, state));

    CHECK(Parse<css::specified::TwoComponentPositionVertical>(range, state)
          == css::specified::TwoComponentPositionVertical {keywords::Top {}});
    CHECK(Parse<css::specified::TwoComponentPositionVertical>(range, state)
          == css::specified::TwoComponentPositionVertical {keywords::Bottom {}});
    CHECK(range.IsAtEnd());
  }
}
