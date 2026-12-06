#include "Krystal.Web/Css/Modules/Values/Specified/Url.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web/Css/Modules/Syntax/ParserContext.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesComputedStyleDependencies.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesValueVisitation.hpp"
#include "Krystal.Web/Css/Values/SerialisationContext.hpp"
#include <string>

namespace krys::web::css::tests
{
  namespace
  {
    std::string S(utf8_stringview value)
    {
      return std::string(reinterpret_cast<const char *>(value.data()), value.size());
    }

    ParserContext ContextWithBase(utf8_stringview base)
    {
      return ParserContext {ParserMode::HTMLStandard, net::Url {base}};
    }
  }

  TEST_CASE("CSSURL(CompleteURL)", "[CSS][Primitives][URL]")
  {
    auto context = ContextWithBase(u8"https://example.com/styles/main.css");

    SECTION("resolves against the base URL")
    {
      auto url = specified::CompleteUrl(u8"../images/a.png", context);
      REQUIRE(url);
      CHECK(S(url->Specified) == "../images/a.png");
      CHECK(S(url->Resolved.String()) == "https://example.com/images/a.png");
    }

    SECTION("doesn't resolve empty or fragment-only URLs")
    {
      auto empty = specified::CompleteUrl(u8"", context);
      REQUIRE(empty);
      CHECK_FALSE(empty->Resolved.IsNull());
      CHECK_FALSE(empty->Resolved.IsValid());

      auto fragment = specified::CompleteUrl(u8"#target", context);
      REQUIRE(fragment);
      CHECK(S(fragment->Resolved.String()) == "#target");
      CHECK_FALSE(fragment->Resolved.IsValid());
    }

    SECTION("doesn't resolve against a null or about:blank base")
    {
      auto withoutBase = specified::CompleteUrl(u8"a.png", ParserContext {ParserMode::HTMLStandard});
      REQUIRE(withoutBase);
      CHECK(withoutBase->Resolved.IsNull());

      auto aboutBlank = specified::CompleteUrl(u8"a.png", ContextWithBase(u8"about:blank"));
      REQUIRE(aboutBlank);
      CHECK(aboutBlank->Resolved.IsNull());
    }
  }

  TEST_CASE("CSSURL(None)", "[CSS][Primitives][URL]")
  {
    CHECK(css::specified::Url::None().IsNone());

    // `url("")` isn't `none`.
    auto empty = specified::CompleteUrl(u8"", ContextWithBase(u8"https://example.com/"));
    REQUIRE(empty);
    CHECK_FALSE(empty->IsNone());
    CHECK_FALSE(specified::CompleteUrl(u8"a.png", ParserContext {ParserMode::HTMLStandard}).value().IsNone());
  }

  TEST_CASE("CSSURL(Resolve)", "[CSS][Primitives][URL]")
  {
    auto unresolved =
      *specified::CompleteUrl(u8"https://example.com/a.png", ParserContext {ParserMode::HTMLStandard});
    CHECK(unresolved.Resolved.IsNull());
    auto resolved = specified::Resolve(krys::move(unresolved));
    CHECK(S(resolved.Resolved.String()) == "https://example.com/a.png");

    // Already resolved URLs are kept.
    auto relative = *specified::CompleteUrl(u8"a.png", ContextWithBase(u8"https://example.com/dir/"));
    CHECK(S(specified::Resolve(krys::move(relative)).Resolved.String()) == "https://example.com/dir/a.png");
  }

  TEST_CASE("CSSURL(MayDependOnBaseURL)", "[CSS][Primitives][URL]")
  {
    auto context = ContextWithBase(u8"https://example.com/");
    CHECK(specified::MayDependOnBaseUrl(*specified::CompleteUrl(u8"a.png", context)));
    CHECK_FALSE(specified::MayDependOnBaseUrl(*specified::CompleteUrl(u8"", context)));
    CHECK_FALSE(specified::MayDependOnBaseUrl(*specified::CompleteUrl(u8"#target", context)));
    CHECK_FALSE(
      specified::MayDependOnBaseUrl(*specified::CompleteUrl(u8"data:image/png;base64,AAAA", context)));
  }

  TEST_CASE("CSSURL(Serialise)", "[CSS][Primitives][URL]")
  {
    const auto &context = DefaultSerialisationContext();
    auto url = *specified::CompleteUrl(u8"images/a b.png", ContextWithBase(u8"https://example.com/"));

    // The specified URL is serialised, as a string.
    CHECK(S(Serialise(context, url)) == "url(\"images/a b.png\")");
    CHECK(
      S(Serialise(context, *specified::CompleteUrl(u8"say \"hi\"", ParserContext {ParserMode::HTMLStandard})))
      == "url(\"say \\\"hi\\\"\")");

    url.Modifiers.CrossOrigin =
      css::specified::UrlCrossOriginFunction {.Parameters = {keywords::UseCredentials {}}};
    url.Modifiers.Integrity = css::specified::UrlIntegrityFunction {.Parameters = u8"sha384-abc"};
    url.Modifiers.ReferrerPolicy =
      css::specified::UrlReferrerPolicyFunction {.Parameters = {keywords::NoReferrer {}}};
    CHECK(S(Serialise(context, url))
          == "url(\"images/a b.png\" cross-origin(use-credentials) integrity(\"sha384-abc\") "
             "referrer-policy(no-referrer))");
  }

  TEST_CASE("CSSURL(equality, dependencies and visitation)", "[CSS][Primitives][URL]")
  {
    auto context = ContextWithBase(u8"https://example.com/");
    auto a = *specified::CompleteUrl(u8"a.png", context);
    CHECK(a == *specified::CompleteUrl(u8"a.png", context));
    CHECK_FALSE(a == *specified::CompleteUrl(u8"b.png", context));

    auto withModifier = a;
    withModifier.Modifiers.ReferrerPolicy =
      css::specified::UrlReferrerPolicyFunction {.Parameters = {keywords::Origin {}}};
    CHECK_FALSE(a == withModifier);

    CHECK(CollectComputedStyleDependencies(a).Properties.empty());

    size_t visited = 0;
    Func<IterationStatus(Value &)> visitor = [&](Value &)
    {
      ++visited;
      return IterationStatus::Continue;
    };
    CHECK(VisitValueChildren(visitor, a) == IterationStatus::Continue);
    CHECK(visited == 0);
  }
}
