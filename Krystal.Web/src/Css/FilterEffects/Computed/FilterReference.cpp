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

#include "Krystal.Web/Css/FilterEffects/Computed/FilterReference.hpp"

#include "Krystal.Web/Css/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/FilterEffects/Computed/Filter.hpp"
#include "Krystal.Web/Css/FilterEffects/Specified/FilterReference.hpp"
#include "Krystal.Web/Dom/Nodes/Document.hpp"

namespace krys::web::style
{
  KRYS_NODISCARD css::specified::FilterReference
    ToSpecifiedFilterReference(const css::computed::FilterReference &reference,
                               const RenderStyle &style) noexcept
  {
    return {.Url = css::ConvertToSpecified<css::specified::Url>(reference.Url, style)};
  }

  css::computed::FilterValue CreateFilterValue(const css::specified::FilterReference &filter,
                                               const BuilderState &state) noexcept
  {
    auto url = ToComputedUrl(filter.Url, state.GetDocument());

    // FIXME: Unify all the fragment accessing/construction.
    utf8_stringview resolved = url.Resolved.String();
    auto fragment = resolved.starts_with(u8'#') ? StringAtom {resolved.substr(1)}
                                                : StringAtom {url.Resolved.FragmentIdentifier()};

    return css::computed::FilterReference {.Url = krys::move(url), .Fragment = krys::move(fragment)};
  }
}
