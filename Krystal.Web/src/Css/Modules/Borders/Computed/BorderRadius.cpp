/*
 * Copyright (C) 2024-2025 Samuel Weinig <sam@webkit.org>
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

#include "Krystal.Web/Css/Modules/Borders/Computed/BorderRadius.hpp"

#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesConversions.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesCSSValueConversion.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesEvaluation.hpp"
#include "Krystal.Web/Css/Modules/Values/Units.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"

namespace krys::web::style
{
  using namespace css::literals;

  // MARK: - Conversion
  css::specified::BorderRadius
    ToCSS<css::computed::BorderRadius>::operator()(const css::computed::BorderRadius &value,
                                                   const RenderStyle &style) noexcept
  {
    return {
      .Horizontal {
        ConvertToCSS(value.TopLeft().Width(), style),
        ConvertToCSS(value.TopRight().Width(), style),
        ConvertToCSS(value.BottomRight().Width(), style),
        ConvertToCSS(value.BottomLeft().Width(), style),
      },
      .Vertical {
        ConvertToCSS(value.TopLeft().Height(), style),
        ConvertToCSS(value.TopRight().Height(), style),
        ConvertToCSS(value.BottomRight().Height(), style),
        ConvertToCSS(value.BottomLeft().Height(), style),
      },
    };
  }

  css::computed::BorderRadius
    ToStyle<css::specified::BorderRadius>::operator()(const css::specified::BorderRadius &value,
                                                      const BuilderState &state) noexcept
  {
    return {
      ConvertToStyle(value.TopLeft(), state),
      ConvertToStyle(value.TopRight(), state),
      ConvertToStyle(value.BottomLeft(), state),
      ConvertToStyle(value.BottomRight(), state),
    };
  }

  css::computed::BorderRadiusValue
    CSSValueConversion<css::computed::BorderRadiusValue>::operator()(BuilderState &state,
                                                                     const css::Value &value) noexcept
  {
    const auto *corner =
      RequiredDowncast<css::TypedValue<css::specified::BorderRadius::Corner>>(state, value);
    if (!corner)
    {
      return {0_css_px, 0_css_px};
    }
    return {ConvertToStyle(corner->Get().Width(), state), ConvertToStyle(corner->Get().Height(), state)};
  }

  Ref<css::Value> CSSValueCreation<css::computed::BorderRadiusValue>::operator()(
    css::ValuePool &, const RenderStyle &style, const css::computed::BorderRadiusValue &value) noexcept
  {
    return css::TypedValue<css::specified::BorderRadius::Corner>::Create(
      css::specified::BorderRadius::Corner {ConvertToCSS(value.Width(), style),
                                            ConvertToCSS(value.Height(), style)});
  }

  // MARK: - Evaluation
  RoundedRect::Radii Evaluation<css::computed::BorderRadius, RoundedRect::Radii>::operator()(
    const css::computed::BorderRadius &value, SizeF referenceSize, ZoomNeeded token) noexcept
  {
    return {
      Evaluate<SizeF>(value.TopLeft(), referenceSize, token),
      Evaluate<SizeF>(value.TopRight(), referenceSize, token),
      Evaluate<SizeF>(value.BottomLeft(), referenceSize, token),
      Evaluate<SizeF>(value.BottomRight(), referenceSize, token),
    };
  }

  LayoutRoundedRect::Radii Evaluation<css::computed::BorderRadius, LayoutRoundedRect::Radii>::operator()(
    const css::computed::BorderRadius &value, LayoutSize referenceSize, ZoomNeeded token) noexcept
  {
    return {
      Evaluate<LayoutSize>(value.TopLeft(), referenceSize, token),
      Evaluate<LayoutSize>(value.TopRight(), referenceSize, token),
      Evaluate<LayoutSize>(value.BottomLeft(), referenceSize, token),
      Evaluate<LayoutSize>(value.BottomRight(), referenceSize, token),
    };
  }
}
