#include "Krystal.Web/Css/Values/Parsing/Ident.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ConsumerTestUtils.hpp"
#include "Krystal.Web/Css/Syntax/InputStream.hpp"
#include "Krystal.Web/Css/Syntax/Tokenizer.hpp"

namespace krys::web::css::parse_property::tests
{
  using css::tests::Tokens;

  TEST_CASE("parse_property(ConsumeIdent)", "[CSS][Properties][Consumers]")
  {
    Tokens tokens {u8"auto  none 5"};
    auto range = tokens.Tokenizer.Tokens();
    CHECK(ConsumeIdent(range) == ValueId::Auto);
    CHECK(ConsumeIdent<ValueId::Auto>(range) == null);
    CHECK(ConsumeIdent<ValueId::Auto, ValueId::None>(range) == ValueId::None);
    CHECK(ConsumeIdent(range) == null);
    CHECK(range.Peek().Type() == TokenType::Number);
  }

  TEST_CASE("parse_property(ConsumeIdent predicate)", "[CSS][Properties][Consumers]")
  {
    Tokens tokens {u8"top left"};
    auto range = tokens.Tokenizer.Tokens();
    auto isTop = [](ValueId id)
    {
      return id == ValueId::Top;
    };
    CHECK(ConsumeIdent(range, isTop) == ValueId::Top);
    CHECK(ConsumeIdent(range, isTop) == null);
    CHECK(ConsumeIdent(range) == ValueId::Left);
    CHECK(range.IsAtEnd());
  }

  TEST_CASE("parse_property(ConsumeCustomIdent)", "[CSS][Properties][Consumers]")
  {
    Tokens tokens {u8"Foo inherit default Bar 5"};
    auto range = tokens.Tokenizer.Tokens();
    CHECK(ConsumeCustomIdent(range) == CSSOMString(u8"Foo"));

    // CSS-wide keywords and "default" aren't valid custom identifiers.
    CHECK(ConsumeCustomIdent(range) == null);
    DiscardIdent(range);
    CHECK(ConsumeCustomIdent(range) == null);
    DiscardIdent(range);

    CHECK(ConsumeCustomIdent(range) == CSSOMString(u8"Bar"));
    CHECK(ConsumeCustomIdent(range) == null);
  }

  TEST_CASE("parse_property(ConsumeDashedIdent)", "[CSS][Properties][Consumers]")
  {
    Tokens tokens {u8"--a foo 5"};
    auto range = tokens.Tokenizer.Tokens();
    CHECK(ConsumeDashedIdent(range) == CSSOMString(u8"--a"));

    // Not dashed: the range is left where it was.
    CHECK(ConsumeDashedIdent(range) == null);
    CHECK(range.Peek().IdentCodePoints() == u8"foo");
    DiscardIdent(range);

    // Not an identifier at all.
    CHECK(ConsumeDashedIdent(range) == null);
    CHECK(range.Peek().Type() == TokenType::Number);
  }
}
