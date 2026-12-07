/*
 * Copyright (C) 2020 Apple Inc. All rights reserved.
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

#include "Krystal.Web/Css/Modules/Grid/Computed/GridTrackSizes.hpp"

#include "Krystal.Core/Memory/NeverDestroyed.hpp"
#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/Grid/Specified/GridTrackSizes.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"

namespace krys::web::css::computed
{
  const GridTrackSize &GridTrackSizeDefaulter::operator()() const noexcept
  {
    static NeverDestroyed<GridTrackSize> staticValue {css::keywords::Auto {}};
    return *staticValue;
  }
}

namespace krys::web::style
{
  // MARK: - Conversion

  css::computed::GridTrackSizes
    CSSValueConversion<css::computed::GridTrackSizes>::operator()(BuilderState &state,
                                                                  const css::Value &value) noexcept
  {
    const auto *typed = RequiredDowncast<css::TypedValue<css::specified::GridTrackSizes>>(state, value);
    if (!typed)
    {
      return css::keywords::Auto {};
    }
    return css::computed::GridTrackSizeList(
      std::from_range, typed->Get()
                         | std::views::transform([&](const css::specified::GridTrackSize &size)
                                                 { return ConvertToStyle(size, state); }));
  }

  Ref<css::Value> CSSValueCreation<css::computed::GridTrackSizes>::operator()(
    css::ValuePool &, const RenderStyle &style, const css::computed::GridTrackSizes &value) noexcept
  {
    return css::TypedValue<css::specified::GridTrackSizes>::Create(css::specified::GridTrackSizes(
      std::from_range, value
                         | std::views::transform([&](const css::computed::GridTrackSize &size)
                                                 { return ConvertToCSS(size, style); })));
  }
}
