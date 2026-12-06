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

#include "Krystal.Web/Css/Modules/Sizing/Computed/ContainIntrinsicSize.hpp"

#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/Sizing/Specified/ContainIntrinsicSize.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesBlending.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesConversions.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"

namespace krys::web::style
{
  css::computed::ContainIntrinsicSize
    CSSValueConversion<css::computed::ContainIntrinsicSize>::operator()(BuilderState &state,
                                                                        const css::Value &value) noexcept
  {
    using Computed = css::computed::ContainIntrinsicSize;
    const auto *size = RequiredDowncast<css::TypedValue<css::specified::ContainIntrinsicSize>>(state, value);
    if (!size)
    {
      return css::keywords::None {};
    }

    const auto &specified = size->Get();
    return krys::SwitchOn(
      specified.Size,
      [&](css::keywords::None) -> Computed
      {
        if (specified.Auto)
        {
          return {css::keywords::Auto {}, css::keywords::None {}};
        }
        return css::keywords::None {};
      },
      [&](const css::specified::Length<css::NonNegative, float> &length) -> Computed
      {
        // The length isn't zoomed.
        auto computed = Computed::Length {
          ConvertToStyle(length, state.CssToLengthConversionData().CopyWithAdjustedZoom(1.0f))};
        if (specified.Auto)
        {
          return {css::keywords::Auto {}, computed};
        }
        return computed;
      });
  }

  Ref<css::Value> CSSValueCreation<css::computed::ContainIntrinsicSize>::operator()(
    css::ValuePool &, const RenderStyle &style, const css::computed::ContainIntrinsicSize &value) noexcept
  {
    css::specified::ContainIntrinsicSize specified {.Size = css::keywords::None {}};
    if (value.HasAuto())
    {
      specified.Auto = css::keywords::Auto {};
    }
    if (auto length = value.TryLength())
    {
      specified.Size = ConvertToCSS(*length, style);
    }
    return css::TypedValue<css::specified::ContainIntrinsicSize>::Create(krys::move(specified));
  }

  // MARK: - Blending

  bool Blending<css::computed::ContainIntrinsicSize>::CanBlend(
    const css::computed::ContainIntrinsicSize &a, const css::computed::ContainIntrinsicSize &b) noexcept
  {
    return a._type == b._type && a.HasLength();
  }

  css::computed::ContainIntrinsicSize
    Blending<css::computed::ContainIntrinsicSize>::Blend(const css::computed::ContainIntrinsicSize &a,
                                                         const css::computed::ContainIntrinsicSize &b,
                                                         const BlendingContext &context) noexcept
  {
    if (context.IsDiscrete)
    {
      krys_debug_assert(!context.Progress || context.Progress == 1);
      return context.Progress ? b : a;
    }

    krys_debug_assert(a._type == b._type);
    krys_debug_assert(a.HasLength());

    return css::computed::ContainIntrinsicSize {a._type, style::Blend(a._length, b._length, context)};
  }
}
