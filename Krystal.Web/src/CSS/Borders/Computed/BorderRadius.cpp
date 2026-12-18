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

#include "Krystal.Web/CSS/Borders/Computed/BorderRadius.hpp"
#include "Krystal.Web/CSS/Values/Used/WidthAndHeight.hpp"

#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputationContext.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberConversion.hpp"
#include "Krystal.Web/CSS/Values/Used/Numbers/Number.hpp"

namespace krys::web::css
{
  using namespace literals;

  namespace traits
  {
    RoundedRect::Radii ToUsed<computed::BorderRadius, RoundedRect::Radii>::operator()(
      const computed::BorderRadius &value, SizeF referenceSize, ZoomFactor token) noexcept
    {
      return {
        css::ToUsed<SizeF>(value.TopLeft(), referenceSize, token),
        css::ToUsed<SizeF>(value.TopRight(), referenceSize, token),
        css::ToUsed<SizeF>(value.BottomLeft(), referenceSize, token),
        css::ToUsed<SizeF>(value.BottomRight(), referenceSize, token),
      };
    }

    LayoutRoundedRect::Radii ToUsed<computed::BorderRadius, LayoutRoundedRect::Radii>::operator()(
      const computed::BorderRadius &value, LayoutSize referenceSize, ZoomFactor token) noexcept
    {
      return {
        css::ToUsed<LayoutSize>(value.TopLeft(), referenceSize, token),
        css::ToUsed<LayoutSize>(value.TopRight(), referenceSize, token),
        css::ToUsed<LayoutSize>(value.BottomLeft(), referenceSize, token),
        css::ToUsed<LayoutSize>(value.BottomRight(), referenceSize, token),
      };
    }
  }
}

namespace krys::web::css::traits
{
  computed::BorderRadius
    ToComputed<computed::BorderRadius>::operator()(const specified::BorderRadius &value,
                                                   const ComputationContext &context) noexcept
  {
    return {
      css::ToComputed<computed::BorderRadiusValue>(value.TopLeft(), context),
      css::ToComputed<computed::BorderRadiusValue>(value.TopRight(), context),
      css::ToComputed<computed::BorderRadiusValue>(value.BottomLeft(), context),
      css::ToComputed<computed::BorderRadiusValue>(value.BottomRight(), context),
    };
  }
}
