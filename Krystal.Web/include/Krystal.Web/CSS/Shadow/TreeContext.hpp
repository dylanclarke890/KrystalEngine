/*
 * Copyright (C) 2021 Apple Inc. All rights reserved.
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

#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Enum.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Maths/Extras.hpp"

namespace krys::web::css
{
  /// @brief Which tree's rules a declaration comes from, relative to the element it applies to: the cascade's
  /// context step. For normal declarations, those from outer trees win.
  /// @see https://drafts.csswg.org/css-cascade-5/#cascade-context
  enum class TreeContext : int8
  {
    ContainingHostLimit = Limits<int8>::min(),
    /// @brief The tree around the element's tree: its `::part()` rules and the user agent parts it can style.
    /// Lower values are trees further out.
    ContainingHost = -1,
    /// @brief The element's own tree.
    Element = 0,
    /// @brief The shadow tree of the slot the element is assigned to (`::slotted()`). Higher values are the
    /// trees of the slots that slot is assigned to in turn.
    FirstSlot = 1,
    SlotLimit = Limits<int8>::max() - 1,
    /// @brief The shadow tree the element hosts (`:host`).
    Shadow = Limits<int8>::max(),
  };

  constexpr TreeContext &operator++(TreeContext &context) noexcept
  {
    krys_debug_assert(context < TreeContext::SlotLimit);
    return context = static_cast<TreeContext>(ToUnderlying(context) + 1);
  }

  constexpr TreeContext &operator--(TreeContext &context) noexcept
  {
    krys_debug_assert(context > TreeContext::ContainingHostLimit);
    return context = static_cast<TreeContext>(ToUnderlying(context) - 1);
  }
}
