/*
 * Copyright (C) 2012 Adobe Systems Incorporated. All rights reserved.
 * Copyright (C) 2024-2025 Samuel Weinig <sam@webkit.org>
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * 1. Redistributions of source code must retain the above
 *    copyright notice, this list of conditions and the following
 *    disclaimer.
 * 2. Redistributions in binary form must reproduce the above
 *    copyright notice, this list of conditions and the following
 *    disclaimer in the documentation and/or other materials
 *    provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDER "AS IS" AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER BE
 * LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY,
 * OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR
 * TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF
 * THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
 * SUCH DAMAGE.
 */

#include "Krystal.Web/Css/SVG/Computed/SVGPathData.hpp"

#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/Css/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/SVG/Specified/SVGPathData.hpp"
#include "Krystal.Web/Css/Values/Computed/NumericTypesBlending.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"

namespace krys::web::style
{
  bool Blending<css::computed::SVGPathData>::CanBlend(const css::computed::SVGPathData &a,
                                                      const css::computed::SVGPathData &b) noexcept
  {
    auto aPath = a.TryPath();
    auto bPath = b.TryPath();
    return aPath && bPath && style::CanBlend(*aPath, *bPath);
  }

  css::computed::SVGPathData
    Blending<css::computed::SVGPathData>::Blend(const css::computed::SVGPathData &a,
                                                const css::computed::SVGPathData &b,
                                                const BlendingContext &context) noexcept
  {
    if (context.IsDiscrete)
    {
      return context.Progress < 0.5 ? a : b;
    }

    krys_debug_assert(style::CanBlend(a, b));
    return style::Blend(*a.TryPath(), *b.TryPath(), context);
  }
}

namespace krys::web::css
{
  computed::SVGPathData
    ToComputed<computed::SVGPathData>::operator()(const specified::SVGPathData &value,
                                                  const style::BuilderState &state) noexcept
  {
    return krys::SwitchOn(
      value.Value, [](const keywords::None &keyword) -> computed::SVGPathData { return keyword; },
      [&](const specified::PathFunction &path) -> computed::SVGPathData
      { return ConvertToComputed<computed::PathFunction>(path, state); });
  }

  void Serialiser<computed::SVGPathData>::operator()(StringBuilder &builder,
                                                     const computed::SVGPathData &value,
                                                     const RenderStyle &style) noexcept
  {
    if (value.IsNone())
    {
      Serialise(builder, keywords::None {}, style);
      return;
    }
    Serialise(builder, *value.TryPath(), style, computed::PathConversion::ForceAbsolute);
  }
}
