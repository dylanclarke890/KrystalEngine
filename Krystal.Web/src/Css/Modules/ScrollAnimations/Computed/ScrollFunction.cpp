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

#include "Krystal.Web/Css/Modules/ScrollAnimations/Computed/ScrollFunction.hpp"

#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Values/KeywordVariant.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValueMappings.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordCSSValueCreation.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordSerialisation.hpp"

namespace krys::web::style
{
  // MARK: - Conversion
  css::computed::ScrollFunction ToComputedScrollFunction(const css::specified::ScrollFunction &value) noexcept
  {
    const auto &scroller = get<0>(value.Parameters);
    const auto &axis = get<1>(value.Parameters);
    return css::computed::ScrollFunction {css::computed::ScrollFunctionParameters {
      scroller ? FromValueId<Scroller>(css::detail::TypedKeyword(*scroller)) : Scroller::Nearest,
      axis ? FromValueId<ScrollAxis>(css::detail::TypedKeyword(*axis)) : ScrollAxis::Block}};
  }

  Ref<css::Value> CSSValueCreation<css::computed::ScrollFunction>::operator()(
    css::ValuePool &, const RenderStyle &, const css::computed::ScrollFunction &value) noexcept
  {
    Maybe<css::specified::Scroller> scroller;
    if (value->Scroller != Scroller::Nearest)
    {
      scroller = css::KeywordVariantFromId<css::specified::Scroller>(ToValueId(value->Scroller));
    }
    Maybe<css::specified::ScrollTimelineAxis> axis;
    if (value->Axis != ScrollAxis::Block)
    {
      axis = css::KeywordVariantFromId<css::specified::ScrollTimelineAxis>(ToValueId(value->Axis));
    }
    return css::TypedValue<css::specified::SingleAnimationTimeline>::Create(
      {css::specified::ScrollFunction {.Parameters = {scroller, axis}}});
  }

  // MARK: - Serialization
  void Serialiser<css::computed::ScrollFunctionParameters>::operator()(
    StringBuilder &builder, const css::SerialisationContext &context, const RenderStyle &style,
    const css::computed::ScrollFunctionParameters &value) noexcept
  {
    auto hasScroller = value.Scroller != Scroller::Nearest;
    auto hasAxis = value.Axis != ScrollAxis::Block;

    bool needsSpace = false;
    if (hasScroller)
    {
      Serialise(builder, context, style, value.Scroller);
      needsSpace = true;
    }

    if (hasAxis)
    {
      if (needsSpace)
      {
        builder.Append(u8' ');
      }
      Serialise(builder, context, style, value.Axis);
    }
  }
}
