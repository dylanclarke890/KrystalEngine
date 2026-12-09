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

#include "Krystal.Web/Css/ScrollAnimations/Computed/ViewFunction.hpp"

#include "Krystal.Web/Css/Values/Computed/LengthPercentageConversion.hpp"

#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/Css/Cascade/Builder/StyleBuilderState.hpp"
#include "Krystal.Web/Css/Values/Computed/NumberSerialisation.hpp"

namespace krys::web::css
{
  css::computed::ViewFunction ToComputedViewFunction(const css::specified::ViewFunction &value,
                                                     const StyleBuilderState &state) noexcept
  {
    const auto &axis = get<0>(value.Parameters);
    const auto &insets = get<1>(value.Parameters);
    return css::computed::ViewFunction {css::computed::ViewFunctionParameters {
      .Axis = axis ? css::ToComputed<ScrollAxis>(*axis) : ScrollAxis::Block,
      .Insets = insets ? ToComputedInsetItem(*insets, state)
                       : css::computed::SingleViewTimelineInset {css::keywords::Auto {}},
    }};
  }
}

namespace krys::web::css::traits
{
  void Serialise<computed::ViewFunctionParameters>::operator()(StringBuilder &builder,
                                                               const computed::ViewFunctionParameters &value,
                                                               const RenderStyle &style) noexcept
  {
    bool needsSpace = false;
    if (value.Axis != ScrollAxis::Block)
    {
      css::Serialise(builder, value.Axis, style);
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
      css::Serialise(builder, value.Insets.Start(), style);
    }
    else
    {
      if (needsSpace)
      {
        builder.Append(u8' ');
      }

      css::Serialise(builder, value.Insets.Start(), style);
      builder.Append(u8' ');
      css::Serialise(builder, value.Insets.End(), style);
    }
  }
}
