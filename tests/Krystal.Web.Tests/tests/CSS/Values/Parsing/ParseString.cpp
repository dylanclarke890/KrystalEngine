#include "Krystal.Web/CSS/Values/Parsing/ParseString.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web/CSS/Syntax/ParserContext.hpp"
#include "Krystal.Web/CSS/Values/Identifiers/CustomIdentifier.hpp"

namespace krys::web::css::tests
{
  TEST_CASE("ParseString", "[CSS][Parsing]")
  {
    const ParserContext context {ParserMode::HTMLStandard};

    auto name = ParseString<CustomIdentifier>(u8"  my-name  ", context);
    REQUIRE(name);
    CHECK(*name == CSSOMStringAtom {u8"my-name"});

    // The whole string has to be the value.
    CHECK_FALSE(ParseString<CustomIdentifier>(u8"one two", context));
    CHECK_FALSE(ParseString<CustomIdentifier>(u8"", context));
    CHECK_FALSE(ParseString<CustomIdentifier>(u8"   ", context));

    // A consumer of its own.
    auto count = 0;
    auto consumed = ParseString(u8" a b ", context,
                                [&](TokenRange &tokens, PropertyParserState &) -> Maybe<int>
                                {
                                  while (!tokens.IsAtEnd())
                                  {
                                    tokens.DiscardIncludingWhitespace();
                                    ++count;
                                  }
                                  return count;
                                });
    CHECK(consumed == 2);
  }
}
