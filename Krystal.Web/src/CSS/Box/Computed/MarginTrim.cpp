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

#include "Krystal.Web/CSS/Box/Computed/MarginTrim.hpp"

#include "Krystal.Web/CSS/Box/Specified/MarginTrim.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputationContext.hpp"

namespace krys::web::css::traits
{
  computed::MarginTrim
    ToComputed<computed::MarginTrim>::operator()(const specified::MarginTrim &value) noexcept
  {
    using computed::MarginTrimSide;
    return krys::SwitchOn(
      value, [](keywords::None) -> computed::MarginTrim { return keywords::None {}; },
      [](const specified::MarginTrimAxes &axes) -> computed::MarginTrim
      {
        computed::MarginTrim::Set result;
        if (axes.Get<keywords::Block>())
        {
          result->Add({MarginTrimSide::BlockStart, MarginTrimSide::BlockEnd});
        }
        if (axes.Get<keywords::Inline>())
        {
          result->Add({MarginTrimSide::InlineStart, MarginTrimSide::InlineEnd});
        }
        return result;
      },
      [](const specified::MarginTrimSides &sides) -> computed::MarginTrim
      {
        computed::MarginTrim::Set result;
        if (sides.Get<keywords::BlockStart>())
        {
          result->Add(MarginTrimSide::BlockStart);
        }
        if (sides.Get<keywords::InlineStart>())
        {
          result->Add(MarginTrimSide::InlineStart);
        }
        if (sides.Get<keywords::BlockEnd>())
        {
          result->Add(MarginTrimSide::BlockEnd);
        }
        if (sides.Get<keywords::InlineEnd>())
        {
          result->Add(MarginTrimSide::InlineEnd);
        }
        return result;
      });
  }
}
