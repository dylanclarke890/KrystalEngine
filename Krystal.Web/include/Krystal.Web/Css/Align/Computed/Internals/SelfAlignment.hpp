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
#include "Krystal.Web/Css/Align/Used/SelfAlignment.hpp"

namespace krys::web::css::computed
{
  KRYS_NODISCARD css::used::SelfAlignment
    ResolveSelfAlignment(const AlignmentParts &parts,
                         Maybe<css::used::SelfAlignment> valueForDefault) noexcept;

  /// @brief The base of `align-self`, `justify-self`, `align-items` and `justify-items`.
  template <KeywordId... Cs>
  struct SelfAlignment : PackedAlignment<Cs...>
  {
    using Base = SelfAlignment;
    using PackedAlignment<Cs...>::PackedAlignment;

    /// @brief The alignment for layout.
    /// @param valueForDefault What `auto`, `normal` and `legacy` on its own resolve to, if not themselves.
    KRYS_NODISCARD css::used::SelfAlignment
      Resolve(Maybe<css::used::SelfAlignment> valueForDefault = null) const noexcept
    {
      return ResolveSelfAlignment(this->Parts(), valueForDefault);
    }
  };
}
