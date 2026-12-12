/*
 * Copyright (C) 2025 Samuel Weinig <sam@webkit.org>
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
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Align/Computed/Internals/PackedAlignment.hpp"
#include "Krystal.Web/Css/Align/Used/ContentAlignment.hpp"

namespace krys::web::css::computed
{
  KRYS_NODISCARD css::used::ContentAlignment
    ResolveContentAlignment(const AlignmentParts &parts,
                            Maybe<css::used::ContentAlignment> valueForNormal) noexcept;

  /// @brief The base of `align-content` and `justify-content`.
  template <KeywordId... Cs>
  struct ContentAlignment : PackedAlignment<Cs...>
  {
    using Base = ContentAlignment;
    using PackedAlignment<Cs...>::PackedAlignment;

    /// @brief The alignment for layout.
    /// @param valueForNormal What `normal` resolves to, if not itself.
    KRYS_NODISCARD css::used::ContentAlignment
      Resolve(Maybe<css::used::ContentAlignment> valueForNormal = null) const noexcept
    {
      return ResolveContentAlignment(this->Parts(), valueForNormal);
    }
  };
}
