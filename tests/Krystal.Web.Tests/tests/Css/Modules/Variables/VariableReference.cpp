#include "Krystal.Web/Css/Modules/Variables/VariableReference.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ValueTestUtils.hpp"
#include "Krystal.Web.Tests/Css/VariableTestUtils.hpp"
#include "Krystal.Web/Css/Modules/Syntax/InputStream.hpp"
#include "Krystal.Web/Css/Modules/Syntax/Tokenizer.hpp"

// Only the Builder-free half: resolution needs `style::Builder`.
namespace krys::web::css::tests
{
  TEST_CASE("VariableReference::Create", "[CSS][Variables][VariableReference]")
  {
    SECTION("From data")
    {
      auto data = MakeVariableData(u8"var(--x, 1px) solid");
      auto *dataPointer = data.get();
      auto value = VariableReference::Create(krys::move(data));
      CHECK(&value->Data() == dataPointer);
      CHECK(&value->Context() == &value->Data().Context());
    }

    SECTION("From a token range and context")
    {
      ParserContext context {ParserMode::HTMLQuirks};
      InputStream input {u8"env(safe-area-inset-top)"};
      Tokenizer tokenizer {input};
      REQUIRE(tokenizer.PumpTokenizer());

      auto value = VariableReference::Create(css::TokenRange(tokenizer.Tokens()), context);
      CHECK(value->Context() == context);
      CHECK(value->Data().Tokens().size() == tokenizer.Tokens().Size());
      CHECK(ToNarrow(value->CssText(DefaultSerialisationContext())) == "env(safe-area-inset-top)");
    }
  }

  TEST_CASE("VariableReference serialisation", "[CSS][Variables][VariableReference]")
  {
    for (auto css :
         {u8"var(--x)", u8"var(--x, 1px) solid", u8"env(safe-area-inset-top)", u8"calc(var(--a) * 2)"})
    {
      auto narrow = ToNarrow(css);
      INFO(narrow);
      auto value = MakeVariableReference(css);
      CHECK(ToNarrow(value->CssText(DefaultSerialisationContext())) == narrow);
      // The text is cached; serialising again gives the same result.
      CHECK(ToNarrow(value->CssText(DefaultSerialisationContext())) == narrow);
    }
  }

  TEST_CASE("VariableReference equality", "[CSS][Variables][VariableReference]")
  {
    auto a = MakeVariableReference(u8"var(--x)");
    auto b = MakeVariableReference(u8"var(--x)");

    CHECK(*a == *b);
    CHECK_FALSE(*a == *MakeVariableReference(u8"var(--y)"));
    CHECK_FALSE(*a == *MakeVariableReference(u8"var(--x, red)"));

    // Values sharing their data are equal.
    auto data = MakeVariableData(u8"var(--z)");
    auto shared1 = VariableReference::Create(Ref<VariableData> {data});
    auto shared2 = VariableReference::Create(Ref<VariableData> {data});
    CHECK(*shared1 == *shared2);
  }
}
