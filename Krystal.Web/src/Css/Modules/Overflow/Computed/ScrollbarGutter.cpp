/*
 * Copyright (C) 2023 Apple Inc. All rights reserved.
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
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/Css/Modules/Overflow/Computed/ScrollbarGutter.hpp"

#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/Overflow/Specified/ScrollbarGutter.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"

namespace krys::web::style
{
  // MARK: - Conversion

  css::computed::ScrollbarGutter
    CSSValueConversion<css::computed::ScrollbarGutter>::operator()(BuilderState &state,
                                                                   const css::Value &value) noexcept
  {
    const auto *gutter = RequiredDowncast<css::TypedValue<css::specified::ScrollbarGutter>>(state, value);
    if (!gutter)
    {
      return css::keywords::Auto {};
    }
    return krys::SwitchOn(
      gutter->Get().Value, [](css::keywords::Auto) -> css::computed::ScrollbarGutter
      { return css::keywords::Auto {}; }, [](css::keywords::Stable) -> css::computed::ScrollbarGutter
      { return css::keywords::Stable {}; }, [](const auto &) -> css::computed::ScrollbarGutter
      { return {css::keywords::Stable {}, css::keywords::BothEdges {}}; });
  }

  Ref<css::Value> CSSValueCreation<css::computed::ScrollbarGutter>::operator()(
    css::ValuePool &, const RenderStyle &, const css::computed::ScrollbarGutter &value) noexcept
  {
    using css::specified::ScrollbarGutter;
    if (value.IsStableBothEdges())
    {
      return css::TypedValue<ScrollbarGutter>::Create(
        ScrollbarGutter {css::SpaceSeparatedTuple {css::keywords::Stable {}, css::keywords::BothEdges {}}});
    }
    if (value.IsStable())
    {
      return css::TypedValue<ScrollbarGutter>::Create(ScrollbarGutter {css::keywords::Stable {}});
    }
    return css::TypedValue<ScrollbarGutter>::Create(ScrollbarGutter {css::keywords::Auto {}});
  }
}
