#include "Krystal.Web/SVG/UrlReferences.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Core/TypeCast.hpp"
#include "Krystal.Web.Tests/CSS/ResolverTestUtils.hpp"
#include "Krystal.Web/DOM/Mixins/DocumentOrShadowRoot.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/SVG/Elements/SVGLinearGradientElement.hpp"
#include "Krystal.Web/SVG/SVGNames.hpp"

namespace krys::web::svg::tests
{
  using css::tests::ResolverFixture;

  TEST_CASE("UrlReferences: same-document references", "[SVG][UrlReferences][svg:processingURL-absolute]")
  {
    auto document = ResolverFixture::Parse(u8"<svg><g id=target /></svg>");
    auto baseUrl = DOMString {document->BaseUrl().String()};

    CHECK(FragmentIdentifier(u8"#target", *document) == u8"target");
    CHECK(FragmentIdentifier(baseUrl + u8"#target", *document) == u8"target");
    CHECK(FragmentIdentifier(u8"target", *document) == u8"");
    CHECK(FragmentIdentifier(u8"https://example.com/a.svg#target", *document) == u8"");

    CHECK_FALSE(IsExternalReference(u8"#target", *document));
    CHECK_FALSE(IsExternalReference(baseUrl + u8"#target", *document));
    CHECK(IsExternalReference(u8"https://example.com/a.svg#target", *document));
  }

  TEST_CASE("UrlReferences: whitespace around a reference isn't part of it",
            "[SVG][UrlReferences][svg:processingURL]")
  {
    auto document = ResolverFixture::Parse(u8"<svg><g id=target /></svg>");
    CHECK(FragmentIdentifier(u8" \n#target\t ", *document) == u8"target");
    CHECK_FALSE(IsExternalReference(u8" #target ", *document));
    CHECK(TargetElement(u8" #target ", document->TreeScope()).Element
          == document->GetElementById(u8"target"));
    CHECK_FALSE(TargetElement(u8" # target ", document->TreeScope()).Element);
    CHECK(FragmentIdentifier(u8"  ", *document) == u8"");
  }

  TEST_CASE("UrlReferences: references compare with the document base URL",
            "[SVG][UrlReferences][svg:processingURL-absolute]")
  {
    auto document =
      ResolverFixture::Parse(u8"<base href='https://example.com/dir/base.svg'><svg><g id=target /></svg>");
    REQUIRE(document->BaseUrl().String() == u8"https://example.com/dir/base.svg");

    CHECK_FALSE(IsExternalReference(u8"base.svg#target", *document));
    CHECK(FragmentIdentifier(u8"base.svg#target", *document) == u8"target");
    CHECK(TargetElement(u8"base.svg#target", document->TreeScope()).Element
          == document->GetElementById(u8"target"));
    CHECK(IsExternalReference(u8"other.svg#target", *document));
    // A fragment-only URL is always same-document.
    CHECK_FALSE(IsExternalReference(u8"#target", *document));
  }

  TEST_CASE("UrlReferences: identifying the target element", "[SVG][UrlReferences][svg:processingURL-target]")
  {
    auto document = ResolverFixture::Parse(u8"<svg><g id=target /></svg>");
    auto &scope = document->TreeScope();

    auto result = TargetElement(u8"#target", scope);
    CHECK(result.Element == document->GetElementById(u8"target"));
    CHECK(result.Identifier == u8"target");

    result = TargetElement(u8"#missing", scope);
    CHECK(result.Element == nullptr);
    CHECK(result.Identifier == u8"missing");

    // Another document's element needs that document.
    result = TargetElement(u8"https://example.com/a.svg#target", scope);
    CHECK(result.Element == nullptr);
    CHECK(result.Identifier == u8"target");

    // Without a fragment, no element is identified.
    result = TargetElement(u8"target", scope);
    CHECK(result.Element == nullptr);
    CHECK(result.Identifier == null);
  }

  TEST_CASE("SVGURIReference: href and xlink:href", "[SVG][SVGURIReference][svg:XLinkRefAttrs]")
  {
    auto document = ResolverFixture::Parse(u8"<svg><linearGradient id=g xlink:href='#a' /></svg>");
    auto &gradient =
      Downcast<SVGLinearGradientElement>(Downcast<SVGElement>(*document->GetElementById(u8"g")));
    CHECK(gradient.Href() == u8"#a");

    // `href` wins over `xlink:href`, which is used again once `href` goes.
    REQUIRE_FALSE(gradient.SetAttribute(u8"href", u8"#b").HasException());
    CHECK(gradient.Href() == u8"#b");
    const auto &xlinkHref = XLinkNames::HrefAttr();
    REQUIRE_FALSE(gradient.SetAttributeNS(xlinkHref.NamespaceURI(), u8"xlink:href", u8"#c").HasException());
    CHECK(gradient.Href() == u8"#b");
    gradient.RemoveAttribute(u8"href");
    CHECK(gradient.Href() == u8"#c");
    gradient.RemoveAttributeNS(xlinkHref.NamespaceURI(), xlinkHref.LocalName());
    CHECK(gradient.Href().empty());
  }
}
