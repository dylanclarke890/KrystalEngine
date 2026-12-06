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

#include "Krystal.Web/Css/Modules/TextDecoration/Computed/TextShadow.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"

#include "Krystal.Core/Memory/NeverDestroyed.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/Css/Modules/Borders/ShadowInterpolation.hpp"
#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesBlending.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesConversions.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesEvaluation.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Css/Values/TextShadowPropertyValue.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"
#include <ranges>

namespace krys::web::style
{
  // MARK: - Conversion
  css::specified::TextShadow
    ToCSS<css::computed::TextShadow>::operator()(const css::computed::TextShadow &value,
                                                 const RenderStyle &style) noexcept
  {
    return {
      .Color = ConvertToCSS(value.Color, style),
      .Location = ConvertToCSS(value.Location, style),
      .Blur = ConvertToCSS(value.Blur, style),
    };
  }

  css::computed::TextShadow
    ToStyle<css::specified::TextShadow>::operator()(const css::specified::TextShadow &value,
                                                    const BuilderState &state) noexcept
  {
    return {
      .Color = value.Color ? ConvertToStyle(*value.Color, state) : css::computed::Color::GetCurrentColor(),
      .Location = ConvertToStyle(value.Location, state),
      .Blur =
        value.Blur ? ConvertToStyle(*value.Blur, state) : css::computed::Length<css::NonNegativeUnzoomed> {0},
    };
  }

  Ref<css::Value> CSSValueCreation<css::computed::TextShadowList>::operator()(
    css::ValuePool &, const RenderStyle &style, const css::computed::TextShadowList &value) noexcept
  {
    css::specified::TextShadowProperty::List list;

    for (const auto &shadow : value | std::views::reverse)
    {
      list.Value.push_back(ConvertToCSS(shadow, style));
    }

    return css::TextShadowPropertyValue::Create(css::specified::TextShadowProperty {krys::move(list)});
  }

  css::computed::TextShadows
    CSSValueConversion<css::computed::TextShadows>::operator()(BuilderState &state,
                                                               const css::Value &value) noexcept
  {
    if (value.ValueId() == css::ValueId::None)
    {
      return css::keywords::None {};
    }

    auto *shadow = RequiredDowncast<css::TextShadowPropertyValue>(state, value);
    if (!shadow)
    {
      return css::keywords::None {};
    }

    return krys::SwitchOn(
      shadow->Shadow(),
      [&](const css::keywords::None &) -> css::computed::TextShadows { return css::keywords::None {}; },
      [&](const typename css::specified::TextShadowProperty::List &list) -> css::computed::TextShadows
      {
        return css::computed::TextShadows::List(
          std::from_range, (list | std::views::reverse)
                             | std::views::transform([&](const css::specified::TextShadow &element)
                                                     { return ConvertToStyle(element, state); }));
      });
  }

  // MARK: - Serialization
  void Serialiser<css::computed::TextShadowList>::operator()(
    StringBuilder &builder, const css::SerialisationContext &context, const RenderStyle &style,
    const css::computed::TextShadowList &value) noexcept
  {
    SerialisationForCSSOnRangeLike(builder, context, style, value | std::views::reverse,
                                   css::SerialisationSeparatorString<css::computed::TextShadowList>);
  }

  // MARK: - Blending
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
