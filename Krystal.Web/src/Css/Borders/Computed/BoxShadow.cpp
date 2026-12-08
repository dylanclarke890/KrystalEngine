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
#include "Krystal.Web/Css/Values/Generic/XAndY.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"

#include "Krystal.Core/Memory/NeverDestroyed.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/Css/Borders/ShadowInterpolation.hpp"
#include "Krystal.Web/Css/Borders/Specified/BoxShadowProperty.hpp"
#include "Krystal.Web/Css/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Values/Computed/NumberBlending.hpp"
#include "Krystal.Web/Css/Values/Computed/NumberConversion.hpp"
#include "Krystal.Web/Css/Values/Computed/NumberEvaluation.hpp"
#include "Krystal.Web/Css/Values/Computed/NumberSerialisation.hpp"
#include "Krystal.Web/Css/Values/Interpolation/InterpolationContext.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"
#include <ranges>

namespace krys::web::css
{
  KRYS_NODISCARD static inline Maybe<keywords::Inset>
    BlendInset(Maybe<keywords::Inset> a, Maybe<keywords::Inset> b, const BlendingContext &context) noexcept
  {
    if (a == b)
    {
      return b;
    }

    auto aVal = !a ? 1.0 : 0.0;
    auto bVal = !b ? 1.0 : 0.0;

    auto result = web::Blend(aVal, bVal, context);
    return result > 0 ? null : Maybe(keywords::Inset {});
  }

  struct MatchingBoxShadows
  {
    static const computed::BoxShadow &ShadowForInterpolation(const computed::BoxShadow &shadowToMatch)
    {
      static NeverDestroyed<const computed::BoxShadow> defaultShadowData {
        computed::BoxShadow {.Color = {Colour::transparentBlack},
                             .Location = XAndY<computed::Length<AllUnzoomed>> {{0}, {0}},
                             .Blur = {0},
                             .Spread = {0},
                             .Inset = null}};
      static NeverDestroyed<const computed::BoxShadow> defaultInsetShadowData {
        computed::BoxShadow {.Color = {Colour::transparentBlack},
                             .Location = XAndY<computed::Length<AllUnzoomed>> {{0}, {0}},
                             .Blur = {0},
                             .Spread = {0},
                             .Inset = keywords::Inset {}}};

      return IsInset(shadowToMatch) ? *defaultInsetShadowData : *defaultShadowData;
    }
  };
}

namespace krys::web::css::traits
{
  computed::BoxShadow ToComputed<computed::BoxShadow>::operator()(const specified::BoxShadow &value,
                                                                  const style::BuilderState &state) noexcept
  {
    return {
      .Color = value.Color ? css::ToComputed<computed::Color>(*value.Color, state)
                           : computed::Color::GetCurrentColor(),
      .Location =
        css::ToComputed<SpaceSeparated<XAndY<computed::Length<AllUnzoomed>>>>(value.Location, state),
      .Blur = value.Blur ? css::ToComputed(*value.Blur, state) : 0_css_px,
      .Spread = value.Spread ? css::ToComputed(*value.Spread, state) : 0_css_px,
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
                                    { return css::ToComputed<computed::BoxShadow>(element, state); }));
      });
  }

  void Serialise<computed::BoxShadowList>::operator()(StringBuilder &builder,
                                                      const computed::BoxShadowList &value,
                                                      const RenderStyle &style) noexcept
  {
    SerialiseOnRangeLike(builder, value | std::views::reverse, ToCssText(ValueSeparator::Comma), style);
  }

  computed::BoxShadow Blend<computed::BoxShadow>::operator()(const computed::BoxShadow &a,
                                                             const computed::BoxShadow &b,
                                                             const css::lerp::Context &context) noexcept
  {
    return {.Color = web::Blend(context.FromStyle.ColorResolvingCurrentColor(a.Color),
                                context.ToStyle.ColorResolvingCurrentColor(b.Color), context),
            .Location = css::Blend(a.Location, b.Location, context),
            .Blur = css::Blend(a.Blur, b.Blur, context),
            .Spread = css::Blend(a.Spread, b.Spread, context),
            .Inset = BlendInset(a.Inset, b.Inset, context)};
  }

  bool Blend<computed::BoxShadows>::CanBlend(const computed::BoxShadows &from, const computed::BoxShadows &to,
                                             const BlendingContext &context) noexcept
  {
    return ShadowInterpolation<computed::BoxShadows, MatchingBoxShadows>::CanInterpolate(
      from, to, context.CompositeOperation);
  }

  computed::BoxShadows Blend<computed::BoxShadows>::operator()(const computed::BoxShadows &from,
                                                               const computed::BoxShadows &to,
                                                               const css::lerp::Context &context) noexcept
  {
    return ShadowInterpolation<computed::BoxShadows, MatchingBoxShadows>::Interpolate(from, to, context);
  }
}
