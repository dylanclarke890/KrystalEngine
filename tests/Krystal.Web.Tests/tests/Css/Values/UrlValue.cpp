#include "Krystal.Web/Css/Values/UrlValue.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ValueTestUtils.hpp"
#include "Krystal.Web/Css/Modules/Syntax/ParserContext.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/Url.hpp"

namespace krys::web::css::tests
{
  namespace
  {
    KRYS_NODISCARD css::specified::Url UrlFor(const CSSOMString &specified) noexcept
    {
      return *css::specified::CompleteUrl(
        specified, ParserContext {ParserMode::HTMLStandard, net::Url {u8"https://example.com/"}});
    }
  }

  TEST_CASE_METHOD(ValueFixture, "UrlValue::Create", "[CSS][Values][UrlValue]")
  {
    auto url = UrlFor(u8"images/a.png");
    auto value = UrlValue::Create(url);
    CHECK(Is<UrlValue>(*value));
    CHECK(value->Url() == url);
    CHECK(ToNarrow(value->StringValue()) == "images/a.png");
    CHECK(ToNarrow(value->Url().Resolved.String()) == "https://example.com/images/a.png");
  }

  TEST_CASE_METHOD(ValueFixture, "UrlValue serialisation", "[CSS][Values][UrlValue]")
  {
    // The specified URL is written, not the resolved one.
    CHECK(CssText(*UrlValue::Create(UrlFor(u8"images/a.png"))) == "url(\"images/a.png\")");

    auto url = UrlFor(u8"a.png");
    url.Modifiers.ReferrerPolicy =
      css::specified::UrlReferrerPolicyFunction {.Parameters = {keywords::NoReferrer {}}};
    CHECK(CssText(*UrlValue::Create(url)) == "url(\"a.png\" referrer-policy(no-referrer))");
  }

  TEST_CASE_METHOD(ValueFixture, "UrlValue equality", "[CSS][Values][UrlValue]")
  {
    auto a = UrlValue::Create(UrlFor(u8"a.png"));
    CHECK(*a == *UrlValue::Create(UrlFor(u8"a.png")));
    CHECK_FALSE(*a == *UrlValue::Create(UrlFor(u8"b.png")));

    auto withModifier = UrlFor(u8"a.png");
    withModifier.Modifiers.ReferrerPolicy =
      css::specified::UrlReferrerPolicyFunction {.Parameters = {keywords::Origin {}}};
    CHECK_FALSE(*a == *UrlValue::Create(withModifier));
  }

  TEST_CASE_METHOD(ValueFixture, "UrlValue has no children", "[CSS][Values][UrlValue]")
  {
    CHECK(Children(*UrlValue::Create(UrlFor(u8"a.png"))).empty());
  }
}
