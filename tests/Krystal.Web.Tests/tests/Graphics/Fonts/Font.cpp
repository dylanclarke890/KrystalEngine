#include "Krystal.Web/Graphics/Fonts/Font.hpp"
#include "catch2/catch_approx.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web/Graphics/Fonts/FontDatabase.hpp"
#include "Krystal.Web/Graphics/Fonts/FontDescription.hpp"

namespace krys::web::tests
{
  namespace
  {
    KRYS_NODISCARD text::FreeTypeFace &AhemFace()
    {
      auto &database = FontDatabase::Singleton();
      (void)database.AddFontFile(std::filesystem::path {KRYS_WEB_TESTS_DATA_DIR} / "fonts" / "Ahem.ttf");
      auto faces = database.FacesInFamily(u8"Ahem");
      REQUIRE(faces.size() == 1u);
      return *faces.front();
    }

    KRYS_NODISCARD Ref<Font> CreateFont(text::FreeTypeFace &face, float size, bool syntheticBold = false,
                                        bool syntheticOblique = false)
    {
      return Font::Create(FontInstance {.Face = ShareRef(face),
                                        .Size = size,
                                        .Synthetic = {.Bold = syntheticBold, .Oblique = syntheticOblique}});
    }
  }

  TEST_CASE("Font: metrics", "[Graphics][Font]")
  {
    SECTION("Ahem")
    {
      auto font = CreateFont(AhemFace(), 16);
      auto &metrics = font->Metrics();
      CHECK(metrics.UnitsPerEm == 1'000u);
      CHECK(metrics.Ascent == Catch::Approx(12.8f));
      CHECK(metrics.Descent == Catch::Approx(3.2f));
      CHECK(metrics.LineGap == 0);
      CHECK(metrics.LineSpacing == 16);
      CHECK(*metrics.XHeight == Catch::Approx(12.8f));
      CHECK(*metrics.CapHeight == Catch::Approx(12.8f));
      CHECK(*metrics.ZeroWidth == 16);
      // Ahem's water ideogram is 1em wide.
      CHECK(*metrics.IdeogramWidth == 16);
      CHECK(*metrics.UnderlinePosition == Catch::Approx(2.128f));
      CHECK(*metrics.UnderlineThickness == Catch::Approx(0.32f));
      CHECK(font->SizePerUnit() == Catch::Approx(0.016f));
      CHECK(font->AvgCharWidth() == 16);
      CHECK(font->MaxCharWidth() == 16);
    }

    SECTION("Liberation Sans")
    {
      auto font = CreateFont(FontDatabase::Singleton().BundledFace(), 16);
      auto &metrics = font->Metrics();
      CHECK(metrics.UnitsPerEm == 2'048u);
      CHECK(metrics.Ascent == Catch::Approx(14.484375f));
      CHECK(metrics.Descent == Catch::Approx(3.390625f));
      CHECK(metrics.LineGap == Catch::Approx(0.5234375f));
      CHECK(metrics.LineSpacing == 18);
      CHECK(*metrics.XHeight == Catch::Approx(8.453125f));
      CHECK(*metrics.CapHeight == Catch::Approx(11.0078125f));
      CHECK(*metrics.ZeroWidth == Catch::Approx(8.8984375f));
      CHECK(font->SpaceWidth() == Catch::Approx(4.4453125f));
      CHECK_FALSE(font->IsFixedPitch());
    }
  }

  TEST_CASE("Font: glyphs", "[Graphics][Font]")
  {
    auto font = CreateFont(AhemFace(), 16);

    auto data = font->GlyphDataForCharacter(U'a');
    CHECK(data.Glyph == 67);
    CHECK(data.Font.get() == font.get());
    CHECK(data.IsValid());
    CHECK(font->GlyphForCharacter(U'X') == 58);
    CHECK(font->WidthForGlyph(58) == 16);

    // Spaces share the space glyph; ZERO WIDTH SPACE has its own, with no width.
    CHECK(font->SpaceGlyph() == 3);
    CHECK(font->GlyphForCharacter(U'\t') == 3);
    CHECK(font->GlyphForCharacter(U'\u00A0') == 3);
    CHECK(font->IsZeroWidthSpaceGlyph(253));
    CHECK(font->WidthForGlyph(253) == 0);

    // Default ignorable and control characters the font lacks use ZERO WIDTH SPACE; those it has keep theirs.
    CHECK(font->GlyphForCharacter(U'\u0001') == 253);
    CHECK(font->GlyphForCharacter(U'\u200D') == 256);

    // Characters the font lacks have no glyph.
    CHECK(font->GlyphForCharacter(U'\u0628') == 0);
    CHECK_FALSE(font->GlyphDataForCharacter(U'\u0628').IsValid());
    CHECK_FALSE(font->GetGlyphPage(GlyphPage::PageNumberForCodePoint(U'\u0628')));
    REQUIRE(font->GetGlyphPage(GlyphPage::PageNumberForCodePoint(U'a')));
    CHECK(&font->GetGlyphPage(GlyphPage::PageNumberForCodePoint(U'a'))->GetFont() == font.get());

    // The ink of an Ahem glyph is its em square, from the ascent above the baseline.
    auto bounds = font->BoundsForGlyph(58);
    CHECK(bounds.X() == 0);
    CHECK(bounds.Y() == Catch::Approx(-12.8f));
    CHECK(bounds.Width() == 16);
    CHECK(bounds.Height() == 16);
    CHECK(font->BoundsForGlyph(253) == RectF());
  }

  TEST_CASE("Font: code point support", "[Graphics][Font]")
  {
    auto font = CreateFont(AhemFace(), 16);
    CHECK(font->SupportsCodePoint(U'a'));
    CHECK_FALSE(font->SupportsCodePoint(U'\u0628'));
    // Support for format characters is the font's own, not the ZERO WIDTH SPACE replacement.
    CHECK(font->SupportsCodePoint(U'\u200D'));
    CHECK_FALSE(font->SupportsCodePoint(U'\u0001'));
    CHECK(font->SupportsCodePoint(U'\u00A0') == font->FaceSupportsCodePoint(U'\u00A0'));
    CHECK(font->CanRenderCombiningCharacterSequence(u8"ab"));
    CHECK_FALSE(font->CanRenderCombiningCharacterSequence(u8"a\u0628"));
    // A variation sequence falls back to its characters.
    CHECK(font->CanRenderCombiningCharacterSequence(u8"a\uFE0F") == font->SupportsCodePoint(U'\uFE0F'));
  }

  TEST_CASE("Font: synthesis and derived fonts", "[Graphics][Font]")
  {
    SECTION("Synthetic bold keeps the glyphs' advances")
    {
      auto font = CreateFont(AhemFace(), 16, true);
      CHECK(font->Instance().Synthetic.Bold);
      CHECK(font->WidthForGlyph(58) == 16);
      CHECK(font->SpaceWidth() == 16);
      // Its ink is thickened by a 24th of the em, as it's drawn: FreeType keeps its left edge and widens it
      // right.
      const auto bounds = font->BoundsForGlyph(58);
      CHECK(bounds.Width() == Catch::Approx(16.f + 16.f / 24.f).margin(0.05));
      CHECK(bounds.X() == 0.f);
    }

    SECTION("Synthetic oblique slants the ink")
    {
      auto font = CreateFont(AhemFace(), 16, false, true);
      auto bounds = font->BoundsForGlyph(58);
      // Leaning right by a quarter of its height, as it's drawn.
      CHECK(bounds.Width() == Catch::Approx(20.f));
      CHECK(font->WidthForGlyph(58) == 16);
    }

    SECTION("Vertical fonts' glyphs are upright on lines running down")
    {
      auto font = Font::Create(
        FontInstance {.Face = ShareRef(AhemFace()), .Size = 20, .Orientation = FontOrientation::Vertical});
      // In the middle of its ascent and descent, 16px and 4px, whichever way the line runs.
      CHECK(font->UprightGlyphOrigin(58) == PointF(-4, 16));
      CHECK(font->BoundsForGlyph(58) == RectF(0, -16, 20, 20));
      CHECK(font->WidthForGlyph(58) == 20.f);
      // One that's a bar under the baseline is halfway along its advance.
      const auto bar = AhemFace().GlyphIndex(U'p');
      CHECK(font->UprightGlyphOrigin(bar) == PointF(-4, 8));
      CHECK(font->BoundsForGlyph(bar) == RectF(8, -16, 4, 20));
      CHECK(font->Metrics().XHeight == CreateFont(AhemFace(), 20)->Metrics().XHeight);
    }

    SECTION("Derived fonts")
    {
      auto font = CreateFont(AhemFace(), 20);
      FontDescription description;
      auto *smallCaps = font->SmallCapsFont(description);
      REQUIRE(smallCaps);
      CHECK(smallCaps->Instance().Size == Catch::Approx(14.f));
      CHECK(smallCaps->WidthForGlyph(58) == Catch::Approx(14.f));
      CHECK(font->SmallCapsFont(description) == smallCaps);
      CHECK(font->EmphasisMarkFont(description)->Instance().Size == 10);
      CHECK(font->VariantFont(description, SmallCapsVariant) == smallCaps);
      CHECK(font->InvisibleFont().GetVisibility() == FontVisibility::Invisible);
      CHECK(font->InvisibleFont().IsInterstitial());
      CHECK(font->UprightOrientationFont().IsTextOrientationFallback());
      CHECK(font->VerticalRightOrientationFont().Instance().Orientation == FontOrientation::Horizontal);
      CHECK(&font->BrokenIdeographFont() != font.get());
      CHECK_FALSE(font->HalfWidthFont());
      CHECK_FALSE(font->VariantCapsSupportedForSynthesis(FontVariantCaps::Small));
      CHECK(font->VariantCapsSupportedForSynthesis(FontVariantCaps::Normal));
    }

    SECTION("Font instance")
    {
      const FontInstance data {.Face = ShareRef(AhemFace()), .Size = 16};
      CHECK(data == FontInstance {.Face = ShareRef(AhemFace()), .Size = 16});
      CHECK(data.Hash() == FontInstance {.Face = ShareRef(AhemFace()), .Size = 16}.Hash());
      CHECK_FALSE(data == FontInstance {.Face = ShareRef(AhemFace()), .Size = 12});
      auto vertical = data;
      vertical.Orientation = FontOrientation::Vertical;
      CHECK_FALSE(data == vertical);
      CHECK(FontInstance {.Face = ShareRef(AhemFace()), .Size = 16, .Synthetic = {.Bold = true}}.Description()
            == u8"Ahem 16px synthetic-bold");
      CHECK(data.FamilyName() == u8"Ahem");
      CHECK(data.Description() == u8"Ahem 16px");
      CHECK_FALSE(FontInstance {}.Face);
      CHECK(Font::Create(data)->Description() == u8"Ahem 16px");
    }
  }

  TEST_CASE("Font: glyph paths", "[Graphics][Font]")
  {
    auto font = CreateFont(AhemFace(), 16);
    auto glyph = font->GlyphForCharacter(U'X');

    // Ahem's glyphs are squares on the em box: 0.8em above the baseline and 0.2em below.
    auto path = font->PathForGlyph(glyph);
    REQUIRE_FALSE(path.IsEmpty());
    auto bounds = path.BoundingRect();
    CHECK(bounds.X() == Catch::Approx(0.f));
    CHECK(bounds.Y() == Catch::Approx(-12.8f));
    CHECK(bounds.Width() == Catch::Approx(16.f));
    CHECK(bounds.Height() == Catch::Approx(16.f));

    // Cached, and the same path again.
    CHECK(font->PathForGlyph(glyph).BoundingRect() == bounds);

    // Synthetic oblique slants the outline to the right as it rises.
    auto oblique = CreateFont(AhemFace(), 16, false, true)->PathForGlyph(glyph).BoundingRect();
    CHECK(oblique.Width() > 16.f);
    CHECK(oblique.Height() == Catch::Approx(16.f));

    // Synthetic bold makes it larger all round.
    auto bold = CreateFont(AhemFace(), 16, true)->PathForGlyph(glyph).BoundingRect();
    CHECK(bold.Width() > 16.f);
    CHECK(bold.Height() > 16.f);

    // A space has no outline.
    CHECK(font->PathForGlyph(font->GlyphForCharacter(U' ')).IsEmpty());
  }
}
