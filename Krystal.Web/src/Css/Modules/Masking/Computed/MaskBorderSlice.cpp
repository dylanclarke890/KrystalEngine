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

#include "Krystal.Web/Css/Modules/Masking/Computed/MaskBorderSlice.hpp"

#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesBlending.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesCSSValueConversion.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesCSSValueCreation.hpp"
#include "Krystal.Web/Css/Values/BorderImageSliceValue.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValue.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"

namespace krys::web::style
{
  using namespace css::literals;

  // MARK: - Conversion
  KRYS_NODISCARD static css::computed::MaskBorderSliceValue
    ConvertMaskBorderSliceValue(BuilderState &state, const css::Value &value) noexcept
  {
    auto *primitiveValue = RequiredDowncast<css::PrimitiveValue>(state, value);
    if (!primitiveValue)
    {
      return css::computed::MaskBorderSliceValue {0_css_number};
    }

    if (primitiveValue->IsNumber())
    {
      return ConvertCSSValueToStyle<css::computed::MaskBorderSliceValue::Number>(state, *primitiveValue);
    }
    return ConvertCSSValueToStyle<css::computed::MaskBorderSliceValue::Percentage>(state, *primitiveValue);
  }

  css::computed::MaskBorderSlice
    CSSValueConversion<css::computed::MaskBorderSlice>::operator()(BuilderState &state,
                                                                   const css::Value &value) noexcept
  {
    if (auto *sliceValue = DynamicDowncast<css::BorderImageSliceValue>(value))
    {
      auto &slices = sliceValue->Slices();
      return css::computed::MaskBorderSlice {
        ConvertMaskBorderSliceValue(state, *slices.Top),
        ConvertMaskBorderSliceValue(state, *slices.Right),
        ConvertMaskBorderSliceValue(state, *slices.Bottom),
        ConvertMaskBorderSliceValue(state, *slices.Left),
        sliceValue->Fill() ? Maybe<css::keywords::Fill> {css::keywords::Fill {}} : std::nullopt,
      };
    }

    // Values coming from CSS Typed OM may not have been converted to a css::BorderImageSliceValue.
    return ConvertMaskBorderSliceValue(state, value);
  }

  Ref<css::Value> CSSValueCreation<css::computed::MaskBorderSlice>::operator()(
    css::ValuePool &pool, const RenderStyle &style, const css::computed::MaskBorderSlice &value) noexcept
  {
    return css::BorderImageSliceValue::Create(
      {
        CreateCSSValue(pool, style, value.Values.Top()),
        CreateCSSValue(pool, style, value.Values.Right()),
        CreateCSSValue(pool, style, value.Values.Bottom()),
        CreateCSSValue(pool, style, value.Values.Left()),
      },
      value.Fill.has_value());
  }

  // MARK: - Blending
  inline bool Blending<css::computed::MaskBorderSliceValue>::CanBlend(
    const css::computed::MaskBorderSliceValue &a, const css::computed::MaskBorderSliceValue &b) noexcept
  {
    return a.HasSameType(b);
  }

  inline bool Blending<css::computed::MaskBorderSliceValue>::RequiresInterpolationForAccumulativeIteration(
    const css::computed::MaskBorderSliceValue &a, const css::computed::MaskBorderSliceValue &b) noexcept
  {
    return !a.HasSameType(b);
  }

  inline css::computed::MaskBorderSliceValue
    Blending<css::computed::MaskBorderSliceValue>::Blend(const css::computed::MaskBorderSliceValue &a,
                                                         const css::computed::MaskBorderSliceValue &b,
                                                         const BlendingContext &context) noexcept
  {
    if (context.IsDiscrete)
    {
      krys_debug_assert(!context.Progress || context.Progress == 1);
      return context.Progress ? b : a;
    }

    return std::visit(
      krys::CreateVisitor([&]<typename T>(const T &a, const T &b) -> css::computed::MaskBorderSliceValue
                          { return style::Blend(a, b, context); },
                          [&](const auto &, const auto &) -> css::computed::MaskBorderSliceValue
                          { krys_unreachable(); }),
      a._value, b._value);
  }

  bool Blending<css::computed::MaskBorderSlice>::CanBlend(const css::computed::MaskBorderSlice &a,
                                                          const css::computed::MaskBorderSlice &b) noexcept
  {
    if (a.Fill != b.Fill)
    {
      return false;
    }

    return style::CanBlend(a.Values.Top(), b.Values.Top())
           && style::CanBlend(a.Values.Right(), b.Values.Right())
           && style::CanBlend(a.Values.Bottom(), b.Values.Bottom())
           && style::CanBlend(a.Values.Left(), b.Values.Left());
  }

  bool Blending<css::computed::MaskBorderSlice>::RequiresInterpolationForAccumulativeIteration(
    const css::computed::MaskBorderSlice &a, const css::computed::MaskBorderSlice &b) noexcept
  {
    return style::RequiresInterpolationForAccumulativeIteration(a.Values.Top(), b.Values.Top())
           && style::RequiresInterpolationForAccumulativeIteration(a.Values.Right(), b.Values.Right())
           && style::RequiresInterpolationForAccumulativeIteration(a.Values.Bottom(), b.Values.Bottom())
           && style::RequiresInterpolationForAccumulativeIteration(a.Values.Left(), b.Values.Left());
  }

  css::computed::MaskBorderSlice
    Blending<css::computed::MaskBorderSlice>::Blend(const css::computed::MaskBorderSlice &a,
                                                    const css::computed::MaskBorderSlice &b,
                                                    const BlendingContext &context) noexcept
  {
    if (context.IsDiscrete)
    {
      krys_debug_assert(!context.Progress || context.Progress == 1);
      return context.Progress ? b : a;
    }

    return css::computed::MaskBorderSlice {
      style::Blend(a.Values.Top(), b.Values.Top(), context),
      style::Blend(a.Values.Right(), b.Values.Right(), context),
      style::Blend(a.Values.Bottom(), b.Values.Bottom(), context),
      style::Blend(a.Values.Left(), b.Values.Left(), context),
      (!context.Progress || !context.IsDiscrete ? a : b).Fill,
    };
  }
}
