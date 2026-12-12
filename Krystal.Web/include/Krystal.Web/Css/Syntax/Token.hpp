// Copyright 2014 The Chromium Authors. All rights reserved.
// Copyright (C) 2016-2024 Apple Inc. All rights reserved.
//
// Redistribution and use in source and binary forms, with or without
// modification, are permitted provided that the following conditions are
// met:
//
//    * Redistributions of source code must retain the above copyright
// notice, this list of conditions and the following disclaimer.
//    * Redistributions in binary form must reproduce the above
// copyright notice, this list of conditions and the following disclaimer
// in the documentation and/or other materials provided with the
// distribution.
//    * Neither the name of Google Inc. nor the names of its
// contributors may be used to endorse or promote products derived from
// this software without specific prior written permission.
//
// THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
// "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
// LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
// A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
// OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
// SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
// LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
// DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
// THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
// (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
// OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

#pragma once

#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Strings/String.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Text/Encodings/Encode.hpp"
#include "Krystal.Text/Encodings/UTF.hpp"
#include "Krystal.Web/Css/CSSOM/CSSOMString.hpp"
#include "Krystal.Web/Css/Properties/PropertyId.hpp"
#include "Krystal.Web/Css/Syntax/NumericValue.hpp"
#include "Krystal.Web/Css/Syntax/TokenSerialisationMode.hpp"
#include "Krystal.Web/Css/Syntax/TokenType.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordLookup.hpp"

namespace krys::web::css
{
  /// @see https://drafts.csswg.org/css-syntax/#tokenization
  class Token
  {
  private:
    using KeywordIdStorage = std::underlying_type_t<css::KeywordId>;

    /// @brief Marks `_keywordId` as not looked up yet.
    constexpr static KeywordIdStorage UncachedKeywordId = std::numeric_limits<KeywordIdStorage>::max();
    static_assert(TotalValueKeywords < UncachedKeywordId);

    TokenType _type : EnumBitWidth<TokenType> {TokenType::Uninitialized};
    BlockTokenType _blockType : EnumBitWidth<BlockTokenType> {BlockTokenType::None};
    HashTokenType _hashType : EnumBitWidth<HashTokenType> {HashTokenType::Unrestricted};
    css::NumericValueType _numericValueType
      : EnumBitWidth<css::NumericValueType> {css::NumericValueType::Integer};
    NumericSignChar _numericSignChar : EnumBitWidth<NumericSignChar> {NumericSignChar::Missing};
    double _numericValue {0.0};
    char32 _delimiter {0};
    char32 _unicodeRangeStart {0};
    char32 _unicodeRangeEnd {0};
    mutable KeywordIdStorage _keywordId {UncachedKeywordId};
    // For numeric and whitespace tokens, the original text is stored first and a dimension's unit after it.
    uint32 _originalTextLength {0};
    SmallList<char8, 32uz> _codePoints;

  public:
    Token(TokenType type) noexcept : _type(type)
    {
    }

    Token(TokenType type, BlockTokenType blockType) noexcept : _type(type), _blockType(blockType)
    {
    }

    Token(TokenType type, char32 codePoint) noexcept : _type(type), _delimiter(codePoint)
    {
      krys_debug_assert(type == TokenType::Delim);

      // Also stored as text so delimiters can be compared against string literals.
      AppendDataInternal(utf32_stringview(&codePoint, 1uz));
    }

    Token(TokenType type, utf32_stringview codePoints,
          BlockTokenType blockType = BlockTokenType::None) noexcept
        : _type(type), _blockType(blockType)
    {
      krys_debug_assert(_type == TokenType::Ident || _type == TokenType::Function || _type == TokenType::Url
                        || _type == TokenType::String);

      AppendDataInternal(codePoints);
    }

    KRYS_NODISCARD bool operator==(const Token &other) const noexcept;

    KRYS_NODISCARD TokenType Type() const noexcept
    {
      return _type;
    }

    KRYS_NODISCARD BlockTokenType BlockType() const noexcept
    {
      return _blockType;
    }

    KRYS_NODISCARD bool IsBlockStart() const noexcept
    {
      return _blockType == BlockTokenType::Start;
    }

    KRYS_NODISCARD bool IsBlockEnd() const noexcept
    {
      return _blockType == BlockTokenType::End;
    }

    KRYS_NODISCARD HashTokenType HashType() const noexcept
    {
      krys_debug_assert(_type == TokenType::Hash);
      return _hashType;
    }

    void HashType(HashTokenType hashType) noexcept
    {
      krys_debug_assert(_type == TokenType::Hash);
      _hashType = hashType;
    }

    KRYS_NODISCARD utf8_stringview IdentCodePoints() const noexcept
    {
      krys_debug_assert(_type == TokenType::Ident || _type == TokenType::Function
                        || _type == TokenType::AtKeyword || _type == TokenType::Hash
                        || _type == TokenType::String || _type == TokenType::Url
                        || _type == TokenType::Delim);

      return utf8_stringview {_codePoints.data(), _codePoints.size()};
    }

    void IdentCodePoints(utf32_stringview codePoints) noexcept
    {
      krys_debug_assert(_type == TokenType::Ident || _type == TokenType::Function
                        || _type == TokenType::AtKeyword || _type == TokenType::Hash
                        || _type == TokenType::String || _type == TokenType::Url
                        || _type == TokenType::Delim);

      AppendDataInternal(codePoints);
    }

    KRYS_NODISCARD char32 Delimiter() const noexcept
    {
      krys_debug_assert(_type == TokenType::Delim);
      return _delimiter;
    }

    KRYS_NODISCARD css::KeywordId KeywordId() const noexcept
    {
      if (_type != TokenType::Ident)
      {
        return css::KeywordId::Invalid;
      }

      return IdentOrFunctionId();
    }

    KRYS_NODISCARD css::KeywordId FunctionId() const noexcept
    {
      if (_type != TokenType::Function)
      {
        return css::KeywordId::Invalid;
      }

      return IdentOrFunctionId();
    }

    KRYS_NODISCARD css::PropertyId PropertyId() const noexcept
    {
      if (_type != TokenType::Ident)
      {
        return css::PropertyId::Invalid;
      }

      return PropertyIdFromName(IdentCodePoints());
    }

    void NumericValue(css::NumericValue value) noexcept
    {
      krys_debug_assert(_type == TokenType::Number || _type == TokenType::Percentage
                        || _type == TokenType::Dimension);

      _numericValue = value.Value;
      _numericValueType = value.Type;
      _numericSignChar = value.SignCharacter;
    }

    KRYS_NODISCARD double NumericValue() const noexcept
    {
      krys_debug_assert(_type == TokenType::Number || _type == TokenType::Percentage
                        || _type == TokenType::Dimension);

      return _numericValue;
    }

    KRYS_NODISCARD css::NumericValueType NumericValueType() const noexcept
    {
      krys_debug_assert(_type == TokenType::Number || _type == TokenType::Percentage
                        || _type == TokenType::Dimension);

      return _numericValueType;
    }

    KRYS_NODISCARD NumericSignChar NumericSign() const noexcept
    {
      // This is valid for Dimension and Percentage tokens, but only used in <an+b> parsing on Number tokens.
      krys_debug_assert(_type == TokenType::Number);

      return _numericSignChar;
    }

    /// @brief Sets the text the token was tokenized from: the number (without `%`) for number and percentage
    /// tokens, the number and the unit as written (escapes included) for dimension tokens, and the whitespace
    /// for whitespace tokens.
    void OriginalText(utf32_stringview text) noexcept
    {
      krys_debug_assert(_type == TokenType::Number || _type == TokenType::Percentage
                        || _type == TokenType::Dimension || _type == TokenType::Whitespace);

      // Keep the unit, which is stored after the original text.
      SmallList<char8, 32uz> unit(_codePoints.begin() + _originalTextLength, _codePoints.end());
      AppendDataInternal(text);
      _originalTextLength = static_cast<uint32>(_codePoints.size());
      _codePoints.append_range(unit);
    }

    /// @brief The text the token was tokenized from (see the setter).
    KRYS_NODISCARD utf8_stringview OriginalText() const noexcept
    {
      krys_debug_assert(_type == TokenType::Number || _type == TokenType::Percentage
                        || _type == TokenType::Dimension || _type == TokenType::Whitespace);

      return utf8_stringview {_codePoints.data(), _originalTextLength};
    }

    void Unit(utf32_stringview unit) noexcept
    {
      krys_debug_assert(_type == TokenType::Dimension);

      _codePoints.resize(_originalTextLength);
      AppendEncoded(unit);
    }

    KRYS_NODISCARD utf8_stringview Unit() const noexcept
    {
      krys_debug_assert(_type == TokenType::Dimension);
      return utf8_stringview {_codePoints.data() + _originalTextLength,
                              _codePoints.size() - _originalTextLength};
    }

    void UnicodeRange(char32 start, char32 end) noexcept
    {
      krys_debug_assert(_type == TokenType::UnicodeRange);

      _unicodeRangeStart = start;
      _unicodeRangeEnd = end;
    }

    KRYS_NODISCARD char32 UnicodeRangeStart() const noexcept
    {
      krys_debug_assert(_type == TokenType::UnicodeRange);
      return _unicodeRangeStart;
    }

    KRYS_NODISCARD char32 UnicodeRangeEnd() const noexcept
    {
      krys_debug_assert(_type == TokenType::UnicodeRange);
      return _unicodeRangeEnd;
    }

    void Serialise(StringBuilder &builder, const Token *nextToken = nullptr,
                   TokenSerialisationMode mode = TokenSerialisationMode::Normal) const noexcept;

  private:
    KRYS_NODISCARD css::KeywordId IdentOrFunctionId() const noexcept
    {
      krys_debug_assert(_type == TokenType::Ident || _type == TokenType::Function);

      if (_keywordId == UncachedKeywordId)
      {
        _keywordId = static_cast<KeywordIdStorage>(KeywordIdFromName(IdentCodePoints()));
      }

      return static_cast<css::KeywordId>(_keywordId);
    }

    void AppendDataInternal(utf32_stringview codePoints) noexcept
    {
      _keywordId = UncachedKeywordId;
      _codePoints.clear();
      AppendEncoded(codePoints);
    }

    void AppendEncoded(utf32_stringview codePoints) noexcept
    {
      // Empty strings and URLs are valid, but Encode reports empty input as an error.
      if (codePoints.empty())
      {
        return;
      }

      auto encodeResult = krys::text::Encode<krys::text::UTF8>(codePoints);
      krys_debug_assert(encodeResult.Error == krys::text::EncodeError::None);
      _codePoints.append_range(encodeResult.Output);
    }
  };
}
