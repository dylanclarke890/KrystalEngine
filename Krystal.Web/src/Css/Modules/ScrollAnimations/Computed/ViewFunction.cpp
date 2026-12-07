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

#include "Krystal.Web/Css/Modules/ScrollAnimations/Computed/ViewFunction.hpp"

#include "Krystal.Web/Css/Modules/Values/Computed/LengthWrapperCSSValueConversion.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValueMappings.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordCSSValueCreation.hpp"

#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesCSSValueCreation.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordSerialisation.hpp"

#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Css/Values/KeywordVariant.hpp"

namespace krys::web::style
{
  // MARK: - Conversion
  css::computed::ViewFunction ToComputedViewFunction(const css::specified::ViewFunction &value,
                                                     const BuilderState &state) noexcept
  {
    const auto &axis = get<0>(value.Parameters);
    const auto &insets = get<1>(value.Parameters);
    return css::computed::ViewFunction {css::computed::ViewFunctionParameters {
      .Axis = axis ? FromValueId<ScrollAxis>(css::detail::TypedKeyword(*axis)) : ScrollAxis::Block,
      .Insets = insets ? ToComputedInsetItem(*insets, state)
                       : css::computed::ViewTimelineInsetItem {css::keywords::Auto {}},
    }};
  }

  Ref<css::Value> CSSValueCreation<css::computed::ViewFunction>::operator()(
    css::ValuePool &, const RenderStyle &style, const css::computed::ViewFunction &value) noexcept
  {
    Maybe<css::specified::ScrollTimelineAxis> axis;
    if (value->Axis != ScrollAxis::Block)
    {
      axis = css::KeywordVariantFromId<css::specified::ScrollTimelineAxis>(ToValueId(value->Axis));
    }
    Maybe<css::specified::ViewTimelineInsetItem> insets;
    if (!value->Insets.Start().IsAuto() || !value->Insets.End().IsAuto())
    {
      insets = ToSpecifiedInsetItem(value->Insets, style);
    }
    return css::TypedValue<css::specified::SingleAnimationTimeline>::Create(
      {css::specified::ViewFunction {.Parameters = {axis, krys::move(insets)}}});
  }

  // MARK: - Serialization
  void Serialiser<css::computed::ViewFunctionParameters>::operator()(
    StringBuilder &builder, const css::SerialisationContext &context, const RenderStyle &style,
    const css::computed::ViewFunctionParameters &value) noexcept
  {
    bool needsSpace = false;
    if (value.Axis != ScrollAxis::Block)
    {
      Serialise(builder, context, style, value.Axis);
      needsSpace = true;
    }

    if (value.Insets.Start() == value.Insets.End())
    {
      if (value.Insets.Start().IsAuto())
      {
        return;
      }

      if (needsSpace)
      {
        builder.Append(u8' ');
      }
      Serialise(builder, context, style, value.Insets.Start());
    }
    else
    {
      if (needsSpace)
      {
        builder.Append(u8' ');
      }

      Serialise(builder, context, style, value.Insets.Start());
      builder.Append(u8' ');
      Serialise(builder, context, style, value.Insets.End());
    }
  }
}
