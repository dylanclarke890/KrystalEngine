#include "Krystal.Web/Css/Values/Specified/Pair.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ConsumerTestUtils.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Coalescing.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Specified/Numbers/Number.hpp"

namespace krys::web::css::tests
{
  namespace
  {
    // A strong type, as a value made of a pair is.
    struct PairTestPoint : specified::Pair<specified::Number<>, specified::Percentage<>>
    {
      using Pair::Pair;
    };
  }

  TEST_CASE("Pair: parsing and serialisation", "[CSS][Values][Combinators]")
  {
    using Numbers = specified::Pair<specified::Number<>>;

    // Spaced, as a sequence.
    CHECK(ParseToText<Numbers>(u8"1 2") == "1 2");
    CHECK(ParseToText<Numbers>(u8"1") == "<null>");
    CHECK(ParseToText<Numbers>(u8"1, 2") == "<null>");
    CHECK(ParseToText<PairTestPoint>(u8"1 50%") == "1 50%");
    CHECK(ParseToText<PairTestPoint>(u8"50% 1") == "<null>");
  }

  TEST_CASE("Pair: separated", "[CSS][Values][Combinators]")
  {
    using Point = CommaSeparated<PairTestPoint>;

    CHECK(ParseToText<Point>(u8"1, 50%") == "1, 50%");
    CHECK(ParseToText<Point>(u8"1 50%") == "<null>");
    CHECK(ParseToText<Point>(u8"1,") == "<null>");
  }

  TEST_CASE("Pair: coalescing", "[CSS][Values][Combinators]")
  {
    using Numbers = SpaceSeparated<Coalescing<specified::Pair<specified::Number<>>>>;

    // The second is the first when it's left out, and left out when it repeats it.
    CHECK(ParseToText<Numbers>(u8"1") == "1");
    CHECK(ParseToText<Numbers>(u8"1 1") == "1");
    CHECK(ParseToText<Numbers>(u8"1 2") == "1 2");
  }

  TEST_CASE("Pair: parts", "[CSS][Values][Combinators]")
  {
    PairTestPoint point {specified::Number<> {1}, specified::Percentage<> {50}};
    CHECK(point.First() == specified::Number<> {1});
    CHECK(point.Second() == specified::Percentage<> {50});
  }
}
