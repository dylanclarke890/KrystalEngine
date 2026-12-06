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

#include "Krystal.Web/Css/Modules/Masking/Computed/ClipPath.hpp"

#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/Masking/Specified/ClipPath.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesBlending.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/Url.hpp"
#include "Krystal.Web/Css/Values/TypedValue.hpp"

namespace krys::web::style
{
  // MARK: - Conversion
  css::computed::ClipPath
    CSSValueConversion<css::computed::ClipPath>::operator()(BuilderState &state,
                                                            const css::Value &value) noexcept
  {
    auto clipPathOf = [](RefPtr<PathOperation> operation)
    {
      return css::computed::ClipPath {krys::move(operation)};
    };

    const auto &clipPath = Downcast<css::TypedValue<css::specified::ClipPath>>(value).Get();
    return krys::SwitchOn(
      clipPath.Value, [](css::keywords::None) -> css::computed::ClipPath { return css::keywords::None {}; },
      [&](const css::specified::Url &url) -> css::computed::ClipPath
      { return clipPathOf(ReferencePathOperationFor(state, url)); },
      [&](const css::specified::ClipPath::ShapeAndBox &shapeAndBox) -> css::computed::ClipPath
      {
        auto box = shapeAndBox.Box ? ToCSSBoxType(*shapeAndBox.Box) : CSSBoxType::BoxMissing;
        if (shapeAndBox.Shape)
        {
          return clipPathOf(
            ShapePathOperation::Create(ConvertToStyle(*shapeAndBox.Shape, state, std::nullopt), box));
        }
        return clipPathOf(BoxPathOperation::Create(box));
      });
  }

  Ref<css::Value>
    CSSValueCreation<css::computed::ClipPath>::operator()(css::ValuePool &, const RenderStyle &style,
                                                          const css::computed::ClipPath &value) noexcept
  {
    using ShapeAndBox = css::specified::ClipPath::ShapeAndBox;
    auto specified =
      value.SwitchOn([](css::keywords::None) -> css::specified::ClipPath { return {css::keywords::None {}}; },
                     [&](const css::computed::ReferencePath &path) -> css::specified::ClipPath
                     { return {ConvertToCSS(path.Url(), style)}; },
                     [&](const css::computed::BasicShapePath &path) -> css::specified::ClipPath
                     {
                       return {ShapeAndBox {.Shape = ConvertToCSS(path.GetShape(), style),
                                            .Box = ToGeometryBox(path.ReferenceBox())}};
                     },
                     [&](const css::computed::BoxPath &path) -> css::specified::ClipPath
                     { return {ShapeAndBox {.Box = ToGeometryBox(path.ReferenceBox())}}; });
    return css::TypedValue<css::specified::ClipPath>::Create(krys::move(specified));
  }

  // MARK: - Blending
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
