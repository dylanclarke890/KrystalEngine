#include "Krystal.Web/CSS/Fonts/FontBuilder.hpp"
#include "catch2/catch_approx.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/CSS/BuilderTestUtils.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+SettersInlines.hpp"
#include "Krystal.Web/CSS/Fonts/Computed/FontFamily.hpp"
#include "Krystal.Web/CSS/Fonts/Computed/FontVariantLigatures.hpp"
#include "Krystal.Web/CSS/Fonts/Computed/FontWeight.hpp"

namespace krys::web::css::tests
{
  namespace
  {
    KRYS_NODISCARD css::computed::FontFamily GenericFamily(CSSOMStringAtom name) noexcept
    {
      return {krys::move(name), css::computed::FontFamilyKind::Generic};
    }
  }

  TEST_CASE_METHOD(BuilderFixture, "FontBuilder: setting properties", "[Style][FontBuilder]")
  {
    auto &font = Context->Font();
    font.Update();
    REQUIRE_FALSE(font.IsOutOfDate());

    SECTION("Values that are already set leave the font up to date")
    {
      font.SetSizeKeyword(css::KeywordId::Medium);
      font.Set(css::computed::InitialFontFamily());
      font.Set(css::computed::InitialFontWeight());
      font.InheritSize();
      CHECK_FALSE(font.IsOutOfDate());
    }

    SECTION("A new value doesn't, until it's updated")
    {
      font.Set(css::computed::FontWeight {700});
      CHECK(font.IsOutOfDate());
      CHECK(Style.FontWeight() == css::computed::FontWeight {700});
      CHECK(ParentStyle.FontWeight() == css::computed::InitialFontWeight());
      font.Update();
      CHECK_FALSE(font.IsOutOfDate());
      CHECK(Style.GetFontCascade().Fonts());
    }

    SECTION("Variant groups set each of their parts")
    {
      font.Set(css::computed::FontVariantLigatures {FontVariantLigaturesValues {
        .Common = web::FontVariantLigatures::No, .Contextual = web::FontVariantLigatures::Yes}});
      CHECK(font.Description().Variants.CommonLigatures == web::FontVariantLigatures::No);
      CHECK(font.Description().Variants.DiscretionaryLigatures == web::FontVariantLigatures::Normal);
      CHECK(font.Description().Variants.ContextualAlternates == web::FontVariantLigatures::Yes);
    }
  }

  TEST_CASE_METHOD(BuilderFixture, "FontBuilder: sizes", "[Style][FontBuilder]")
  {
    auto &font = Context->Font();

    SECTION("Absolute")
    {
      font.SetAbsoluteSize(20);
      CHECK(font.Description().SpecifiedSize == 20);
      CHECK(font.Description().ComputedSize == 20);
      CHECK(font.Description().IsAbsoluteSize);
      CHECK(font.Description().KeywordSizeAsIdentifier() == css::KeywordId::Invalid);
    }

    SECTION("A keyword isn't absolute, though the inherited size was")
    {
      font.SetAbsoluteSize(20);
      font.SetSizeKeyword(css::KeywordId::Medium);
      CHECK_FALSE(font.Description().IsAbsoluteSize);
      CHECK(font.Description().SpecifiedSize == 16);
    }

    SECTION("The computed size includes the zoom")
    {
      std::ignore = Style.SetUsedZoom(2);
      font.SetAbsoluteSize(10);
      CHECK(font.Description().SpecifiedSize == 10);
      CHECK(font.Description().ComputedSize == 20);
      CHECK(font.Description().UsedZoomFactor == 2);
    }

    SECTION("The size follows the family, whichever is set first")
    {
      font.SetSizeKeyword(css::KeywordId::Large);
      font.Set(GenericFamily(css::generic_font_family_names::MonospaceFamily()));
      font.Update();
      auto sizeFirst = font.Description().SpecifiedSize;
      font.SetSizeKeyword(css::KeywordId::Large);
      font.Update();
      CHECK(font.Description().SpecifiedSize == sizeFirst);
      CHECK(sizeFirst < 18);

      font.Set(GenericFamily(css::generic_font_family_names::SerifFamily()));
      font.Update();
      CHECK(font.Description().SpecifiedSize == 18);
    }

    SECTION("A relative size goes back to what it was with the family")
    {
      font.SetRelativeSize(32);
      font.Set(GenericFamily(css::generic_font_family_names::MonospaceFamily()));
      font.Update();
      font.Invalidate();
      font.Update();
      CHECK(font.Description().SpecifiedSize == 26);
      font.Set(GenericFamily(css::generic_font_family_names::SerifFamily()));
      font.Update();
      CHECK(font.Description().SpecifiedSize == Catch::Approx(32));
    }
  }
}
