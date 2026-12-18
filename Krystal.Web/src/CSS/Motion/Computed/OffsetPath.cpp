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

#include "Krystal.Web/CSS/Motion/Computed/OffsetPath.hpp"

#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/CSS/Box/Computed/GeometryBox.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputationContext.hpp"
#include "Krystal.Web/CSS/Motion/Specified/OffsetPath.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberBlending.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberSerialisation.hpp"
#include "Krystal.Web/CSS/Values/Computed/Url.hpp"

namespace krys::web::css
{
  RefPtr<PathOperation>
    ToPlatform<computed::OffsetPath>::operator()(const computed::OffsetPath &value) noexcept
  {
    return value._operation;
  }
}

namespace krys::web::css::traits
{
  computed::OffsetPath
    ToComputed<computed::OffsetPath>::operator()(const specified::OffsetPath &offsetPath,
                                                 const ComputationContext &context) noexcept
  {
    auto offsetPathOf = [](RefPtr<PathOperation> operation)
    {
      return computed::OffsetPath {krys::move(operation)};
    };

    return krys::SwitchOn(
      offsetPath, [](keywords::None) -> computed::OffsetPath { return keywords::None {}; },
      [&](const specified::OffsetPath::PathAndBox &pathAndBox) -> computed::OffsetPath
      {
        auto box =
          pathAndBox.Box() ? css::ToCSSBoxType(*pathAndBox.Box()) : css::computed::GeometryBox::BoxMissing;
        if (!pathAndBox.Path())
        {
          return offsetPathOf(BoxPathOperation::Create(box));
        }
        return krys::SwitchOn(
          *pathAndBox.Path(),
          [&](const specified::RayFunction &ray) -> computed::OffsetPath
          {
            return offsetPathOf(
              RayPathOperation::Create(css::ToComputed<computed::RayFunction>(ray, context), box));
          },
          [&](const specified::Url &url) -> computed::OffsetPath
          { return offsetPathOf(css::ReferencePathOperationFor(context, url)); },
          [&](const specified::BasicShape &shape) -> computed::OffsetPath
          {
            return offsetPathOf(
              ShapePathOperation::Create(css::ToComputed<computed::BasicShape>(shape, context), box));
          });
      });
  }

  void Serialise<computed::OffsetPath>::operator()(StringBuilder &builder, const computed::OffsetPath &value,
                                                   const ComputedStyle &style) noexcept
  {
    return krys::SwitchOn(
      value, [&](const computed::BasicShapePath &path)
      { css::Serialise(builder, path, computed::PathConversion::ForceAbsolute); },
      [&](const auto &path) { css::Serialise(builder, path, style); });
  }

  bool Blend<computed::OffsetPath>::CanBlend(const computed::OffsetPath &a,
                                             const computed::OffsetPath &b) noexcept
  {
    if (a.IsNone() || b.IsNone())
    {
      return false;
    }

    return a._operation->CanBlend(*b._operation);
  }

  computed::OffsetPath Blend<computed::OffsetPath>::operator()(const computed::OffsetPath &a,
                                                               const computed::OffsetPath &b,
                                                               const BlendingContext &context) noexcept
  {
    krys_debug_assert(CanBlend(a, b));
    return computed::OffsetPath {a._operation->Blend(b._operation.get(), context)};
  }
}
