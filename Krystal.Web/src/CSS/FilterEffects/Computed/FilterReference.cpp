/*
 * Copyright (C) 2024-2025 Samuel Weinig <sam@webkit.org>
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

#include "Krystal.Web/CSS/FilterEffects/Computed/FilterReference.hpp"

#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputationContext.hpp"
#include "Krystal.Web/CSS/FilterEffects/Computed/Filter.hpp"
#include "Krystal.Web/CSS/FilterEffects/Specified/Types/FilterReference.hpp"

namespace krys::web::css
{
  KRYS_NODISCARD specified::FilterReference
    ToSpecifiedFilterReference(const computed::FilterReference &reference,
                               const ComputedStyle &style) noexcept
  {
    return {.Url = ToSpecified<specified::Url>(reference.Url, style)};
  }

  computed::FilterValue CreateFilterValue(const specified::FilterReference &filter,
                                          const ComputationContext &context) noexcept
  {
    auto url = ToComputedUrl(filter.Url, context.GetDocument());

    // FIXME: Unify all the fragment accessing/construction.
    utf8_stringview resolved = url.Resolved.String();
    auto fragment = resolved.starts_with(u8'#') ? StringAtom {resolved.substr(1)}
                                                : StringAtom {url.Resolved.FragmentIdentifier()};

    return computed::FilterReference {.Url = krys::move(url), .Fragment = krys::move(fragment)};
  }
}
