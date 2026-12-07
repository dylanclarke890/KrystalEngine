#include "Krystal.Web/Css/Modules/CounterStyles/CounterStylesParsing.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ConsumerTestUtils.hpp"

namespace krys::web::css::parse_property::tests
{
  using css::tests::ConsumeToText;
  using css::tests::Tokens;

  TEST_CASE("parse_property(ConsumeCounterStyle)", "[CSS][Properties][Consumers]")
  {
    auto name = [](utf8_stringview css) -> CSSOMStringAtom
    {
      Tokens tokens {css};
      auto range = tokens.Tokenizer.Tokens();
      auto style = ConsumeCounterStyle(range);
      return style ? style->Value : CSSOMStringAtom {null};
    };

    CHECK(name(u8"decimal") == u8"decimal");
    CHECK(name(u8"my-style") == u8"my-style");

    // Predefined counter style names are case-insensitive.
    CHECK(name(u8"DECIMAL") == u8"decimal");

    CHECK(name(u8"none") == null);
    CHECK(name(u8"inherit") == null);
    CHECK(name(u8"\"x\"") == null);
  }

  TEST_CASE("parse_property(ConsumeCounterStyleFallback)", "[CSS][Properties][Consumers]")
  {
    CHECK(ConsumeToText(u8"decimal", ConsumeCounterStyleFallback) == "decimal");
    CHECK(ConsumeToText(u8"Decimal", ConsumeCounterStyleFallback) == "decimal");
    CHECK(ConsumeToText(u8"my-style", ConsumeCounterStyleFallback) == "my-style");
    CHECK(ConsumeToText(u8"none", ConsumeCounterStyleFallback) == "<null>");
  }

  TEST_CASE("parse_property(ConsumeCounterStyleNameInPrelude)", "[CSS][Properties][Consumers]")
  {
    auto prelude = [](utf8_stringview css)
    {
      Tokens tokens {css};
      auto range = tokens.Tokenizer.Tokens();
      return ConsumeCounterStyleNameInPrelude(range);
    };

    CHECK(prelude(u8"my-style") == u8"my-style");
    CHECK(prelude(u8"none") == null);
    CHECK(prelude(u8"my-style extra") == null);

    // The predefined styles that can't be redefined.
    CHECK(prelude(u8"decimal") == null);
    CHECK(prelude(u8"disc") == null);

    // Other predefined styles can be, and their names are lowercased.
    CHECK(prelude(u8"Upper-Roman") == u8"upper-roman");
  }

  TEST_CASE("parse_property(ConsumeCounterStyleSystem)", "[CSS][Properties][Consumers]")
  {
    for (auto system : {u8"cyclic", u8"fixed", u8"symbolic", u8"additive", u8"alphabetic", u8"numeric"})
    {
      CHECK(ConsumeToText(system, ConsumeCounterStyleSystem) == css::tests::ToNarrow(system));
    }

    CHECK(ConsumeToText(u8"fixed 3", ConsumeCounterStyleSystem) == "fixed 3");
    CHECK(ConsumeToText(u8"extends decimal", ConsumeCounterStyleSystem) == "extends decimal");

    CHECK(ConsumeToText(u8"extends none", ConsumeCounterStyleSystem) == "<null>");
    CHECK(ConsumeToText(u8"cyclic 3", ConsumeCounterStyleSystem) == "<partial>");
  }

  TEST_CASE("parse_property(ConsumeCounterStyleRange)", "[CSS][Properties][Consumers]")
  {
    CHECK(ConsumeToText(u8"auto", ConsumeCounterStyleRange) == "auto");
    CHECK(ConsumeToText(u8"1 5", ConsumeCounterStyleRange) == "1 5");
    CHECK(ConsumeToText(u8"infinite 10", ConsumeCounterStyleRange) == "infinite 10");
    CHECK(ConsumeToText(u8"1 infinite, 20 30", ConsumeCounterStyleRange) == "1 infinite, 20 30");

    // The lower bound can't exceed the upper bound.
    CHECK(ConsumeToText(u8"5 1", ConsumeCounterStyleRange) == "<null>");
    CHECK(ConsumeToText(u8"1", ConsumeCounterStyleRange) == "<null>");
  }

  TEST_CASE("parse_property(ConsumeCounterStyleAdditiveSymbols)", "[CSS][Properties][Consumers]")
  {
    CHECK(ConsumeToText(u8"1 a", ConsumeCounterStyleAdditiveSymbols) == "1 a");
    CHECK(ConsumeToText(u8"\"x\" 5", ConsumeCounterStyleAdditiveSymbols) == "5 \"x\"");
    CHECK(ConsumeToText(u8"10 x, 5 y, 1 z", ConsumeCounterStyleAdditiveSymbols) == "10 x, 5 y, 1 z");

    // Weights must be non-negative and strictly descending.
    CHECK(ConsumeToText(u8"1 a, 5 b", ConsumeCounterStyleAdditiveSymbols) == "<null>");
    CHECK(ConsumeToText(u8"-1 a", ConsumeCounterStyleAdditiveSymbols) == "<null>");
    CHECK(ConsumeToText(u8"1 a b", ConsumeCounterStyleAdditiveSymbols) == "<null>");
  }

  TEST_CASE("parse_property(ConsumeCounterStyleSymbol)", "[CSS][Properties][Consumers]")
  {
    CHECK(ConsumeToText(u8"\"x\"", ConsumeCounterStyleSymbol) == "\"x\"");
    CHECK(ConsumeToText(u8"\"\"", ConsumeCounterStyleSymbol) == "\"\"");
    CHECK(ConsumeToText(u8"x", ConsumeCounterStyleSymbol) == "x");
    CHECK(ConsumeToText(u8"linear-gradient(red, blue)", ConsumeCounterStyleSymbol)
          == "linear-gradient(red, blue)");

    CHECK(ConsumeToText(u8"inherit", ConsumeCounterStyleSymbol) == "<null>");
    CHECK(ConsumeToText(u8"1", ConsumeCounterStyleSymbol) == "<null>");
  }

  TEST_CASE("parse_property(ConsumeCounterStyleSymbols)", "[CSS][Properties][Consumers]")
  {
    CHECK(ConsumeToText(u8"a", ConsumeCounterStyleSymbols) == "a");
    CHECK(ConsumeToText(u8"a \"b\" c", ConsumeCounterStyleSymbols) == "a \"b\" c");

    CHECK(ConsumeToText(u8"1", ConsumeCounterStyleSymbols) == "<null>");
    CHECK(ConsumeToText(u8"a 1", ConsumeCounterStyleSymbols) == "<partial>");
  }

  TEST_CASE("parse_property(ConsumeCounterStyleNegative)", "[CSS][Properties][Consumers]")
  {
    CHECK(ConsumeToText(u8"\"-\"", ConsumeCounterStyleNegative) == "\"-\"");
    CHECK(ConsumeToText(u8"\"(\" \")\"", ConsumeCounterStyleNegative) == "\"(\" \")\"");
    CHECK(ConsumeToText(u8"a b c", ConsumeCounterStyleNegative) == "<partial>");
  }

  TEST_CASE("parse_property(ConsumeCounterStylePad)", "[CSS][Properties][Consumers]")
  {
    CHECK(ConsumeToText(u8"3 \"0\"", ConsumeCounterStylePad) == "3 \"0\"");
    CHECK(ConsumeToText(u8"\"0\" 3", ConsumeCounterStylePad) == "3 \"0\"");

    CHECK(ConsumeToText(u8"3", ConsumeCounterStylePad) == "<null>");
    CHECK(ConsumeToText(u8"-3 \"0\"", ConsumeCounterStylePad) == "<null>");
  }

  TEST_CASE("parse_property(ConsumeCounterStyleSpeakAs)", "[CSS][Properties][Consumers]")
  {
    CHECK(ConsumeToText(u8"spell-out", ConsumeCounterStyleSpeakAs) == "spell-out");
    CHECK(ConsumeToText(u8"Upper-Roman", ConsumeCounterStyleSpeakAs) == "upper-roman");
    CHECK(ConsumeToText(u8"none", ConsumeCounterStyleSpeakAs) == "<null>");
  }
}
