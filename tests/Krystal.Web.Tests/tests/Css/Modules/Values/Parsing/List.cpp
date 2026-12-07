#include "Krystal.Web/Css/Modules/Values/Parsing/List.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ConsumerTestUtils.hpp"
#include "Krystal.Web.Tests/Css/ValueTestUtils.hpp"
#include "Krystal.Web/Css/Modules/Backgrounds/Specified/FillBox.hpp"
#include "Krystal.Web/Css/Modules/Syntax/InputStream.hpp"
#include "Krystal.Web/Css/Modules/Syntax/ParserContext.hpp"
#include "Krystal.Web/Css/Modules/Syntax/Tokenizer.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParser.hpp"
#include "Krystal.Web/Css/Properties/PropertyId.hpp"

namespace krys::web::css::parse_property::tests
{
  using css::tests::CssText;
  using css::tests::Tokens;

  namespace
  {
    constexpr auto ConsumeIdentValue = [](TokenRange &tokens) -> RefPtr<Value>
    {
      auto identifier = ConsumeCustomIdentRaw(tokens);
      return identifier ? RefPtr<Value> {TypedValue<CustomIdentifier>::Create(
                            {.Value = CSSOMStringAtom {*identifier}})}
                        : nullptr;
    };

    template <char Separator, ListBounds Bounds>
    std::string ConsumeList(utf8_stringview css, bool expectAtEnd = true)
    {
      Tokens tokens {css};
      auto range = tokens.Tokenizer.Tokens();
      auto items = ConsumeListSeparatedByIntoBuilder<Separator, Bounds>(range, ConsumeIdentValue);
      if (!items)
      {
        return "<null>";
      }

      CHECK(range.IsAtEnd() == expectAtEnd);
      std::string text;
      for (const auto &item : *items)
      {
        text += (text.empty() ? "" : ", ") + CssText(*item);
      }
      return text;
    }
  }

  TEST_CASE("parse_property(ConsumeListSeparatedByIntoBuilder)", "[CSS][Properties][Consumers]")
  {
    CHECK(ConsumeList<',', OneOrMore>(u8"a, b ,c") == "a, b, c");
    CHECK(ConsumeList<'/', OneOrMore>(u8"a / b") == "a, b");
    CHECK(ConsumeList<' ', OneOrMore>(u8"a b c") == "a, b, c");

    // A failed element fails a comma- or slash-separated list, but ends a space-separated one.
    CHECK(ConsumeList<',', OneOrMore>(u8"a, 5") == "<null>");
    CHECK(ConsumeList<'/', OneOrMore>(u8"a / 5") == "<null>");
    CHECK(ConsumeList<' ', OneOrMore>(u8"a b 5", false) == "a, b");
    CHECK(ConsumeList<' ', OneOrMore>(u8"5", false) == "<null>");
    CHECK(ConsumeList<' ', ZeroOrMore>(u8"5", false).empty());
  }

  TEST_CASE("parse_property(ConsumeListSeparatedByIntoBuilder bounds)", "[CSS][Properties][Consumers]")
  {
    CHECK(ConsumeList<',', ListBounds::Exactly(2)>(u8"a, b") == "a, b");
    CHECK(ConsumeList<',', ListBounds::Exactly(2)>(u8"a") == "<null>");
    CHECK(ConsumeList<',', ListBounds::Exactly(2)>(u8"a, b, c") == "<null>");
    CHECK(ConsumeList<',', ListBounds::MinimumOf(2)>(u8"a, b, c") == "a, b, c");
    CHECK(ConsumeList<' ', ListBounds {1, 2}>(u8"a b c") == "<null>");
  }

  TEST_CASE("Lists of items", "[CSS][Properties][TypedValue]")
  {
    using css::specified::FillBox;
    auto parse = [](utf8_stringview text)
    {
      return PropertyParser::ParseStylePropertyLonghand(PropertyId::BackgroundOrigin, CSSOMString {text},
                                                        StrictParserContext());
    };

    auto list = parse(u8"border-box, content-box");
    REQUIRE(list);
    REQUIRE(Is<TypedValue<CommaSeparatedList<FillBox>>>(*list));
    const auto &typed = Downcast<TypedValueBase>(*list);
    REQUIRE(typed.IsList());
    REQUIRE(typed.ItemCount() == 2);
    CHECK(Is<TypedValue<FillBox>>(*typed.Item(0)));
    CHECK(typed.Item(1)->ValueId() == ValueId::ContentBox);
    CHECK(list->ValueId() == ValueId::Invalid);
    CHECK(list->Equals(*TypedValueBase::CreateList(ListItems(*list))));
    CHECK_FALSE(list->Equals(*parse(u8"border-box")));

    // A list of one item is its keyword.
    auto single = parse(u8"border-box");
    REQUIRE(Is<TypedValue<CommaSeparatedList<FillBox>>>(*single));
    CHECK(single->ValueId() == ValueId::BorderBox);

    // What isn't a list is its own only item.
    auto item = typed.Item(0);
    CHECK_FALSE(Downcast<TypedValueBase>(*item).IsList());
    auto items = ListItems(*item);
    REQUIRE(items.size() == 1);
    CHECK(items[0].get() == item.get());

    CHECK(CssText(*InitialListItem(PropertyId::BackgroundOrigin)) == "padding-box");
    CHECK(CssText(*InitialListItem(PropertyId::AnimationTimingFunction)) == "ease");
  }
}
