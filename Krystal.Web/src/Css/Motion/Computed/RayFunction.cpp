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

#include "Krystal.Web/Css/Motion/Computed/RayFunction.hpp"

#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/Css/Motion/Specified/Types/RayFunction.hpp"
#include "Krystal.Web/Css/Values/Computed/Numbers/NumberSerialisation.hpp"
#include "Krystal.Web/Css/Values/Computed/Position.hpp"

namespace krys::web::css::traits
{
  computed::Ray ToComputed<computed::Ray>::operator()(const specified::RayParameters &value,
                                                      const StyleBuilderState &state) noexcept
  {
    return computed::Ray {
      .Angle = css::ToComputed<computed::Angle<>>(value.Angle(), state),
      .Size = value.Size().value_or(RaySize::ClosestSide),
      .Contain = value.Contain(),
      .Position = value.Position() ? Maybe<computed::Position> {css::ToComputed<computed::Position>(
                                       value.Position()->Position(), state)}
                                   : null,
    };
  }

  void Serialise<computed::Ray>::operator()(StringBuilder &builder, const computed::Ray &value) noexcept
  {
    // ray() = ray( <angle> && <ray-size>? && contain? && [at <position>]? )
    // https://drafts.csswg.org/motion-1/#ray-function

    css::Serialise(builder, value.Angle);

    if (value.Size != computed::RaySize::ClosestSide)
    {
      builder.Append(u8' ');
      css::Serialise(builder, value.Size);
    }

    if (value.Contain)
    {
      builder.Append(u8' ');
      css::Serialise(builder, *value.Contain);
    }

    if (value.Position)
    {
      builder.Append(u8" at ");
      css::Serialise(builder, *value.Position);
    }
  }
}
