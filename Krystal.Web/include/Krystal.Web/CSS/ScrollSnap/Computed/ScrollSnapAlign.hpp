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
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/ScrollSnap/Specified/ScrollSnapAlign.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/CSS/Values/Traits/Internals/TupleLike.hpp"
#include "Krystal.Web/CSS/Values/Traits/Serialise.hpp"
#include "Krystal.Web/CSS/Values/Traits/ToComputed.hpp"

namespace krys::web::css::computed
{
  /// @see https://drafts.csswg.org/css-scroll-snap-1/#propdef-scroll-snap-align
  struct ScrollSnapAlign
  {
    constexpr ScrollSnapAlign(keywords::None) noexcept
    {
    }

    constexpr ScrollSnapAlign(computed::ScrollSnapAxisAlignType bothAxes) noexcept
        : BlockAlign {bothAxes}, InlineAlign {bothAxes}
    {
    }

    constexpr ScrollSnapAlign(computed::ScrollSnapAxisAlignType blockAlign,
                              computed::ScrollSnapAxisAlignType inlineAlign) noexcept
        : BlockAlign {blockAlign}, InlineAlign {inlineAlign}
    {
    }

    KRYS_NODISCARD bool IsNone() const noexcept
    {
      return BlockAlign == computed::ScrollSnapAxisAlignType::None
             && InlineAlign == computed::ScrollSnapAxisAlignType::None;
    }

    computed::ScrollSnapAxisAlignType BlockAlign {computed::ScrollSnapAxisAlignType::None};
    computed::ScrollSnapAxisAlignType InlineAlign {computed::ScrollSnapAxisAlignType::None};

    KRYS_NODISCARD constexpr bool operator==(const ScrollSnapAlign &) const noexcept = default;
  };

  KRYS_NODISCARD constexpr ScrollSnapAlign InitialScrollSnapAlign() noexcept
  {
    return keywords::None {};
  }
}

namespace krys::web::css::traits
{
  template <>
  struct Serialise<computed::ScrollSnapAlign> : SerialiseCoalescing<ValueSeparator::Space>
  {
  };

  template <>
  struct ToComputed<computed::ScrollSnapAlign>
  {
    KRYS_NODISCARD computed::ScrollSnapAlign operator()(const specified::ScrollSnapAlign &) noexcept;
  };

  template <>
  struct Shape<computed::ScrollSnapAlign>
      : TupleShape<&computed::ScrollSnapAlign::BlockAlign, &computed::ScrollSnapAlign::InlineAlign>
  {
  };
}
