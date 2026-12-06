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

#include "Krystal.Web/Css/Modules/Motion/Computed/OffsetPath.hpp"

#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/Motion/Specified/OffsetPath.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesBlending.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesCSSValueCreation.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/Url.hpp"
#include "Krystal.Web/Css/Values/TypedValue.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordCSSValueCreation.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordSerialisation.hpp"

namespace krys::web::style
{
  // MARK: - Conversion

  css::computed::OffsetPath
    CSSValueConversion<css::computed::OffsetPath>::operator()(BuilderState &state,
                                                              const css::Value &value) noexcept
  {
    auto offsetPathOf = [](RefPtr<PathOperation> operation)
    {
      return css::computed::OffsetPath {krys::move(operation)};
    };

    const auto &offsetPath = Downcast<css::TypedValue<css::specified::OffsetPath>>(value).Get();
    return krys::SwitchOn(
      offsetPath.Value,
      [](css::keywords::None) -> css::computed::OffsetPath { return css::keywords::None {}; },
      [&](const css::specified::OffsetPath::PathAndBox &pathAndBox) -> css::computed::OffsetPath
      {
        auto box = pathAndBox.Box ? ToCSSBoxType(*pathAndBox.Box) : CSSBoxType::BoxMissing;
        if (!pathAndBox.Path)
        {
          return offsetPathOf(BoxPathOperation::Create(box));
        }
        return krys::SwitchOn(
          *pathAndBox.Path, [&](const css::specified::RayFunction &ray) -> css::computed::OffsetPath
          { return offsetPathOf(RayPathOperation::Create(ConvertToStyle(ray, state), box)); },
          [&](const css::specified::Url &url) -> css::computed::OffsetPath
          { return offsetPathOf(ReferencePathOperationFor(state, url)); },
          [&](const css::specified::BasicShape &shape) -> css::computed::OffsetPath
          {
            return offsetPathOf(ShapePathOperation::Create(ConvertToStyle(shape, state, std::nullopt), box));
          });
      });
  }

  Ref<css::Value>
    CSSValueCreation<css::computed::OffsetPath>::operator()(css::ValuePool &, const RenderStyle &style,
                                                            const css::computed::OffsetPath &value) noexcept
  {
    using PathAndBox = css::specified::OffsetPath::PathAndBox;
    auto specified = value.SwitchOn(
      [](css::keywords::None) -> css::specified::OffsetPath { return {css::keywords::None {}}; },
      [&](const css::computed::RayPath &path) -> css::specified::OffsetPath
      {
        return {PathAndBox {.Path = PathAndBox::Kind {ConvertToCSS(path.Ray(), style)},
                            .Box = ToGeometryBox(path.ReferenceBox())}};
      },
      [&](const css::computed::ReferencePath &path) -> css::specified::OffsetPath
      { return {PathAndBox {.Path = PathAndBox::Kind {ConvertToCSS(path.Url(), style)}}}; },
      [&](const css::computed::BasicShapePath &path) -> css::specified::OffsetPath
      {
        return {PathAndBox {.Path = PathAndBox::Kind {ConvertToCSS(
                              path.GetShape(), style, css::computed::PathConversion::ForceAbsolute)},
                            .Box = ToGeometryBox(path.ReferenceBox())}};
      },
      [&](const css::computed::BoxPath &path) -> css::specified::OffsetPath
      { return {PathAndBox {.Box = ToGeometryBox(path.ReferenceBox())}}; });
    return css::TypedValue<css::specified::OffsetPath>::Create(krys::move(specified));
  }

  // MARK: - Serialization

  void Serialiser<css::computed::OffsetPath>::operator()(StringBuilder &builder,
                                                         const css::SerialisationContext &context,
                                                         const RenderStyle &style,
                                                         const css::computed::OffsetPath &value) noexcept
  {
    return krys::SwitchOn(
      value, [&](const css::computed::BasicShapePath &path)
      { Serialise(builder, context, style, path, css::computed::PathConversion::ForceAbsolute); },
      [&](const auto &path) { Serialise(builder, context, style, path); });
  }

  // MARK: - Blending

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

  // MARK: - Platform

  RefPtr<PathOperation>
    ToPlatform<css::computed::OffsetPath>::operator()(const css::computed::OffsetPath &value) noexcept
  {
    return value._operation;
  }
}
