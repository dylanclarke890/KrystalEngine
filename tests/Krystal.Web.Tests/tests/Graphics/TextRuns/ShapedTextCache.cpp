#include "Krystal.Web/Graphics/TextRuns/ShapedTextCache.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/BoxLayout/LayoutTestUtils.hpp"
#include "Krystal.Web/Graphics/DisplayLists/DisplayList.hpp"
#include "Krystal.Web/Graphics/DisplayLists/DisplayListRecorder.hpp"
#include "Krystal.Web/Graphics/Fonts/Cascade/FontCascade.hpp"
#include "Krystal.Web/Graphics/Fonts/Font.hpp"
#include "Krystal.Web/Graphics/TextRuns/GlyphBuffer.hpp"
#include "Krystal.Web/Graphics/TextRuns/GlyphRun.hpp"

namespace krys::web::tests
{
  namespace
  {
    KRYS_NODISCARD FontCascade CachedTextFont(float letterSpacing = 0)
    {
      layout::tests::RegisterAhem();
      FontCascadeDescription description;
      description.Families = {StringAtom {u8"Ahem"}};
      description.SetComputedSize(16);
      FontCascade font {krys::move(description)};
      font.SetLetterSpacing(letterSpacing);
      font.Update();
      return font;
    }

    /// @brief The glyphs that @p run is drawn with in @p font.
    KRYS_NODISCARD Ref<const GlyphRun> DrawnGlyphs(const FontCascade &font, const TextRun &run,
                                                   PointF point = {0, 20})
    {
      DisplayListRecorder recorder({500, 50});
      (void)static_cast<GraphicsContext &>(recorder).DrawText(font, run, point);
      const auto list = recorder.TakeDisplayList();
      REQUIRE(list->Items().size() == 1u);
      const auto &item = std::get<display_list::DrawGlyphs>(list->Items()[0]);
      CHECK(item.LocalAnchor() == point);
      return ShareRef(item.Run());
    }
  }

  TEST_CASE("ShapedTextCache: text that's drawn again shares its glyphs", "[Graphics][Fonts]")
  {
    const auto font = CachedTextFont();
    const auto glyphs = DrawnGlyphs(font, {.Text = u8"shaped once"});
    CHECK(glyphs->Glyphs().size() == 11u);
    CHECK(DrawnGlyphs(font, {.Text = u8"shaped once"}, {30, 5}).get() == glyphs.get());
    // Where it is only matters to tabs.
    CHECK(DrawnGlyphs(font, {.Text = u8"shaped once", .XPos = 7}).get() == glyphs.get());

    CHECK(DrawnGlyphs(font, {.Text = u8"shaped 0nce"}).get() != glyphs.get());
    CHECK(DrawnGlyphs(font, {.Text = u8"shaped once", .Expansion = 10}).get() != glyphs.get());

    // The fonts are the same, but not how far apart the letters are.
    const auto spaced = CachedTextFont(3);
    const auto spacedGlyphs = DrawnGlyphs(spaced, {.Text = u8"shaped once"});
    CHECK(spacedGlyphs.get() != glyphs.get());
    CHECK(spacedGlyphs->Advances()[0].Width() == glyphs->Advances()[0].Width() + 3);
  }

  TEST_CASE("ShapedTextCache: keeps what was drawn last", "[Graphics][Fonts]")
  {
    const auto font = CachedTextFont();
    const auto primary = font.PrimaryFont();
    auto glyphs = GlyphBuffer {};
    constexpr size_t Count = 1'024;
    for (uint32 index = 0; index < Count; ++index)
    {
      glyphs.Add(1, *primary, 16.f, index);
    }
    glyphs.Flatten();

    const auto keyOf = [](utf8_stringview text)
    {
      return ShapedTextCache::Key {{.Text = text}, 0, static_cast<uint32>(text.size()), 0, 0};
    };
    auto cache = ShapedTextCache {};
    CHECK(cache.Find(keyOf(u8"a")) == nullptr);
    CHECK(cache.Add(keyOf(u8"a"), glyphs).Runs.size() == 1u);
    for (const auto *text : {u8"b", u8"c", u8"d", u8"e", u8"f", u8"g"})
    {
      (void)cache.Add(keyOf(text), glyphs);
      // It's drawn again each time.
      CHECK(cache.Find(keyOf(u8"a")) != nullptr);
    }
    for (const auto *text : {u8"h", u8"i", u8"j"})
    {
      (void)cache.Add(keyOf(text), glyphs);
    }
    CHECK(cache.Find(keyOf(u8"b")) == nullptr);
    CHECK(cache.Find(keyOf(u8"j")) != nullptr);
  }

  TEST_CASE("GlyphRun: the ink's bounds are around all of the glyphs", "[Graphics][Fonts]")
  {
    const auto font = CachedTextFont();
    const auto glyphs = DrawnGlyphs(font, {.Text = u8"XX"});
    // Ahem's X fills its em, a fifth of which is under the baseline.
    const auto &bounds = glyphs->InkBounds();
    CHECK(bounds.Width() >= 31.f);
    CHECK(bounds.Width() <= 33.f);
    CHECK(bounds.Y() < -12.f);
    CHECK(bounds.MaxY() > 3.f);
  }
}
