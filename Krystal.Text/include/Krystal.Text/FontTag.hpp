/*
 * Copyright (C) 2011 Google Inc. All rights reserved.
 * Copyright (C) 2016-2023 Apple Inc. All rights reserved.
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

#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/Array.hpp"
#include "Krystal.Core/Containers/Span.hpp"
#include "Krystal.Core/Hashing/FastHash.hpp"
#include "Krystal.Core/Numeric.hpp"

namespace krys::text
{
  /// @brief An OpenType tag: four characters naming a table, a feature or a variation axis, e.g. `liga` or
  /// `wght`.
  using FontTag = Array<char, 4>;

  /// @brief The tag a four-character string literal spells, e.g. `ToFontTag("liga")`.
  KRYS_NODISCARD inline FontTag ToFontTag(Span<const char, 5> nullTerminatedString) noexcept
  {
    krys_debug_assert(nullTerminatedString[4] == '\0');
    return {nullTerminatedString[0], nullTerminatedString[1], nullTerminatedString[2],
            nullTerminatedString[3]};
  }

  /// @brief The big-endian integer @p tag's characters spell, which is how OpenType files, FreeType and
  /// HarfBuzz hold tags.
  KRYS_NODISCARD constexpr uint32 FontTagValue(const FontTag &tag) noexcept
  {
    return (static_cast<uint32>(static_cast<uint8>(tag[0])) << 24)
           | (static_cast<uint32>(static_cast<uint8>(tag[1])) << 16)
           | (static_cast<uint32>(static_cast<uint8>(tag[2])) << 8)
           | static_cast<uint32>(static_cast<uint8>(tag[3]));
  }

  /// @brief The integer a four-character string literal's tag is, e.g. `FontTagValue("wght")`.
  KRYS_NODISCARD inline uint32 FontTagValue(Span<const char, 5> nullTerminatedString) noexcept
  {
    return FontTagValue(ToFontTag(nullTerminatedString));
  }

  /// @brief Hashes a tag as its integer, so `HashMap` can key on tags.
  struct FontTagHash
  {
    KRYS_NODISCARD static size_t Hash(const FontTag &tag) noexcept
    {
      return FastHash<uint32> {}(FontTagValue(tag));
    }

    KRYS_NODISCARD size_t operator()(const FontTag &tag) const noexcept
    {
      return Hash(tag);
    }
  };
}
