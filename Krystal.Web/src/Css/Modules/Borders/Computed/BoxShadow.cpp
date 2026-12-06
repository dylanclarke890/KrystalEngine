/*
 * Copyright (C) 2024 Samuel Weinig <sam@webkit.org>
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

#include "Krystal.Web/Css/Modules/Borders/Computed/BoxShadow.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"

#include "Krystal.Core/Memory/NeverDestroyed.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/Css/Modules/Borders/ShadowInterpolation.hpp"
#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesBlending.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesConversions.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesEvaluation.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Css/Values/BoxShadowPropertyValue.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"
#include <ranges>

namespace krys::web::style
{
  // MARK: - Conversion
  css::specified::BoxShadow ToCSS<css::computed::BoxShadow>::operator()(const css::computed::BoxShadow &value,
                                                                        const RenderStyle &style) noexcept
  {
    return {
      .Color = ConvertToCSS(value.Color, style),
      .Location = ConvertToCSS(value.Location, style),
      .Blur = ConvertToCSS(value.Blur, style),
      .Spread = ConvertToCSS(value.Spread, style),
      .Inset = ConvertToCSS(value.Inset, style),
    };
  }

  css::computed::BoxShadow
    ToStyle<css::specified::BoxShadow>::operator()(const css::specified::BoxShadow &value,
                                                   const BuilderState &state) noexcept
  {
    return {
      .Color = value.Color ? ConvertToStyle(*value.Color, state) : css::computed::Color::GetCurrentColor(),
      .Location = ConvertToStyle(value.Location, state),
      .Blur = value.Blur ? ConvertToStyle(*value.Blur, state) : 0_css_px,
      .Spread = value.Spread ? ConvertToStyle(*value.Spread, state) : 0_css_px,
      .Inset = ConvertToStyle(value.Inset, state),
    };
  }

  Ref<css::Value> CSSValueCreation<css::computed::BoxShadowList>::operator()(
    css::ValuePool &, const RenderStyle &style, const css::computed::BoxShadowList &value) noexcept
  {
    css::specified::BoxShadowProperty::List list;

    for (const auto &shadow : value | std::views::reverse)
    {
      list.Value.push_back(ConvertToCSS(shadow, style));
    }

    return css::BoxShadowPropertyValue::Create(css::specified::BoxShadowProperty {krys::move(list)});
  }

  css::computed::BoxShadows
    CSSValueConversion<css::computed::BoxShadows>::operator()(BuilderState &state,
                                                              const css::Value &value) noexcept
  {
    if (value.ValueId() == css::ValueId::None)
    {
      return css::keywords::None {};
    }

    auto *shadow = RequiredDowncast<css::BoxShadowPropertyValue>(state, value);
    if (!shadow)
    {
      return css::keywords::None {};
    }

    return krys::SwitchOn(
      shadow->Shadow(),
      [&](const css::keywords::None &) -> css::computed::BoxShadows { return css::keywords::None {}; },
      [&](const typename css::specified::BoxShadowProperty::List &list) -> css::computed::BoxShadows
      {
        return css::computed::BoxShadows::List(
          std::from_range, (list | std::views::reverse)
                             | std::views::transform([&](const css::specified::BoxShadow &element)
                                                     { return ConvertToStyle(element, state); }));
      });
  }

  // MARK: - Serialization
  void Serialiser<css::computed::BoxShadowList>::operator()(
    StringBuilder &builder, const css::SerialisationContext &context, const RenderStyle &style,
    const css::computed::BoxShadowList &value) noexcept
  {
    SerialisationForCSSOnRangeLike(builder, context, style, value | std::views::reverse,
                                   css::SerialisationSeparatorString<css::computed::BoxShadowList>);
  }

  // MARK: - Blending
  KRYS_NODISCARD static inline Maybe<css::keywords::Inset> BlendInset(Maybe<css::keywords::Inset> a,
                                                                      Maybe<css::keywords::Inset> b,
                                                                      const BlendingContext &context) noexcept
  {
    if (a == b)
    {
      return b;
    }

    auto aVal = !a ? 1.0 : 0.0;
    auto bVal = !b ? 1.0 : 0.0;

    auto result = web::Blend(aVal, bVal, context);
    return result > 0 ? null : Maybe(css::keywords::Inset {});
  }

  css::computed::BoxShadow Blending<css::computed::BoxShadow>::Blend(const css::computed::BoxShadow &a,
                                                                     const css::computed::BoxShadow &b,
                                                                     const RenderStyle &aStyle,
                                                                     const RenderStyle &bStyle,
                                                                     const BlendingContext &context) noexcept
  {
    return {.Color = web::Blend(aStyle.ColorResolvingCurrentColor(a.Color),
                                bStyle.ColorResolvingCurrentColor(b.Color), context),
            .Location = krys::web::style::Blend(a.Location, b.Location, context),
            .Blur = krys::web::style::Blend(a.Blur, b.Blur, context),
            .Spread = krys::web::style::Blend(a.Spread, b.Spread, context),
            .Inset = BlendInset(a.Inset, b.Inset, context)};
  }

  struct MatchingBoxShadows
  {
    static const css::computed::BoxShadow &
      ShadowForInterpolation(const css::computed::BoxShadow &shadowToMatch)
    {
      static NeverDestroyed<const css::computed::BoxShadow> defaultShadowData {
        css::computed::BoxShadow {.Color = {Colour::transparentBlack},
                                  .Location = {{0}, {0}},
                                  .Blur = {0},
                                  .Spread = {0},
                                  .Inset = null}};
      static NeverDestroyed<const css::computed::BoxShadow> defaultInsetShadowData {
        css::computed::BoxShadow {.Color = {Colour::transparentBlack},
                                  .Location = {{0}, {0}},
                                  .Blur = {0},
                                  .Spread = {0},
                                  .Inset = css::keywords::Inset {}}};

      return IsInset(shadowToMatch) ? *defaultInsetShadowData : *defaultShadowData;
    }
  };

  bool Blending<css::computed::BoxShadows>::CanBlend(const css::computed::BoxShadows &from,
                                                     const css::computed::BoxShadows &to,
                                                     CompositeOperation compositeOperation) noexcept
  {
    return ShadowInterpolation<css::computed::BoxShadows, MatchingBoxShadows>::CanInterpolate(
      from, to, compositeOperation);
  }

  css::computed::BoxShadows Blending<css::computed::BoxShadows>::Blend(
    const css::computed::BoxShadows &from, const css::computed::BoxShadows &to, const RenderStyle &fromStyle,
    const RenderStyle &toStyle, const BlendingContext &context) noexcept
  {
    return ShadowInterpolation<css::computed::BoxShadows, MatchingBoxShadows>::Interpolate(
      from, to, fromStyle, toStyle, context);
  }
}
