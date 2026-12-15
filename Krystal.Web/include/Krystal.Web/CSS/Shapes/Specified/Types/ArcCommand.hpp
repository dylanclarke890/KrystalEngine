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
#include "Krystal.Web/CSS/Shapes/Specified/Types/ArcSize.hpp"
#include "Krystal.Web/CSS/Shapes/Specified/Types/ArcSweep.hpp"
#include "Krystal.Web/CSS/Shapes/Specified/Types/ByCoordinatePair.hpp"
#include "Krystal.Web/CSS/Shapes/Specified/Types/ToPosition.hpp"
#include "Krystal.Web/CSS/Values/Generic/WidthAndHeight.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Coalescing.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/Number.hpp"
#include "Krystal.Web/CSS/Values/Traits/Parse.hpp"
#include "Krystal.Web/CSS/Values/Traits/Shape.hpp"

namespace krys::web::css::specified
{
  /// @grammar <arc-command> = arc [to <position>] | [by <coordinate-pair>] of <length-percentage>{1,2} [<arc-sweep>? || <arc-size>? || [rotate <angle>]?]
  /// @see https://drafts.csswg.org/css-shapes-2/#typedef-shape-arc-command
  // Modified by a CSSWG resolution.
  // @see https://github.com/w3c/csswg-drafts/issues/10649#issuecomment-2412816773
  struct ArcCommand
  {
    using To = ToPosition;
    using By = ByCoordinatePair;
    using SizeOfEllipse = SpaceSeparated<Coalescing<WidthAndHeight<LengthPercentage<>>>>;

    constexpr static auto Name = KeywordId::Arc;

    Variant<To, By> ToBy;
    SizeOfEllipse Size;
    specified::ArcSweep ArcSweep;
    specified::ArcSize ArcSize;
    Angle<> Rotation;

    KRYS_NODISCARD bool operator==(const ArcCommand &) const noexcept = default;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::ArcCommand>
  {
    KRYS_NODISCARD Maybe<specified::ArcCommand> operator()(TokenRange &, PropertyParserState &,
                                                           const NumberParsingOptions &) noexcept;
  };

  template <>
  struct Shape<specified::ArcCommand>
      : TupleShape<&specified::ArcCommand::ToBy, &specified::ArcCommand::Size,
                   &specified::ArcCommand::ArcSweep, &specified::ArcCommand::ArcSize,
                   &specified::ArcCommand::Rotation>
  {
  };
}
