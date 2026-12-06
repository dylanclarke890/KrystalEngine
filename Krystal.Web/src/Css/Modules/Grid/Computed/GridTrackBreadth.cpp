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
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/Css/Modules/Grid/Computed/GridTrackBreadth.hpp"

#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/LengthWrapperBlending.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/LengthWrapperCSSValueConversion.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesBlending.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesCSSValueConversion.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValue.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"

namespace krys::web::style
{
  // MARK: - Conversion
  css::computed::GridTrackBreadth CSSValueConversion<css::computed::GridTrackBreadth>::operator()(
    BuilderState &state, const css::PrimitiveValue &primitiveValue) noexcept
  {
    if (primitiveValue.IsFlex())
    {
      return ConvertCSSValueToStyle<css::computed::Flex<css::NonNegative>>(state, primitiveValue);
    }
    return ConvertCSSValueToStyle<css::computed::GridTrackBreadthLength>(state, primitiveValue);
  }

  // MARK: - Blending
  css::computed::GridTrackBreadth
    Blending<css::computed::GridTrackBreadth>::Blend(const css::computed::GridTrackBreadth &from,
                                                     const css::computed::GridTrackBreadth &to,
                                                     const BlendingContext &context) noexcept
  {
    if (from.IsFlex() != to.IsFlex())
    {
      return context.Progress < 0.5 ? from : to;
    }

    if (from.IsFlex())
    {
      return style::Blend(from.GetFlex(), to.GetFlex(), context);
    }
    return style::Blend(from.Length(), to.Length(), context);
  }
}
