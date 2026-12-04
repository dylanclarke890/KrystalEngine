#include "Krystal.Web/Graphics/TextRuns/WidthIterator.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Strings/CodePointIterator.hpp"
#include "Krystal.Core/Strings/Unicode.hpp"
#include "Krystal.Text/Bidi.hpp"
#include "Krystal.Text/CharacterProperties.hpp"
#include "Krystal.Web/Graphics/Fonts/Cascade/FontCascade.hpp"
#include "Krystal.Web/Graphics/Fonts/Font.hpp"
#include "Krystal.Web/Graphics/TextRuns/TextRun.hpp"
#include "Krystal.Web/Text/TextSpacing.hpp"
#include <algorithm>

namespace krys::web
{
  namespace
  {
    /// @brief The character's font from the cascade: the glyph's font (in its half-width form if
    /// `text-spacing-trim` trims the character), or the primary font if no font has the character.
    KRYS_NODISCARD RefPtr<const Font> FontForCharacter(char32 character, GlyphData &glyph,
                                                       const TextSpacingTrim &spacingTrim,
                                                       const Font &primaryFont) noexcept
    {
      if (!glyph.Font)
      {
        return ShareRefPtr(&primaryFont);
      }
      if (!spacingTrim.IsSpaceAll())
      {
        text_spacing::CharactersData characters {
          .CurrentCharacter = character, .CurrentCharacterClass = text_spacing::GetCharacterClass(character)};
        if (RefPtr<const Font> halfWidth =
              text_spacing::GetHalfWidthFontIfNeeded(*glyph.Font, spacingTrim, characters))
        {
          glyph.Font = CreateWeakPtr(halfWidth.get());
          return halfWidth;
        }
      }
      return ShareRefPtr(glyph.Font.get());
    }

    /// @brief Which sides of a character justification expands: a space's end side (its right, left to
    /// right), and the run's visual ends as its expansion behaviour forces or forbids.
    struct ExpansionSides
    {
      bool Left;
      bool Right;
    };

    KRYS_NODISCARD ExpansionSides SidesToExpand(bool isSpace, bool ltr, bool forbidLeft, bool forbidRight,
                                                bool forceLeft, bool forceRight) noexcept
    {
      krys_debug_assert(!(forbidLeft && forceLeft) && !(forbidRight && forceRight));
      return {.Left = forceLeft || (isSpace && !ltr && !forbidLeft),
              .Right = forceRight || (isSpace && ltr && !forbidRight)};
    }

    /// @brief The characters the simple path draws specially (see `ApplyVisibilityRules`) or that need
    /// shaping, so the simplified measuring can't take its glyph's advance as its width.
    constexpr char32 CharactersNotForSimplifiedMeasuring[] = {
      text::NoBreakSpace,
      text::SoftHyphen,
      text::LeftToRightMark,
      text::RightToLeftMark,
      text::LeftToRightEmbed,
      text::RightToLeftEmbed,
      text::LeftToRightOverride,
      text::RightToLeftOverride,
      text::LeftToRightIsolate,
      text::RightToLeftIsolate,
      text::PopDirectionalFormatting,
      text::PopDirectionalIsolate,
      text::FirstStrongIsolate,
      text::ObjectReplacementCharacter,
      text::ZeroWidthNoBreakSpace,
      text::ZeroWidthNonJoiner,
      text::ZeroWidthJoiner,
      text::WordJoiner,
      text::ZeroWidthSpace,
      text::FunctionApplication,
      text::InvisibleTimes,
      text::InvisibleSeparator,
      text::InhibitSymmetricSwapping,
      text::ActivateSymmetricSwapping,
      text::InhibitArabicFormShaping,
      text::ActivateArabicFormShaping,
      text::NationalDigitShapes,
      text::NominalDigitShapes,
      text::MediumShade,
    };
  }

  WidthIterator::WidthIterator(const FontCascade &fontCascade, const TextRun &run,
                               HashSet<RefPtr<const Font>> *fallbackFonts, bool accountForGlyphBounds,
                               bool forTextEmphasis) noexcept
      : _fontCascade(fontCascade), _run(run), _fallbackFonts(fallbackFonts),
        _accountForGlyphBounds(accountForGlyphBounds), _forTextEmphasis(forTextEmphasis),
        _expansion(run.Expansion),
        _previousCharacterClass(run.TextSpacingState.LastCharacterClassFromPreviousRun)
  {
    // FIXME: A negative expansion.
    if (_expansion)
    {
      if (const auto opportunities =
            ExpansionOpportunityCount(run.Text, run.Direction, run.ExpansionBehavior).first)
      {
        _expansionPerOpportunity = _expansion / static_cast<float>(opportunities);
      }
    }
  }

  void WidthIterator::Advance(uint32 offset, GlyphBuffer &glyphBuffer) noexcept
  {
    const uint32 to = std::min(offset, _run.Length());
    if (_currentCharacterIndex >= to)
    {
      return;
    }
    const uint32 firstGlyph = glyphBuffer.Size();
    const float startingWidth = _runWidthSoFar;
    // Characters that start before the offset are laid out whole.
    const auto [end, containsTabs] = AddGlyphs(_currentCharacterIndex, to, glyphBuffer);
    _currentCharacterIndex = end;

    // Justification left over from the last glyph of the previous piece goes on the first of this one.
    if (firstGlyph < glyphBuffer.Size())
    {
      glyphBuffer.ExpandAdvance(firstGlyph, _pendingLeftExpansion);
      _runWidthSoFar += _pendingLeftExpansion;
      _pendingLeftExpansion = 0;
    }

    if (HasExtraSpacing() || containsTabs || _run.HorizontalGlyphStretch != 1
        || !_fontCascade.GetTextAutospace().IsNoAutospace())
    {
      ApplySpacing(glyphBuffer, firstGlyph, startingWidth);
    }
    ApplyVisibilityRules(glyphBuffer, firstGlyph);
  }

  bool WidthIterator::AdvanceOneCharacter(float &width, GlyphBuffer &glyphBuffer) noexcept
  {
    const uint32 glyphCount = glyphBuffer.Size();
    const uint32 length =
      _currentCharacterIndex < _run.Length()
        ? text::DecodeUTF8(Span<const char8> {_run.Text}.subspan(_currentCharacterIndex)).Length
        : 1;
    Advance(_currentCharacterIndex + length, glyphBuffer);
    width = 0;
    for (uint32 i = glyphCount; i < glyphBuffer.Size(); ++i)
    {
      width += glyphBuffer.AdvanceAt(i).Width();
    }
    return glyphBuffer.Size() > glyphCount;
  }

  void WidthIterator::Finalize(GlyphBuffer &glyphBuffer) noexcept
  {
    // In right-to-left text, the last glyph's left justification goes before the run.
    krys_debug_assert(_run.Rtl() || !_pendingLeftExpansion);
    glyphBuffer.ExpandInitialAdvance(_pendingLeftExpansion);
    _runWidthSoFar += _pendingLeftExpansion;
    _pendingLeftExpansion = 0;
  }

  bool WidthIterator::CharacterCanUseSimplifiedTextMeasuring(char32 character) noexcept
  {
    if (character == text::NewlineCharacter || character == text::CarriageReturn)
    {
      return true;
    }
    // Kana and everything after it are left to the full measuring, as are the other controls (tabs among
    // them).
    return character < text::HiraganaLetterSmallA && !text::IsControlCharacter(character)
           && std::ranges::find(CharactersNotForSimplifiedMeasuring, character)
                == std::end(CharactersNotForSimplifiedMeasuring);
  }

  bool WidthIterator::HasExtraSpacing() const noexcept
  {
    return !_run.SpacingDisabled
           && (_fontCascade.LetterSpacing() || _fontCascade.WordSpacing() || _expansion);
  }

#pragma region Glyphs

  WidthIterator::AddedGlyphs WidthIterator::AddGlyphs(uint32 from, uint32 to,
                                                      GlyphBuffer &glyphBuffer) noexcept
  {
    const auto &description = _fontCascade.GetFontDescription();
    const Ref<const Font> primaryFont = _fontCascade.PrimaryFont();
    const auto caps = description.Variants.Caps;
    const bool allSmallCaps = caps == FontVariantCaps::AllSmall || caps == FontVariantCaps::AllPetite;
    const bool canSynthesizeSmallCaps = description.Synthesis.AllowsSmallCaps();

    // Small caps the font can't draw are synthesized, from the first character that needs them until the
    // font changes: lowercase letters become capitals in a smaller font (or, for the `all-` values,
    // everything does).
    RefPtr<const Font> runFont;
    bool synthesizing = false;
    const Font *smallCapsFont = nullptr;

    bool containsTabs = false;
    text::CodePointIterator it {_run.Text.substr(from)};
    const auto offsetOf = [&]
    {
      return static_cast<uint32>(it.CodeUnitsSince(_run.Text.data()));
    };
    for (; !it.AtEnd() && offsetOf() < to; ++it)
    {
      const char32 character = *it;
      const uint32 offset = offsetOf();
      containsTabs |= character == text::TabCharacter;

      // Default ignorable characters draw nothing unless a font has a glyph for them, which the simple path
      // doesn't look for. The first character starts the run of characters in one font even so.
      const bool drawsSomething = !text::IsDefaultIgnorableCodePoint(character);
      if (!drawsSomething && runFont)
      {
        continue;
      }
      auto glyphData = _fontCascade.GlyphDataForCharacter(character, false, NormalVariant);
      auto font = FontForCharacter(character, glyphData, description.SpacingTrim, *primaryFont);
      if (font != runFont)
      {
        runFont = font;
        synthesizing = false;
        smallCapsFont = nullptr;
      }
      const auto capital = Capitalized(character);
      if (!synthesizing
          && ShouldSynthesizeSmallCaps(!canSynthesizeSmallCaps, font.get(), character, capital, caps,
                                       allSmallCaps))
      {
        synthesizing = true;
        smallCapsFont = font->SmallCapsFont(description);
      }
      if (!drawsSomething)
      {
        continue;
      }

      char32 drawn = synthesizing ? capital.value_or(character) : character;
      const Font &drawnFont = synthesizing && (capital || allSmallCaps) ? *smallCapsFont : *font;
      if (_run.Rtl())
      {
        drawn = text::MirroredCharacter(drawn);
      }
      text::Glyph glyph = glyphData.Glyph;
      if (glyphData.Font.get() != &drawnFont || drawn != character)
      {
        glyph = drawnFont.GlyphForCharacter(drawn);
      }

      // Spaces are as wide as the font says a space is, whatever their glyphs.
      const float glyphWidth = drawnFont.WidthForGlyph(glyph);
      const float advance =
        TreatAsSpace(drawn) && drawn != text::TabCharacter ? drawnFont.SpaceWidth() : glyphWidth;
      if (_fallbackFonts && glyphWidth && &drawnFont != primaryFont.get())
      {
        _fallbackFonts->insert(ShareRefPtr(&drawnFont));
      }
      if (_accountForGlyphBounds)
      {
        const auto bounds = drawnFont.BoundsForGlyph(glyph);
        if (!offset)
        {
          _firstGlyphOverflow = std::max(0.f, -bounds.X());
        }
        _maxGlyphBoundingBoxY = std::max(_maxGlyphBoundingBoxY, bounds.MaxY());
        _minGlyphBoundingBoxY = std::min(_minGlyphBoundingBoxY, bounds.Y());
        _lastGlyphOverflow = std::max(0.f, bounds.MaxX() - glyphWidth);
      }
      if (_forTextEmphasis && !CanReceiveTextEmphasis(drawn))
      {
        glyph = DeletedGlyph;
      }
      glyphBuffer.Add(glyph, drawnFont, advance, offset);
      _runWidthSoFar += advance;
    }
    return {.End = it.AtEnd() ? _run.Length() : offsetOf(), .ContainsTabs = containsTabs};
  }

  void WidthIterator::ApplyVisibilityRules(GlyphBuffer &glyphBuffer, uint32 firstGlyph) noexcept
  {
    for (uint32 i = firstGlyph; i < glyphBuffer.Size(); ++i)
    {
      const char32 character = _run.CharacterAt(glyphBuffer.UncheckedStringOffsetAt(i));
      switch (character)
      {
        case text::NewlineCharacter:
        case text::CarriageReturn:
          // FIXME: The space may come from another font than the line break's.
          if (const auto space = glyphBuffer.FontAt(i).SpaceGlyph())
          {
            glyphBuffer.Glyphs(i)[0] = space;
          }
          continue;
        case text::NoBreakSpace: continue;
        case text::TabCharacter: glyphBuffer.MakeGlyphInvisible(i); continue;
        default:                 break;
      }
      // Ignorable characters aren't drawn; other controls are drawn visibly (as .notdef).
      if (IsCharacterWhoseGlyphsShouldBeDeletedForTextRendering(character))
      {
        _runWidthSoFar -= glyphBuffer.AdvanceAt(i).Width();
        glyphBuffer.DeleteGlyphWithoutAffectingSize(i);
      }
      else if (text::IsControlCharacter(character))
      {
        constexpr text::Glyph NotDefinedGlyph = 0;
        const float width = glyphBuffer.FontAt(i).WidthForGlyph(NotDefinedGlyph);
        _runWidthSoFar += width - glyphBuffer.AdvanceAt(i).Width();
        glyphBuffer.Glyphs(i)[0] = NotDefinedGlyph;
        glyphBuffer.Advances(i)[0].SetWidth(width);
        glyphBuffer.Origins(i)[0] = PointF();
      }
    }
  }

#pragma endregion

#pragma region Spacing

  void WidthIterator::ApplySpacing(GlyphBuffer &glyphBuffer, uint32 firstGlyph, float startingWidth) noexcept
  {
    // Each character has one glyph, so the glyphs are the characters in order. Tab stops are found from the
    // glyphs' advances before stretching.
    List<float> naturalAdvances;
    for (uint32 i = firstGlyph; i < glyphBuffer.Size(); ++i)
    {
      naturalAdvances.push_back(glyphBuffer.AdvanceAt(i).Width());
    }

    // SVG `textLength` stretches everything but tabs.
    if (const float stretch = _run.HorizontalGlyphStretch; stretch != 1)
    {
      for (uint32 i = firstGlyph; i < glyphBuffer.Size(); ++i)
      {
        if (_run.CharacterAt(glyphBuffer.UncheckedStringOffsetAt(i)) != text::TabCharacter)
        {
          const float advance = glyphBuffer.AdvanceAt(i).Width();
          glyphBuffer.ExpandAdvance(i, advance * stretch - advance);
        }
      }
    }

    const auto autospace = _fontCascade.GetTextAutospace();
    float position = _run.XPos + startingWidth;
    for (uint32 i = firstGlyph; i < glyphBuffer.Size(); ++i)
    {
      const uint32 offset = glyphBuffer.UncheckedStringOffsetAt(i);
      const char32 character = _run.CharacterAt(offset);

      // A tab goes to the next tab stop; letter spacing follows characters that have advances, and word
      // spacing spaces (but not the run's first unless it's a no-break space).
      float extra = 0;
      const bool isTabStop = character == text::TabCharacter && _run.AllowTabs();
      if (isTabStop)
      {
        extra += _fontCascade.TabWidth(glyphBuffer.FontAt(i), *_run.TabSize, position)
                 - glyphBuffer.AdvanceAt(i).Width();
      }
      ExpansionSides expand {false, false};
      if (HasExtraSpacing())
      {
        const bool isSpace = TreatAsSpace(character);
        if (glyphBuffer.AdvanceAt(i).Width())
        {
          extra += _fontCascade.LetterSpacing();
        }
        if (isSpace && !isTabStop && (offset || character == text::NoBreakSpace)
            && _fontCascade.WordSpacing())
        {
          extra += _fontCascade.WordSpacing();
        }
        if (_expansion > 0)
        {
          // The run's expansion behaviour applies at its visual ends.
          const bool isFirst = !offset;
          const bool isLast =
            offset + text::DecodeUTF8(Span<const char8> {_run.Text}.subspan(offset)).Length == _run.Length();
          const bool isLeftmost = _run.Ltr() ? isFirst : isLast;
          const bool isRightmost = _run.Ltr() ? isLast : isFirst;
          const auto ends = _run.ExpansionBehavior;
          using Behavior = ExpansionBehavior::Behavior;
          const bool forceLeft = isLeftmost && ends.Left == Behavior::Force;
          const bool forceRight = isRightmost && ends.Right == Behavior::Force;
          if (isSpace || forceLeft || forceRight)
          {
            expand = SidesToExpand(isSpace, _run.Ltr(), isLeftmost && ends.Left == Behavior::Forbid,
                                   isRightmost && ends.Right == Behavior::Forbid, forceLeft, forceRight);
          }
        }
      }
      const float leftExpansion = expand.Left ? _expansionPerOpportunity : 0;
      const float rightExpansion = expand.Right ? _expansionPerOpportunity : 0;
      _expansion -= leftExpansion + rightExpansion;
      _runWidthSoFar += leftExpansion + extra + rightExpansion;

      // Space on a character's right widens its glyph. Space on its left widens the glyph to its left: the
      // previous glyph left to right, the next right to left (or, for the last so far, whatever comes next).
      if (extra + rightExpansion)
      {
        glyphBuffer.ExpandAdvance(i, extra + rightExpansion);
      }
      if (leftExpansion)
      {
        if (_run.Ltr())
        {
          if (i)
          {
            glyphBuffer.ExpandAdvance(i - 1, leftExpansion);
          }
          else
          {
            glyphBuffer.ExpandInitialAdvance(leftExpansion);
          }
        }
        else if (i + 1 < glyphBuffer.Size())
        {
          glyphBuffer.ExpandAdvance(i + 1, leftExpansion);
        }
        else
        {
          _pendingLeftExpansion = leftExpansion;
          _runWidthSoFar -= leftExpansion;
        }
      }

      // `text-autospace` adds space between ideographs and letters or numbers.
      auto characterClass = text_spacing::CharacterClass::Undefined;
      if (!autospace.IsNoAutospace())
      {
        characterClass = text_spacing::GetCharacterClass(character);
        if (autospace.ShouldApplySpacing(characterClass, _previousCharacterClass))
        {
          const float spacing = TextAutospace::TextAutospaceSize(glyphBuffer.FontAt(i));
          glyphBuffer.ExpandAdvanceToLogicalRight(i, spacing);
          _runWidthSoFar += spacing;
        }
      }
      _previousCharacterClass = characterClass;

      // FIXME: Tab stops after stretched or autospaced glyphs.
      position += naturalAdvances[i - firstGlyph] + extra + leftExpansion + rightExpansion;
    }
  }

#pragma endregion
}
