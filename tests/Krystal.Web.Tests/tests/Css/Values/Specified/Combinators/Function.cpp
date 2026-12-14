#include "Krystal.Web/Css/Values/Specified/Combinators/Function.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ConsumerTestUtils.hpp"
#include "Krystal.Web/Css/Syntax/ParserContext.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Parsing/ParseString.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"

namespace krys::web::css::tests
{
  namespace
  {
    // A strong type, as a function value is.
    struct FunctionTestScale : specified::Function<keywords::Scale, specified::Number<>>
    {
    };
  }

  TEST_CASE("Function: parameters", "[CSS][Values][Combinators]")
  {
    CHECK(ParseToText<FunctionTestScale>(u8"scale(2)") == "scale(2)");
    CHECK(ParseToText<FunctionTestScale>(u8"scale( 2 )") == "scale(2)");
    // The parameters are needed, and are all that's in the parentheses.
    CHECK(ParseToText<FunctionTestScale>(u8"scale()") == "<null>");
    CHECK(ParseToText<FunctionTestScale>(u8"scale(2 3)") == "<null>");
    // Only the function of its name.
    CHECK(ParseToText<FunctionTestScale>(u8"rotate(2)") == "<null>");
    CHECK(ParseToText<FunctionTestScale>(u8"scale") == "<null>");

    auto scale = ParseString<FunctionTestScale>(u8"scale(2)", ParserContext {ParserMode::HTMLStandard});
    REQUIRE(scale);
    CHECK(scale->Parameters == specified::Number<>(2));
  }

  TEST_CASE("Function: optional parameters", "[CSS][Values][Combinators]")
  {
    using Scale = specified::Function<keywords::Scale, Maybe<specified::Number<>>>;

    CHECK(ParseToText<Scale>(u8"scale()") == "scale()");
    CHECK(ParseToText<Scale>(u8"scale(2)") == "scale(2)");
    CHECK(ParseToText<Scale>(u8"scale(2 3)") == "<null>");
    CHECK(ParseToText<Scale>(u8"scale(a)") == "<null>");
  }

  TEST_CASE("Function: no parameters", "[CSS][Values][Combinators]")
  {
    using Scale = specified::Function<keywords::Scale>;

    CHECK(ParseToText<Scale>(u8"scale()") == "scale()");
    CHECK(ParseToText<Scale>(u8"scale( )") == "scale()");
    CHECK(ParseToText<Scale>(u8"scale(2)") == "<null>");
  }
}
