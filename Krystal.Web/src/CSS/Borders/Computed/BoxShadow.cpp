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

#include "Krystal.Web/CSS/Borders/Computed/BoxShadow.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Values/Generic/XAndY.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"

#include "Krystal.Core/Memory/NeverDestroyed.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/CSS/Borders/ShadowInterpolation.hpp"
#include "Krystal.Web/CSS/Borders/Specified/BoxShadow.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputationContext.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberBlending.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberConversion.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberSerialisation.hpp"
#include "Krystal.Web/CSS/Values/Interpolation/InterpolationContext.hpp"
#include "Krystal.Web/CSS/Values/Used/Numbers/Number.hpp"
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
    static const computed::SingleBoxShadow &
      ShadowForInterpolation(const computed::SingleBoxShadow &shadowToMatch)
    {
      static NeverDestroyed<const computed::SingleBoxShadow> defaultShadowData {
        computed::SingleBoxShadow {.Color = {Colour::transparentBlack},
                                   .Location = XAndY<computed::Length<All>> {{0}, {0}},
                                   .Blur = {0},
                                   .Spread = {0},
                                   .Inset = null}};
      static NeverDestroyed<const computed::SingleBoxShadow> defaultInsetShadowData {
        computed::SingleBoxShadow {.Color = {Colour::transparentBlack},
                                   .Location = XAndY<computed::Length<All>> {{0}, {0}},
                                   .Blur = {0},
                                   .Spread = {0},
                                   .Inset = keywords::Inset {}}};

      return IsInset(shadowToMatch) ? *defaultInsetShadowData : *defaultShadowData;
    }
  };
}

namespace krys::web::css::traits
{
  computed::SingleBoxShadow
    ToComputed<computed::SingleBoxShadow>::operator()(const specified::SingleBoxShadow &value,
                                                      const ComputationContext &context) noexcept
  {
    const auto &lengths = value.Lengths();
    const auto &blurAndSpread = lengths.BlurAndSpread();
    return {
      .Color = value.Color() ? css::ToComputed<computed::Color>(*value.Color(), context)
                             : computed::Color::GetCurrentColor(),
      .Location = {css::ToComputed(lengths.X(), context), css::ToComputed(lengths.Y(), context)},
      .Blur = blurAndSpread ? css::ToComputed(blurAndSpread->Blur(), context) : 0_css_px,
      .Spread = blurAndSpread && blurAndSpread->Spread() ? css::ToComputed(*blurAndSpread->Spread(), context)
                                                         : 0_css_px,
      .Inset = value.Inset(),
    };
  }

  computed::BoxShadow ToComputed<computed::BoxShadow>::operator()(const specified::BoxShadow &value,
                                                                  const ComputationContext &context) noexcept
  {
    return krys::SwitchOn(
      value, [&](const keywords::None &) -> computed::BoxShadow { return keywords::None {}; },
      [&](const typename specified::BoxShadow::List &list) -> computed::BoxShadow
      {
        return computed::BoxShadow::List(
          std::from_range, (list | std::views::reverse)
                             | std::views::transform(
                               [&](const specified::SingleBoxShadow &element)
                               { return css::ToComputed<computed::SingleBoxShadow>(element, context); }));
      });
  }

  void Serialise<computed::BoxShadowList>::operator()(StringBuilder &builder,
                                                      const computed::BoxShadowList &value,
                                                      const ComputedStyle &style) noexcept
  {
    SerialiseOnRangeLike(builder, value | std::views::reverse, ToCssText(ValueSeparator::Comma), style);
  }

  computed::SingleBoxShadow
    Blend<computed::SingleBoxShadow>::operator()(const computed::SingleBoxShadow &a,
                                                 const computed::SingleBoxShadow &b,
                                                 const lerp::Context &context) noexcept
  {
    return {.Color = web::Blend(context.FromStyle.ColorResolvingCurrentColor(a.Color),
                                context.ToStyle.ColorResolvingCurrentColor(b.Color), context),
            .Location = css::Blend(a.Location, b.Location, context),
            .Blur = css::Blend(a.Blur, b.Blur, context),
            .Spread = css::Blend(a.Spread, b.Spread, context),
            .Inset = BlendInset(a.Inset, b.Inset, context)};
  }

  bool Blend<computed::BoxShadow>::CanBlend(const computed::BoxShadow &from, const computed::BoxShadow &to,
                                            const BlendingContext &context) noexcept
  {
    return ShadowInterpolation<computed::BoxShadow, MatchingBoxShadows>::CanInterpolate(
      from, to, context.CompositeOperation);
  }

  computed::BoxShadow Blend<computed::BoxShadow>::operator()(const computed::BoxShadow &from,
                                                             const computed::BoxShadow &to,
                                                             const lerp::Context &context) noexcept
  {
    return ShadowInterpolation<computed::BoxShadow, MatchingBoxShadows>::Interpolate(from, to, context);
  }
}
