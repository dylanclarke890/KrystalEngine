#include "Krystal.Web/CSS/AnchorPosition/AnchorPositionParsing.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/CSS/ConsumerTestUtils.hpp"
#include "Krystal.Web/CSS/AnchorPosition/Specified/AnchorName.hpp"
#include "Krystal.Web/CSS/AnchorPosition/Specified/AnchorScope.hpp"
#include "Krystal.Web/CSS/AnchorPosition/Specified/PositionAnchor.hpp"
#include "Krystal.Web/CSS/AnchorPosition/Specified/PositionArea.hpp"
#include "Krystal.Web/CSS/AnchorPosition/Specified/PositionTryFallbacks.hpp"
#include "Krystal.Web/CSS/AnchorPosition/Specified/PositionTryOrder.hpp"
#include "Krystal.Web/CSS/AnchorPosition/Specified/PositionVisibility.hpp"

namespace krys::web::css::parse_property::tests
{
  using css::tests::ConsumeToText;
  using css::tests::CssText;
  using css::tests::ParseToText;

  TEST_CASE("position-try-fallbacks: parsing", "[CSS][Properties][Consumers]")
  {
    CHECK(ParseToText<specified::PositionTryFallbacks>(u8"none") == "none");
    CHECK(ParseToText<specified::PositionTryFallbacks>(u8"--foo") == "--foo");
    CHECK(ParseToText<specified::PositionTryFallbacks>(u8"flip-block") == "flip-block");
    CHECK(ParseToText<specified::PositionTryFallbacks>(u8"--foo flip-x flip-y") == "--foo flip-x flip-y");

    // The rule name comes first, whichever order it's written in.
    CHECK(ParseToText<specified::PositionTryFallbacks>(u8"flip-inline --foo") == "--foo flip-inline");

    // <'position-area'>
    CHECK(ParseToText<specified::PositionTryFallbacks>(u8"top left") == "left top");
    CHECK(ParseToText<specified::PositionTryFallbacks>(u8"--a, flip-start, bottom")
          == "--a, flip-start, bottom");

    CHECK(ParseToText<specified::PositionTryFallbacks>(u8"flip-x flip-x") == "<null>");
    CHECK(ParseToText<specified::PositionTryFallbacks>(u8"foo") == "<null>");
    CHECK(ParseToText<specified::PositionTryFallbacks>(u8"--a, none") == "<null>");
    CHECK(ParseToText<specified::PositionTryFallbacks>(u8"--a,") == "<null>");
  }

  TEST_CASE("position-area: parsing", "[CSS][Properties][Consumers]")
  {
    CHECK(ParseToText<specified::PositionArea>(u8"none") == "none");
    CHECK(ParseToText<specified::PositionArea>(u8"top") == "top");
    CHECK(ParseToText<specified::PositionArea>(u8"left top") == "left top");

    // The X/block keyword goes first; span-all next to an explicit keyword is dropped.
    CHECK(ParseToText<specified::PositionArea>(u8"top left") == "left top");
    CHECK(ParseToText<specified::PositionArea>(u8"inline-end block-start") == "block-start inline-end");
    CHECK(ParseToText<specified::PositionArea>(u8"span-all top") == "top");
    CHECK(ParseToText<specified::PositionArea>(u8"start span-end") == "start span-end");
    CHECK(ParseToText<specified::PositionArea>(u8"center center") == "center");

    // A valid prefix is taken, leaving the rest, which makes the declaration invalid.
    CHECK(ParseToText<specified::PositionArea>(u8"left right") == "<partial>");
    CHECK(ParseToText<specified::PositionArea>(u8"top start") == "<partial>");
    CHECK(ParseToText<specified::PositionArea>(u8"foo") == "<null>");
    CHECK(ParseToText<specified::PositionArea>(u8"5") == "<null>");
  }

  TEST_CASE("position-area: center and span-all belong to every alternative", "[CSS][Properties][Consumers]")
  {
    // They fill whichever axis the other keyword leaves, in either order.
    CHECK(ParseToText<specified::PositionArea>(u8"center left") == "left center");
    CHECK(ParseToText<specified::PositionArea>(u8"center start") == "center start");
    CHECK(ParseToText<specified::PositionArea>(u8"block-start center") == "block-start center");
    CHECK(ParseToText<specified::PositionArea>(u8"center self-inline-end") == "center self-inline-end");
    CHECK(ParseToText<specified::PositionArea>(u8"span-all block-start") == "block-start");
    CHECK(ParseToText<specified::PositionArea>(u8"self-end span-all") == "self-end span-all");

    // Alone, they're valid in any alternative.
    CHECK(ParseToText<specified::PositionArea>(u8"center") == "center");
    CHECK(ParseToText<specified::PositionArea>(u8"span-all center") == "span-all center");

    // A keyword of one alternative doesn't pair with another's: the first is taken alone.
    CHECK(ParseToText<specified::PositionArea>(u8"left block-start") == "<partial>");
    CHECK(ParseToText<specified::PositionArea>(u8"start self-end") == "<partial>");
    CHECK(ParseToText<specified::PositionArea>(u8"block-start block-end") == "<partial>");
    CHECK(ParseToText<specified::PositionArea>(u8"center center center") == "<partial>");
  }

  TEST_CASE("Anchor positioning's specified values follow their grammars", "[CSS][Properties][Consumers]")
  {
    SECTION("anchor-name and anchor-scope")
    {
      CHECK(ParseToText<specified::AnchorName>(u8"none") == "none");
      CHECK(ParseToText<specified::AnchorName>(u8"--a, --b") == "--a, --b");
      CHECK(ParseToText<specified::AnchorName>(u8"a") == "<null>");
      CHECK(ParseToText<specified::AnchorScope>(u8"all") == "all");
      CHECK(ParseToText<specified::AnchorScope>(u8"--a") == "--a");
    }

    SECTION("position-anchor")
    {
      CHECK(ParseToText<specified::PositionAnchor>(u8"auto") == "auto");
      CHECK(ParseToText<specified::PositionAnchor>(u8"--a") == "--a");
      CHECK(ParseToText<specified::PositionAnchor>(u8"none") == "<null>");
    }

    SECTION("position-visibility")
    {
      CHECK(ParseToText<specified::PositionVisibility>(u8"always") == "always");
      CHECK(ParseToText<specified::PositionVisibility>(u8"no-overflow anchors-valid")
            == "anchors-valid no-overflow");
      CHECK(ParseToText<specified::PositionVisibility>(u8"always no-overflow") == "<partial>");
    }

    SECTION("position-try-order")
    {
      CHECK(ParseToText<specified::PositionTryOrder>(u8"normal") == "normal");
      CHECK(ParseToText<specified::PositionTryOrder>(u8"most-block-size") == "most-block-size");
      CHECK(ParseToText<specified::PositionTryOrder>(u8"most") == "<null>");
    }

    SECTION("A position-try-fallbacks item")
    {
      CHECK(ParseToText<specified::PositionTryFallback>(u8"--a") == "--a");
      CHECK(ParseToText<specified::PositionTryFallback>(u8"flip-x --a") == "--a flip-x");
      CHECK(ParseToText<specified::PositionTryFallback>(u8"left top") == "left top");
      // The flips keep their order, which they're composed in.
      CHECK(ParseToText<specified::PositionTryFallback>(u8"flip-start flip-block")
            == "flip-start flip-block");
      CHECK(ParseToText<specified::PositionTryFallback>(u8"flip-x flip-x") == "<null>");
      CHECK(ParseToText<specified::PositionTryFallback>(u8"none") == "<null>");
    }
  }
}
