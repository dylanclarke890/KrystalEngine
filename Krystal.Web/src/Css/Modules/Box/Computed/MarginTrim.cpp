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
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"

namespace krys::web::style
{
  css::computed::MarginTrim
    CSSValueConversion<css::computed::MarginTrim>::operator()(BuilderState &state,
                                                              const css::Value &value) noexcept
  {
    using css::computed::MarginTrimSide;
    const auto *typed = RequiredDowncast<css::TypedValue<css::specified::MarginTrim>>(state, value);
    if (!typed)
    {
      return css::keywords::None {};
    }
    return krys::SwitchOn(
      typed->Get().Value,
      [](css::keywords::None) -> css::computed::MarginTrim { return css::keywords::None {}; },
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

  Ref<css::Value>
    CSSValueCreation<css::computed::MarginTrim>::operator()(css::ValuePool &, const RenderStyle &,
                                                            const css::computed::MarginTrim &value) noexcept
  {
    using css::computed::MarginTrimSide;
    using css::specified::MarginTrim;
    if (value.IsNone())
    {
      return css::TypedValue<MarginTrim>::Create(MarginTrim {css::keywords::None {}});
    }

    bool blockStart = value.Contains(MarginTrimSide::BlockStart);
    bool blockEnd = value.Contains(MarginTrimSide::BlockEnd);
    bool inlineStart = value.Contains(MarginTrimSide::InlineStart);
    bool inlineEnd = value.Contains(MarginTrimSide::InlineEnd);
    if (blockStart == blockEnd && inlineStart == inlineEnd)
    {
      css::specified::MarginTrimAxes axes;
      if (blockStart)
      {
        axes.Block = css::keywords::Block {};
      }
      if (inlineStart)
      {
        axes.Inline = css::keywords::Inline {};
      }
      return css::TypedValue<MarginTrim>::Create(MarginTrim {krys::move(axes)});
    }

    css::specified::MarginTrimSides sides;
    if (blockStart)
    {
      sides.BlockStart = css::keywords::BlockStart {};
    }
    if (inlineStart)
    {
      sides.InlineStart = css::keywords::InlineStart {};
    }
    if (blockEnd)
    {
      sides.BlockEnd = css::keywords::BlockEnd {};
    }
    if (inlineEnd)
    {
      sides.InlineEnd = css::keywords::InlineEnd {};
    }
    return css::TypedValue<MarginTrim>::Create(MarginTrim {krys::move(sides)});
  }
}
