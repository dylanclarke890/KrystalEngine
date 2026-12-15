#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ConsumerTestUtils.hpp"
#include "Krystal.Web/Css/Backgrounds/Specified/BackgroundClip.hpp"
#include "Krystal.Web/Css/Backgrounds/Specified/BackgroundSize.hpp"
#include "Krystal.Web/Css/Backgrounds/Specified/RepeatStyle.hpp"
#include "Krystal.Web/Css/Backgrounds/Specified/Types/BackgroundPosition.hpp"
#include "Krystal.Web/Css/Masking/Specified/MaskSize.hpp"
#include "Krystal.Web/Css/Values/Specified/Numbers/Number.hpp"

namespace krys::web::css::tests
{
  TEST_CASE("single-background-size: parsing", "[CSS][Properties][Consumers]")
  {
    CHECK(ParseToText<specified::BackgroundSize>(u8"cover") == "cover");
    CHECK(ParseToText<specified::BackgroundSize>(u8"contain") == "contain");
    // Both values are serialised, even when the height is `auto`.
    CHECK(ParseToText<specified::BackgroundSize>(u8"auto") == "auto auto");
    CHECK(ParseToText<specified::BackgroundSize>(u8"auto auto") == "auto auto");
    CHECK(ParseToText<specified::BackgroundSize>(u8"50% 10px") == "50% 10px");

    // A single length gets an `auto` height.
    CHECK(ParseToText<specified::BackgroundSize>(u8"10px") == "10px auto");
    CHECK(ParseToText<specified::BackgroundSize>(u8"10px auto") == "10px auto");

    CHECK(ParseToText<specified::BackgroundSize>(u8"-1px") == "<null>");
    CHECK(ParseToText<specified::BackgroundSize>(u8"cover 10px") == "<partial>");

    // mask-size is a <bg-size> too.
    CHECK(ParseToText<specified::MaskSize>(u8"10px") == "10px auto");
    CHECK(ParseToText<specified::MaskSize>(u8"10px 20px") == "10px 20px");
  }

  TEST_CASE("<bg-clip>: parsing", "[CSS][Properties][Consumers]")
  {
    CHECK(ParseToText<specified::BackgroundClip>(u8"padding-box") == "padding-box");
    CHECK(ParseToText<specified::BackgroundClip>(u8"border-area") == "border-area");
    CHECK(ParseToText<specified::BackgroundClip>(u8"text") == "text");

    // border-area and text together, in either order.
    CHECK(ParseToText<specified::BackgroundClip>(u8"border-area text") == "border-area text");
    CHECK(ParseToText<specified::BackgroundClip>(u8"text border-area") == "border-area text");

    CHECK(ParseToText<specified::BackgroundClip>(u8"border-box text") == "<partial>");
    CHECK(ParseToText<specified::BackgroundClip>(u8"text text") == "<partial>");
  }

  TEST_CASE("repeat-style: parsing", "[CSS][Properties][Consumers]")
  {
    CHECK(ParseToText<specified::RepeatStyle>(u8"repeat-x") == "repeat-x");
    CHECK(ParseToText<specified::RepeatStyle>(u8"repeat-y") == "repeat-y");
    CHECK(ParseToText<specified::RepeatStyle>(u8"repeat") == "repeat");
    CHECK(ParseToText<specified::RepeatStyle>(u8"space round") == "space round");
    CHECK(ParseToText<specified::RepeatStyle>(u8"no-repeat no-repeat") == "no-repeat");
    CHECK(ParseToText<specified::RepeatStyle>(u8"repeat-x repeat") == "<partial>");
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

  TEST_CASE("<bg-position>: splitting", "[CSS][Primitives][Position]")
  {
    SECTION("three components, length first")
    {
      css::specified::FourComponentPositionHorizontal horizontal {
        keywords::Right {}, css::specified::LengthPercentage<> {5_css_px}};
      css::specified::BackgroundPosition position {
        css::specified::PositionThree {css::specified::PositionThree::HorizontalOffset {
          horizontal, css::specified::ThreeComponentPositionVertical {keywords::Bottom {}}}}};

      auto [x, y] = specified::Split(position);
      CHECK(x == css::specified::PositionX {horizontal});
      // The keyword-only half becomes its two-component form.
      CHECK(
        y == css::specified::PositionY {css::specified::TwoComponentPositionVertical {keywords::Bottom {}}});
    }

    SECTION("three components, length second")
    {
      css::specified::FourComponentPositionVertical vertical {
        keywords::Top {}, css::specified::LengthPercentage<> {20_css_percentage}};
      css::specified::BackgroundPosition position {
        css::specified::PositionThree {css::specified::PositionThree::VerticalOffset {
          css::specified::ThreeComponentPositionHorizontal {keywords::Center {}}, vertical}}};

      auto [x, y] = specified::Split(position);
      CHECK(
        x
        == css::specified::PositionX {css::specified::TwoComponentPositionHorizontal {keywords::Center {}}});
      CHECK(y == css::specified::PositionY {vertical});
    }
  }
}
