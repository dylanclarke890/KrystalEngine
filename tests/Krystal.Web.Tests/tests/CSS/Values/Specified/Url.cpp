#include "Krystal.Web/CSS/Values/Specified/Url.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/CSS/ConsumerTestUtils.hpp"
#include "Krystal.Web/CSS/Syntax/ParserContext.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/Number.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/NumberSerialisation.hpp"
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
    auto url = *specified::CompleteUrl(u8"images/a b.png", ContextWithBase(u8"https://example.com/"));

    // The specified URL is serialised, as a string.
    CHECK(S(Serialise(url)) == "url(\"images/a b.png\")");
    CHECK(S(Serialise(*specified::CompleteUrl(u8"say \"hi\"", ParserContext {ParserMode::HTMLStandard})))
          == "url(\"say \\\"hi\\\"\")");

    url.Modifiers =
      css::specified::UrlModifiers {css::specified::UrlCrossOriginFunction {{{keywords::UseCredentials {}}}},
                                    css::specified::UrlIntegrityFunction {{u8"sha384-abc"}},
                                    css::specified::UrlReferrerPolicyFunction {{{keywords::NoReferrer {}}}}};
    CHECK(S(Serialise(url))
          == "url(\"images/a b.png\" cross-origin(use-credentials) integrity(\"sha384-abc\") "
             "referrer-policy(no-referrer))");
  }

  TEST_CASE("CSSURL(equality and dependencies)", "[CSS][Primitives][URL]")
  {
    auto context = ContextWithBase(u8"https://example.com/");
    auto a = *specified::CompleteUrl(u8"a.png", context);
    CHECK(a == *specified::CompleteUrl(u8"a.png", context));
    CHECK_FALSE(a == *specified::CompleteUrl(u8"b.png", context));

    auto withModifier = a;
    withModifier.Modifiers = css::specified::UrlModifiers {
      null, null, css::specified::UrlReferrerPolicyFunction {{{keywords::Origin {}}}}};
    CHECK_FALSE(a == withModifier);

    CHECK(CollectDependencies(a).Properties.empty());
  }

  namespace
  {
    constexpr auto UrlConsumer(parse_property::AllowedUrlModifiers allowed) noexcept
    {
      return [allowed](TokenRange &tokens, PropertyParserState &state)
      {
        return parse_property::ConsumeUrl(tokens, state, allowed);
      };
    }

    constexpr auto AllModifiers = parse_property::AllowedUrlModifiers {
      parse_property::AllowedUrlModifier::CrossOrigin, parse_property::AllowedUrlModifier::Integrity,
      parse_property::AllowedUrlModifier::ReferrerPolicy};
  }

  TEST_CASE("<url>: parsing", "[CSS][Properties][Consumers]")
  {
    ParserContext context {ParserMode::HTMLStandard, net::Url(u8"https://example.com/dir/")};

    CHECK(ParseToText<specified::Url>(u8"url(a.png)", context) == "url(\"a.png\")");
    CHECK(ParseToText<specified::Url>(u8"url(\"a.png\")", context) == "url(\"a.png\")");
    CHECK(ParseToText<specified::Url>(u8"URL('b.png')  ", context) == "url(\"b.png\")");

    // An empty string is a valid URL.
    CHECK(ParseToText<specified::Url>(u8"url(\"\")", context) == "url(\"\")");

    CHECK(ParseToText<specified::Url>(u8"url()", context) == "url(\"\")");
    CHECK(ParseToText<specified::Url>(u8"url(a b)", context) == "<null>");
    CHECK(ParseToText<specified::Url>(u8"\"a.png\"", context) == "<null>");
    CHECK(ParseToText<specified::Url>(u8"src(\"a.png\")", context) == "<null>");
  }

  TEST_CASE("<url>: parsing modifiers", "[CSS][Properties][Consumers]")
  {
    ParserContext context {ParserMode::HTMLStandard, net::Url(u8"https://example.com/")};

    CHECK(ConsumeToText(u8"url(\"a\" cross-origin(anonymous))", UrlConsumer(AllModifiers), context)
          == "url(\"a\" cross-origin(anonymous))");
    CHECK(ConsumeToText(u8"url(\"a\" referrer-policy(no-referrer) cross-origin(use-credentials))",
                        UrlConsumer(AllModifiers), context)
          == "url(\"a\" cross-origin(use-credentials) referrer-policy(no-referrer))");

    // Nothing but the URL is valid without them being asked for.
    CHECK(ParseToText<specified::Url>(u8"url(\"a\" cross-origin(anonymous))", context) == "<null>");

    // Duplicates, bad arguments and modifiers that aren't allowed here.
    CHECK(ConsumeToText(u8"url(\"a\" cross-origin(anonymous) cross-origin(anonymous))",
                        UrlConsumer(AllModifiers), context)
          == "<null>");
    CHECK(ConsumeToText(u8"url(\"a\" cross-origin(foo))", UrlConsumer(AllModifiers), context) == "<null>");
    CHECK(ConsumeToText(u8"url(\"a\" cross-origin(anonymous))",
                        UrlConsumer(parse_property::AllowedUrlModifier::ReferrerPolicy), context)
          == "<null>");
    CHECK(ConsumeToText(u8"url(\"a\" foo(bar))", UrlConsumer(AllModifiers), context) == "<null>");

    CHECK(ConsumeToText(u8"url(\"a\" integrity(\"sha384-x\"))", UrlConsumer(AllModifiers), context)
          == "url(\"a\" integrity(\"sha384-x\"))");
    CHECK(ConsumeToText(u8"url(\"a\" integrity(\"\"))", UrlConsumer(AllModifiers), context)
          == "url(\"a\" integrity(\"\"))");
    CHECK(ConsumeToText(u8"url(\"a\" integrity(x))", UrlConsumer(AllModifiers), context) == "<null>");
  }
}
