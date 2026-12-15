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

#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Markable.hpp"
#include "Krystal.Web/Css/Borders/Specified/Types/ShadowBlurAndSpread.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/Sequence.hpp"
#include "Krystal.Web/Css/Values/Specified/Numbers/Number.hpp"

namespace krys::web::css::specified
{
  /// @brief A shadow's offset, and its blur radius and spread distance when they're given.
  /// @grammar <length>{2} [ <length [0,∞]> <length>? ]?
  /// @see https://drafts.csswg.org/css-borders-4/#typedef-shadow
  struct ShadowLengths : Sequence<Length<All>, Length<All>, Markable<ShadowBlurAndSpread>>
  {
    using Sequence::Sequence;

    KRYS_NODISCARD const Length<All> &X() const noexcept
    {
      return Get<0>();
    }

    KRYS_NODISCARD const Length<All> &Y() const noexcept
    {
      return Get<1>();
    }

    KRYS_NODISCARD const Markable<ShadowBlurAndSpread> &BlurAndSpread() const noexcept
    {
      return Get<2>();
    }
  };
}
