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
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. ``AS IS'' AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL APPLE INC. OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Borders/Computed/BorderImageRepeat.hpp"
#include "Krystal.Web/CSS/Values/Generic/WidthAndHeight.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Coalescing.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/CSS/Values/Traits/Internals/TupleLike.hpp"
#include "Krystal.Web/CSS/Values/Traits/ToComputed.hpp"

namespace krys::web::css::specified
{
  struct BorderImageRepeat;
}

namespace krys::web::css::computed
{
  /// @see https://drafts.csswg.org/css-masking-1/#propdef-mask-border-repeat
  struct MaskBorderRepeat
  {
    SpaceSeparated<Coalescing<WidthAndHeight<css::computed::NinePieceImageRule>>> Values {
      css::computed::NinePieceImageRule::Stretch, css::computed::NinePieceImageRule::Stretch};

    constexpr MaskBorderRepeat(
      SpaceSeparated<Coalescing<WidthAndHeight<css::computed::NinePieceImageRule>>> values) noexcept
        : Values {values}
    {
    }

    constexpr MaskBorderRepeat(css::computed::NinePieceImageRule horizontalRule,
                               css::computed::NinePieceImageRule verticalRule) noexcept
        : Values {horizontalRule, verticalRule}
    {
    }

    constexpr MaskBorderRepeat(css::computed::NinePieceImageRule rule) noexcept : Values {rule, rule}
    {
    }

    constexpr MaskBorderRepeat(keywords::Stretch) noexcept
        : MaskBorderRepeat {css::computed::NinePieceImageRule::Stretch}
    {
    }

    constexpr MaskBorderRepeat(keywords::Repeat) noexcept
        : MaskBorderRepeat {css::computed::NinePieceImageRule::Repeat}
    {
    }

    constexpr MaskBorderRepeat(keywords::Round) noexcept
        : MaskBorderRepeat {css::computed::NinePieceImageRule::Round}
    {
    }

    constexpr MaskBorderRepeat(keywords::Space) noexcept
        : MaskBorderRepeat {css::computed::NinePieceImageRule::Space}
    {
    }

    KRYS_NODISCARD constexpr css::computed::NinePieceImageRule HorizontalRule() const noexcept
    {
      return Values->Width();
    }

    KRYS_NODISCARD constexpr css::computed::NinePieceImageRule VerticalRule() const noexcept
    {
      return Values->Height();
    }

    KRYS_NODISCARD constexpr bool operator==(const MaskBorderRepeat &) const noexcept = default;
  };

  KRYS_NODISCARD inline MaskBorderRepeat InitialMaskBorderRepeat() noexcept
  {
    return keywords::Stretch {};
  }
}

namespace krys::web::css::traits
{
  template <>
  struct ToComputed<computed::MaskBorderRepeat>
  {
    KRYS_NODISCARD computed::MaskBorderRepeat operator()(const specified::BorderImageRepeat &) noexcept;
  };

  template <>
  struct Shape<computed::MaskBorderRepeat> : TupleShape<&computed::MaskBorderRepeat::Values>
  {
  };
}
