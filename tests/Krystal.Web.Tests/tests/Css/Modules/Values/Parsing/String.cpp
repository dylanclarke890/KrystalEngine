#include "Krystal.Web/Css/Modules/Values/Parsing/String.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ConsumerTestUtils.hpp"
#include "Krystal.Web.Tests/Css/ValueTestUtils.hpp"
#include "Krystal.Web/Css/Modules/Syntax/InputStream.hpp"
#include "Krystal.Web/Css/Modules/Syntax/Tokenizer.hpp"

namespace krys::web::css::parse_property::tests
{
  using css::tests::Tokens;
  using css::tests::ToNarrow;

  TEST_CASE("parse_property(ConsumeStringRaw)", "[CSS][Properties][Consumers]")
  {
    Tokens tokens {u8"\"foo\"  'bar' baz"};
    auto range = tokens.Tokenizer.Tokens();
    CHECK(ToNarrow(ConsumeStringRaw(range)) == "foo");
    CHECK(ToNarrow(ConsumeStringRaw(range)) == "bar");
    CHECK(ConsumeStringRaw(range).empty());
    CHECK(range.Peek().Type() == TokenType::Ident);
  }
}
