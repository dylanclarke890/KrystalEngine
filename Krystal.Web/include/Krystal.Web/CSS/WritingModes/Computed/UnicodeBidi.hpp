/*
 * Copyright (C) 2011 Google, Inc. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. ``AS IS'' AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL APPLE INC. OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordEnum.hpp"

namespace krys::web::css::computed
{
  /// @brief How an element's text takes part in the bidirectional algorithm.
  /// @see https://www.w3.org/TR/css-writing-modes-3/#propdef-unicode-bidi
  enum class UnicodeBidi : uint8
  {
    Normal,
    Embed,
    Override,
    Isolate,
    Plaintext,
    IsolateOverride,
  };

  consteval UnicodeBidi MaxEnumValue(UnicodeBidi) noexcept
  {
    return UnicodeBidi::IsolateOverride;
  }

  consteval auto EnumKeywords(UnicodeBidi) noexcept
  {
    return KeywordTable<UnicodeBidi>({
      {UnicodeBidi::Normal, KeywordId::Normal},
      {UnicodeBidi::Embed, KeywordId::Embed},
      {UnicodeBidi::Override, KeywordId::BidiOverride},
      {UnicodeBidi::Isolate, KeywordId::Isolate},
      {UnicodeBidi::Plaintext, KeywordId::Plaintext},
      {UnicodeBidi::IsolateOverride, KeywordId::IsolateOverride},
    });
  }

  KRYS_NODISCARD constexpr bool IsIsolated(UnicodeBidi unicodeBidi) noexcept
  {
    return unicodeBidi == UnicodeBidi::Isolate || unicodeBidi == UnicodeBidi::IsolateOverride
           || unicodeBidi == UnicodeBidi::Plaintext;
  }

  KRYS_NODISCARD constexpr bool IsOverride(UnicodeBidi unicodeBidi) noexcept
  {
    return unicodeBidi == UnicodeBidi::Override || unicodeBidi == UnicodeBidi::IsolateOverride;
  }

  /// @brief What @p unicodeBidi computes to on ruby containers and internal ruby boxes, which are isolated.
  /// @see https://drafts.csswg.org/css-ruby-1/#bidi
  KRYS_NODISCARD constexpr UnicodeBidi IsolateForRuby(UnicodeBidi unicodeBidi) noexcept
  {
    if (IsIsolated(unicodeBidi))
    {
      return unicodeBidi;
    }
    return IsOverride(unicodeBidi) ? UnicodeBidi::IsolateOverride : UnicodeBidi::Isolate;
  }

  KRYS_NODISCARD constexpr UnicodeBidi InitialUnicodeBidi() noexcept
  {
    return UnicodeBidi::Normal;
  }
}
