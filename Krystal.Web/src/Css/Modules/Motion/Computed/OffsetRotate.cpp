/*
 * Copyright (C) 2021 Apple Inc. All rights reserved.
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
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. AND ITS CONTRIBUTORS ``AS IS''
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
 * THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL APPLE INC. OR ITS CONTRIBUTORS
 * BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF
 * THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/Css/Modules/Motion/Computed/OffsetRotate.hpp"

#include "Krystal.Web/Css/Modules/Motion/Specified/OffsetRotate.hpp"

#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesBlending.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesConversions.hpp"

namespace krys::web::css::computed
{
  using namespace css::literals;
}

namespace krys::web::style
{
  // MARK: - Conversion

  css::computed::OffsetRotate
    CSSValueConversion<css::computed::OffsetRotate>::operator()(BuilderState &state,
                                                                const css::Value &value) noexcept
  {
    const auto &rotate = Downcast<css::TypedValue<css::specified::OffsetRotate>>(value).Get();

    auto angleInDegrees = 0.0f;
    if (rotate.Angle)
    {
      angleInDegrees = static_cast<float>(ConvertToStyle(*rotate.Angle, state).Value);
    }

    Maybe<css::keywords::Auto> autoKeyword;
    if (rotate.Modifier)
    {
      autoKeyword = css::keywords::Auto {};
      // `reverse` is `auto 180deg`.
      if (HoldsAlternative<css::keywords::Reverse>(*rotate.Modifier))
      {
        angleInDegrees += 180.0f;
      }
    }

    return css::computed::OffsetRotate {autoKeyword, css::computed::OffsetRotate::Angle {angleInDegrees}};
  }

  Ref<css::Value> CSSValueCreation<css::computed::OffsetRotate>::operator()(
    css::ValuePool &, const RenderStyle &style, const css::computed::OffsetRotate &value) noexcept
  {
    css::specified::OffsetRotate rotate;
    if (value.HasAuto())
    {
      rotate.Modifier = css::keywords::Auto {};
    }
    rotate.Angle = ConvertToCSS(css::computed::Angle<> {value.GetAngle().Value}, style);
    return css::TypedValue<css::specified::OffsetRotate>::Create(krys::move(rotate));
  }

  // MARK: - Blending

  bool Blending<css::computed::OffsetRotate>::CanBlend(const css::computed::OffsetRotate &from,
                                                       const css::computed::OffsetRotate &to) noexcept
  {
    return from.HasAuto() == to.HasAuto();
  }

  css::computed::OffsetRotate
    Blending<css::computed::OffsetRotate>::Blend(const css::computed::OffsetRotate &from,
                                                 const css::computed::OffsetRotate &to,
                                                 const BlendingContext &context) noexcept
  {
    if (context.IsDiscrete)
    {
      krys_debug_assert(!context.Progress || context.Progress == 1.0);
      return context.Progress ? to : from;
    }

    krys_debug_assert(CanBlend(from, to));
    return css::computed::OffsetRotate {from.AutoKeyword(),
                                        krys::web::style::Blend(from.GetAngle(), to.GetAngle(), context)};
  }
}
