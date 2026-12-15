#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/CSS/ConsumerTestUtils.hpp"
#include "Krystal.Web/CSS/Lists/Specified/CounterIncrement.hpp"
#include "Krystal.Web/CSS/Lists/Specified/CounterReset.hpp"
#include "Krystal.Web/CSS/Lists/Specified/CounterSet.hpp"

namespace krys::web::css::tests
{
  TEST_CASE("counter-reset: parsing", "[CSS][Properties][Consumers]")
  {
    CHECK(ParseToText<specified::CounterReset>(u8"none") == "none");
    CHECK(ParseToText<specified::CounterReset>(u8"chapter") == "chapter 0");
    CHECK(ParseToText<specified::CounterReset>(u8"chapter 3") == "chapter 3");
    CHECK(ParseToText<specified::CounterReset>(u8"chapter -3 section") == "chapter -3 section 0");
    CHECK(ParseToText<specified::CounterReset>(u8"a calc(1 + 2)") == "a calc(3)");

    CHECK(ParseToText<specified::CounterReset>(u8"3") == "<null>");
    CHECK(ParseToText<specified::CounterReset>(u8"chapter 1.5") == "<null>");
    CHECK(ParseToText<specified::CounterReset>(u8"chapter, section") == "<null>");
    CHECK(ParseToText<specified::CounterReset>(u8"inherit") == "<null>");
    CHECK(ParseToText<specified::CounterReset>(u8"none chapter") == "<partial>");

    // A counter can't be named `none`.
    CHECK(ParseToText<specified::CounterReset>(u8"chapter none") == "<null>");
  }

  TEST_CASE("counter-increment and counter-set: parsing", "[CSS][Properties][Consumers]")
  {
    // counter-increment defaults to 1; counter-set to 0.
    CHECK(ParseToText<specified::CounterIncrement>(u8"chapter") == "chapter 1");
    CHECK(ParseToText<specified::CounterIncrement>(u8"chapter 2 section") == "chapter 2 section 1");
    CHECK(ParseToText<specified::CounterIncrement>(u8"none") == "none");

    CHECK(ParseToText<specified::CounterSet>(u8"chapter") == "chapter 0");
    CHECK(ParseToText<specified::CounterSet>(u8"chapter 5") == "chapter 5");
    CHECK(ParseToText<specified::CounterSet>(u8"none") == "none");
  }
}
