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

#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Shapes/Computed/Types/AbsoluteControlPoint.hpp"
#include "Krystal.Web/Css/Shapes/Computed/Types/CommandAffinity.hpp"
#include "Krystal.Web/Css/Shapes/Computed/Types/CoordinatePair.hpp"
#include "Krystal.Web/Css/Shapes/Computed/Types/RelativeControlPoint.hpp"
#include "Krystal.Web/Css/Values/Computed/Position.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Traits/Shape.hpp"

namespace krys::web::css::computed
{
  // <smooth-command> = smooth [to <position> [with <to-control-point>]?]
  //                         | [by <coordinate-pair> [with <relative-control-point>]?]
  // https://drafts.csswg.org/css-shapes-2/#typedef-shape-smooth-command
  // Modified by https://github.com/w3c/csswg-drafts/issues/10649#issuecomment-2412816773
  struct SmoothCommand
  {
    constexpr static auto Name = KeywordId::Smooth;

    struct To
    {
      constexpr static computed::CommandAffinity Affinity = computed::CommandAffinity::To;

      computed::Position Offset;
      Maybe<computed::AbsoluteControlPoint> ControlPoint;

      KRYS_NODISCARD bool operator==(const To &) const noexcept = default;
    };

    struct By
    {
      constexpr static computed::CommandAffinity Affinity = computed::CommandAffinity::By;

      computed::CoordinatePair Offset;
      Maybe<computed::RelativeControlPoint> ControlPoint;

      KRYS_NODISCARD bool operator==(const By &) const noexcept = default;
    };

    Variant<To, By> ToBy;

    KRYS_NODISCARD bool operator==(const computed::SmoothCommand &) const noexcept = default;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Shape<computed::SmoothCommand::To>
      : TupleShape<&computed::SmoothCommand::To::Offset, &computed::SmoothCommand::To::ControlPoint>
  {
  };

  template <>
  struct Shape<computed::SmoothCommand::By>
      : TupleShape<&computed::SmoothCommand::By::Offset, &computed::SmoothCommand::By::ControlPoint>
  {
  };

  template <>
  struct Shape<computed::SmoothCommand> : SingleValueTuple<&computed::SmoothCommand::ToBy>
  {
  };
}
