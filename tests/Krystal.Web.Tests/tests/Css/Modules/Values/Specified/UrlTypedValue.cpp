#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ValueTestUtils.hpp"
#include "Krystal.Web/Css/Modules/Syntax/ParserContext.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/Url.hpp"

namespace krys::web::css::tests
{
  namespace
  {
    using TypedUrl = TypedValue<css::specified::Url>;

    KRYS_NODISCARD css::specified::Url TypedUrlUrlFor(const CSSOMString &specified) noexcept
    {
      return *css::specified::CompleteUrl(
        specified, ParserContext {ParserMode::HTMLStandard, net::Url {u8"https://example.com/"}});
    }
  }

  TEST_CASE_METHOD(ValueFixture, "TypedValue<Url>::Create", "[CSS][Values][TypedValue]")
  {
    auto url = TypedUrlUrlFor(u8"images/a.png");
    auto value = TypedUrl::Create(url);
    CHECK(Is<TypedUrl>(*value));
    CHECK(value->Get() == url);
    CHECK(ToNarrow(value->Get().Specified) == "images/a.png");
    CHECK(ToNarrow(value->Get().Resolved.String()) == "https://example.com/images/a.png");
  }

  TEST_CASE_METHOD(ValueFixture, "TypedValue<Url> serialisation", "[CSS][Values][TypedValue]")
  {
    // The specified URL is written, not the resolved one.
    CHECK(CssText(*TypedUrl::Create(TypedUrlUrlFor(u8"images/a.png"))) == "url(\"images/a.png\")");

    auto url = TypedUrlUrlFor(u8"a.png");
    url.Modifiers.ReferrerPolicy =
      css::specified::UrlReferrerPolicyFunction {.Parameters = {keywords::NoReferrer {}}};
    CHECK(CssText(*TypedUrl::Create(url)) == "url(\"a.png\" referrer-policy(no-referrer))");
  }

  TEST_CASE_METHOD(ValueFixture, "TypedValue<Url> equality", "[CSS][Values][TypedValue]")
  {
    auto a = TypedUrl::Create(TypedUrlUrlFor(u8"a.png"));
    CHECK(*a == *TypedUrl::Create(TypedUrlUrlFor(u8"a.png")));
    CHECK_FALSE(*a == *TypedUrl::Create(TypedUrlUrlFor(u8"b.png")));

    auto withModifier = TypedUrlUrlFor(u8"a.png");
    withModifier.Modifiers.ReferrerPolicy =
      css::specified::UrlReferrerPolicyFunction {.Parameters = {keywords::Origin {}}};
    CHECK_FALSE(*a == *TypedUrl::Create(withModifier));
  }

  TEST_CASE_METHOD(ValueFixture, "TypedValue<Url> has no children", "[CSS][Values][TypedValue]")
  {
    CHECK(Children(*TypedUrl::Create(TypedUrlUrlFor(u8"a.png"))).empty());
  }
}
