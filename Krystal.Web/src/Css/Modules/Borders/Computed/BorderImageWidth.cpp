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

#include "Krystal.Web/Css/Modules/Borders/Computed/BorderImageWidth.hpp"

#include "Krystal.Web/Css/Values/BorderImageWidthValue.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValue.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"
#include "Krystal.Web/Style/Builder/BuilderState.hpp"
#include "Krystal.Web/Style/Values/Primitives/LengthWrapperBlending.hpp"
#include "Krystal.Web/Style/Values/Primitives/LengthWrapperCSSValueConversion.hpp"
#include "Krystal.Web/Style/Values/Primitives/NumericTypesBlending.hpp"
#include "Krystal.Web/Style/Values/Primitives/NumericTypesCSSValueConversion.hpp"
#include "Krystal.Web/Style/Values/Primitives/NumericTypesCSSValueCreation.hpp"

namespace krys::web::style
{
  using namespace css::literals;

  // MARK: - Conversion
  KRYS_NODISCARD static css::computed::BorderImageWidthValue
    ConvertBorderImageWidthValue(BuilderState &state, const css::Value &value) noexcept
  {
    auto *primitiveValue = RequiredDowncast<css::PrimitiveValue>(state, value);
    if (!primitiveValue)
    {
      return css::computed::BorderImageWidthValue {1_css_number};
    }

    if (primitiveValue->ValueId() == css::ValueId::Auto)
    {
      return css::keywords::Auto {};
    }

    if (primitiveValue->IsNumber())
    {
      return ConvertCSSValueToStyle<css::computed::BorderImageWidthValue::Number>(state, *primitiveValue);
    }
    return ConvertCSSValueToStyle<css::computed::BorderImageWidthValue::LengthPercentage>(state,
                                                                                          *primitiveValue);
  }

  css::computed::BorderImageWidth
    CSSValueConversion<css::computed::BorderImageWidth>::operator()(BuilderState &state,
                                                                    const css::Value &value) noexcept
  {
    if (auto *widthValue = DynamicDowncast<css::BorderImageWidthValue>(value))
    {
      auto &widths = widthValue->Widths();
      return css::computed::BorderImageWidth {
        ConvertBorderImageWidthValue(state, *widths.Top),
        ConvertBorderImageWidthValue(state, *widths.Right),
        ConvertBorderImageWidthValue(state, *widths.Bottom),
        ConvertBorderImageWidthValue(state, *widths.Left),
        widthValue->OverridesBorderWidths(),
      };
    }

    // Values coming from CSS Typed OM may not have been converted to a css::BorderImageWidthValue.
    return ConvertBorderImageWidthValue(state, value);
  }

  Ref<css::Value> CSSValueCreation<css::computed::BorderImageWidth>::operator()(
    css::ValuePool &pool, const RenderStyle &style, const css::computed::BorderImageWidth &value) noexcept
  {
    return css::BorderImageWidthValue::Create(
      {
        CreateCSSValue(pool, style, value.Values.Top()),
        CreateCSSValue(pool, style, value.Values.Right()),
        CreateCSSValue(pool, style, value.Values.Bottom()),
        CreateCSSValue(pool, style, value.Values.Left()),
      },
      value.LegacyWebkitBorderImage);
  }

  // MARK: - Blending
  inline bool Blending<css::computed::BorderImageWidthValue>::CanBlend(
    const css::computed::BorderImageWidthValue &a, const css::computed::BorderImageWidthValue &b) noexcept
  {
    if (a.HasSameType(b))
    {
      return true;
    }

    return (a.IsLengthPercentage() || a.IsNumber()) && (b.IsLengthPercentage() || b.IsNumber())
           && a.IsNumber() == b.IsNumber();
  }

  inline bool Blending<css::computed::BorderImageWidthValue>::RequiresInterpolationForAccumulativeIteration(
    const css::computed::BorderImageWidthValue &a, const css::computed::BorderImageWidthValue &b) noexcept
  {
    return a.IsCalculated() || b.IsCalculated() || !a.HasSameType(b);
  }

  inline css::computed::BorderImageWidthValue
    Blending<css::computed::BorderImageWidthValue>::Blend(const css::computed::BorderImageWidthValue &a,
                                                          const css::computed::BorderImageWidthValue &b,
                                                          const BlendingContext &context) noexcept
  {
    if (context.IsDiscrete)
    {
      krys_debug_assert(!context.Progress || context.Progress == 1);
      return context.Progress ? b : a;
    }

    return std::visit(krys::CreateVisitor([&]<typename T>(const T &a, const T &b) -> css::computed::BorderImageWidthValue
                                          { return style::Blend(a, b, context); },
                                          [&](const auto &, const auto &) -> css::computed::BorderImageWidthValue
                                          { krys_unreachable(); }),
                      a._value, b._value);
  }

  bool Blending<css::computed::BorderImageWidth>::CanBlend(const css::computed::BorderImageWidth &a,
                                                           const css::computed::BorderImageWidth &b) noexcept
  {
    if (a.LegacyWebkitBorderImage != b.LegacyWebkitBorderImage)
    {
      return false;
    }

    return style::CanBlend(a.Values.Top(), b.Values.Top())
           && style::CanBlend(a.Values.Right(), b.Values.Right())
           && style::CanBlend(a.Values.Bottom(), b.Values.Bottom())
           && style::CanBlend(a.Values.Left(), b.Values.Left());
  }

  bool Blending<css::computed::BorderImageWidth>::RequiresInterpolationForAccumulativeIteration(
    const css::computed::BorderImageWidth &a, const css::computed::BorderImageWidth &b) noexcept
  {
    return style::RequiresInterpolationForAccumulativeIteration(a.Values.Top(), b.Values.Top())
           && style::RequiresInterpolationForAccumulativeIteration(a.Values.Right(), b.Values.Right())
           && style::RequiresInterpolationForAccumulativeIteration(a.Values.Bottom(), b.Values.Bottom())
           && style::RequiresInterpolationForAccumulativeIteration(a.Values.Left(), b.Values.Left());
  }

  css::computed::BorderImageWidth
    Blending<css::computed::BorderImageWidth>::Blend(const css::computed::BorderImageWidth &a,
                                                     const css::computed::BorderImageWidth &b,
                                                     const BlendingContext &context) noexcept
  {
    if (context.IsDiscrete)
    {
      krys_debug_assert(!context.Progress || context.Progress == 1);
      return context.Progress ? b : a;
    }

    return css::computed::BorderImageWidth {
      style::Blend(a.Values.Top(), b.Values.Top(), context),
      style::Blend(a.Values.Right(), b.Values.Right(), context),
      style::Blend(a.Values.Bottom(), b.Values.Bottom(), context),
      style::Blend(a.Values.Left(), b.Values.Left(), context),
      (!context.Progress || !context.IsDiscrete ? a : b).LegacyWebkitBorderImage,
    };
  }
}
