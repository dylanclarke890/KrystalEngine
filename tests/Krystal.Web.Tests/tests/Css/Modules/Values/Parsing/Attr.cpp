#include "Krystal.Web/Css/Modules/Values/Parsing/Attr.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ConsumerTestUtils.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/SerialisationContext.hpp"

namespace krys::web::css::parse_property::tests
{
  namespace
  {
    KRYS_NODISCARD std::string AttrText(utf8_stringview arguments, bool isHTMLDocument = false) noexcept
    {
      css::tests::Tokens tokens {arguments};
      ParserContext context {ParserMode::HTMLStandard};
      context.IsHTMLDocument = isHTMLDocument;
      PropertyParserState state {.Context = context};
      auto attr = ConsumeAttr(tokens.Tokenizer.Tokens(), state);
      return attr ? css::tests::ToNarrow(Serialise(DefaultSerialisationContext(), *attr)) : "<null>";
    }
  }

  TEST_CASE("parse_property(ConsumeAttr)", "[CSS][Properties][Consumers]")
  {
    CHECK(AttrText(u8"data-x") == "attr(data-x)");
    CHECK(AttrText(u8"Data-X") == "attr(Data-X)");
    CHECK(AttrText(u8"title, \"none\"") == "attr(title, \"none\")");
    CHECK(AttrText(u8"title,") == "attr(title)");

    // An empty fallback is the same as none.
    CHECK(AttrText(u8"title, \"\"") == "attr(title)");

    CHECK(AttrText(u8"5") == "<null>");
    CHECK(AttrText(u8"a b") == "<null>");
    CHECK(AttrText(u8"a, b") == "<null>");
    CHECK(AttrText(u8"a, \"b\" c") == "<null>");

    // HTML documents' attribute names are lowercase.
    CHECK(AttrText(u8"Data-X", true) == "attr(data-x)");
  }
}
