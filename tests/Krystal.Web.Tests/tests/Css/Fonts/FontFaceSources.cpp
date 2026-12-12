#include "Krystal.Web/Css/Fonts/Specified/FontFaceSources.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ValueTestUtils.hpp"
#include "Krystal.Web/Css/Syntax/ParserContext.hpp"

namespace krys::web::css::tests
{
  TEST_CASE("FontTechnology", "[CSS][Fonts][FontFaceSources]")
  {
    CHECK(ToLower(ToKeywordId(FontTechnology::ColorColrv0)) == u8"color-colrv0");
    CHECK(ToLower(ToKeywordId(FontTechnology::ColorColrv1)) == u8"color-colrv1");
    CHECK(ToLower(ToKeywordId(FontTechnology::ColorCbdt)) == u8"color-cbdt");
    CHECK(ToLower(ToKeywordId(FontTechnology::ColorSbix)) == u8"color-sbix");
    CHECK(ToLower(ToKeywordId(FontTechnology::ColorSvg)) == u8"color-svg");
    CHECK(ToLower(ToKeywordId(FontTechnology::FeaturesAat)) == u8"features-aat");
    CHECK(ToLower(ToKeywordId(FontTechnology::FeaturesGraphite)) == u8"features-graphite");
    CHECK(ToLower(ToKeywordId(FontTechnology::FeaturesOpentype)) == u8"features-opentype");
    CHECK(ToLower(ToKeywordId(FontTechnology::Incremental)) == u8"incremental");
    CHECK(ToLower(ToKeywordId(FontTechnology::Palettes)) == u8"palettes");
    CHECK(ToLower(ToKeywordId(FontTechnology::Variations)) == u8"variations");
  }

  namespace
  {
    using css::specified::FontFaceSources;
    using css::specified::FontFaceSrcLocal;
    using css::specified::FontFaceSrcUrl;

    css::specified::Url FontUrl(utf8_stringview url)
    {
      return *css::specified::CompleteUrl(
        CSSOMString {url}, ParserContext {ParserMode::HTMLStandard, net::Url {u8"https://example.com/"}});
    }

    FontFaceSources Sources(auto... sources)
    {
      FontFaceSources list;
      (list.Value->push_back(krys::move(sources)), ...);
      return list;
    }

    std::string SourcesText(const FontFaceSources &sources)
    {
      return ToNarrow(Serialise(sources));
    }
  }

  TEST_CASE("FontFaceSources serialisation", "[CSS][Fonts][FontFaceSources]")
  {
    // The name is serialised as a string.
    CHECK(SourcesText(Sources(FontFaceSrcLocal {u8"Helvetica Neue"})) == "local(\"Helvetica Neue\")");
    CHECK(SourcesText(Sources(FontFaceSrcLocal {u8"a\"b"})) == "local(\"a\\\"b\")");

    CHECK(SourcesText(Sources(FontFaceSrcUrl {FontUrl(u8"a.woff"), {}, {}})) == "url(\"a.woff\")");
    CHECK(SourcesText(Sources(FontFaceSrcUrl {FontUrl(u8"a.woff2"), u8"woff2", {}}))
          == "url(\"a.woff2\") format(\"woff2\")");
    CHECK(SourcesText(Sources(FontFaceSrcUrl {FontUrl(u8"a.ttf"), {}, {FontTechnology::Variations}}))
          == "url(\"a.ttf\") tech(variations)");
    CHECK(SourcesText(Sources(FontFaceSrcLocal {u8"Arial"},
                              FontFaceSrcUrl {FontUrl(u8"a.ttf"),
                                              u8"opentype",
                                              {FontTechnology::ColorColrv1, FontTechnology::Palettes}}))
          == "local(\"Arial\"), url(\"a.ttf\") format(\"opentype\") tech(color-colrv1, palettes)");
  }

  TEST_CASE("FontFaceSources equality", "[CSS][Fonts][FontFaceSources]")
  {
    CHECK(FontFaceSrcLocal {u8"Arial"} == FontFaceSrcLocal {u8"Arial"});
    CHECK_FALSE(FontFaceSrcLocal {u8"Arial"} == FontFaceSrcLocal {u8"Times"});

    auto make = [](utf8_stringview url, CSSOMString format, List<FontTechnology> technologies)
    {
      return FontFaceSrcUrl {FontUrl(url), krys::move(format), krys::move(technologies)};
    };
    auto a = make(u8"a.woff2", u8"woff2", {FontTechnology::Variations});
    CHECK(a == make(u8"a.woff2", u8"woff2", {FontTechnology::Variations}));
    CHECK_FALSE(a == make(u8"b.woff2", u8"woff2", {FontTechnology::Variations}));
    CHECK_FALSE(a == make(u8"a.woff2", u8"woff", {FontTechnology::Variations}));
    CHECK_FALSE(a == make(u8"a.woff2", u8"woff2", {}));
    CHECK_FALSE(a == make(u8"a.woff2", u8"woff2", {FontTechnology::Variations, FontTechnology::Palettes}));

    // A URL parsed without a base is resolved on creation, so absolute URLs compare equal to resolved ones.
    auto unresolved =
      *css::specified::CompleteUrl(u8"https://example.com/a.woff", ParserContext {ParserMode::HTMLStandard});
    REQUIRE(unresolved.Resolved.IsNull());
    CHECK(FontFaceSrcUrl {krys::move(unresolved), {}, {}} == make(u8"https://example.com/a.woff", {}, {}));
  }

  TEST_CASE("FontFaceSources base URL and subresources", "[CSS][Fonts][FontFaceSources]")
  {
    auto dependsOnBase = [](utf8_stringview url)
    {
      return MayDependOnBaseUrlIn(
        Sources(FontFaceSrcLocal {u8"Arial"}, FontFaceSrcUrl {FontUrl(url), {}, {}}));
    };
    CHECK(dependsOnBase(u8"a.woff"));
    CHECK_FALSE(dependsOnBase(u8"#font"));
    CHECK_FALSE(dependsOnBase(u8"data:font/woff2;base64,AAAA"));
    CHECK_FALSE(MayDependOnBaseUrlIn(Sources(FontFaceSrcLocal {u8"Arial"})));

    // No font is loaded, so there are no subresources.
    bool called = false;
    Func<bool(const CachedResource &)> handler = [&](const CachedResource &)
    {
      called = true;
      return true;
    };
    CHECK_FALSE(TraverseSubresourcesIn(handler, Sources(FontFaceSrcUrl {FontUrl(u8"a.woff"), {}, {}})));
    CHECK_FALSE(called);
  }
}
