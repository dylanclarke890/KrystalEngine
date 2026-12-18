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

#include "Krystal.Web/CSS/ScrollSnap/Computed/ScrollMargin.hpp"

#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputationContext.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberConversion.hpp"
#include "Krystal.Web/CSS/Values/Used/Numbers/Number.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutRect.hpp"

namespace krys::web::css
{
  namespace traits
  {
    LayoutUnit
      ToUsed<computed::ScrollMarginEdge, LayoutUnit>::operator()(const computed::ScrollMarginEdge &edge,
                                                                 LayoutUnit, ZoomFactor token) noexcept
    {
      return css::ToUsed<LayoutUnit>(edge._value, token);
    }

    LayoutUnit
      ToUsed<computed::ScrollMarginEdge, LayoutUnit>::operator()(const computed::ScrollMarginEdge &edge,
                                                                 ZoomFactor token) noexcept
    {
      return css::ToUsed<LayoutUnit>(edge._value, token);
    }

    float ToUsed<computed::ScrollMarginEdge, float>::operator()(const computed::ScrollMarginEdge &edge, float,
                                                                ZoomFactor token) noexcept
    {
      return css::ToUsed<float>(edge._value, token);
    }

    float ToUsed<computed::ScrollMarginEdge, float>::operator()(const computed::ScrollMarginEdge &edge,
                                                                ZoomFactor token) noexcept
    {
      return css::ToUsed<float>(edge._value, token);
    }
  }

  // MARK: - Extent
  KRYS_NODISCARD LayoutBoxExtent ExtentForRect(const computed::ScrollMarginBox &margin,
                                               const LayoutRect &rect, ZoomFactor zoom) noexcept
  {
    return LayoutBoxExtent {
      css::ToUsed<LayoutUnit>(margin->Top(), rect.Height(), zoom),
      css::ToUsed<LayoutUnit>(margin->Right(), rect.Width(), zoom),
      css::ToUsed<LayoutUnit>(margin->Bottom(), rect.Height(), zoom),
      css::ToUsed<LayoutUnit>(margin->Left(), rect.Width(), zoom),
    };
  }
}

namespace krys::web::css::traits
{
  computed::ScrollMarginEdge
    ToComputed<computed::ScrollMarginEdge>::operator()(const specified::Length<> &value,
                                                       const ComputationContext &context) noexcept
  {
    return computed::ScrollMarginEdge {css::ToComputed<computed::Length<>>(value, context)};
  }
}
