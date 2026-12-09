/*
 * Copyright (C) 2007-2023 Apple Inc. All rights reserved.
 * Copyright (C) 2012, 2013 Adobe Systems Incorporated. All rights reserved.
 * Copyright (C) 2025 Sam Weinig. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * 1.  Redistributions of source code must retain the above copyright
 *     notice, this list of conditions and the following disclaimer.
 * 2.  Redistributions in binary form must reproduce the above copyright
 *     notice, this list of conditions and the following disclaimer in the
 *     documentation and/or other materials provided with the distribution.
 * 3.  Neither the name of Apple Inc. ("Apple") nor the names of
 *     its contributors may be used to endorse or promote products derived
 *     from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY APPLE AND ITS CONTRIBUTORS "AS IS" AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
 * WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED. IN NO EVENT SHALL APPLE OR ITS CONTRIBUTORS BE LIABLE FOR ANY
 * DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
 * (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
 * LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND
 * ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF
 * THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/Css/Display/Computed/Visibility.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"

namespace krys::web::css::traits
{
  bool Blend<computed::Visibility>::CanBlend(computed::Visibility from, computed::Visibility to) noexcept
  {
    // If neither value is visible, then discrete animation is used.
    return from == computed::Visibility::Visible || to == computed::Visibility::Visible;
  }

  computed::Visibility Blend<computed::Visibility>::operator()(computed::Visibility from,
                                                               computed::Visibility to,
                                                               const BlendingContext &context) noexcept
  {
    // Any non-zero result means we consider the object to be visible. Only at 0 do we consider the object to
    // be invisible. The invisible value we use (Visibility::Hidden vs. Visibility::Collapse) depends on the
    // specified from/to values.
    double fromVal = from == computed::Visibility::Visible ? 1. : 0.;
    double toVal = to == computed::Visibility::Visible ? 1. : 0.;
    if (fromVal == toVal)
    {
      return to;
    }
    // The composite operation here is irrelevant.
    double result = web::Blend(fromVal, toVal, BlendingContext {context.Progress});
    return result > 0. ? computed::Visibility::Visible : (to != computed::Visibility::Visible ? to : from);
  }
}
