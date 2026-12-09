#include "Krystal.Web/Css/CounterStyles/CounterStylesParsing.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ConsumerTestUtils.hpp"
#include "Krystal.Web/Css/CounterStyles/Specified/AdditiveSymbols.hpp"
#include "Krystal.Web/Css/CounterStyles/Specified/CounterStyleFallback.hpp"
#include "Krystal.Web/Css/CounterStyles/Specified/CounterStyleNegative.hpp"
#include "Krystal.Web/Css/CounterStyles/Specified/CounterStylePad.hpp"
#include "Krystal.Web/Css/CounterStyles/Specified/CounterStyleRangeDescriptor.hpp"
#include "Krystal.Web/Css/CounterStyles/Specified/CounterStyleSpeakAs.hpp"
#include "Krystal.Web/Css/CounterStyles/Specified/CounterStyleSymbol.hpp"
#include "Krystal.Web/Css/CounterStyles/Specified/CounterStyleSymbols.hpp"
#include "Krystal.Web/Css/CounterStyles/Specified/CounterStyleSystemDescriptor.hpp"
#include "Krystal.Web/Css/Values/Parsing/Properties/PropertyParserState.hpp"

namespace krys::web::css::parse_property::tests
{
  using css::tests::ConsumeToText;
  using css::tests::ParseToText;
  using css::tests::Tokens;

  TEST_CASE("ConsumeCounterStyle: parsing", "[CSS][Properties][Consumers]")
  {
    auto name = [](utf8_stringview css) -> CSSOMStringAtom
    {
      Tokens tokens {css};
      auto range = tokens.Tokenizer.Tokens();
      ParserContext context {ParserMode::HTMLStandard};
      PropertyParserState state {.Context = context};
      auto style = ConsumeCounterStyle(range, state);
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

  TEST_CASE("counter-style-fallback: parsing", "[CSS][Properties][Consumers]")
  {
    CHECK(ParseToText<specified::CounterStyleFallback>(u8"decimal") == "decimal");
    CHECK(ParseToText<specified::CounterStyleFallback>(u8"Decimal") == "decimal");
    CHECK(ParseToText<specified::CounterStyleFallback>(u8"my-style") == "my-style");
    CHECK(ParseToText<specified::CounterStyleFallback>(u8"none") == "<null>");
  }

  TEST_CASE("ConsumeCounterStyleNameInPrelude: parsing", "[CSS][Properties][Consumers]")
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

  TEST_CASE("counter-style-system: parsing", "[CSS][Properties][Consumers]")
  {
    for (auto system : {u8"cyclic", u8"fixed", u8"symbolic", u8"additive", u8"alphabetic", u8"numeric"})
    {
      CHECK(ParseToText<specified::CounterStyleSystemDescriptor>(system) == css::tests::ToNarrow(system));
    }

    CHECK(ParseToText<specified::CounterStyleSystemDescriptor>(u8"fixed 3") == "fixed 3");
    CHECK(ParseToText<specified::CounterStyleSystemDescriptor>(u8"extends decimal") == "extends decimal");

    CHECK(ParseToText<specified::CounterStyleSystemDescriptor>(u8"extends none") == "<null>");
    CHECK(ParseToText<specified::CounterStyleSystemDescriptor>(u8"cyclic 3") == "<partial>");
  }

  TEST_CASE("counter-style-range: parsing", "[CSS][Properties][Consumers]")
  {
    CHECK(ParseToText<specified::CounterStyleRangeDescriptor>(u8"auto") == "auto");
    CHECK(ParseToText<specified::CounterStyleRangeDescriptor>(u8"1 5") == "1 5");
    CHECK(ParseToText<specified::CounterStyleRangeDescriptor>(u8"infinite 10") == "infinite 10");
    CHECK(ParseToText<specified::CounterStyleRangeDescriptor>(u8"1 infinite, 20 30") == "1 infinite, 20 30");

    // The lower bound can't exceed the upper bound.
    CHECK(ParseToText<specified::CounterStyleRangeDescriptor>(u8"5 1") == "<null>");
    CHECK(ParseToText<specified::CounterStyleRangeDescriptor>(u8"1") == "<null>");
  }

  TEST_CASE("counter-style-additive-symbols: parsing", "[CSS][Properties][Consumers]")
  {
    CHECK(ParseToText<specified::AdditiveSymbols>(u8"1 a") == "1 a");
    CHECK(ParseToText<specified::AdditiveSymbols>(u8"\"x\" 5") == "5 \"x\"");
    CHECK(ParseToText<specified::AdditiveSymbols>(u8"10 x, 5 y, 1 z") == "10 x, 5 y, 1 z");

    // Weights must be non-negative and strictly descending.
    CHECK(ParseToText<specified::AdditiveSymbols>(u8"1 a, 5 b") == "<null>");
    CHECK(ParseToText<specified::AdditiveSymbols>(u8"-1 a") == "<null>");
    CHECK(ParseToText<specified::AdditiveSymbols>(u8"1 a b") == "<partial>");
  }

  TEST_CASE("counter-style-symbol: parsing", "[CSS][Properties][Consumers]")
  {
    CHECK(ParseToText<specified::CounterStyleSymbol>(u8"\"x\"") == "\"x\"");
    CHECK(ParseToText<specified::CounterStyleSymbol>(u8"\"\"") == "\"\"");
    CHECK(ParseToText<specified::CounterStyleSymbol>(u8"x") == "x");
    CHECK(ParseToText<specified::CounterStyleSymbol>(u8"linear-gradient(red, blue)")
          == "linear-gradient(red, blue)");

    CHECK(ParseToText<specified::CounterStyleSymbol>(u8"inherit") == "<null>");
    CHECK(ParseToText<specified::CounterStyleSymbol>(u8"1") == "<null>");
  }

  TEST_CASE("counter-style-symbols: parsing", "[CSS][Properties][Consumers]")
  {
    CHECK(ParseToText<specified::CounterStyleSymbols>(u8"a") == "a");
    CHECK(ParseToText<specified::CounterStyleSymbols>(u8"a \"b\" c") == "a \"b\" c");

    CHECK(ParseToText<specified::CounterStyleSymbols>(u8"1") == "<null>");
    CHECK(ParseToText<specified::CounterStyleSymbols>(u8"a 1") == "<partial>");
  }

  TEST_CASE("counter-style-negative: parsing", "[CSS][Properties][Consumers]")
  {
    CHECK(ParseToText<specified::CounterStyleNegative>(u8"\"-\"") == "\"-\"");
    CHECK(ParseToText<specified::CounterStyleNegative>(u8"\"(\" \")\"") == "\"(\" \")\"");
    CHECK(ParseToText<specified::CounterStyleNegative>(u8"a b c") == "<partial>");
  }

  TEST_CASE("counter-style-pad: parsing", "[CSS][Properties][Consumers]")
  {
    CHECK(ParseToText<specified::CounterStylePad>(u8"3 \"0\"") == "3 \"0\"");
    CHECK(ParseToText<specified::CounterStylePad>(u8"\"0\" 3") == "3 \"0\"");

    CHECK(ParseToText<specified::CounterStylePad>(u8"3") == "<null>");
    CHECK(ParseToText<specified::CounterStylePad>(u8"-3 \"0\"") == "<null>");
  }

  TEST_CASE("counter-style-speak-as: parsing", "[CSS][Properties][Consumers]")
  {
    CHECK(ParseToText<specified::CounterStyleSpeakAs>(u8"spell-out") == "spell-out");
    CHECK(ParseToText<specified::CounterStyleSpeakAs>(u8"Upper-Roman") == "upper-roman");
    CHECK(ParseToText<specified::CounterStyleSpeakAs>(u8"none") == "<null>");
  }
}
