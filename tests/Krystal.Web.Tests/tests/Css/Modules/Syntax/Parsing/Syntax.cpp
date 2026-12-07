#include "Krystal.Web/Css/Modules/Syntax/Parsing/Syntax.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ConsumerTestUtils.hpp"
#include "Krystal.Web/Css/Modules/Variables/VariableData.hpp"

namespace krys::web::css::parse_property::tests
{
  namespace
  {
    std::string DeclarationValueText(utf8_stringview css)
    {
      css::tests::Tokens tokens {css};
      ParserContext context {ParserMode::HTMLStandard};
      PropertyParserState state {.Context = context};
      auto range = tokens.Tokenizer.Tokens();
      auto value = ConsumeDeclarationValue(range, state);
      return value ? css::tests::ToNarrow((*value)->Serialise()) : "<null>";
    }
  }

  TEST_CASE("parse_property(ConsumeDeclarationValue)", "[CSS][Properties][Consumers]")
  {
    CHECK(DeclarationValueText(u8"foo bar") == "foo bar");
    CHECK(DeclarationValueText(u8"var(--x)") == "var(--x)");

    CHECK(DeclarationValueText(u8"inherit") == "inherit");

    // Bad tokens and unmatched closing brackets aren't allowed in <declaration-value>.
    CHECK(DeclarationValueText(u8"foo )") == "<null>");
  }
}
