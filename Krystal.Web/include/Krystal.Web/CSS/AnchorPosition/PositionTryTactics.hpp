/*
 * Copyright (C) 2024 Apple Inc. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1.  Redistributions of source code must retain the above copyright
 *     notice, this list of conditions and the following disclaimer.
 * 2.  Redistributions in binary form must reproduce the above copyright
 *     notice, this list of conditions and the following disclaimer in the
 *     documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. AND ITS CONTRIBUTORS ``AS IS'' AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
 * WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED. IN NO EVENT SHALL APPLE INC. OR ITS CONTRIBUTORS BE LIABLE FOR ANY
 * DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
 * (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
 * LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON
 * ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
 * SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/CSS/CSSOM/Property.hpp"
#include "Krystal.Web/Text/WritingMode.hpp"

namespace krys::web::css
{
  struct ComputedStyleBuilderPositionTryFallback;

  /// @brief The property that a declaration for @p property applies to once @p fallback's try tactics swap
  /// the box's sides and axes.
  /// @see https://drafts.csswg.org/css-anchor-position-1/#swap-due-to-a-try-tactic
  KRYS_NODISCARD PropertyId
    ResolvePositionTryFallbackProperty(PropertyId property, WritingMode writingMode,
                                       const ComputedStyleBuilderPositionTryFallback &fallback) noexcept;

  /// @brief @p value, declared for @p declared (`align-self` or `justify-self`), as @p applied's value once
  /// @p fallback's tactics are applied; null if its position has no counterpart there.
  KRYS_NODISCARD Maybe<Property>
    ResolvePositionTryFallbackSelfAlignment(PropertyId declared, PropertyId applied, const Property &property,
                                            WritingMode writingMode,
                                            const ComputedStyleBuilderPositionTryFallback &fallback) noexcept;
}
