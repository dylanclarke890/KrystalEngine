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

#include "Krystal.Web/Css/Motion/Computed/OffsetPath.hpp"

#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/Css/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Motion/Specified/OffsetPath.hpp"
#include "Krystal.Web/Css/Values/Computed/NumericTypesBlending.hpp"
#include "Krystal.Web/Css/Values/Computed/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Css/Values/Computed/Url.hpp"
#include "Krystal.Web/Css/Values/Internals/KeywordSerialisation.hpp"
#include "Krystal.Web/Css/Values/Internals/SpecifiedType.hpp"

namespace krys::web::style
{
  bool Blending<css::computed::OffsetPath>::CanBlend(const css::computed::OffsetPath &a,
                                                     const css::computed::OffsetPath &b) noexcept
  {
    if (a.IsNone() || b.IsNone())
    {
      return false;
    }

    return a._operation->CanBlend(*b._operation);
  }

  css::computed::OffsetPath
    Blending<css::computed::OffsetPath>::Blend(const css::computed::OffsetPath &a,
                                               const css::computed::OffsetPath &b,
                                               const BlendingContext &context) noexcept
  {
    if (context.IsDiscrete)
    {
      krys_debug_assert(!context.Progress || context.Progress == 1.0);
      return context.Progress ? b : a;
    }

    krys_debug_assert(CanBlend(a, b));
    return css::computed::OffsetPath {a._operation->Blend(b._operation.get(), context)};
  }

  RefPtr<PathOperation>
    ToPlatform<css::computed::OffsetPath>::operator()(const css::computed::OffsetPath &value) noexcept
  {
    return value._operation;
  }
}

namespace krys::web::css
{
  computed::OffsetPath ToComputed<computed::OffsetPath>::operator()(const specified::OffsetPath &offsetPath,
                                                                    const style::BuilderState &state) noexcept
  {
    auto offsetPathOf = [](RefPtr<PathOperation> operation)
    {
      return computed::OffsetPath {krys::move(operation)};
    };

    return krys::SwitchOn(
      offsetPath.Value, [](keywords::None) -> computed::OffsetPath { return keywords::None {}; },
      [&](const specified::OffsetPath::PathAndBox &pathAndBox) -> computed::OffsetPath
      {
        auto box = pathAndBox.Box ? style::ToCSSBoxType(*pathAndBox.Box) : CSSBoxType::BoxMissing;
        if (!pathAndBox.Path)
        {
          return offsetPathOf(BoxPathOperation::Create(box));
        }
        return krys::SwitchOn(
          *pathAndBox.Path,
          [&](const specified::RayFunction &ray) -> computed::OffsetPath
          {
            return offsetPathOf(
              RayPathOperation::Create(ConvertToComputed<computed::RayFunction>(ray, state), box));
          },
          [&](const specified::Url &url) -> computed::OffsetPath
          { return offsetPathOf(style::ReferencePathOperationFor(state, url)); },
          [&](const specified::BasicShape &shape) -> computed::OffsetPath
          {
            return offsetPathOf(ShapePathOperation::Create(
              ConvertToComputed<computed::BasicShape>(shape, state, std::nullopt), box));
          });
      });
  }

  void Serialiser<computed::OffsetPath>::operator()(StringBuilder &builder, const computed::OffsetPath &value,
                                                    const RenderStyle &style) noexcept
  {
    return krys::SwitchOn(
      value, [&](const computed::BasicShapePath &path)
      { Serialise(builder, path, style, computed::PathConversion::ForceAbsolute); },
      [&](const auto &path) { Serialise(builder, path, style); });
  }
}
