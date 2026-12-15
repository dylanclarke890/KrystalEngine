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
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/CSS/Borders/Specified/Types/ShadowLengths.hpp"
#include "Krystal.Web/CSS/Color/Specified/Color.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/AllOf.hpp"

namespace krys::web::css::specified
{
  /// @brief One shadow of `box-shadow`.
  /// @grammar <shadow> = <color>? && [ <length>{2} <length [0,∞]>? <length>? ] && inset?
  /// @see https://drafts.csswg.org/css-borders-4/#typedef-shadow
  struct SingleBoxShadow : AllOf<Markable<specified::Color>, ShadowLengths, Maybe<keywords::Inset>>
  {
    using AllOf::AllOf;

    KRYS_NODISCARD const Markable<specified::Color> &Color() const noexcept
    {
      return Get<0>();
    }

    KRYS_NODISCARD const ShadowLengths &Lengths() const noexcept
    {
      return Get<1>();
    }

    KRYS_NODISCARD const Maybe<keywords::Inset> &Inset() const noexcept
    {
      return Get<2>();
    }
  };
}
