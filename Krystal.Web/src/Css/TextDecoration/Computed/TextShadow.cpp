/*
 * Copyright (C) 2024 Samuel Weinig <sam@webkit.org>
 * Copyright (C) 2025 Apple Inc. All rights reserved.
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

#include "Krystal.Web/Css/TextDecoration/Computed/TextShadow.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"

#include "Krystal.Core/Memory/NeverDestroyed.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/Css/Borders/ShadowInterpolation.hpp"
#include "Krystal.Web/Css/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/TextDecoration/Specified/TextShadowProperty.hpp"
#include "Krystal.Web/Css/Values/Computed/NumericTypesBlending.hpp"
#include "Krystal.Web/Css/Values/Computed/NumericTypesConversions.hpp"
#include "Krystal.Web/Css/Values/Computed/NumericTypesEvaluation.hpp"
#include "Krystal.Web/Css/Values/Computed/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"
#include <ranges>

namespace krys::web::style
{
  css::computed::TextShadow Blending<css::computed::TextShadow>::Blend(
    const css::computed::TextShadow &a, const css::computed::TextShadow &b, const RenderStyle &aStyle,
    const RenderStyle &bStyle, const BlendingContext &context) noexcept
  {
    return {
      .Color = web::Blend(aStyle.ColorResolvingCurrentColor(a.Color),
                          bStyle.ColorResolvingCurrentColor(b.Color), context),
      .Location = krys::web::style::Blend(a.Location, b.Location, context),
      .Blur = krys::web::style::Blend(a.Blur, b.Blur, context),
    };
  }

  struct MatchingTextShadows
  {
    static const css::computed::TextShadow &ShadowForInterpolation(const css::computed::TextShadow &)
    {
      static NeverDestroyed<const css::computed::TextShadow> defaultShadowData {css::computed::TextShadow {
        .Color = {Colour::transparentBlack},
        .Location = {{0}, {0}},
        .Blur = {0},
      }};
      return *defaultShadowData;
    }
  };

  bool Blending<css::computed::TextShadows>::CanBlend(const css::computed::TextShadows &from,
                                                      const css::computed::TextShadows &to,
                                                      CompositeOperation compositeOperation) noexcept
  {
    return ShadowInterpolation<css::computed::TextShadows, MatchingTextShadows>::CanInterpolate(
      from, to, compositeOperation);
  }

  css::computed::TextShadows Blending<css::computed::TextShadows>::Blend(
    const css::computed::TextShadows &from, const css::computed::TextShadows &to,
    const RenderStyle &fromStyle, const RenderStyle &toStyle, const BlendingContext &context) noexcept
  {
    return ShadowInterpolation<css::computed::TextShadows, MatchingTextShadows>::Interpolate(
      from, to, fromStyle, toStyle, context);
  }
}

namespace krys::web::css
{
  computed::TextShadow ToComputed<computed::TextShadow>::operator()(const specified::TextShadow &value,
                                                                    const style::BuilderState &state) noexcept
  {
    return {
      .Color = value.Color ? ConvertToComputed<computed::Color>(*value.Color, state)
                           : computed::Color::GetCurrentColor(),
      .Location =
        ConvertToComputed<SpaceSeparatedPoint<computed::Length<AllUnzoomed>>>(value.Location, state),
      .Blur = value.Blur ? ConvertToComputed(*value.Blur, state) : computed::Length<NonNegativeUnzoomed> {0},
    };
  }

  computed::TextShadows
    ToComputed<computed::TextShadows>::operator()(const specified::TextShadowProperty &value,
                                                  const style::BuilderState &state) noexcept
  {
    return krys::SwitchOn(
      value, [&](const keywords::None &) -> computed::TextShadows { return keywords::None {}; },
      [&](const typename specified::TextShadowProperty::List &list) -> computed::TextShadows
      {
        return computed::TextShadows::List(
          std::from_range,
          (list | std::views::reverse)
            | std::views::transform([&](const specified::TextShadow &element)
                                    { return ConvertToComputed<computed::TextShadow>(element, state); }));
      });
  }

  void Serialiser<computed::TextShadowList>::operator()(StringBuilder &builder,
                                                        const computed::TextShadowList &value,
                                                        const RenderStyle &style) noexcept
  {
    SerialiseOnRangeLike(builder, value | std::views::reverse,
                         SerialisationSeparatorString<computed::TextShadowList>, style);
  }
}
