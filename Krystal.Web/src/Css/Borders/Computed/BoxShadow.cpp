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

#include "Krystal.Web/Css/Borders/Computed/BoxShadow.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"

#include "Krystal.Core/Memory/NeverDestroyed.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/Css/Borders/ShadowInterpolation.hpp"
#include "Krystal.Web/Css/Borders/Specified/BoxShadowProperty.hpp"
#include "Krystal.Web/Css/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Values/Computed/NumericTypesBlending.hpp"
#include "Krystal.Web/Css/Values/Computed/NumericTypesConversions.hpp"
#include "Krystal.Web/Css/Values/Computed/NumericTypesEvaluation.hpp"
#include "Krystal.Web/Css/Values/Computed/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"
#include <ranges>

namespace krys::web::style
{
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

namespace krys::web::css
{
  computed::BoxShadow ToComputed<computed::BoxShadow>::operator()(const specified::BoxShadow &value,
                                                                  const style::BuilderState &state) noexcept
  {
    return {
      .Color = value.Color ? ConvertToComputed<computed::Color>(*value.Color, state)
                           : computed::Color::GetCurrentColor(),
      .Location =
        ConvertToComputed<SpaceSeparatedPoint<computed::Length<AllUnzoomed>>>(value.Location, state),
      .Blur = value.Blur ? ConvertToComputed(*value.Blur, state) : 0_css_px,
      .Spread = value.Spread ? ConvertToComputed(*value.Spread, state) : 0_css_px,
      .Inset = value.Inset,
    };
  }

  computed::BoxShadows ToComputed<computed::BoxShadows>::operator()(const specified::BoxShadowProperty &value,
                                                                    const style::BuilderState &state) noexcept
  {
    return krys::SwitchOn(
      value, [&](const keywords::None &) -> computed::BoxShadows { return keywords::None {}; },
      [&](const typename specified::BoxShadowProperty::List &list) -> computed::BoxShadows
      {
        return computed::BoxShadows::List(
          std::from_range,
          (list | std::views::reverse)
            | std::views::transform([&](const specified::BoxShadow &element)
                                    { return ConvertToComputed<computed::BoxShadow>(element, state); }));
      });
  }

  void Serialiser<computed::BoxShadowList>::operator()(StringBuilder &builder,
                                                       const computed::BoxShadowList &value,
                                                       const RenderStyle &style) noexcept
  {
    SerialiseOnRangeLike(builder, value | std::views::reverse,
                         SerialisationSeparatorString<computed::BoxShadowList>, style);
  }
}
