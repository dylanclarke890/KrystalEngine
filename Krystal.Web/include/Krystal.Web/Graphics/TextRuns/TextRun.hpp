/*
 * Copyright (C) 2000 Lars Knoll (knoll@kde.org)
 *           (C) 2000 Antti Koivisto (koivisto@kde.org)
 *           (C) 2000 Dirk Mueller (mueller@kde.org)
 * Copyright (C) 2003-2022 Apple Inc. All rights reserved.
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public License
 * along with this library; see the file COPYING.LIB.  If not, write to
 * the Free Software Foundation, Inc., 51 Franklin Street, Fifth Floor,
 * Boston, MA 02110-1301, USA.
 *
 */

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
  /// @brief A run of UTF-8 text to measure, with the direction, expansion and tab settings it's laid out
  /// with. Offsets into the run are byte offsets.
  /// @attention The run doesn't own its text: the text must outlive it.
  class TextRun final
  {
  private:
    utf8_stringview _text;
    /// @brief How far apart the tab stops are; null if tabs are collapsed, as other white space is.
    Maybe<TabSize> _tabSize;
    // _xpos is the x position relative to the left start of the text line, not relative to the left
    // start of the containing block. In the case of right alignment or center alignment, left start of
    // the text line is not the same as left start of the containing block. This variable is only used
    // to calculate the width of \t
    float _xpos {0};
    float _horizontalGlyphStretch {1};
    float _expansion {0};
    ExpansionBehavior _expansionBehavior;
    text_spacing::SpacingState _textSpacingState;
    text::TextDirection _direction : 1 {text::TextDirection::LTR};
    bool _directionalOverride : 1 {false}; // Was this direction set by an override character.
    bool _characterScanForCodePath : 1 {true};
    bool _disableSpacing : 1 {false};

  public:
    explicit TextRun(utf8_stringview text, float xpos = 0, float expansion = 0,
                     ExpansionBehavior expansionBehavior = ExpansionBehavior::DefaultBehavior(),
                     text::TextDirection direction = text::TextDirection::LTR,
                     bool directionalOverride = false, bool characterScanForCodePath = true) noexcept
        : _text(text), _xpos(xpos), _expansion(expansion), _expansionBehavior(expansionBehavior),
          _direction(direction), _directionalOverride(directionalOverride),
          _characterScanForCodePath(characterScanForCodePath)
    {
    }

    TextRun(const TextRun &) noexcept = default;

    TextRun &operator=(const TextRun &) noexcept = default;

    KRYS_NODISCARD bool operator==(const TextRun &other) const noexcept;

    KRYS_NODISCARD TextRun SubRun(uint32 startOffset, uint32 length) const noexcept
    {
      krys_assert(startOffset + length <= _text.length());
      auto result {*this};
      result.SetText(_text.substr(startOffset, length));
      return result;
    }

    /// @brief The code point that starts at byte @p offset, or U+FFFD if no valid sequence starts there.
    KRYS_NODISCARD char32 CharacterAt(uint32 offset) const noexcept
    {
      krys_assert(offset < _text.length());
      return text::DecodeUTF8(Span<const char8> {_text}.subspan(offset)).CodePoint;
    }

    /// @brief The length of the text in bytes.
    KRYS_NODISCARD uint32 Length() const noexcept
    {
      return static_cast<uint32>(_text.length());
    }

    void SetText(utf8_stringview text) noexcept
    {
      _text = text;
    }

    KRYS_NODISCARD float HorizontalGlyphStretch() const noexcept
    {
      return _horizontalGlyphStretch;
    }

    void SetHorizontalGlyphStretch(float scale) noexcept
    {
      _horizontalGlyphStretch = scale;
    }

    /// @brief Whether a tab advances to the next tab stop, rather than being collapsed like a space.
    KRYS_NODISCARD bool AllowTabs() const noexcept
    {
      return _tabSize.has_value();
    }

    KRYS_NODISCARD const Maybe<web::TabSize> &TabSize() const noexcept
    {
      return _tabSize;
    }

    void SetTabSize(Maybe<web::TabSize> tabSize) noexcept
    {
      _tabSize = tabSize;
    }

    KRYS_NODISCARD float XPos() const noexcept
    {
      return _xpos;
    }

    void SetXPos(float xPos) noexcept
    {
      _xpos = xPos;
    }

    KRYS_NODISCARD float Expansion() const noexcept
    {
      return _expansion;
    }

    KRYS_NODISCARD web::ExpansionBehavior ExpansionBehavior() const noexcept
    {
      return _expansionBehavior;
    }

    KRYS_NODISCARD text::TextDirection Direction() const noexcept
    {
      return _direction;
    }

    KRYS_NODISCARD bool Rtl() const noexcept
    {
      return _direction == text::TextDirection::RTL;
    }

    KRYS_NODISCARD bool Ltr() const noexcept
    {
      return _direction == text::TextDirection::LTR;
    }

    KRYS_NODISCARD bool DirectionalOverride() const noexcept
    {
      return _directionalOverride;
    }

    KRYS_NODISCARD bool CharacterScanForCodePath() const noexcept
    {
      return _characterScanForCodePath;
    }

    KRYS_NODISCARD bool SpacingDisabled() const noexcept
    {
      return _disableSpacing;
    }

    void DisableSpacing() noexcept
    {
      _disableSpacing = true;
    }

    void SetDirection(text::TextDirection direction) noexcept
    {
      _direction = direction;
    }

    void SetDirectionalOverride(bool override) noexcept
    {
      _directionalOverride = override;
    }

    void SetCharacterScanForCodePath(bool scan) noexcept
    {
      _characterScanForCodePath = scan;
    }

    KRYS_NODISCARD utf8_stringview Text() const noexcept
    {
      return _text;
    }

    void SetTextSpacingState(text_spacing::SpacingState spacingState) noexcept
    {
      _textSpacingState = spacingState;
    }

    KRYS_NODISCARD text_spacing::SpacingState TextSpacingState() const noexcept
    {
      return _textSpacingState;
    }
  };

  inline bool TextRun::operator==(const TextRun &other) const noexcept
  {
    return _text == other._text && _tabSize == other._tabSize && _xpos == other._xpos
           && _horizontalGlyphStretch == other._horizontalGlyphStretch && _expansion == other._expansion
           && _expansionBehavior == other._expansionBehavior && _direction == other._direction
           && _directionalOverride == other._directionalOverride
           && _characterScanForCodePath == other._characterScanForCodePath
           && _disableSpacing == other._disableSpacing && _textSpacingState == other._textSpacingState;
  }
}
