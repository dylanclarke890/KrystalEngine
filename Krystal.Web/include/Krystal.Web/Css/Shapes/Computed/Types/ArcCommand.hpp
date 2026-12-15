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
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Shapes/Computed/Types/ArcSize.hpp"
#include "Krystal.Web/Css/Shapes/Computed/Types/ArcSweep.hpp"
#include "Krystal.Web/Css/Shapes/Computed/Types/ByCoordinatePair.hpp"
#include "Krystal.Web/Css/Shapes/Computed/Types/ToPosition.hpp"
#include "Krystal.Web/Css/Values/Computed/Numbers/Number.hpp"
#include "Krystal.Web/Css/Values/Generic/WidthAndHeight.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Coalescing.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Traits/Blend.hpp"
#include "Krystal.Web/Css/Values/Traits/Shape.hpp"

namespace krys::web::css::computed
{
  // <arc-command> = arc [to <position>] | [by <coordinate-pair>] of <length-percentage>{1,2} [<arc-sweep>? ||
  // <arc-size>? || [rotate <angle>]?] https://drafts.csswg.org/css-shapes-2/#typedef-shape-arc-command
  // Modified by https://github.com/w3c/csswg-drafts/issues/10649#issuecomment-2412816773
  struct ArcCommand
  {
    constexpr static auto Name = KeywordId::Arc;
    using To = ToPosition;
    using By = ByCoordinatePair;
    Variant<To, By> ToBy;

    using SizeOfEllipse = SpaceSeparated<Coalescing<WidthAndHeight<computed::LengthPercentage<>>>>;
    SizeOfEllipse Size;

    computed::ArcSweep ArcSweep;
    computed::ArcSize ArcSize;
    computed::Angle<> Rotation;

    KRYS_NODISCARD bool operator==(const computed::ArcCommand &) const noexcept = default;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Blend<computed::ArcCommand>
  {
    KRYS_NODISCARD static bool CanBlend(const computed::ArcCommand &, const computed::ArcCommand &) noexcept;

    KRYS_NODISCARD computed::ArcCommand operator()(const computed::ArcCommand &, const computed::ArcCommand &,
                                                   const BlendingContext &) noexcept;
  };

  template <>
  struct Shape<computed::ArcCommand>
      : TupleShape<&computed::ArcCommand::ToBy, &computed::ArcCommand::Size, &computed::ArcCommand::ArcSweep,
                   &computed::ArcCommand::ArcSize, &computed::ArcCommand::Rotation>
  {
  };
}
