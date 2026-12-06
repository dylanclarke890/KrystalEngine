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

#include "Krystal.Web/Css/Modules/ScrollSnap/Computed/ScrollMargin.hpp"

#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesCSSValueConversion.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesEvaluation.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutRect.hpp"

namespace krys::web::style
{
  // MARK: - Conversion
  css::computed::ScrollMarginEdge
    CSSValueConversion<css::computed::ScrollMarginEdge>::operator()(BuilderState &state,
                                                                    const css::Value &value) noexcept
  {
    return css::computed::ScrollMarginEdge {ConvertCSSValueToStyle<css::computed::Length<>>(state, value)};
  }

  // MARK: - Evaluation
  LayoutUnit Evaluation<css::computed::ScrollMarginEdge, LayoutUnit>::operator()(
    const css::computed::ScrollMarginEdge &edge, LayoutUnit, ZoomNeeded token) noexcept
  {
    return Evaluate<LayoutUnit>(edge._value, token);
  }

  LayoutUnit Evaluation<css::computed::ScrollMarginEdge, LayoutUnit>::operator()(
    const css::computed::ScrollMarginEdge &edge, ZoomNeeded token) noexcept
  {
    return Evaluate<LayoutUnit>(edge._value, token);
  }

  float Evaluation<css::computed::ScrollMarginEdge, float>::operator()(
    const css::computed::ScrollMarginEdge &edge, float, ZoomNeeded token) noexcept
  {
    return Evaluate<float>(edge._value, token);
  }

  float Evaluation<css::computed::ScrollMarginEdge, float>::operator()(
    const css::computed::ScrollMarginEdge &edge, ZoomNeeded token) noexcept
  {
    return Evaluate<float>(edge._value, token);
  }

  // MARK: - Extent
  KRYS_NODISCARD LayoutBoxExtent ExtentForRect(const css::computed::ScrollMarginBox &margin,
                                               const LayoutRect &rect) noexcept
  {
    return LayoutBoxExtent {
      Evaluate<LayoutUnit>(margin.Top(), rect.Height(), ZoomNeeded {}),
      Evaluate<LayoutUnit>(margin.Right(), rect.Width(), ZoomNeeded {}),
      Evaluate<LayoutUnit>(margin.Bottom(), rect.Height(), ZoomNeeded {}),
      Evaluate<LayoutUnit>(margin.Left(), rect.Width(), ZoomNeeded {}),
    };
  }
}
