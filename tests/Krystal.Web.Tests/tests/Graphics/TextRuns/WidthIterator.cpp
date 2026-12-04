#include "Krystal.Web/Graphics/TextRuns/WidthIterator.hpp"
#include "catch2/catch_approx.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web/Graphics/Fonts/Cascade/FontCascade.hpp"
#include "Krystal.Web/Graphics/Fonts/FontDatabase.hpp"
#include "Krystal.Web/Graphics/TextRuns/GlyphBuffer.hpp"
#include "Krystal.Web/Graphics/TextRuns/TextRun.hpp"
#include "Krystal.Web/Graphics/TextRuns/WidthCache.hpp"

namespace krys::web::tests
{
  namespace
  {
    KRYS_NODISCARD FontCascade WidthAhem()
    {
      (void)FontDatabase::Singleton().AddFontFile(std::filesystem::path {KRYS_WEB_TESTS_DATA_DIR} / "fonts"
                                                  / "Ahem.ttf");
      FontCascadeDescription description;
      description.Families = {StringAtom {u8"Ahem"}};
      description.SetComputedSize(16);
      FontCascade cascade {krys::move(description)};
      cascade.Update();
      return cascade;
    }
  }

  TEST_CASE("WidthIterator", "[Graphics][WidthIterator]")
  {
    auto cascade = WidthAhem();

    SECTION("Glyphs are added per character, with byte offsets")
    {
      TextRun run {.Text = u8"a\u4E00b"};
      WidthIterator it {cascade, run};
      GlyphBuffer buffer;
      it.Advance(1, buffer);
      CHECK(it.CurrentCharacterIndex() == 1);
      CHECK(it.RunWidthSoFar() == 16);
      // Advancing into a character lays out the whole character.
      it.Advance(2, buffer);
      CHECK(it.CurrentCharacterIndex() == 4);
      it.Advance(run.Length(), buffer);
      it.Finalize(buffer);
      CHECK(it.RunWidthSoFar() == 48);
      REQUIRE(buffer.Size() == 3);
      CHECK(buffer.UncheckedStringOffsetAt(0) == 0);
      CHECK(buffer.UncheckedStringOffsetAt(1) == 1);
      CHECK(buffer.UncheckedStringOffsetAt(2) == 4);
      CHECK(buffer.GlyphAt(0) == cascade.PrimaryFont()->GlyphForCharacter(U'a'));
      CHECK(&buffer.FontAt(0) == cascade.PrimaryFont().get());
    }

    SECTION("Fallback fonts are collected")
    {
      TextRun run {.Text = u8"a\u0416b"};
      HashSet<RefPtr<const Font>> fallbackFonts;
      WidthIterator it {cascade, run, &fallbackFonts};
      GlyphBuffer buffer;
      it.Advance(run.Length(), buffer);
      it.Finalize(buffer);
      REQUIRE(fallbackFonts.size() == 1);
      CHECK((*fallbackFonts.begin())->Instance().Face.get() == &FontDatabase::Singleton().BundledFace());
      CHECK(&buffer.FontAt(1) == fallbackFonts.begin()->get());
    }

    SECTION("Advancing one character at a time")
    {
      TextRun run {.Text = u8"a\u4E00"};
      WidthIterator it {cascade, run};
      GlyphBuffer buffer;
      float width = 0;
      CHECK(it.AdvanceOneCharacter(width, buffer));
      CHECK(width == 16);
      CHECK(it.AdvanceOneCharacter(width, buffer));
      CHECK(width == 16);
      CHECK(it.CurrentCharacterIndex() == 4);
      CHECK_FALSE(it.AdvanceOneCharacter(width, buffer));
    }

    SECTION("Tabs are invisible")
    {
      TextRun run {.Text = u8"a\tb"};
      run.TabSize = TabSize::Spaces(8);
      WidthIterator it {cascade, run};
      GlyphBuffer buffer;
      it.Advance(run.Length(), buffer);
      REQUIRE(buffer.Size() == 3);
      CHECK(buffer.GlyphAt(1) == DeletedGlyph);
      CHECK(buffer.AdvanceAt(1).Width() == 112);
    }

    SECTION("RTL expansion is added before the run")
    {
      // The space is the run's last character, so in RTL its expansion is on the run's left.
      TextRun run {.Text = u8"a ",
                   .Direction = text::TextDirection::RTL,
                   .Expansion = 10,
                   .ExpansionBehavior = ExpansionBehavior {ExpansionBehavior::Behavior::Allow,
                                                           ExpansionBehavior::Behavior::Allow}};
      WidthIterator it {cascade, run};
      GlyphBuffer buffer;
      it.Advance(run.Length(), buffer);
      it.Finalize(buffer);
      CHECK(it.RunWidthSoFar() == 42);
      CHECK(buffer.InitialAdvance().Width() == 10);
    }

    SECTION("Glyph bounds")
    {
      TextRun run {.Text = u8"ab"};
      WidthIterator it {cascade, run, nullptr, true};
      GlyphBuffer buffer;
      it.Advance(run.Length(), buffer);
      CHECK(it.MinGlyphBoundingBoxY() == Catch::Approx(-12.8f));
      CHECK(it.MaxGlyphBoundingBoxY() == Catch::Approx(3.2f));
      CHECK(it.FirstGlyphOverflow() == 0);
      CHECK(it.LastGlyphOverflow() == 0);
    }

    SECTION("Characters that draw nothing are passed over")
    {
      // A zero width space has no glyph, but advancing over it still moves past it (SVG text metrics stop
      // when the index doesn't move).
      TextRun run {.Text = u8"a​b​"};
      WidthIterator it {cascade, run};
      GlyphBuffer buffer;
      it.Advance(1, buffer);
      it.Advance(4, buffer);
      CHECK(it.CurrentCharacterIndex() == 4);
      it.Advance(run.Length(), buffer);
      CHECK(it.CurrentCharacterIndex() == run.Length());
      CHECK(buffer.Size() == 2);
      CHECK(it.RunWidthSoFar() == 32);
    }

    SECTION("text-autospace carries on from one piece of the run to the next")
    {
      auto description = cascade.GetFontDescription();
      description.Autospace = TextAutospace {TextAutospace::Options {TextAutospaceType::Normal}};
      FontCascade autospace {krys::move(description)};
      autospace.Update();
      const float spacing = TextAutospace::TextAutospaceSize(*autospace.PrimaryFont());
      REQUIRE(spacing > 0);

      // The ideograph is spaced from the letter before it, and the letter after it from the ideograph,
      // whether the run's laid out at once or a character at a time.
      TextRun run {.Text = u8"a一b"};
      WidthIterator whole {autospace, run};
      GlyphBuffer wholeBuffer;
      whole.Advance(run.Length(), wholeBuffer);
      CHECK(whole.RunWidthSoFar() == Catch::Approx(48 + 2 * spacing));

      WidthIterator pieces {autospace, run};
      GlyphBuffer piecesBuffer;
      pieces.Advance(1, piecesBuffer);
      pieces.Advance(4, piecesBuffer);
      CHECK(pieces.RunWidthSoFar() == Catch::Approx(32 + spacing));
      pieces.Advance(run.Length(), piecesBuffer);
      CHECK(pieces.RunWidthSoFar() == Catch::Approx(whole.RunWidthSoFar()));
    }

    SECTION("Characters for simplified measuring")
    {
      CHECK(WidthIterator::CharacterCanUseSimplifiedTextMeasuring(U'a'));
      CHECK(WidthIterator::CharacterCanUseSimplifiedTextMeasuring(U'\n'));
      CHECK_FALSE(WidthIterator::CharacterCanUseSimplifiedTextMeasuring(U'\t'));
      CHECK_FALSE(WidthIterator::CharacterCanUseSimplifiedTextMeasuring(text::ZeroWidthJoiner));
      CHECK_FALSE(WidthIterator::CharacterCanUseSimplifiedTextMeasuring(text::HiraganaLetterSmallA));
      CHECK_FALSE(WidthIterator::CharacterCanUseSimplifiedTextMeasuring(U'\u0001'));
    }
  }

  TEST_CASE("WidthCache", "[Graphics][WidthCache]")
  {
    WidthCache cache;

    SECTION("Words are sampled, and hits sample the next words")
    {
      // The cache starts by sampling one word in 21.
      for (int32 i = 0; i < 20; ++i)
      {
        CHECK_FALSE(cache.Add(u8"word", 5));
      }
      auto *entry = cache.Add(u8"word", 5);
      REQUIRE(entry);
      CHECK(*entry == 5);
      for (int32 i = 0; i < 20; ++i)
      {
        CHECK_FALSE(cache.Add(u8"word", 7));
      }
      // A hit returns the cached width, and makes the cache sample every word.
      entry = cache.Add(u8"word", 7);
      REQUIRE(entry);
      CHECK(*entry == 5);
      CHECK(cache.Add(u8"\u4E00", 9));
      CHECK(*cache.Add(u8"\u4E00", 3) == 9);

      cache.Clear();
      CHECK(*cache.Add(u8"word", 7) == 7);
    }

    SECTION("Empty and long words aren't cached")
    {
      CHECK_FALSE(cache.Add(u8"", 1));
      CHECK_FALSE(cache.Add(u8"seventeen letters", 1));
    }

    SECTION("Runs are only cached when the cache helps and the width doesn't depend on context")
    {
      TextRun run {.Text = u8"word"};
      CHECK_FALSE(cache.Add(run, 1, false, false, false, nullptr));
      CHECK_FALSE(cache.Add(run, 1, true, true, false, nullptr));
      GlyphOverflow overflow;
      CHECK_FALSE(cache.Add(run, 1, true, false, false, &overflow));
      TextRun tabs {.Text = u8"word"};
      tabs.TabSize = TabSize::Spaces(8);
      CHECK_FALSE(cache.Add(tabs, 1, true, false, false, nullptr));
      // Once an ideograph is seen, text-spacing runs aren't cached.
      CHECK_FALSE(cache.Add(TextRun {.Text = u8"\u4E00"}, 1, true, false, true, nullptr));
      CHECK_FALSE(cache.Add(run, 1, true, false, true, nullptr));
    }
  }

  TEST_CASE("GlyphBuffer and TextRun", "[Graphics][GlyphBuffer]")
  {
    auto cascade = WidthAhem();
    auto &font = *cascade.PrimaryFont();

    SECTION("Glyph buffers")
    {
      GlyphBuffer buffer;
      CHECK(buffer.IsEmpty());
      buffer.Add(1, font, 10, 0);
      buffer.Add(2, font, 20, 1);
      buffer.Add(3, font, SizeF(30, 0), 2, PointF {1, 2});
      CHECK(buffer.Size() == 3);
      CHECK(buffer.CheckedStringOffsetAt(2, 3) == 2u);
      CHECK_FALSE(buffer.CheckedStringOffsetAt(2, 2));
      CHECK_FALSE(buffer.IsFlattened());

      buffer.Reverse(0, 3);
      CHECK(buffer.GlyphAt(0) == 3);
      CHECK(buffer.GlyphAt(2) == 1);

      buffer.ExpandAdvance(0, 5);
      CHECK(buffer.AdvanceAt(0).Width() == 35);
      buffer.ExpandAdvanceToLogicalRight(1, 1);
      CHECK(buffer.AdvanceAt(1).Width() == 21);

      buffer.Add(4, font, 40, 3);
      buffer.Add(5, font, 50, 4);
      buffer.Remove(1, 2);
      CHECK(buffer.Size() == 3);
      CHECK(buffer.GlyphAt(1) == 4);

      buffer.DeleteGlyphWithoutAffectingSize(2);
      CHECK(buffer.GlyphAt(2) == DeletedGlyph);
      CHECK(buffer.AdvanceAt(2).Width() == 0);

      buffer.ExpandInitialAdvance(4);
      buffer.Flatten();
      CHECK(buffer.IsFlattened());
      // The first glyph's origin moves into the initial advance.
      CHECK(buffer.InitialAdvance().Width() == 5);

      buffer.Shrink(1);
      CHECK(buffer.Size() == 1);
      buffer.Clear();
      CHECK(buffer.IsEmpty());
    }

    SECTION("Text runs")
    {
      TextRun run {.Text = u8"a\u4E00b"};
      CHECK(run.Length() == 5);
      CHECK(run.CharacterAt(1) == U'\u4E00');
      // A continuation byte isn't a character.
      CHECK(run.CharacterAt(2) == text::UnicodeReplacementChar);
      auto sub = run.SubRun(1, 3);
      CHECK(sub.Text == u8"\u4E00");
      CHECK(sub != run);
      sub.Text = run.Text;
      CHECK(sub == run);
      CHECK(run.Ltr());
      run.Direction = text::TextDirection::RTL;
      CHECK(run.Rtl());
      CHECK(run.ExpansionBehavior == ExpansionBehavior::DefaultBehavior());
      CHECK(run.HorizontalGlyphStretch == 1);
      CHECK(run.CharacterScanForCodePath);
      CHECK_FALSE(run.SpacingDisabled);
      run.SpacingDisabled = true;
      CHECK(run.SpacingDisabled);
    }
  }
}
