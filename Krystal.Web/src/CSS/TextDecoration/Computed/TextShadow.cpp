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

#include "Krystal.Web/CSS/TextDecoration/Computed/TextShadow.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Values/Generic/XAndY.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"

#include "Krystal.Core/Memory/NeverDestroyed.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/CSS/Borders/ShadowInterpolation.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputationContext.hpp"
#include "Krystal.Web/CSS/TextDecoration/Specified/TextShadow.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberBlending.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberConversion.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberSerialisation.hpp"
#include "Krystal.Web/CSS/Values/Interpolation/InterpolationContext.hpp"
#include "Krystal.Web/CSS/Values/Used/Numbers/Number.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"
#include <ranges>

namespace krys::web::css
{
  struct MatchingTextShadows
  {
    static const computed::SingleTextShadow &ShadowForInterpolation(const computed::SingleTextShadow &)
    {
      static NeverDestroyed<const computed::SingleTextShadow> defaultShadowData {computed::SingleTextShadow {
        .Color = {Colour::transparentBlack},
        .Location = XAndY<computed::Length<All>> {{0}, {0}},
        .Blur = {0},
      }};
      return *defaultShadowData;
    }
  };
}

namespace krys::web::css::traits
{
  computed::SingleTextShadow
    ToComputed<computed::SingleTextShadow>::operator()(const specified::SingleTextShadow &value,
                                                       const ComputationContext &context) noexcept
  {
    return {
      .Color = value.Color ? css::ToComputed<computed::Color>(*value.Color, context)
                           : computed::Color::GetCurrentColor(),
      .Location = css::ToComputed<SpaceSeparated<XAndY<computed::Length<All>>>>(value.Location, context),
      .Blur = value.Blur ? css::ToComputed(*value.Blur, context) : computed::Length<NonNegative> {0},
    };
  }

  computed::TextShadow
    ToComputed<computed::TextShadow>::operator()(const specified::TextShadow &value,
                                                 const ComputationContext &context) noexcept
  {
    return krys::SwitchOn(
      value, [&](const keywords::None &) -> computed::TextShadow { return keywords::None {}; },
      [&](const typename specified::TextShadow::List &list) -> computed::TextShadow
      {
        return computed::TextShadow::List(
          std::from_range, (list | std::views::reverse)
                             | std::views::transform(
                               [&](const specified::SingleTextShadow &element)
                               { return css::ToComputed<computed::SingleTextShadow>(element, context); }));
      });
  }

  void Serialise<computed::TextShadowList>::operator()(StringBuilder &builder,
                                                       const computed::TextShadowList &value,
                                                       const ComputedStyle &style) noexcept
  {
    SerialiseOnRangeLike(builder, value | std::views::reverse, ToCssText(ValueSeparator::Comma), style);
  }

  computed::SingleTextShadow
    Blend<computed::SingleTextShadow>::operator()(const computed::SingleTextShadow &a,
                                                  const computed::SingleTextShadow &b,
                                                  const lerp::Context &context) noexcept
  {
    return {
      .Color = web::Blend(context.FromStyle.ColorResolvingCurrentColor(a.Color),
                          context.ToStyle.ColorResolvingCurrentColor(b.Color), context),
      .Location = css::Blend(a.Location, b.Location, context),
      .Blur = css::Blend(a.Blur, b.Blur, context),
    };
  }

  bool Blend<computed::TextShadow>::CanBlend(const computed::TextShadow &from, const computed::TextShadow &to,
                                             const BlendingContext &context) noexcept
  {
    return ShadowInterpolation<computed::TextShadow, MatchingTextShadows>::CanInterpolate(
      from, to, context.CompositeOperation);
  }

  computed::TextShadow Blend<computed::TextShadow>::operator()(const computed::TextShadow &from,
                                                               const computed::TextShadow &to,
                                                               const lerp::Context &context) noexcept
  {
    return ShadowInterpolation<computed::TextShadow, MatchingTextShadows>::Interpolate(from, to, context);
  }
}
