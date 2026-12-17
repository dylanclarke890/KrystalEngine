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

#include "Krystal.Web/CSS/Grid/Computed/GridAutoFlow.hpp"

#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputationContext.hpp"
#include "Krystal.Web/CSS/Grid/Specified/GridAutoFlow.hpp"

namespace krys::web::css::traits
{
  computed::GridAutoFlow
    ToComputed<computed::GridAutoFlow>::operator()(const specified::GridAutoFlow &value) noexcept
  {
    using Computed = computed::GridAutoFlow;
    return krys::SwitchOn(
      value, [](keywords::Normal) -> Computed { return keywords::Normal {}; },
      [](const specified::GridAutoFlowKeywords &flow) -> Computed
      {
        if (!flow.Get<specified::GridAutoFlowDirection>())
        {
          return keywords::Dense {};
        }
        if (krys::HoldsAlternative<keywords::Column>(*flow.Get<specified::GridAutoFlowDirection>()))
        {
          return flow.Get<keywords::Dense>() ? Computed {keywords::Column {}, keywords::Dense {}}
                                             : Computed {keywords::Column {}};
        }
        return flow.Get<keywords::Dense>() ? Computed {keywords::Row {}, keywords::Dense {}}
                                           : Computed {keywords::Row {}};
      });
  }
}
