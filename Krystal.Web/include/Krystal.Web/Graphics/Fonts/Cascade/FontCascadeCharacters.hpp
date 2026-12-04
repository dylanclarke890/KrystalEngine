#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Core/Strings/String.hpp"
#include "Krystal.Core/Strings/Unicode.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Text/CharacterProperties.hpp"
#include "Krystal.Web/Graphics/TextRuns/TextRun.hpp"
#include "Krystal.Web/Text/TextFlags.hpp"
#include <utility>

namespace krys::web
{
  class Font;

  /// @brief How a run of text is measured and drawn: by advancing glyph by glyph (`Simple`), the same while
  /// tracking how far glyphs reach outside the run (`SimpleWithGlyphOverflow`, for stacked diacritics), or
  /// by shaping (`Complex`). `Auto` picks one from the text.
  enum class TextCodePath : uint8
  {
    Auto,
    Simple,
    Complex,
    SimpleWithGlyphOverflow,
  };

  /// @brief The code path @p text (UTF-8) needs: `Complex` for scripts and marks that need shaping, emoji
  /// sequences and variation selectors, `SimpleWithGlyphOverflow` for Latin with stacked diacritics, else
  /// `Simple`.
  KRYS_NODISCARD TextCodePath CharacterRangeCodePath(utf8_stringview text) noexcept;

  /// @brief Whether @p c is a CJK ideograph: in the Unified or Compatibility Ideographs blocks or their
  /// extensions, or the radicals and strokes.
  KRYS_NODISCARD bool IsCJKIdeograph(char32 c) noexcept;

  /// @brief Whether @p c is a CJK ideograph, or a symbol or kana set like one: drawn upright in vertical
  /// text, and with an expansion opportunity on each side when justified.
  KRYS_NODISCARD bool IsCJKIdeographOrSymbol(char32 c) noexcept;

  /// @brief Whether vertical text sets @p c upright even in mixed orientation, though it isn't an ideograph:
  /// roughly UTR #50's `Vertical_Orientation` `U` and `Tu` (kana, Hangul, and many symbols).
  // FIXME: Read Vertical_Orientation from the Unicode data rather than keeping a list.
  KRYS_NODISCARD bool IsUprightInMixedOrientation(char32 c) noexcept;

  /// @brief Whether @p c can take an emphasis mark: anything but separators, controls, formatting and
  /// unassigned characters, and punctuation other than the symbols that read as letters (`#`, `%`, `&`, `@`
  /// and their kin).
  /// @see https://drafts.csswg.org/css-text-decor-3/#text-emphasis-style-property
  KRYS_NODISCARD bool CanReceiveTextEmphasis(char32 c) noexcept;

  /// @brief Whether @p c is drawn as a space: the space, tab, line feed and no-break space.
  KRYS_NODISCARD constexpr bool TreatAsSpace(char32 c) noexcept
  {
    return c == text::Space || c == text::TabCharacter || c == text::NewlineCharacter
           || c == text::NoBreakSpace;
  }

  /// @brief Whether shaping draws @p c as nothing: controls, the soft hyphen, zero width space, the
  /// directional marks, embeddings and overrides, and the byte order mark.
  KRYS_NODISCARD constexpr bool TreatAsZeroWidthSpaceInComplexScript(char32 c) noexcept
  {
    return c < text::Space || (c >= text::DeleteCharacter && c < text::NoBreakSpace) || c == text::SoftHyphen
           || c == text::ZeroWidthSpace || (c >= text::LeftToRightMark && c <= text::RightToLeftMark)
           || (c >= text::LeftToRightEmbed && c <= text::RightToLeftOverride)
           || c == text::ZeroWidthNoBreakSpace;
  }

  /// @brief Whether @p c is drawn as nothing: `TreatAsZeroWidthSpaceInComplexScript`'s characters and the
  /// zero width joiner and non-joiner.
  // FIXME: Callers might want IsCharacterWhoseGlyphsShouldBeDeletedForTextRendering instead.
  KRYS_NODISCARD constexpr bool TreatAsZeroWidthSpace(char32 c) noexcept
  {
    return TreatAsZeroWidthSpaceInComplexScript(c) || c == text::ZeroWidthNonJoiner
           || c == text::ZeroWidthJoiner;
  }

  /// @brief @p c, or the space or zero width space it's drawn as.
  KRYS_NODISCARD constexpr char32 NormalizeSpaces(char32 c) noexcept
  {
    if (TreatAsSpace(c))
    {
      return text::Space;
    }
    return TreatAsZeroWidthSpace(c) ? text::ZeroWidthSpace : c;
  }

  /// @brief Whether @p c's glyph is removed from the text drawn: the tab, line feed and carriage return
  /// (whose space is accounted for elsewhere), null (as in Chrome and Firefox), and the default ignorable
  /// characters. Other controls are drawn visibly.
  /// @see https://drafts.csswg.org/css-text-3/#white-space-processing
  KRYS_NODISCARD inline bool IsCharacterWhoseGlyphsShouldBeDeletedForTextRendering(char32 c) noexcept
  {
    if (c == text::TabCharacter || c == text::NewlineCharacter || c == text::CarriageReturn
        || c == text::NullCharacter)
    {
      return true;
    }
    return !text::IsControlCharacter(c) && text::IsDefaultIgnorableCodePoint(c);
  }

  /// @brief How many expansion opportunities @p text (UTF-8) has when justified (one after each space), and
  /// whether it ends with one. With none, whether it ends with one is whether the start may not have one.
  KRYS_NODISCARD std::pair<uint32, bool>
    ExpansionOpportunityCount(utf8_stringview text, text::TextDirection direction,
                              ExpansionBehavior expansionBehavior) noexcept;

  /// @brief The uppercase letter small caps draw @p c as, or null if it has none or is a mark.
  // FIXME: Capitalisation depends on the language and the context, and should be of grapheme clusters.
  KRYS_NODISCARD Maybe<char32> Capitalized(char32 c) noexcept;

  /// @brief Whether a character in @p nextFont needs synthesised small caps: `font-variant-caps` asks for
  /// small or petite caps the font can't draw itself, `font-synthesis` allows it, and it's a letter with a
  /// capital (or, for the `all-` values, anything but white space).
  KRYS_NODISCARD bool ShouldSynthesizeSmallCaps(bool dontSynthesizeSmallCaps, const Font *nextFont,
                                                char32 baseCharacter, Maybe<char32> capitalizedBase,
                                                FontVariantCaps fontVariantCaps,
                                                bool engageAllSmallCapsProcessing) noexcept;
}
