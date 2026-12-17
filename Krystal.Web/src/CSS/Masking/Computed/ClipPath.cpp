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

#include "Krystal.Web/CSS/Masking/Computed/ClipPath.hpp"

#include "Krystal.Web/CSS/Box/Computed/GeometryBox.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputationContext.hpp"
#include "Krystal.Web/CSS/Masking/Specified/ClipPath.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberBlending.hpp"
#include "Krystal.Web/CSS/Values/Computed/Url.hpp"

namespace krys::web::css::traits
{
  computed::ClipPath ToComputed<computed::ClipPath>::operator()(const specified::ClipPath &clipPath,
                                                                const ComputationContext &context) noexcept
  {
    auto clipPathOf = [](RefPtr<PathOperation> operation)
    {
      return computed::ClipPath {krys::move(operation)};
    };

    return krys::SwitchOn(
      clipPath, [](keywords::None) -> computed::ClipPath { return keywords::None {}; },
      [&](const specified::Url &url) -> computed::ClipPath
      { return clipPathOf(css::ReferencePathOperationFor(context, url)); },
      [&](const specified::ClipPath::ShapeAndBox &shapeAndBox) -> computed::ClipPath
      {
        auto box =
          shapeAndBox.Box() ? css::ToCSSBoxType(*shapeAndBox.Box()) : css::computed::GeometryBox::BoxMissing;
        if (shapeAndBox.Shape())
        {
          return clipPathOf(ShapePathOperation::Create(
            css::ToComputed<computed::BasicShape>(*shapeAndBox.Shape(), context), box));
        }
        return clipPathOf(BoxPathOperation::Create(box));
      });
  }

  bool Blend<computed::ClipPath>::CanBlend(const computed::ClipPath &a, const computed::ClipPath &b) noexcept
  {
    if (a.IsNone() || b.IsNone())
    {
      return false;
    }

    return a._operation->CanBlend(*b._operation);
  }

  computed::ClipPath Blend<computed::ClipPath>::operator()(const computed::ClipPath &a,
                                                           const computed::ClipPath &b,
                                                           const BlendingContext &context) noexcept
  {
    krys_debug_assert(CanBlend(a, b));
    return computed::ClipPath {a._operation->Blend(b._operation.get(), context)};
  }
}
