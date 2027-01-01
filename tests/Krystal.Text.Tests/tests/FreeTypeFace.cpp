#include "Krystal.Text/FreeTypeFace.hpp"
#include "catch2/catch_approx.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Core/Move.hpp"
#include "Krystal.Paint/Path.hpp"
#include <cstring>
#include <filesystem>
#include <freetype/freetype.h>
#include <fstream>
#include <hb.h>
#include <iterator>

namespace krys::text::tests
{
  namespace
  {
    KRYS_NODISCARD Ref<FontFileData> LiberationSans()
    {
      std::ifstream file(std::filesystem::path {KRYS_TEXT_TESTS_FONTS_DIR} / "LiberationSans-Regular.ttf",
                         std::ios::binary);
      REQUIRE(file);
      const List<char> bytes {std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
      List<byte> data(bytes.size());
      std::memcpy(data.data(), bytes.data(), bytes.size());
      return FontFileData::Create(krys::move(data));
    }

    constexpr uint32 Tag(char a, char b, char c, char d) noexcept
    {
      return (static_cast<uint32>(a) << 24) | (static_cast<uint32>(b) << 16) | (static_cast<uint32>(c) << 8)
             | static_cast<uint32>(d);
    }
  }

  TEST_CASE("FreeTypeFace: opens a face", "[Text]")
  {
    auto data = LiberationSans();
    CHECK(FreeTypeFace::FaceCount(*data) == 1u);
    auto face = FreeTypeFace::Create(data, 0);
    REQUIRE(face);

    CHECK(face->FamilyName() == u8"Liberation Sans");
    CHECK(face->StyleName() == u8"Regular");
    CHECK(face->PostScriptName() == u8"LiberationSans");
    CHECK(face->Style() == FaceStyle {.Weight = 400.f, .Width = 100.f, .Italic = false});
    CHECK_FALSE(face->IsFixedPitch());
    CHECK(face->UnitsPerEm() == 2'048u);
    REQUIRE(face->Face() != nullptr);
    // No size is set: users measure in font units or make sizes of their own.
    CHECK((face->Face()->size == nullptr || face->Face()->size->metrics.x_ppem == 0u));
  }

  TEST_CASE("FreeTypeFace: maps characters to glyphs", "[Text]")
  {
    auto face = FreeTypeFace::Create(LiberationSans(), 0);
    REQUIRE(face);
    const text::Glyph a = face->GlyphIndex(U'A');
    CHECK(a != 0u);
    CHECK(face->GlyphIndex(U'B') != 0u);
    CHECK(face->GlyphIndex(U'B') != a);
    // Liberation Sans has no Arabic, and no variant of A.
    CHECK(face->GlyphIndex(U'ب') == 0u);
    CHECK(face->GlyphIndex(U'A', U'️') == 0u);
  }

  TEST_CASE("FreeTypeFace: reads tables and makes a HarfBuzz face", "[Text]")
  {
    auto face = FreeTypeFace::Create(LiberationSans(), 0);
    REQUIRE(face);
    auto head = face->OpenTypeTable(Tag('h', 'e', 'a', 'd'));
    REQUIRE(head);
    CHECK(head->size() == 54u);
    CHECK(face->OpenTypeTable(Tag('O', 'S', '/', '2')));
    CHECK_FALSE(face->OpenTypeTable(Tag('x', 'x', 'x', 'x')));

    auto *harfBuzz = face->HarfBuzzFace();
    REQUIRE(harfBuzz != nullptr);
    CHECK(face->HarfBuzzFace() == harfBuzz);
    CHECK(hb_face_get_glyph_count(harfBuzz) == static_cast<unsigned>(face->Face()->num_glyphs));
    CHECK(hb_face_get_upem(harfBuzz) == face->UnitsPerEm());
  }

  TEST_CASE("FreeTypeFace: refuses what isn't a font", "[Text]")
  {
    auto data = FontFileData::Create(List<byte>(16, byte {0}));
    CHECK(FreeTypeFace::FaceCount(*data) == 0u);
    CHECK_FALSE(FreeTypeFace::Create(data, 0));
    CHECK_FALSE(FreeTypeFace::Create(LiberationSans(), 1));
  }

  TEST_CASE("FreeTypeFace: measures and outlines glyphs", "[Text]")
  {
    auto face = FreeTypeFace::Create(LiberationSans(), 0);
    REQUIRE(face);
    const auto h = face->GlyphIndex(U'H');

    // Metrics are in font units: the ascent above the baseline and the descent below it, both positive.
    const auto metrics = face->Metrics();
    CHECK(metrics.Ascent > 0.f);
    CHECK(metrics.Descent > 0.f);
    CHECK(metrics.UnderlinePosition < 0.f);
    CHECK(metrics.UnderlineThickness > 0.f);
    REQUIRE(metrics.CapHeight);
    CHECK(*metrics.CapHeight > 0.f);

    // H sits on the baseline (y pointing up) and reaches the cap height.
    const auto bounds = face->GlyphBounds(h);
    REQUIRE(bounds);
    CHECK(bounds->Y() == *metrics.CapHeight);
    const auto advance = face->GlyphAdvance(h, GlyphOrientation::Horizontal);
    REQUIRE(advance);
    CHECK(*advance > bounds->Width());

    // The outline is in pixels with y pointing down: H's top is the cap height above the baseline.
    const float size = static_cast<float>(face->UnitsPerEm());
    const auto outline = face->GlyphOutline(h, size, {});
    const auto box = outline.FastBoundingRect();
    CHECK(box.Y() == -*metrics.CapHeight);
    CHECK(box.MaxY() == 0.f);

    // A synthetic oblique slants it right by a quarter of the height; a synthetic bold thickens it.
    const auto oblique = face->GlyphOutline(h, size, {.Oblique = true}).FastBoundingRect();
    CHECK(oblique.MaxX() - box.MaxX() == *metrics.CapHeight * SyntheticStyle::ObliqueSlant);
    const auto bold = face->GlyphOutline(h, size, {.Bold = true}).FastBoundingRect();
    CHECK(bold.Width() > box.Width());

    CHECK(face->GlyphOutline(face->GlyphIndex(U' '), size, {}).IsEmpty());

    // Bounds measure the synthetic styles too, as the outline has them.
    const auto obliqueBounds = face->GlyphBounds(h, {.Oblique = true});
    REQUIRE(obliqueBounds);
    CHECK(obliqueBounds->Width() - bounds->Width()
          == Catch::Approx(*metrics.CapHeight * SyntheticStyle::ObliqueSlant).margin(1.0));
    const auto boldBounds = face->GlyphBounds(h, {.Bold = true});
    REQUIRE(boldBounds);
    CHECK(boldBounds->Width() > bounds->Width());
    CHECK(boldBounds->Y() > bounds->Y());

    // On a line running down, in a font without metrics of its own for that, a glyph is in the middle of its
    // advance both ways.
    const auto down = face->GlyphAdvance(h, GlyphOrientation::Vertical);
    REQUIRE(down);
    const auto origin = face->VerticalOrigin(h);
    REQUIRE(origin);
    CHECK(origin->X() == Catch::Approx(*advance / 2).margin(1.0));
    CHECK(origin->Y() - bounds->Y() == Catch::Approx((*down - bounds->Height()) / 2).margin(1.0));
  }
}
