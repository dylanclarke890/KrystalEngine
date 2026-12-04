#include "Krystal.Web/Graphics/TextRuns/ComplexTextController.hpp"
#include "catch2/catch_approx.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web/Graphics/Fonts/Cascade/FontCascade.hpp"
#include "Krystal.Web/Graphics/Fonts/FontDatabase.hpp"
#include "Krystal.Web/Graphics/TextRuns/TextRun.hpp"

namespace krys::web::tests
{
  namespace
  {
    KRYS_NODISCARD FontCascade Cascade(const char8_t *family, Kerning kerning = Kerning::Auto,
                                       TextRenderingMode textRendering = TextRenderingMode::Auto)
    {
      (void)FontDatabase::Singleton().AddFontFile(std::filesystem::path {KRYS_WEB_TESTS_DATA_DIR} / "fonts"
                                                  / "Ahem.ttf");
      FontCascadeDescription description;
      description.Families = {StringAtom {family}};
      description.SetComputedSize(20);
      description.FontKerning = kerning;
      description.RenderingMode = textRendering;
      FontCascade cascade {krys::move(description)};
      cascade.Update();
      return cascade;
    }

    KRYS_NODISCARD TextRun Rtl(utf8_stringview text)
    {
      return TextRun {.Text = text, .Direction = text::TextDirection::RTL};
    }

    // Liberation Sans at 20px: A and V are 1366/2048em, and the pair kerns by -152/2048em.
    constexpr float AdvanceOfA = 13.33984f;
    constexpr float KernedAV = 25.19531f;
  }

  TEST_CASE("ComplexTextController: shaping", "[Graphics][ComplexTextController]")
  {
    auto liberation = Cascade(u8"Liberation Sans");

    SECTION("Fonts have HarfBuzz fonts")
    {
      auto *font = liberation.PrimaryFont()->HarfBuzzFont();
      CHECK(font);
      CHECK(liberation.PrimaryFont()->HarfBuzzFont() == font);
    }

    SECTION("Kerning")
    {
      TextRun run {.Text = u8"AV"};
      ComplexTextController controller {liberation, run};
      CHECK(controller.TotalAdvance().Width() == Catch::Approx(KernedAV));
      // Text is shaped by default (kerning is on), so widths are kerned.
      CHECK(liberation.Width(run) == Catch::Approx(KernedAV));

      // Without kerning, shaping turns kerning off.
      auto noKerning = Cascade(u8"Liberation Sans", Kerning::NoShift);
      ComplexTextController unkerned {noKerning, run};
      CHECK(unkerned.TotalAdvance().Width() == Catch::Approx(2 * AdvanceOfA));

      // Text rendered for speed isn't shaped: the simple path measures it.
      auto fast = Cascade(u8"Liberation Sans", Kerning::Auto, TextRenderingMode::OptimizeSpeed);
      CHECK(fast.Width(run) == Catch::Approx(2 * AdvanceOfA));
    }

    SECTION("Combining characters are composed")
    {
      TextRun run {.Text = u8"e\u0301x"};
      CHECK(liberation.GetCodePath(run) == FontCascade::CodePath::Complex);
      ComplexTextController controller {liberation, run};
      GlyphBuffer buffer;
      controller.Advance(run.Length(), &buffer);
      REQUIRE(buffer.Size() == 2);
      CHECK(buffer.GlyphAt(0) == liberation.PrimaryFont()->GlyphForCharacter(U'\u00E9'));
      CHECK(buffer.UncheckedStringOffsetAt(0) == 0);
      CHECK(buffer.UncheckedStringOffsetAt(1) == 3);

      float before = 0;
      float after = 0;
      auto acute = liberation.WidthOfTextRange(run, 0, 3, before, after);
      CHECK(acute == Catch::Approx(liberation.Width(u8"\u00E9")));
      CHECK(before == 0);
      CHECK(after == Catch::Approx(10.f));

      // Positions inside the cluster go to its edges.
      CHECK(liberation.OffsetForPosition(run, 5, false) == 0);
      CHECK(liberation.OffsetForPosition(run, 8, true) == 3);
      CHECK(liberation.OffsetForPosition(run, 1'000, true) == 4);
    }

    SECTION("RTL text")
    {
      // Hebrew shin, lamed, vav, final mem.
      auto run = Rtl(u8"\u05E9\u05DC\u05D5\u05DD");
      ComplexTextController controller {liberation, run};
      auto total = controller.TotalAdvance().Width();
      CHECK(total == Catch::Approx(43.95508f));

      // Glyphs are emitted in string order.
      GlyphBuffer buffer;
      controller.Advance(run.Length(), &buffer);
      REQUIRE(buffer.Size() == 4);
      CHECK(buffer.UncheckedStringOffsetAt(0) == 0);
      CHECK(buffer.UncheckedStringOffsetAt(3) == 6);

      // The run starts on the right.
      CHECK(liberation.OffsetForPosition(run, 1, true) == 8);
      CHECK(liberation.OffsetForPosition(run, total - 1, true) == 0);

      auto rects = liberation.CharacterSelectionRectsForText(run, LayoutRect {0, 0, 0, 20}, 0, 2);
      REQUIRE(rects.size() == 2);
      auto shin =
        liberation.PrimaryFont()->WidthForGlyph(liberation.PrimaryFont()->GlyphForCharacter(U'\u05E9'));
      CHECK(rects[0].X().ToFloat() == Catch::Approx(total - shin).margin(0.02f));
      CHECK(rects[0].Width() == LayoutUnit::FromFloatCeil(shin));
      // The second byte of shin adds nothing.
      CHECK(rects[1].Width() == 0);

      auto advances = ComplexTextController::GlyphAdvancesForTextRun(liberation, run);
      REQUIRE(advances.size() == 8);
      CHECK(advances[0] == Catch::Approx(shin));
      CHECK(advances[1] == 0);
      CHECK(advances[0] + advances[2] + advances[4] + advances[6] == Catch::Approx(total));
    }

    SECTION("Arabic falls back to the bundled Arabic face and joins")
    {
      // Seen, lam, alef, meem.
      auto run = Rtl(u8"سلام");
      ComplexTextController controller {liberation, run};
      GlyphBuffer buffer;
      HashSet<RefPtr<const Font>> fallbackFonts;
      controller.Advance(run.Length(), &buffer, GlyphIterationStyle::IncludePartialGlyphs, &fallbackFonts);
      REQUIRE(fallbackFonts.size() == 1);
      auto &arabic = **fallbackFonts.begin();
      CHECK(arabic.Instance().Face.get() == &FontDatabase::Singleton().BundledArabicFace());

      // One glyph a letter (the font draws lam-alef as two joined glyphs), emitted in string order.
      REQUIRE(buffer.Size() == 4);
      CHECK(buffer.UncheckedStringOffsetAt(0) == 0);
      CHECK(buffer.UncheckedStringOffsetAt(1) == 2);
      CHECK(buffer.UncheckedStringOffsetAt(2) == 4);
      CHECK(buffer.UncheckedStringOffsetAt(3) == 6);
      // Seen is initial, lam medial and alef final; alef doesn't join to what follows it, so meem is
      // isolated.
      CHECK(buffer.GlyphAt(0) != arabic.GlyphForCharacter(U'س'));
      CHECK(buffer.GlyphAt(1) != arabic.GlyphForCharacter(U'ل'));
      CHECK(buffer.GlyphAt(2) != arabic.GlyphForCharacter(U'ا'));
      CHECK(buffer.GlyphAt(3) == arabic.GlyphForCharacter(U'م'));

      // Marks don't advance: beh with fatha is as wide as beh.
      auto beh = Rtl(u8"ب");
      auto behWithFatha = Rtl(u8"بَ");
      CHECK(liberation.Width(behWithFatha) == Catch::Approx(liberation.Width(beh)));

      // Arabic-Indic digits come from the Arabic face too.
      CHECK(liberation.Width(Rtl(u8"٣")) > 0);
      auto font = liberation.FontForCombiningCharacterSequence(u8"٣");
      REQUIRE(font);
      CHECK(font->Instance().Face.get() == &FontDatabase::Singleton().BundledArabicFace());
    }

    SECTION("Marks don't advance")
    {
      // Shin with qamats, then lamed.
      auto run = Rtl(u8"\u05E9\u05B8\u05DC");
      CHECK(liberation.GetCodePath(run) == FontCascade::CodePath::Complex);
      ComplexTextController controller {liberation, run};
      auto &font = *liberation.PrimaryFont();
      CHECK(controller.TotalAdvance().Width()
            == Catch::Approx(font.WidthForGlyph(font.GlyphForCharacter(U'\u05E9'))
                             + font.WidthForGlyph(font.GlyphForCharacter(U'\u05DC'))));
    }

    SECTION("Clusters a family lacks fall back as a whole")
    {
      auto ahem = Cascade(u8"Ahem");
      TextRun run {.Text = u8"a\u0301"};
      HashSet<RefPtr<const Font>> fallbackFonts;
      // Shaped widths don't report their fallback fonts; advancing through the glyphs does.
      (void)ahem.Width(run, &fallbackFonts);
      CHECK(fallbackFonts.empty());
      ComplexTextController controller {ahem, run};
      controller.Advance(run.Length(), nullptr, GlyphIterationStyle::IncludePartialGlyphs, &fallbackFonts);
      REQUIRE(fallbackFonts.size() == 1);
      CHECK((*fallbackFonts.begin())->Instance().Face == &FontDatabase::Singleton().BundledFace());
      auto font = ahem.FontForCombiningCharacterSequence(u8"a\u0301");
      REQUIRE(font);
      CHECK(font->Instance().Face.get() == &FontDatabase::Singleton().BundledFace());
      // A single character keeps the family's font.
      CHECK(ahem.FontForCombiningCharacterSequence(u8"a").get() == ahem.PrimaryFont().get());
    }

    SECTION("Synthesised small caps shape capitals of any UTF-8 length")
    {
      auto smallCaps = liberation;
      smallCaps.MutableFontDescription().Variants.Caps = FontVariantCaps::Small;
      smallCaps.Update();

      // Dotless i (2 bytes) capitalises to I (1 byte), and turned a (2 bytes) to turned A (3 bytes).
      TextRun run {.Text = u8"\u0131x\u0250"};
      ComplexTextController controller {smallCaps, run};
      GlyphBuffer buffer;
      controller.Advance(run.Length(), &buffer);
      REQUIRE(buffer.Size() == 3);
      auto &primary = *smallCaps.PrimaryFont();
      CHECK(buffer.GlyphAt(0) == primary.GlyphForCharacter(U'I'));
      CHECK(buffer.GlyphAt(1) == primary.GlyphForCharacter(U'X'));
      CHECK(buffer.GlyphAt(2) == primary.GlyphForCharacter(U'\u2C6F'));
      CHECK(buffer.UncheckedStringOffsetAt(0) == 0);
      CHECK(buffer.UncheckedStringOffsetAt(1) == 2);
      CHECK(buffer.UncheckedStringOffsetAt(2) == 3);
      CHECK(controller.TotalAdvance().Width() < liberation.Width(TextRun {.Text = u8"IX\u2C6F"}));
    }

    SECTION("Glyph bounds")
    {
      auto ahem = Cascade(u8"Ahem");
      auto [ascent, descent] =
        ComplexTextController::EnclosingGlyphBoundsForTextRun(ahem, TextRun {.Text = u8"ab"});
      CHECK(ascent == Catch::Approx(-16.f));
      CHECK(descent == Catch::Approx(4.f));

      GlyphOverflow overflow;
      overflow.ComputeBounds = true;
      CHECK(ahem.Width(TextRun {.Text = u8"ab"}, nullptr, &overflow) == 40);
      CHECK(overflow.Top.ToFloat() == Catch::Approx(16.f).margin(0.02f));
      CHECK(overflow.Left == 0);
      CHECK(overflow.Right == 0);
    }
  }

  TEST_CASE("ComplexTextController: given runs", "[Graphics][ComplexTextController]")
  {
    auto liberation = Cascade(u8"Liberation Sans");
    auto &font = *liberation.PrimaryFont();

    // One glyph (a ligature, say) for two two-byte characters.
    utf8_stringview text = u8"\u00E9\u00E9";
    TextRun run {.Text = text};
    Array<SizeF, 1> advances {SizeF {10, 0}};
    Array<PointF, 1> origins {PointF {}};
    Array<text::Glyph, 1> glyphs {1};
    Array<uint32, 1> indices {0};
    List<Ref<ComplexTextController::ComplexTextRun>> runs;
    runs.push_back(ComplexTextController::ComplexTextRun::Create(advances, origins, glyphs, indices, SizeF {},
                                                                 font, text, 0, 0, 4, true));
    ComplexTextController controller {liberation, run, runs};
    CHECK(controller.TotalAdvance().Width() == Catch::Approx(10.f));

    SECTION("A ligature's advance is divided between its characters")
    {
      controller.Advance(1);
      CHECK(controller.RunWidthSoFar() == Catch::Approx(5.f));
      controller.Advance(2);
      CHECK(controller.RunWidthSoFar() == Catch::Approx(5.f));
      controller.Advance(3);
      CHECK(controller.RunWidthSoFar() == Catch::Approx(10.f));
      controller.Advance(4);
      CHECK(controller.RunWidthSoFar() == Catch::Approx(10.f));
      // Going back starts again.
      controller.Advance(1, nullptr, GlyphIterationStyle::ByWholeGlyphs);
      CHECK(controller.RunWidthSoFar() == Catch::Approx(10.f));
    }

    SECTION("Positions inside a ligature")
    {
      CHECK(controller.OffsetForPosition(2, false) == 0);
      CHECK(controller.OffsetForPosition(7, false) == 2);
      CHECK(controller.OffsetForPosition(7, true) == 2);
      CHECK(controller.OffsetForPosition(9, true) == 4);
      CHECK(controller.OffsetForPosition(-1, true) == 0);
    }
  }
}
