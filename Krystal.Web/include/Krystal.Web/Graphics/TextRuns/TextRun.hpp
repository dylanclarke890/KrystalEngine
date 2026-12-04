#pragma once

#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Strings/CodePointIterator.hpp"
#include "Krystal.Core/Strings/String.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Graphics/TextRuns/TabSize.hpp"
#include "Krystal.Web/Text/TextFlags.hpp"
#include "Krystal.Web/Text/TextSpacing.hpp"
#include "Krystal.Web/Text/WritingMode.hpp"

namespace krys::web
{
  /// @brief Some UTF-8 text to measure or draw, and how: its direction, justification, tab stops and
  /// spacing. Offsets into a run are byte offsets.
  /// @attention A run doesn't own its text, which must outlive it.
  struct TextRun
  {
    utf8_stringview Text;

    text::TextDirection Direction {text::TextDirection::LTR};

    /// @brief Whether the direction comes from a bidi override, so characters aren't reordered within the
    /// run.
    bool DirectionalOverride {false};

    /// @brief Where the run starts, from the start of its line, which tab stops are measured from.
    float XPos {0};

    /// @brief The space justification adds to the run, shared out over its expansion opportunities.
    float Expansion {0};

    /// @brief Whether justification may add space before the run's first character and after its last.
    web::ExpansionBehavior ExpansionBehavior {web::ExpansionBehavior::DefaultBehavior()};

    /// @brief How far apart tab stops are; null when tabs are collapsed like other white space.
    Maybe<web::TabSize> TabSize;

    /// @brief How much glyphs are stretched horizontally (SVG `textLength` with `lengthAdjust`).
    float HorizontalGlyphStretch {1};

    /// @brief The `text-spacing` state at the run's start, carried over from the text before it.
    text_spacing::SpacingState TextSpacingState;

    /// @brief Whether the text is scanned for characters that need shaping; when not, the simple path is
    /// used.
    bool CharacterScanForCodePath {true};

    /// @brief Whether letter and word spacing are left out.
    bool SpacingDisabled {false};

    KRYS_NODISCARD bool operator==(const TextRun &) const noexcept = default;

    /// @brief The length of the text in bytes.
    KRYS_NODISCARD uint32 Length() const noexcept
    {
      return static_cast<uint32>(Text.length());
    }

    KRYS_NODISCARD bool Rtl() const noexcept
    {
      return Direction == text::TextDirection::RTL;
    }

    KRYS_NODISCARD bool Ltr() const noexcept
    {
      return Direction == text::TextDirection::LTR;
    }

    /// @brief Whether a tab advances to the next tab stop, rather than being collapsed like a space.
    KRYS_NODISCARD bool AllowTabs() const noexcept
    {
      return TabSize.has_value();
    }

    /// @brief The code point that starts at byte @p offset, or U+FFFD if no valid sequence starts there.
    KRYS_NODISCARD char32 CharacterAt(uint32 offset) const noexcept
    {
      krys_assert(offset < Text.length());
      return text::DecodeUTF8(Span<const char8> {Text}.subspan(offset)).CodePoint;
    }

    /// @brief The same run over @p length bytes of the text from @p start.
    KRYS_NODISCARD TextRun SubRun(uint32 start, uint32 length) const noexcept
    {
      krys_assert(start + length <= Text.length());
      auto run = *this;
      run.Text = Text.substr(start, length);
      return run;
    }
  };
}
