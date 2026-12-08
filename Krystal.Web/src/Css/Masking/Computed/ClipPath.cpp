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

#include "Krystal.Web/Css/Masking/Computed/ClipPath.hpp"

#include "Krystal.Web/Css/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Masking/Specified/ClipPath.hpp"
#include "Krystal.Web/Css/Values/Computed/NumericTypesBlending.hpp"
#include "Krystal.Web/Css/Values/Computed/Url.hpp"
#include "Krystal.Web/Css/Values/Internals/SpecifiedType.hpp"

namespace krys::web::style
{
  bool Blending<css::computed::ClipPath>::CanBlend(const css::computed::ClipPath &a,
                                                   const css::computed::ClipPath &b) noexcept
  {
    if (a.IsNone() || b.IsNone())
    {
      return false;
    }

    return a._operation->CanBlend(*b._operation);
  }

  css::computed::ClipPath Blending<css::computed::ClipPath>::Blend(const css::computed::ClipPath &a,
                                                                   const css::computed::ClipPath &b,
                                                                   const BlendingContext &context) noexcept
  {
    if (context.IsDiscrete)
    {
      krys_debug_assert(!context.Progress || context.Progress == 1.0);
      return context.Progress ? b : a;
    }

    krys_debug_assert(CanBlend(a, b));
    return css::computed::ClipPath {a._operation->Blend(b._operation.get(), context)};
  }
}

namespace krys::web::css
{
  computed::ClipPath ToComputed<computed::ClipPath>::operator()(const specified::ClipPath &clipPath,
                                                                const style::BuilderState &state) noexcept
  {
    auto clipPathOf = [](RefPtr<PathOperation> operation)
    {
      return computed::ClipPath {krys::move(operation)};
    };

    return krys::SwitchOn(
      clipPath.Value, [](keywords::None) -> computed::ClipPath { return keywords::None {}; },
      [&](const specified::Url &url) -> computed::ClipPath
      { return clipPathOf(style::ReferencePathOperationFor(state, url)); },
      [&](const specified::ClipPath::ShapeAndBox &shapeAndBox) -> computed::ClipPath
      {
        auto box = shapeAndBox.Box ? style::ToCSSBoxType(*shapeAndBox.Box) : CSSBoxType::BoxMissing;
        if (shapeAndBox.Shape)
        {
          return clipPathOf(ShapePathOperation::Create(
            ConvertToComputed<computed::BasicShape>(*shapeAndBox.Shape, state, std::nullopt), box));
        }
        return clipPathOf(BoxPathOperation::Create(box));
      });
  }
}
