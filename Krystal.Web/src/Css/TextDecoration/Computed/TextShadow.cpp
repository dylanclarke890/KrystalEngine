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
#include "Krystal.Web/Css/Values/Generic/XAndY.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"

#include "Krystal.Core/Memory/NeverDestroyed.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/Css/Borders/ShadowInterpolation.hpp"
#include "Krystal.Web/Css/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/TextDecoration/Specified/TextShadowProperty.hpp"
#include "Krystal.Web/Css/Values/Computed/NumberBlending.hpp"
#include "Krystal.Web/Css/Values/Computed/NumberConversion.hpp"
#include "Krystal.Web/Css/Values/Computed/NumberEvaluation.hpp"
#include "Krystal.Web/Css/Values/Computed/NumberSerialisation.hpp"
#include "Krystal.Web/Css/Values/Interpolation/InterpolationContext.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"
#include <ranges>

namespace krys::web::css
{
  struct MatchingTextShadows
  {
    static const computed::TextShadow &ShadowForInterpolation(const computed::TextShadow &)
    {
      static NeverDestroyed<const computed::TextShadow> defaultShadowData {computed::TextShadow {
        .Color = {Colour::transparentBlack},
        .Location = XAndY<computed::Length<AllUnzoomed>> {{0}, {0}},
        .Blur = {0},
      }};
      return *defaultShadowData;
    }
  };
}

namespace krys::web::css::traits
{
  computed::TextShadow ToComputed<computed::TextShadow>::operator()(const specified::TextShadow &value,
                                                                    const style::BuilderState &state) noexcept
  {
    return {
      .Color = value.Color ? css::ToComputed<computed::Color>(*value.Color, state)
                           : computed::Color::GetCurrentColor(),
      .Location =
        css::ToComputed<SpaceSeparated<XAndY<computed::Length<AllUnzoomed>>>>(value.Location, state),
      .Blur = value.Blur ? css::ToComputed(*value.Blur, state) : computed::Length<NonNegativeUnzoomed> {0},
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
                                    { return css::ToComputed<computed::TextShadow>(element, state); }));
      });
  }

  void Serialise<computed::TextShadowList>::operator()(StringBuilder &builder,
                                                       const computed::TextShadowList &value,
                                                       const RenderStyle &style) noexcept
  {
    SerialiseOnRangeLike(builder, value | std::views::reverse, ToCssText(ValueSeparator::Comma), style);
  }

  computed::TextShadow Blend<computed::TextShadow>::operator()(const computed::TextShadow &a,
                                                               const computed::TextShadow &b,
                                                               const css::lerp::Context &context) noexcept
  {
    return {
      .Color = web::Blend(context.FromStyle.ColorResolvingCurrentColor(a.Color),
                          context.ToStyle.ColorResolvingCurrentColor(b.Color), context),
      .Location = css::Blend(a.Location, b.Location, context),
      .Blur = css::Blend(a.Blur, b.Blur, context),
    };
  }

  bool Blend<computed::TextShadows>::CanBlend(const computed::TextShadows &from,
                                              const computed::TextShadows &to,
                                              const BlendingContext &context) noexcept
  {
    return ShadowInterpolation<computed::TextShadows, MatchingTextShadows>::CanInterpolate(
      from, to, context.CompositeOperation);
  }

  computed::TextShadows Blend<computed::TextShadows>::operator()(const computed::TextShadows &from,
                                                                 const computed::TextShadows &to,
                                                                 const css::lerp::Context &context) noexcept
  {
    return ShadowInterpolation<computed::TextShadows, MatchingTextShadows>::Interpolate(from, to, context);
  }
}
