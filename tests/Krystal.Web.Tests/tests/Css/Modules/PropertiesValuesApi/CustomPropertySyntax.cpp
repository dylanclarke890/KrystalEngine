#include "Krystal.Web/Css/Modules/PropertiesValuesApi/CustomPropertySyntax.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Core/Types/Pair.hpp"
#include "Krystal.Web/Css/Modules/Syntax/InputStream.hpp"
#include "Krystal.Web/Css/Modules/Syntax/Tokenizer.hpp"
#include "Krystal.Web/Css/Modules/Syntax/TokenRange.hpp"

namespace krys::web::css::tests
{
  namespace
  {
    using SyntaxType = CustomPropertySyntax::Type;
    using Multiplier = CustomPropertySyntax::Multiplier;

    Maybe<CustomPropertySyntax::Component> Single(CSSOMStringView syntax)
    {
      auto parsed = CustomPropertySyntax::Parse(syntax);
      if (!parsed || parsed->Definition.size() != 1uz)
      {
        return {};
      }
      return parsed->Definition[0];
    }

    /// @brief Runs ConsumeType on `css` and returns the result and the remaining tokens' serialisation.
    Pair<Maybe<CustomPropertySyntax>, CSSOMString> ConsumeType(utf8_stringview css)
    {
      InputStream input {css};
      Tokenizer tokenizer {input};
      tokenizer.PumpTokenizer();
      auto tokens = tokenizer.Tokens();
      auto type = CustomPropertySyntax::ConsumeType(tokens);
      return {krys::move(type), tokens.Serialise(TokenSerialisationMode::Normal)};
    }
  }

  TEST_CASE("CustomPropertySyntax::Parse", "[CSS][Parser][CustomPropertySyntax]")
  {
    SECTION("Universal")
    {
      for (auto syntax : {u8"*", u8"  *  ", u8"\t*\n"})
      {
        auto parsed = CustomPropertySyntax::Parse(syntax);
        REQUIRE(parsed);
        CHECK(parsed->IsUniversal());
      }
      CHECK_FALSE(CustomPropertySyntax::Parse(u8"* *"));
      CHECK_FALSE(CustomPropertySyntax::Parse(u8"*+"));
      CHECK(CustomPropertySyntax::Universal().IsUniversal());
    }

    SECTION("Data type names")
    {
      struct Case
      {
        const char8 *Syntax;
        SyntaxType Expected;
      };

      for (auto [syntax, expected] : {
             Case {u8"<angle>", SyntaxType::Angle},
             Case {u8"<color>", SyntaxType::Color},
             Case {u8"<custom-ident>", SyntaxType::CustomIdent},
             Case {u8"<image>", SyntaxType::Image},
             Case {u8"<integer>", SyntaxType::Integer},
             Case {u8"<length>", SyntaxType::Length},
             Case {u8"<length-percentage>", SyntaxType::LengthPercentage},
             Case {u8"<number>", SyntaxType::Number},
             Case {u8"<percentage>", SyntaxType::Percentage},
             Case {u8"<resolution>", SyntaxType::Resolution},
             Case {u8"<string>", SyntaxType::String},
             Case {u8"<time>", SyntaxType::Time},
             Case {u8"<transform-function>", SyntaxType::TransformFunction},
             Case {u8"<transform-list>", SyntaxType::TransformList},
             Case {u8"<url>", SyntaxType::Url},
             Case {u8"<foo>", SyntaxType::Unknown},
             // SyntaxType names are case-sensitive.
             Case {u8"<Length>", SyntaxType::Unknown},
           })
      {
        auto component = Single(syntax);
        REQUIRE(component);
        CHECK(component->Type == expected);
        CHECK(component->Multiplier == Multiplier::Single);
        CHECK(component->Ident == null);
      }
    }

    SECTION("Multipliers")
    {
      auto spaceList = Single(u8"<length>+");
      REQUIRE(spaceList);
      CHECK(spaceList->Multiplier == Multiplier::SpaceList);

      auto commaList = Single(u8"<length># ");
      REQUIRE(commaList);
      CHECK(commaList->Multiplier == Multiplier::CommaList);

      // <transform-list> is pre-multiplied.
      auto transformList = Single(u8"<transform-list>+");
      REQUIRE(transformList);
      CHECK(transformList->Type == SyntaxType::Unknown);

      CHECK_FALSE(CustomPropertySyntax::Parse(u8"<length>++"));
      CHECK_FALSE(CustomPropertySyntax::Parse(u8"<length> +"));
    }

    SECTION("Idents")
    {
      auto component = Single(u8"foo");
      REQUIRE(component);
      CHECK(component->Type == SyntaxType::CustomIdent);
      CHECK(component->Ident == u8"foo");

      auto list = Single(u8"foo#");
      REQUIRE(list);
      CHECK(list->Ident == u8"foo");
      CHECK(list->Multiplier == Multiplier::CommaList);

      // Not valid custom identifiers.
      CHECK_FALSE(CustomPropertySyntax::Parse(u8"initial"));
      CHECK_FALSE(CustomPropertySyntax::Parse(u8"default"));
      CHECK_FALSE(CustomPropertySyntax::Parse(u8"foo bar"));
      CHECK_FALSE(CustomPropertySyntax::Parse(u8"1px"));
      CHECK_FALSE(CustomPropertySyntax::Parse(u8"'foo'"));
    }

    SECTION("Alternatives")
    {
      auto parsed = CustomPropertySyntax::Parse(u8" <length> | auto | <color>#");
      REQUIRE(parsed);
      REQUIRE(parsed->Definition.size() == 3uz);
      CHECK(parsed->Definition[0].Type == SyntaxType::Length);
      CHECK(parsed->Definition[1].Type == SyntaxType::CustomIdent);
      CHECK(parsed->Definition[1].Ident == u8"auto");
      CHECK(parsed->Definition[2].Type == SyntaxType::Color);
      CHECK(parsed->Definition[2].Multiplier == Multiplier::CommaList);
      CHECK_FALSE(parsed->IsUniversal());
      CHECK_FALSE(parsed->ContainsUnknownType());

      // A trailing bar is allowed.
      auto trailing = CustomPropertySyntax::Parse(u8"<length> |");
      REQUIRE(trailing);
      CHECK(trailing->Definition.size() == 1uz);

      auto unknown = CustomPropertySyntax::Parse(u8"<length> | <foo>");
      REQUIRE(unknown);
      CHECK(unknown->ContainsUnknownType());
    }

    SECTION("Invalid")
    {
      for (auto syntax :
           {u8"", u8"   ", u8"<>", u8"<length", u8"<length> extra", u8"<length> | | <color>", u8"| <length>"})
      {
        CAPTURE(reinterpret_cast<const char *>(syntax));
        CHECK_FALSE(CustomPropertySyntax::Parse(syntax));
      }
    }
  }

  TEST_CASE("CustomPropertySyntax::ConsumeType", "[CSS][Parser][CustomPropertySyntax]")
  {
    SECTION("Syntax component")
    {
      auto [type, rest] = ConsumeType(u8"<length>, 1px");
      REQUIRE(type);
      REQUIRE(type->Definition.size() == 1uz);
      CHECK(type->Definition[0].Type == SyntaxType::Length);
      CHECK(rest == u8", 1px");
    }

    SECTION("Stops at a colon or whitespace")
    {
      auto [colonType, colonRest] = ConsumeType(u8"<color>#: red");
      REQUIRE(colonType);
      CHECK(colonType->Definition[0].Multiplier == Multiplier::CommaList);
      CHECK(colonRest == u8": red");

      auto [spaceType, spaceRest] = ConsumeType(u8"foo bar");
      REQUIRE(spaceType);
      CHECK(spaceType->Definition[0].Ident == u8"foo");
      CHECK(spaceRest == u8"bar");
    }

    SECTION("type()")
    {
      auto [type, rest] = ConsumeType(u8"TYPE(<length> | <percentage>) x");
      REQUIRE(type);
      REQUIRE(type->Definition.size() == 2uz);
      CHECK(type->Definition[1].Type == SyntaxType::Percentage);
      CHECK(rest == u8"x");

      auto [universal, universalRest] = ConsumeType(u8"type(*)");
      REQUIRE(universal);
      CHECK(universal->IsUniversal());
    }

    SECTION("Invalid")
    {
      CHECK_FALSE(ConsumeType(u8"<foo>").first);
      CHECK_FALSE(ConsumeType(u8"type(<foo>)").first);
      CHECK_FALSE(ConsumeType(u8"other(<length>)").first);
      // Only one component outside type().
      CHECK_FALSE(ConsumeType(u8"<length>|<color>").first);
    }
  }
}
