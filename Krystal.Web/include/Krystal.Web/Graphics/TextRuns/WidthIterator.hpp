#pragma once

#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/HashSet.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Web/Graphics/TextRuns/GlyphBuffer.hpp"
#include "Krystal.Web/Text/TextSpacing.hpp"
#include <limits>

namespace krys::web
{
  class Font;
  class FontCascade;
  struct TextRun;

  /// @brief Lays out a run of text for the simple code path: a glyph per character from the cascade's fonts,
  /// without shaping, then letter, word and tab spacing, justification and `text-autospace` on top.
  /// @note The run is laid out a piece at a time, each `Advance` adding the glyphs up to an offset to a glyph
  /// buffer (the caller's, in logical order); `Finalize` adds what's left once the run's done.
  class WidthIterator final
  {
  private:
    const FontCascade &_fontCascade;
    const TextRun &_run;
    HashSet<RefPtr<const Font>> *_fallbackFonts;
    bool _accountForGlyphBounds;
    bool _forTextEmphasis;

    uint32 _currentCharacterIndex {0};
    float _runWidthSoFar {0};

    /// @brief The justification not yet shared out, and each expansion opportunity's share.
    float _expansion;
    float _expansionPerOpportunity {0};

    /// @brief The class of the last character laid out, for `text-autospace` between it and the next
    /// (carried over from the text before the run at its start).
    text_spacing::CharacterClass _previousCharacterClass;

    /// @brief Justification for the left of the last glyph so far in right-to-left text, which goes on the
    /// next glyph laid out (to its left), or before the run.
    float _pendingLeftExpansion {0};

    float _maxGlyphBoundingBoxY {std::numeric_limits<float>::lowest()};
    float _minGlyphBoundingBoxY {std::numeric_limits<float>::max()};
    float _firstGlyphOverflow {0};
    float _lastGlyphOverflow {0};

  public:
    /// @param fallbackFonts If not null, gets each font other than the primary one that a glyph with an
    /// advance comes from.
    /// @param accountForGlyphBounds Whether to track the glyphs' ink bounds (`MinGlyphBoundingBoxY` and so
    /// on).
    /// @param forTextEmphasis Whether the glyphs are for placing emphasis marks, so characters that can't
    /// take one get no glyph.
    WidthIterator(const FontCascade &fontCascade, const TextRun &run,
                  HashSet<RefPtr<const Font>> *fallbackFonts = nullptr, bool accountForGlyphBounds = false,
                  bool forTextEmphasis = false) noexcept;

    /// @brief Lays out the run up to byte offset @p offset (or its end), adding the glyphs to @p glyphBuffer.
    void Advance(uint32 offset, GlyphBuffer &glyphBuffer) noexcept;

    /// @brief Lays out the next character, setting @p width to its glyphs' advance.
    /// @return Whether it has glyphs (false past the end, and for characters that draw nothing).
    KRYS_NODISCARD bool AdvanceOneCharacter(float &width, GlyphBuffer &glyphBuffer) noexcept;

    /// @brief Adds the justification still pending, once the whole run has been laid out.
    void Finalize(GlyphBuffer &glyphBuffer) noexcept;

    KRYS_NODISCARD uint32 CurrentCharacterIndex() const noexcept
    {
      return _currentCharacterIndex;
    }

    /// @brief The advance of the glyphs laid out so far.
    KRYS_NODISCARD float RunWidthSoFar() const noexcept
    {
      return _runWidthSoFar;
    }

    /// @brief How far the glyphs' ink reaches above the baseline (negative) and below it.
    KRYS_NODISCARD float MinGlyphBoundingBoxY() const noexcept
    {
      krys_debug_assert(_accountForGlyphBounds);
      return _minGlyphBoundingBoxY;
    }

    KRYS_NODISCARD float MaxGlyphBoundingBoxY() const noexcept
    {
      krys_debug_assert(_accountForGlyphBounds);
      return _maxGlyphBoundingBoxY;
    }

    /// @brief How far the first glyph's ink reaches before its origin.
    KRYS_NODISCARD float FirstGlyphOverflow() const noexcept
    {
      krys_debug_assert(_accountForGlyphBounds);
      return _firstGlyphOverflow;
    }

    /// @brief How far the last glyph's ink reaches past its advance.
    KRYS_NODISCARD float LastGlyphOverflow() const noexcept
    {
      krys_debug_assert(_accountForGlyphBounds);
      return _lastGlyphOverflow;
    }

    /// @brief Whether @p character can be measured by the simplified inline text measuring: the simple path
    /// draws it as its glyph, with nothing special done to it.
    KRYS_NODISCARD static bool CharacterCanUseSimplifiedTextMeasuring(char32 character) noexcept;

  private:
    struct AddedGlyphs
    {
      /// @brief The offset after the last character.
      uint32 End;
      bool ContainsTabs;
    };

    /// @brief Adds a glyph for each character that starts from byte offset @p from up to @p to and draws
    /// something.
    AddedGlyphs AddGlyphs(uint32 from, uint32 to, GlyphBuffer &glyphBuffer) noexcept;

    /// @brief Whether letter or word spacing or justification adds to the glyphs' advances.
    KRYS_NODISCARD bool HasExtraSpacing() const noexcept;

    /// @brief Adds the spacing, tab stops, stretching and `text-autospace` to the glyphs from
    /// @p firstGlyph on, @p startingWidth being the run's width before them.
    void ApplySpacing(GlyphBuffer &glyphBuffer, uint32 firstGlyph, float startingWidth) noexcept;

    /// @brief Replaces the glyphs from @p firstGlyph on of characters drawn specially: line breaks as spaces,
    /// tabs as nothing, controls as visible glyphs, and other ignorable characters not at all.
    /// @see https://drafts.csswg.org/css-text-3/#white-space-processing
    void ApplyVisibilityRules(GlyphBuffer &glyphBuffer, uint32 firstGlyph) noexcept;
  };
}
