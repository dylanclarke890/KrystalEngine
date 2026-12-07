#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/BuilderTestUtils.hpp"
#include "Krystal.Web/Css/Modules/Content/Computed/Content.hpp"
#include "Krystal.Web/Css/Modules/Content/Computed/Quotes.hpp"
#include "Krystal.Web/Dom/Nodes/Element.hpp"
#include "Krystal.Web/Style/Values/CSSValueConversion.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordCSSValueConversion.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordCSSValueCreation.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordSerialisation.hpp"

namespace krys::web::style::tests
{
  using css::PropertyId;

  TEST_CASE_METHOD(BuilderFixture, "Style Content", "[Style][Values][Content]")
  {
    CHECK(Convert<css::computed::Content>(PropertyId::Content, u8"normal").IsNormal());
    CHECK(Convert<css::computed::Content>(PropertyId::Content, u8"none").IsNone());
    CHECK(Serialised(Convert<css::computed::Content>(PropertyId::Content, u8"none")) == "none");

    auto content = Convert<css::computed::Content>(
      PropertyId::Content, u8"\"a\" open-quote counter(item) counters(item, \".\", upper-roman) "
                           u8"url(https://example.com/a.png) / \"alt\"");
    REQUIRE(content.IsData());
    const auto &data = *content.TryData();
    REQUIRE(data.List.size() == 5);
    CHECK(std::get<css::computed::Content::Text>(data.List[0]).Value == u8"a");
    CHECK(std::get<css::computed::Content::Quote>(data.List[1]).Value == QuoteType::OpenQuote);
    CHECK(std::holds_alternative<css::computed::Content::Counter>(data.List[2]));
    CHECK(std::holds_alternative<css::computed::Content::Image>(data.List[4]));
    CHECK(data.AltText == u8"alt");
    CHECK(Serialised(content)
          == "\"a\" open-quote counter(item) counters(item, \".\", upper-roman) "
             "url(\"https://example.com/a.png\") / "
             "\"alt\"");

    auto counters = Convert<css::computed::Content>(
      PropertyId::Content, u8"counter(item) counter(item, upper-roman) counters(item, \".\", upper-roman)");
    CHECK(Created(counters) == "counter(item) counter(item, upper-roman) counters(item, \".\", upper-roman)");

    SECTION("attr()")
    {
      auto element = Document->CreateElement(u8"div").ReleaseValue();
      (void)element->SetAttribute(u8"title", u8"from attribute");
      Reset(element.get());

      auto withAttr = Convert<css::computed::Content>(PropertyId::Content, u8"attr(title) / attr(title)");
      REQUIRE(withAttr.IsData());
      CHECK(std::get<css::computed::Content::Text>(withAttr.TryData()->List[0]).Value == u8"from attribute");
      CHECK(withAttr.TryData()->AltText == u8"from attribute");
      CHECK(Style.HasAttrContent());

      // A missing attribute is empty.
      auto missing = Convert<css::computed::Content>(PropertyId::Content, u8"attr(lang)");
      CHECK(std::get<css::computed::Content::Text>(missing.TryData()->List[0]).Value.empty());

      // Unless it has a fallback.
      auto fallback = Convert<css::computed::Content>(PropertyId::Content, u8"attr(lang, \"en\")");
      CHECK(std::get<css::computed::Content::Text>(fallback.TryData()->List[0]).Value == u8"en");
    }
  }

  TEST_CASE_METHOD(BuilderFixture, "Style Quotes", "[Style][Values][Content]")
  {
    CHECK(Convert<css::computed::Quotes>(PropertyId::Quotes, u8"auto").IsAuto());
    CHECK(Convert<css::computed::Quotes>(PropertyId::Quotes, u8"none").IsNone());

    auto quotes = Convert<css::computed::Quotes>(PropertyId::Quotes, u8"\"<\" \">\" \"[\" \"]\"");
    REQUIRE(quotes.IsQuotes());
    CHECK(quotes.OpenQuote(0) == u8"<");
    CHECK(quotes.CloseQuote(0) == u8">");
    CHECK(quotes.OpenQuote(1) == u8"[");
    // Deeper levels reuse the last pair.
    CHECK(quotes.CloseQuote(5) == u8"]");
    CHECK(Serialised(quotes) == "\"<\" \">\" \"[\" \"]\"");
    CHECK(Convert<css::computed::Quotes>(PropertyId::Quotes, u8"none").OpenQuote(0).empty());

    // Copies share their strings.
    auto copy = quotes;
    CHECK((copy == quotes));
  }
}
