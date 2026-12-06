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

#include "Krystal.Web/Css/Modules/Sizing/Computed/AspectRatio.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"

#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/Sizing/Specified/AspectRatio.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesConversions.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValue.hpp"
#include "Krystal.Web/Css/Values/ValueList.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"

namespace krys::web::style
{
  css::computed::AspectRatio
    CSSValueConversion<css::computed::AspectRatio>::operator()(BuilderState &state,
                                                               const css::Value &value) noexcept
  {
    const auto &aspectRatio = Downcast<css::TypedValue<css::specified::AspectRatio>>(value).Get();
    if (!aspectRatio.Ratio)
    {
      return css::keywords::Auto {};
    }
    auto ratio = ConvertToStyle(*aspectRatio.Ratio, state);
    if (aspectRatio.Auto)
    {
      return {css::keywords::Auto {}, ratio};
    }
    return ratio;
  }

  Ref<css::Value>
    CSSValueCreation<css::computed::AspectRatio>::operator()(css::ValuePool &, const RenderStyle &style,
                                                             const css::computed::AspectRatio &value) noexcept
  {
    css::specified::AspectRatio aspectRatio;
    if (value.IsAuto() || value.IsAutoAndRatio())
    {
      aspectRatio.Auto = css::keywords::Auto {};
    }
    if (!value.IsAuto())
    {
      aspectRatio.Ratio = ConvertToCSS(*value.TryRatio(), style);
    }
    return css::TypedValue<css::specified::AspectRatio>::Create(krys::move(aspectRatio));
  }

  // MARK: - Blending

  bool Blending<css::computed::AspectRatio>::CanBlend(const css::computed::AspectRatio &a,
                                                      const css::computed::AspectRatio &b) noexcept
  {
    return (a.IsRatio() && b.IsRatio()) || (a.IsAutoAndRatio() && b.IsAutoAndRatio());
  }

  css::computed::AspectRatio Blending<css::computed::AspectRatio>::Blend(
    const css::computed::AspectRatio &a, const css::computed::AspectRatio &b, const RenderStyle &aStyle,
    const RenderStyle &bStyle, const BlendingContext &context) noexcept
  {
    if (context.IsDiscrete)
    {
      krys_debug_assert(!context.Progress || context.Progress == 1);
      return context.Progress ? b : a;
    }

    krys_debug_assert(a._type == b._type);
    auto blendedRatio =
      web::Blend(std::log(aStyle.LogicalAspectRatio()), std::log(bStyle.LogicalAspectRatio()), context);
    return css::computed::AspectRatio {
      a._type, css::computed::Ratio {.Numerator = {std::exp(blendedRatio)}, .Denominator = {1}}};
  }
}
