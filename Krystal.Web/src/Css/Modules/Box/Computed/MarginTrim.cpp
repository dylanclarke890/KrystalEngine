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

#include "Krystal.Web/Css/Modules/Box/Computed/MarginTrim.hpp"

#include "Krystal.Web/Css/Modules/Box/Specified/MarginTrim.hpp"
#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"

namespace krys::web::style
{
  css::computed::MarginTrim SpecifiedConversion<css::computed::MarginTrim>::operator()(
    BuilderState &, const css::specified::MarginTrim &value) noexcept
  {
    using css::computed::MarginTrimSide;
    return krys::SwitchOn(
      value.Value, [](css::keywords::None) -> css::computed::MarginTrim { return css::keywords::None {}; },
      [](const css::specified::MarginTrimAxes &axes) -> css::computed::MarginTrim
      {
        css::computed::MarginTrimSideEnumSet result;
        if (axes.Block)
        {
          result.Value.Add({MarginTrimSide::BlockStart, MarginTrimSide::BlockEnd});
        }
        if (axes.Inline)
        {
          result.Value.Add({MarginTrimSide::InlineStart, MarginTrimSide::InlineEnd});
        }
        return krys::move(result);
      },
      [](const css::specified::MarginTrimSides &sides) -> css::computed::MarginTrim
      {
        css::computed::MarginTrimSideEnumSet result;
        if (sides.BlockStart)
        {
          result.Value.Add(MarginTrimSide::BlockStart);
        }
        if (sides.InlineStart)
        {
          result.Value.Add(MarginTrimSide::InlineStart);
        }
        if (sides.BlockEnd)
        {
          result.Value.Add(MarginTrimSide::BlockEnd);
        }
        if (sides.InlineEnd)
        {
          result.Value.Add(MarginTrimSide::InlineEnd);
        }
        return krys::move(result);
      });
  }
}
