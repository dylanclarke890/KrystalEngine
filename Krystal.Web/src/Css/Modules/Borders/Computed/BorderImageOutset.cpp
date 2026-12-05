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

#include "Krystal.Web/Css/Modules/Borders/Computed/BorderImageOutset.hpp"

#include "Krystal.Web/Css/Values/PrimitiveValue.hpp"
#include "Krystal.Web/Css/Values/QuadValue.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"
#include "Krystal.Web/Style/Builder/BuilderState.hpp"
#include "Krystal.Web/Style/Values/Primitives/NumericTypesBlending.hpp"
#include "Krystal.Web/Style/Values/Primitives/NumericTypesCSSValueConversion.hpp"
#include "Krystal.Web/Style/Values/Primitives/NumericTypesCSSValueCreation.hpp"

namespace krys::web::style
{
  using namespace css::literals;

  // MARK: - Conversion
  KRYS_NODISCARD static css::computed::BorderImageOutsetValue
    ConvertBorderImageOutsetValue(BuilderState &state, const css::Value &value) noexcept
  {
    auto *primitiveValue = RequiredDowncast<css::PrimitiveValue>(state, value);
    if (!primitiveValue)
    {
      return css::computed::BorderImageOutsetValue {0_css_number};
    }

    if (primitiveValue->IsNumber())
    {
      return ConvertCSSValueToStyle<css::computed::BorderImageOutsetValue::Number>(state, *primitiveValue);
    }
    return ConvertCSSValueToStyle<css::computed::BorderImageOutsetValue::Length>(state, *primitiveValue);
  }

  css::computed::BorderImageOutset
    CSSValueConversion<css::computed::BorderImageOutset>::operator()(BuilderState &state,
                                                                     const css::Value &value) noexcept
  {
    if (auto *quadValue = DynamicDowncast<css::QuadValue>(value))
    {
      auto &quad = quadValue->Sides();
      return css::computed::BorderImageOutset {
        ConvertBorderImageOutsetValue(state, *quad.Top),
        ConvertBorderImageOutsetValue(state, *quad.Right),
        ConvertBorderImageOutsetValue(state, *quad.Bottom),
        ConvertBorderImageOutsetValue(state, *quad.Left),
      };
    }

    // Values coming from CSS Typed OM may not have been converted to a Quad.
    return ConvertBorderImageOutsetValue(state, value);
  }

  Ref<css::Value> CSSValueCreation<css::computed::BorderImageOutset>::operator()(
    css::ValuePool &pool, const RenderStyle &style, const css::computed::BorderImageOutset &value) noexcept
  {
    return css::QuadValue::Create({
      CreateCSSValue(pool, style, value.Values.Top()),
      CreateCSSValue(pool, style, value.Values.Right()),
      CreateCSSValue(pool, style, value.Values.Bottom()),
      CreateCSSValue(pool, style, value.Values.Left()),
    });
  }

  // MARK: - Blending
  inline bool Blending<css::computed::BorderImageOutsetValue>::CanBlend(
    const css::computed::BorderImageOutsetValue &a, const css::computed::BorderImageOutsetValue &b) noexcept
  {
    return a.HasSameType(b);
  }

  inline bool Blending<css::computed::BorderImageOutsetValue>::RequiresInterpolationForAccumulativeIteration(
    const css::computed::BorderImageOutsetValue &a, const css::computed::BorderImageOutsetValue &b) noexcept
  {
    return !a.HasSameType(b);
  }

  inline css::computed::BorderImageOutsetValue
    Blending<css::computed::BorderImageOutsetValue>::Blend(const css::computed::BorderImageOutsetValue &a,
                                                           const css::computed::BorderImageOutsetValue &b,
                                                           const BlendingContext &context) noexcept
  {
    if (!a.HasSameType(b))
    {
      return css::computed::BorderImageOutsetValue {0_css_px};
    }

    if (!context.Progress && context.IsReplace())
    {
      return a;
    }
    if (context.Progress == 1 && context.IsReplace())
    {
      return b;
    }

    return std::visit(krys::CreateVisitor([&]<typename T>(const T &a, const T &b) -> css::computed::BorderImageOutsetValue
                                          { return style::Blend(a, b, context); },
                                          [&](const auto &, const auto &) -> css::computed::BorderImageOutsetValue
                                          { krys_unreachable(); }),
                      a._value, b._value);
  }

  bool
    Blending<css::computed::BorderImageOutset>::CanBlend(const css::computed::BorderImageOutset &a,
                                                         const css::computed::BorderImageOutset &b) noexcept
  {
    return style::CanBlend(a.Values.Top(), b.Values.Top())
           && style::CanBlend(a.Values.Right(), b.Values.Right())
           && style::CanBlend(a.Values.Bottom(), b.Values.Bottom())
           && style::CanBlend(a.Values.Left(), b.Values.Left());
  }

  bool Blending<css::computed::BorderImageOutset>::RequiresInterpolationForAccumulativeIteration(
    const css::computed::BorderImageOutset &a, const css::computed::BorderImageOutset &b) noexcept
  {
    return style::RequiresInterpolationForAccumulativeIteration(a.Values.Top(), b.Values.Top())
           && style::RequiresInterpolationForAccumulativeIteration(a.Values.Right(), b.Values.Right())
           && style::RequiresInterpolationForAccumulativeIteration(a.Values.Bottom(), b.Values.Bottom())
           && style::RequiresInterpolationForAccumulativeIteration(a.Values.Left(), b.Values.Left());
  }

  css::computed::BorderImageOutset
    Blending<css::computed::BorderImageOutset>::Blend(const css::computed::BorderImageOutset &a,
                                                      const css::computed::BorderImageOutset &b,
                                                      const BlendingContext &context) noexcept
  {
    if (context.IsDiscrete)
    {
      krys_debug_assert(!context.Progress || context.Progress == 1);
      return context.Progress ? b : a;
    }

    return css::computed::BorderImageOutset {
      style::Blend(a.Values.Top(), b.Values.Top(), context),
      style::Blend(a.Values.Right(), b.Values.Right(), context),
      style::Blend(a.Values.Bottom(), b.Values.Bottom(), context),
      style::Blend(a.Values.Left(), b.Values.Left(), context),
    };
  }
}
