#include "Krystal.Web/Css/Values/Parsing/String.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ConsumerTestUtils.hpp"
#include "Krystal.Web/Css/Syntax/InputStream.hpp"
#include "Krystal.Web/Css/Syntax/Tokenizer.hpp"

namespace krys::web::css::parse_property::tests
{
  using css::tests::Tokens;

  TEST_CASE("parse_property(ConsumeString)", "[CSS][Properties][Consumers]")
  {
    Tokens tokens {u8"\"foo\"  'bar' '' baz"};
    auto range = tokens.Tokenizer.Tokens();
    CHECK(ConsumeString(range) == CSSOMStringView(u8"foo"));
    CHECK(ConsumeString(range) == CSSOMStringView(u8"bar"));
    CHECK(ConsumeString(range) == CSSOMStringView(u8""));

    // Not a string: the range is left where it was.
    CHECK(ConsumeString(range) == null);
    CHECK(range.Peek().Type() == TokenType::Ident);
  }
}
