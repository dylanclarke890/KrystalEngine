#include "Krystal.Web/CSS/Resolution/InitialContainingBlockStyle.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/CSS/ResolverTestUtils.hpp"
#include "Krystal.Web/CSS/Fonts/GenericFontFamilyNames.hpp"
#include "Krystal.Web/SVG/SVGDocument.hpp"

namespace krys::web::css::tests
{
  TEST_CASE("InitialContainingBlockStyleFor", "[Style][InitialContainingBlockStyle]")
  {
    auto document = CreateRef<HTMLDocument>();
    auto style = InitialContainingBlockStyleFor(*document);

    CHECK(style.Display() == css::computed::Display::Block);
    CHECK(style.UserModify() == css::computed::UserModify::ReadOnly);
    CHECK(style.ComputedFontSize() == 16);
    CHECK(style.GetFontDescription().SpecifiedSize == 16);
    CHECK(style.GetFontDescription().FirstFamily() == css::generic_font_family_names::StandardFamily());
    CHECK(style.GetFontDescription().KeywordSizeAsIdentifier() == css::KeywordId::Medium);

    SECTION("The document's initial containing block style")
    {
      auto *initialContainingBlockStyle = document->InitialContainingBlockStyle();
      REQUIRE(initialContainingBlockStyle);
      CHECK(document->InitialContainingBlockStyle() == initialContainingBlockStyle);
      CHECK(*initialContainingBlockStyle == style);
    }

    SECTION("SVG documents use the SVG zoom rules")
    {
      auto svgDocument = CreateRef<SVGDocument>();
      CHECK(InitialContainingBlockStyleFor(*svgDocument).ComputedFontSize() == 16);
    }
  }
}
