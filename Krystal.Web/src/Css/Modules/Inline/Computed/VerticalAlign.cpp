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

#include "Krystal.Web/Css/Modules/Inline/Computed/VerticalAlign.hpp"

#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/LengthWrapperBlending.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/LengthWrapperCSSValueConversion.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesBlending.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesCSSValueConversion.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValue.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"

namespace krys::web::style
{
  css::computed::VerticalAlign
    CSSValueConversion<css::computed::VerticalAlign>::operator()(BuilderState &state,
                                                                 const css::Value &value) noexcept
  {
    auto *primitiveValue = RequiredDowncast<css::PrimitiveValue>(state, value);
    if (!primitiveValue)
    {
      return css::keywords::Baseline {};
    }

    if (primitiveValue->IsValueId())
    {
      switch (primitiveValue->ValueId())
      {
        case css::ValueId::Baseline:               return css::keywords::Baseline {};
        case css::ValueId::Sub:                    return css::keywords::Sub {};
        case css::ValueId::Super:                  return css::keywords::Super {};
        case css::ValueId::Top:                    return css::keywords::Top {};
        case css::ValueId::TextTop:                return css::keywords::TextTop {};
        case css::ValueId::Middle:                 return css::keywords::Middle {};
        case css::ValueId::Bottom:                 return css::keywords::Bottom {};
        case css::ValueId::TextBottom:             return css::keywords::TextBottom {};
        case css::ValueId::InternalBaselineMiddle: return css::keywords::InternalBaselineMiddle {};
        default:                                   break;
      }

      state.SetCurrentPropertyInvalidAtComputedValueTime();
      return css::keywords::Baseline {};
    }

    return ConvertCSSValueToStyle<css::computed::VerticalAlignLength>(state, *primitiveValue);
  }

  // MARK: - Blending
  bool Blending<css::computed::VerticalAlign>::CanBlend(const css::computed::VerticalAlign &a,
                                                        const css::computed::VerticalAlign &b) noexcept
  {
    return a._value.index() == b._value.index();
  }

  bool Blending<css::computed::VerticalAlign>::RequiresInterpolationForAccumulativeIteration(
    const css::computed::VerticalAlign &a, const css::computed::VerticalAlign &b) noexcept
  {
    if (a._value.index() != b._value.index())
    {
      return true;
    }
    if (!a.IsLength())
    {
      return false;
    }
    return style::RequiresInterpolationForAccumulativeIteration(*a.TryLength(), *b.TryLength());
  }

  css::computed::VerticalAlign
    Blending<css::computed::VerticalAlign>::Blend(const css::computed::VerticalAlign &a,
                                                  const css::computed::VerticalAlign &b,
                                                  const BlendingContext &context) noexcept
  {
    if (!a.IsLength() || !b.IsLength())
    {
      return context.Progress < 0.5 ? a : b;
    }

    krys_debug_assert(CanBlend(a, b));
    return style::Blend(*a.TryLength(), *b.TryLength(), context);
  }
}
