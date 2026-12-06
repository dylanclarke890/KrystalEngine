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

#include "Krystal.Web/Css/Modules/ScrollSnap/Computed/ScrollSnapType.hpp"

#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/ScrollSnap/Specified/ScrollSnapType.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordCSSValueConversion.hpp"

namespace krys::web::style
{
  css::computed::ScrollSnapType
    CSSValueConversion<css::computed::ScrollSnapType>::operator()(BuilderState &state,
                                                                  const css::Value &value) noexcept
  {
    using css::computed::ScrollSnapAxis;
    const auto *typed = RequiredDowncast<css::TypedValue<css::specified::ScrollSnapType>>(state, value);
    if (!typed)
    {
      return css::keywords::None {};
    }
    return krys::SwitchOn(
      typed->Get().Value,
      [](css::keywords::None) -> css::computed::ScrollSnapType { return css::keywords::None {}; },
      [](const css::specified::ScrollSnapTypeAxis &type) -> css::computed::ScrollSnapType
      {
        auto axis = krys::SwitchOn(
          type.Axis, [](css::keywords::X) { return ScrollSnapAxis::XAxis; }, [](css::keywords::Y)
          { return ScrollSnapAxis::YAxis; }, [](css::keywords::Block) { return ScrollSnapAxis::Block; },
          [](css::keywords::Inline) { return ScrollSnapAxis::Inline; },
          [](css::keywords::Both) { return ScrollSnapAxis::Both; });
        return {axis, type.Strictness ? css::computed::ScrollSnapStrictness::Mandatory
                                      : css::computed::ScrollSnapStrictness::Proximity};
      });
  }

  Ref<css::Value> CSSValueCreation<css::computed::ScrollSnapType>::operator()(
    css::ValuePool &, const RenderStyle &, const css::computed::ScrollSnapType &value) noexcept
  {
    using css::computed::ScrollSnapAxis;
    using css::specified::ScrollSnapType;
    auto container = value.TryContainer();
    if (!container)
    {
      return css::TypedValue<ScrollSnapType>::Create(ScrollSnapType {css::keywords::None {}});
    }

    using Axis = Variant<css::keywords::X, css::keywords::Y, css::keywords::Block, css::keywords::Inline,
                         css::keywords::Both>;
    Axis axis = css::keywords::Both {};
    switch (container->Axis)
    {
      case ScrollSnapAxis::XAxis:  axis = css::keywords::X {}; break;
      case ScrollSnapAxis::YAxis:  axis = css::keywords::Y {}; break;
      case ScrollSnapAxis::Block:  axis = css::keywords::Block {}; break;
      case ScrollSnapAxis::Inline: axis = css::keywords::Inline {}; break;
      case ScrollSnapAxis::Both:   break;
    }
    css::specified::ScrollSnapTypeAxis type {.Axis = krys::move(axis)};
    if (container->Strictness == css::computed::ScrollSnapStrictness::Mandatory)
    {
      type.Strictness = css::keywords::Mandatory {};
    }
    return css::TypedValue<ScrollSnapType>::Create(ScrollSnapType {krys::move(type)});
  }
}
