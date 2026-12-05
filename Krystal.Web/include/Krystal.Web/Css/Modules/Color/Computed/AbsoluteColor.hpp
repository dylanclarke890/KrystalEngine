/*
 * Copyright (C) 2024 Apple Inc. All rights reserved.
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
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. AND ITS CONTRIBUTORS ``AS IS''
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
 * THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL APPLE INC. OR ITS CONTRIBUTORS
 * BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF
 * THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Web/Css/Modules/Color/ColorResolutionState.hpp"
#include "Krystal.Web/Css/Modules/Color/Computed/Color.hpp"
#include "Krystal.Web/Css/Modules/Color/Computed/ResolvedColor.hpp"
#include "Krystal.Web/Css/Modules/Color/Specified/AbsoluteColor.hpp"
#include "Krystal.Web/Css/Modules/Color/Specified/AbsoluteColorResolver.hpp"

namespace krys::web::style
{
  // NOTE: There is no style::AbsoluteColor<D> type. Style conversion of css::specified::AbsoluteColor<D>
  // yields a css::computed::ResolvedColor.
  template <typename D>
  KRYS_NODISCARD css::computed::Color ToStyleColor(const css::specified::AbsoluteColor<D> &unresolved,
                                                   ColorResolutionState &state) noexcept
  {
    ColorResolutionStateNester nester {state};

    auto resolver = css::specified::AbsoluteColorResolver<D> {.Components = unresolved.Components,
                                                              .NestingLevel = state.NestingLevel};

    return css::computed::Color {
      css::computed::ResolvedColor {css::specified::Resolve(krys::move(resolver), state.ConversionData)}};
  }
}
