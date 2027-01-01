#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Strings/CodePointIterator.hpp"
#include "Krystal.Text/TextBreakIterator.hpp"
#include "Krystal.Web/Graphics/Fonts/Cascade/FontCascade.hpp"
#include "Krystal.Web/Graphics/TextRuns/ComplexTextController.hpp"
#include "Krystal.Web/Graphics/TextRuns/WidthCache.hpp"
#include "Krystal.Web/Graphics/TextRuns/WidthIterator.hpp"
#include <algorithm>
#include <cmath>
#include <limits>

namespace krys::web
{
  namespace
  {
    // Families whose fonts give an average character width that can't be trusted, so the width of `0`
    // stands in for it. They're macOS fonts, but the list applies everywhere so text sizes agree.
    constexpr utf8_stringview FamiliesWithBadAverageCharWidth[] = {
      u8"#GungSeo",
      u8"#HeadLineA",
      u8"#PCMyungjo",
      u8"#PilGi",
      u8"American Typewriter",
      u8"Apple Braille",
      u8"Apple LiGothic",
      u8"Apple LiSung",
      u8"Apple Symbols",
      u8"AppleGothic",
      u8"AppleMyungjo",
      u8"Arial Hebrew",
      u8"Chalkboard",
      u8"Cochin",
      u8"Corsiva Hebrew",
      u8"Courier",
      u8"Euphemia UCAS",
      u8"Geneva",
      u8"Gill Sans",
      u8"Hei",
      u8"Helvetica",
      u8"Hoefler Text",
      u8"InaiMathi",
      u8"Kai",
      u8"Lucida Grande",
      u8"Marker Felt",
      u8"Monaco",
      u8"Mshtakan",
      u8"New Peninim MT",
      u8"Osaka",
      u8"Raanana",
      u8"STHeiti",
      u8"Symbol",
      u8"Times",
    };

    /// @brief Sets @p overflow's top and bottom from the glyphs' ink, @p minY above the baseline to @p maxY
    /// below it: the ink itself, or how far it reaches past the font's ascent and descent.
    void ExtendVerticalOverflow(GlyphOverflow &overflow, float minY, float maxY,
                                const FontMetrics &metrics) noexcept
    {
      const float ascent = overflow.ComputeBounds ? 0 : metrics.Ascent;
      const float descent = overflow.ComputeBounds ? 0 : metrics.Descent;
      overflow.Top = LayoutUnit(std::max<double>(overflow.Top, -minY - ascent));
      overflow.Bottom = LayoutUnit(std::max<double>(overflow.Bottom, maxY - descent));
    }
  }

  bool FontCascade::IsShaped(CodePath codePath) const noexcept
  {
    switch (codePath)
    {
      case CodePath::Complex: return true;
      case CodePath::Simple:
      case CodePath::SimpleWithGlyphOverflow:
        // WidthIterator doesn't shape, so text needing anything from shaping is shaped.
        return _fontDescription.Variants.Caps != FontVariantCaps::Normal
               || _fontDescription.Variants.Emoji == FontVariantEmoji::Emoji || EnableKerning()
               || RequiresShaping();
      case CodePath::Auto: break;
    }
    krys_assert(false);
    return false;
  }

  FontCascade::CodePath FontCascade::GetCodePath(const TextRun &run, Maybe<uint32>,
                                                 Maybe<uint32>) const noexcept
  {
    return run.CharacterScanForCodePath ? CharacterRangeCodePath(run.Text) : CodePath::Simple;
  }

#pragma region Widths

  float FontCascade::Width(utf8_stringview text) const noexcept
  {
    return Width(TextRun {.Text = text});
  }

  float FontCascade::Width(const TextRun &run, HashSet<RefPtr<const Font>> *fallbackFonts,
                           GlyphOverflow *glyphOverflow) const noexcept
  {
    if (!run.Length())
    {
      return 0;
    }

    const auto codePath = GetCodePath(run);
    if (codePath != CodePath::Complex)
    {
      // Only the complex path finds fallback fonts, and the simple path skips the overflow unless it's
      // wanted.
      fallbackFonts = nullptr;
      if (codePath != CodePath::SimpleWithGlyphOverflow && glyphOverflow && !glyphOverflow->ComputeBounds)
      {
        glyphOverflow = nullptr;
      }
    }

    float *cached = EnsureFonts().GetWidthCache().Add(
      run, std::numeric_limits<float>::quiet_NaN(), EnableKerning() || RequiresShaping(),
      WordSpacing() || LetterSpacing(), !GetTextAutospace().IsNoAutospace(), glyphOverflow);
    if (cached && !std::isnan(*cached))
    {
      return *cached;
    }

    // A width that used fallback fonts isn't cached, as the fallback fonts aren't.
    HashSet<RefPtr<const Font>> runFallbackFonts;
    auto &usedFallbackFonts = fallbackFonts ? *fallbackFonts : runFallbackFonts;
    const float width = Width(codePath, run, &usedFallbackFonts, glyphOverflow);
    if (cached && usedFallbackFonts.empty())
    {
      *cached = width;
    }
    return width;
  }

  float FontCascade::Width(CodePath codePath, const TextRun &run, HashSet<RefPtr<const Font>> *fallbackFonts,
                           GlyphOverflow *glyphOverflow) const noexcept
  {
    if (IsShaped(codePath))
    {
      ComplexTextController controller(*this, run, true, fallbackFonts);
      if (glyphOverflow)
      {
        ExtendVerticalOverflow(*glyphOverflow, controller.MinGlyphBoundingBoxY(),
                               controller.MaxGlyphBoundingBoxY(), MetricsOfPrimaryFont());
        glyphOverflow->Left = LayoutUnit(std::max<double>(0, -controller.MinGlyphBoundingBoxX()));
        glyphOverflow->Right = LayoutUnit(
          std::max<double>(0, controller.MaxGlyphBoundingBoxX() - controller.TotalAdvance().Width()));
      }
      return controller.TotalAdvance().Width();
    }

    WidthIterator iterator(*this, run, fallbackFonts, glyphOverflow != nullptr);
    GlyphBuffer glyphs;
    iterator.Advance(run.Length(), glyphs);
    iterator.Finalize(glyphs);
    if (glyphOverflow)
    {
      ExtendVerticalOverflow(*glyphOverflow, iterator.MinGlyphBoundingBoxY(), iterator.MaxGlyphBoundingBoxY(),
                             MetricsOfPrimaryFont());
      glyphOverflow->Left = LayoutUnit(iterator.FirstGlyphOverflow());
      glyphOverflow->Right = LayoutUnit(iterator.LastGlyphOverflow());
    }
    return iterator.RunWidthSoFar();
  }

  float FontCascade::WidthForTextUsingSimplifiedMeasuring(utf8_stringview text,
                                                          text::TextDirection direction) const noexcept
  {
    if (text.empty())
    {
      return 0;
    }
    krys_debug_assert(GetCodePath(TextRun {.Text = text}) != CodePath::Complex);
    // Fonts are shared by cascades that space words and letters differently.
    auto isSpaced = WordSpacing() || LetterSpacing();
    float *cached =
      isSpaced ? nullptr : EnsureFonts().GetWidthCache().Add(text, std::numeric_limits<float>::quiet_NaN());
    if (cached && !std::isnan(*cached))
    {
      return *cached;
    }
    const float width = Width(
      CodePath::Simple, TextRun {.Text = text, .Direction = direction, .CharacterScanForCodePath = false});
    if (cached)
    {
      *cached = width;
    }
    return width;
  }

  float FontCascade::WidthOfTextRange(const TextRun &run, uint32 from, uint32 to, float &outWidthBeforeRange,
                                      float &outWidthAfterRange) const noexcept
  {
    krys_debug_assert(from <= to && to <= run.Length());
    if (!run.Length())
    {
      return 0;
    }

    // The width so far at the range's start, its end, and the run's end.
    float atFrom = 0;
    float atTo = 0;
    float total = 0;
    if (IsShaped(GetCodePath(run)))
    {
      ComplexTextController controller(*this, run);
      const auto widthAt = [&](uint32 offset)
      {
        controller.Advance(offset, nullptr, GlyphIterationStyle::IncludePartialGlyphs, nullptr);
        return controller.RunWidthSoFar();
      };
      atFrom = widthAt(from);
      atTo = widthAt(to);
      total = widthAt(run.Length());
    }
    else
    {
      WidthIterator iterator(*this, run);
      GlyphBuffer glyphs;
      const auto widthAt = [&](uint32 offset)
      {
        iterator.Advance(offset, glyphs);
        return iterator.RunWidthSoFar();
      };
      atFrom = widthAt(from);
      atTo = widthAt(to);
      total = widthAt(run.Length());
      // FIXME: Finalizing can change the total width, which the widths above don't account for.
      iterator.Finalize(glyphs);
    }
    outWidthBeforeRange = atFrom;
    outWidthAfterRange = total - atTo;
    return atTo - atFrom;
  }

  bool FontCascade::CanUseSimplifiedTextMeasuring(char32 character, FontVariant fontVariant,
                                                  bool whitespaceIsCollapsed,
                                                  const Font &primaryFont) const noexcept
  {
    // Preserved tabs need tab stops; the rest is as with collapsed white space.
    if (character == text::TabCharacter && !whitespaceIsCollapsed)
    {
      return false;
    }

    const bool isCached = fontVariant == AutoVariant && character < _simplifiedMeasuring.size();
    if (isCached && _simplifiedMeasuring[character])
    {
      return *_simplifiedMeasuring[character];
    }
    bool result = WidthIterator::CharacterCanUseSimplifiedTextMeasuring(character);
    if (result)
    {
      const auto glyph = GlyphDataForCharacter(character, false, fontVariant);
      result = glyph.IsValid() && glyph.Font.get() == &primaryFont;
    }
    if (isCached)
    {
      _simplifiedMeasuring[character] = result;
    }
    return result;
  }

  float FontCascade::TabWidth(const Font &font, const web::TabSize &tabSize, float position) const noexcept
  {
    const float tabStop = tabSize.WidthInPixels(font.SpaceWidth());
    if (!tabStop)
    {
      return LetterSpacing();
    }
    const float width = tabStop - std::fmod(position, tabStop);
    return width < font.SpaceWidth() / 2 ? width + tabStop : width;
  }

  float FontCascade::ZeroWidth() const noexcept
  {
    // https://drafts.csswg.org/css-values-4/#ch
    const float halfEm = _fontDescription.ComputedSize / 2;
    if (!MetricsOfPrimaryFont().ZeroWidth)
    {
      return halfEm;
    }
    const auto zero = GlyphDataForCharacter(U'0', false);
    return zero.IsValid() ? zero.Font->Metrics().ZeroWidth.value_or(halfEm) : halfEm;
  }

  bool FontCascade::HasValidAverageCharWidth() const noexcept
  {
    const auto family = FirstFamily().View();
    return !family.empty()
           && std::ranges::find(FamiliesWithBadAverageCharWidth, family)
                == std::end(FamiliesWithBadAverageCharWidth);
  }

  bool FontCascade::FastAverageCharWidthIfAvailable(float &width) const noexcept
  {
    if (!HasValidAverageCharWidth())
    {
      return false;
    }
    // FIXME: The primary font needn't be the first family's.
    width = std::round(PrimaryFont()->AvgCharWidth());
    return true;
  }

#pragma endregion

#pragma region Positions and selection

  int32 FontCascade::OffsetForPosition(const TextRun &run, float position,
                                       bool includePartialGlyphs) const noexcept
  {
    if (IsShaped(GetCodePath(run)))
    {
      ComplexTextController controller(*this, run);
      return static_cast<int32>(controller.OffsetForPosition(position, includePartialGlyphs));
    }

    // Walk the characters from the start edge until the position falls in one. Right to left, the position
    // is measured back from the run's end.
    const bool rtl = run.Rtl();
    float remaining = rtl ? position - Width(CodePath::Simple, run) : position;
    WidthIterator iterator(*this, run);
    GlyphBuffer glyphs;
    uint32 offset = 0;
    while (true)
    {
      offset = iterator.CurrentCharacterIndex();
      float width = 0;
      if (!iterator.AdvanceOneCharacter(width, glyphs))
      {
        break;
      }
      // How far the position is past the character's end (left to right) or start (right to left).
      remaining += rtl ? width : -width;
      const float slack = includePartialGlyphs ? width / 2 : 0;
      if (rtl ? remaining - slack >= 0 : remaining + slack <= 0)
      {
        break;
      }
    }
    iterator.Finalize(glyphs);
    return static_cast<int32>(offset);
  }

  void FontCascade::AdjustSelectionRectForText(const TextRun &run, LayoutRect &selectionRect, uint32 from,
                                               Maybe<uint32> to) const noexcept
  {
    const uint32 end = to.value_or(run.Length());
    float before = 0;
    float after = 0;
    // The rect starts at the text before the range: from the left, or right to left from the run's width
    // after the range.
    float start = 0;
    if (IsShaped(GetCodePath(run)))
    {
      ComplexTextController controller(*this, run);
      controller.Advance(from);
      before = controller.RunWidthSoFar();
      controller.Advance(end);
      after = controller.RunWidthSoFar();
      start = run.Rtl() ? controller.TotalAdvance().Width() - after : before;
    }
    else
    {
      WidthIterator iterator(*this, run);
      GlyphBuffer glyphs;
      iterator.Advance(from, glyphs);
      before = iterator.RunWidthSoFar();
      iterator.Advance(end, glyphs);
      after = iterator.RunWidthSoFar();
      if (run.Rtl())
      {
        iterator.Advance(run.Length(), glyphs);
      }
      iterator.Finalize(glyphs);
      start = run.Rtl() ? iterator.RunWidthSoFar() - after : before;
    }
    selectionRect.Move(LayoutUnit(start), 0);
    selectionRect.SetWidth(LayoutUnit::FromFloatCeil(after - before));
  }

  List<LayoutRect> FontCascade::CharacterSelectionRectsForText(const TextRun &run,
                                                               const LayoutRect &selectionRect, uint32 from,
                                                               Maybe<uint32> to) const noexcept
  {
    const uint32 end = to.value_or(run.Length());
    krys_debug_assert(from <= end);

    // FIXME: The simple path, where it applies.
    ComplexTextController controller(*this, run);
    controller.Advance(from);
    List<LayoutRect> rects;
    rects.reserve(end - from);
    for (uint32 offset = from + 1; offset <= end; ++offset)
    {
      const float before = controller.RunWidthSoFar();
      controller.Advance(offset);
      const float after = controller.RunWidthSoFar();
      auto rect = selectionRect;
      rect.Move(LayoutUnit(run.Rtl() ? controller.TotalAdvance().Width() - after : before), 0);
      rect.SetWidth(LayoutUnit::FromFloatCeil(after - before));
      rects.push_back(rect);
    }
    return rects;
  }

  List<TypographicCharacter> FontCascade::TypographicCharacters(const TextRun &run) const noexcept
  {
    List<TypographicCharacter> characters;
    const auto glyphs = LayoutText(GetCodePath(run), run, 0, run.Length());
    auto startsGlyph = List<bool>(run.Length(), false);
    for (uint32 i = 0; i < glyphs.Size(); ++i)
    {
      if (const auto offset = glyphs.CheckedStringOffsetAt(i, run.Length()))
      {
        startsGlyph[*offset] = true;
      }
    }

    // A grapheme cluster with no glyph of its own is part of a ligature with the one before it.
    const text::TextBreakIterator clusters {run.Text, text::TextBreakUnit::GraphemeCluster};
    for (uint32 start = 0; start < run.Length();)
    {
      const auto end = clusters.Following(start).value_or(run.Length());
      const auto hasGlyph =
        std::find(startsGlyph.begin() + start, startsGlyph.begin() + end, true) != startsGlyph.begin() + end;
      if (hasGlyph || characters.empty())
      {
        characters.push_back({start, end});
      }
      else
      {
        characters.back().End = end;
      }
      start = end;
    }

    // The glyphs are in visual order.
    auto left = glyphs.InitialAdvance().Width();
    TypographicCharacter *last = nullptr;
    for (uint32 i = 0; i < glyphs.Size(); ++i)
    {
      const auto offset = glyphs.CheckedStringOffsetAt(i, run.Length());
      auto *character = last;
      if (offset)
      {
        character =
          &*std::prev(std::ranges::upper_bound(characters, *offset, {}, &TypographicCharacter::Start));
      }
      const auto advance = glyphs.AdvanceAt(i).Width();
      if (character)
      {
        if (!character->Width)
        {
          character->Left = left;
        }
        character->Width += advance;
      }
      left += advance;
      last = character;
    }
    return characters;
  }

#pragma endregion

#pragma region Emphasis marks

  Maybe<GlyphData> FontCascade::EmphasisMarkGlyph(const StringAtom &mark) const noexcept
  {
    if (mark.View().empty())
    {
      return null;
    }
    const auto glyph =
      GlyphDataForCharacter(*text::CodePointIterator {mark.View()}, false, EmphasisMarkVariant);
    if (!glyph.IsValid())
    {
      return null;
    }
    return glyph;
  }

  int32 FontCascade::EmphasisMarkAscent(const StringAtom &mark) const noexcept
  {
    const auto glyph = EmphasisMarkGlyph(mark);
    return glyph ? glyph->Font->Metrics().RoundedAscent() : 0;
  }

  int32 FontCascade::EmphasisMarkDescent(const StringAtom &mark) const noexcept
  {
    const auto glyph = EmphasisMarkGlyph(mark);
    return glyph ? glyph->Font->Metrics().RoundedDescent() : 0;
  }

  float FontCascade::FloatEmphasisMarkHeight(const StringAtom &mark) const noexcept
  {
    const auto glyph = EmphasisMarkGlyph(mark);
    return glyph ? glyph->Font->Metrics().Height() : 0;
  }

#pragma endregion

#pragma region Layout

  GlyphBuffer FontCascade::LayoutText(CodePath codePath, const TextRun &run, uint32 from, uint32 to,
                                      ForEmphasis forEmphasis) const noexcept
  {
    return IsShaped(codePath) ? LayoutComplexText(run, from, to, forEmphasis)
                              : LayoutSimpleText(run, from, to, forEmphasis);
  }

  GlyphBuffer FontCascade::LayoutSimpleText(const TextRun &run, uint32 from, uint32 to,
                                            ForEmphasis forEmphasis) const noexcept
  {
    WidthIterator iterator(*this, run, nullptr, false, forEmphasis == ForEmphasis::Yes);
    // The glyphs outside the range go in their own buffer, only for their width.
    // FIXME: Kerning and ligatures across the range's ends.
    GlyphBuffer outside;
    iterator.Advance(from, outside);
    const float before = iterator.RunWidthSoFar();
    GlyphBuffer glyphs;
    iterator.Advance(to, glyphs);
    if (glyphs.IsEmpty())
    {
      return glyphs;
    }
    const float after = iterator.RunWidthSoFar();
    if (run.Rtl())
    {
      iterator.Advance(run.Length(), outside);
    }
    iterator.Finalize(outside);
    // The glyphs are in logical order; drawn, right to left text starts after the text that follows it.
    glyphs.ExpandInitialAdvance(run.Rtl() ? iterator.RunWidthSoFar() - after : before);
    if (run.Rtl())
    {
      glyphs.Reverse(0, glyphs.Size());
    }
    return glyphs;
  }

  GlyphBuffer FontCascade::LayoutComplexText(const TextRun &run, uint32 from, uint32 to,
                                             ForEmphasis forEmphasis) const noexcept
  {
    ComplexTextController controller(*this, run, false, nullptr, forEmphasis == ForEmphasis::Yes);
    GlyphBuffer before;
    controller.Advance(from, &before);
    GlyphBuffer glyphs;
    controller.Advance(to, &glyphs);
    if (glyphs.IsEmpty())
    {
      return glyphs;
    }

    // Drawn, a right to left range starts after the text that follows it (everything but the text before it
    // and the range itself), and a left to right one after the text before it. The advances are taken off
    // or added one by one.
    // FIXME: The initial advances of the glyphs before and in the range.
    SizeF initialAdvance = run.Rtl() ? controller.TotalAdvance() : before.InitialAdvance();
    for (uint32 i = 0; i < before.Size(); ++i)
    {
      initialAdvance += run.Rtl() ? -before.AdvanceAt(i) : before.AdvanceAt(i);
    }
    if (run.Rtl())
    {
      for (uint32 i = 0; i < glyphs.Size(); ++i)
      {
        initialAdvance -= glyphs.AdvanceAt(i);
      }
      glyphs.Reverse(0, glyphs.Size());
    }
    glyphs.SetInitialAdvance(initialAdvance);
    return glyphs;
  }

#pragma endregion
}
