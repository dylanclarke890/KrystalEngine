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
#include "Krystal.Web/Css/Values/Internals/KeywordMappings.hpp"

namespace krys::web::css::computed
{
  /// @brief How an element's text takes part in the bidirectional algorithm.
  // <'unicode-bidi'> = normal | embed | isolate | bidi-override | isolate-override | plaintext
  // https://www.w3.org/TR/css-writing-modes-3/#propdef-unicode-bidi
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

  KRYS_NODISCARD constexpr bool IsIsolated(UnicodeBidi unicodeBidi) noexcept
  {
    return unicodeBidi == UnicodeBidi::Isolate || unicodeBidi == UnicodeBidi::IsolateOverride
           || unicodeBidi == UnicodeBidi::Plaintext;
  }

  KRYS_NODISCARD constexpr bool IsOverride(UnicodeBidi unicodeBidi) noexcept
  {
    return unicodeBidi == UnicodeBidi::Override || unicodeBidi == UnicodeBidi::IsolateOverride;
  }
}

namespace krys::web
{
  KRYS_NODISCARD constexpr css::ValueId ToValueId(css::computed::UnicodeBidi e) noexcept
  {
    switch (e)
    {
      case css::computed::UnicodeBidi::Normal:          return css::ValueId::Normal;
      case css::computed::UnicodeBidi::Embed:           return css::ValueId::Embed;
      case css::computed::UnicodeBidi::Override:        return css::ValueId::BidiOverride;
      case css::computed::UnicodeBidi::Isolate:         return css::ValueId::Isolate;
      case css::computed::UnicodeBidi::IsolateOverride: return css::ValueId::IsolateOverride;
      case css::computed::UnicodeBidi::Plaintext:       return css::ValueId::Plaintext;
    }
    krys_debug_assert_msg(false, "Unexpected value");
    return css::ValueId::Invalid;
  }

  template <>
  KRYS_NODISCARD constexpr css::computed::UnicodeBidi FromValueId(css::ValueId valueID) noexcept
  {
    switch (valueID)
    {
      case css::ValueId::Normal:          return css::computed::UnicodeBidi::Normal;
      case css::ValueId::Embed:           return css::computed::UnicodeBidi::Embed;
      case css::ValueId::BidiOverride:    return css::computed::UnicodeBidi::Override;
      case css::ValueId::Isolate:         return css::computed::UnicodeBidi::Isolate;
      case css::ValueId::IsolateOverride: return css::computed::UnicodeBidi::IsolateOverride;
      case css::ValueId::Plaintext:       return css::computed::UnicodeBidi::Plaintext;
      default:                            break;
    }
    krys_debug_assert_msg(false, "Unexpected value");
    return css::computed::UnicodeBidi::Normal;
  }
}
