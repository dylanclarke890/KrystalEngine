#include "Krystal.Web/SVG/SVGTests.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.I18n/Language.hpp"
#include "Krystal.Web.Tests/CSS/ResolverTestUtils.hpp"
#include "Krystal.Web.Tests/SVG/TestSVGElement.hpp"

namespace krys::web::svg::tests
{
  using css::tests::ResolverFixture;

  TEST_CASE("SVGTests: conditional processing", "[SVG][SVGTests][svg:ConditionalProcessingOverview]")
  {
    auto document = ResolverFixture::Parse(u8"<svg id=root></svg>");
    auto element = CreateTestSVGElement(*document);
    REQUIRE_FALSE(document->GetElementById(u8"root")->AppendChild(*element).HasException());

    // Without the attributes, the element doesn't have its conditional processing attributes.
    CHECK(element->SVGElement::ConditionalProcessingAttributesIfExists() == nullptr);
    CHECK(element->IsValid());

    CHECK(SVGTests::HasExtension(u8"http://www.w3.org/1999/xhtml"));
    CHECK(SVGTests::HasExtension(u8"http://www.w3.org/1998/Math/MathML"));
    CHECK_FALSE(SVGTests::HasExtension(u8"http://www.w3.org/2000/svg"));

    REQUIRE_FALSE(element
                    ->SetAttribute(u8"requiredExtensions",
                                   u8"http://www.w3.org/1999/xhtml http://www.w3.org/1998/Math/MathML")
                    .HasException());
    CHECK(element->SVGElement::ConditionalProcessingAttributesIfExists() != nullptr);
    CHECK(element->RequiredExtensions().NumberOfItems() == 2);
    CHECK(element->IsValid());
    REQUIRE_FALSE(element->SetAttribute(u8"requiredExtensions", u8"bogus").HasException());
    CHECK_FALSE(element->IsValid());
    // Present but empty, the attribute is false; absent, it's true.
    REQUIRE_FALSE(element->SetAttribute(u8"requiredExtensions", u8"").HasException());
    CHECK(element->RequiredExtensions().NumberOfItems() == 1);
    CHECK_FALSE(element->IsValid());
    element->RemoveAttribute(u8"requiredExtensions");
    CHECK(element->RequiredExtensions().NumberOfItems() == 0);
    CHECK(element->IsValid());

    REQUIRE_FALSE(element->SetAttribute(u8"systemLanguage", u8"x-none").HasException());
    CHECK_FALSE(element->IsValid());
    // Present but empty, systemLanguage is false too.
    REQUIRE_FALSE(element->SetAttribute(u8"systemLanguage", u8"").HasException());
    CHECK_FALSE(element->IsValid());
    element->RemoveAttribute(u8"systemLanguage");
    CHECK(element->IsValid());
  }

  TEST_CASE("SVGTests: systemLanguage", "[SVG][SVGTests][svg:ConditionalProcessingSystemLanguageAttribute]")
  {
    i18n::OverrideUserPreferredLanguages({u8"en", u8"fr-CA"});

    // A preferred language matches a tag that's the same, or that it's a prefix of before a `-`, ignoring
    // ASCII case.
    CHECK(SVGTests::MatchesUserLanguage(u8"en"));
    CHECK(SVGTests::MatchesUserLanguage(u8"EN-gb"));
    CHECK(SVGTests::MatchesUserLanguage(u8"fr-ca"));
    CHECK(SVGTests::MatchesUserLanguage(u8"fr-CA-x-test"));
    CHECK_FALSE(SVGTests::MatchesUserLanguage(u8"eng"));
    // A preference's primary language counts too, as SVG 2 suggests a user interface add it: fr-CA matches fr
    // and fr-FR.
    CHECK(SVGTests::MatchesUserLanguage(u8"fr"));
    CHECK(SVGTests::MatchesUserLanguage(u8"fr-FR"));
    CHECK_FALSE(SVGTests::MatchesUserLanguage(u8""));

    auto document = ResolverFixture::Parse(u8"<svg id=root></svg>");
    auto element = CreateTestSVGElement(*document);
    REQUIRE_FALSE(document->GetElementById(u8"root")->AppendChild(*element).HasException());

    // The attribute is a set of comma-separated tokens, and is true if any of them matches.
    REQUIRE_FALSE(element->SetAttribute(u8"systemLanguage", u8"mi, en").HasException());
    REQUIRE(element->SystemLanguage().NumberOfItems() == 2);
    CHECK(element->SystemLanguage().Items()[1] == u8"en");
    CHECK(element->SystemLanguage().ValueAsString() == u8"mi, en");
    CHECK(element->IsValid());
    REQUIRE_FALSE(element->SetAttribute(u8"systemLanguage", u8"mi, de").HasException());
    CHECK_FALSE(element->IsValid());

    i18n::OverrideUserPreferredLanguages({});
  }
}
