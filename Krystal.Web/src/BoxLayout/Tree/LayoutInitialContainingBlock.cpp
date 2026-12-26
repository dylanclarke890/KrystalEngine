/*
 * Copyright (C) 2020 Apple Inc. All rights reserved.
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

#include "Krystal.Web/BoxLayout/Tree/LayoutInitialContainingBlock.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+SettersInlines.hpp"

namespace krys::web::layout
{
  namespace
  {
    /// @brief @p style as a block container's, which it is whatever the initial display.
    /// @see https://drafts.csswg.org/css-display-3/#initial-containing-block
    KRYS_NODISCARD css::ComputedStyle AsBlock(css::ComputedStyle style) noexcept
    {
      style.SetEffectiveDisplay(css::computed::Display::Block);
      return style;
    }
  }

  InitialContainingBlock::InitialContainingBlock(css::ComputedStyle &&style,
                                                 UniquePtr<css::ComputedStyle> &&firstLineStyle) noexcept
      : ElementBox({}, AsBlock(krys::move(style)), krys::move(firstLineStyle),
                   Box::InitialContainingBlockFlag)
  {
  }
}
