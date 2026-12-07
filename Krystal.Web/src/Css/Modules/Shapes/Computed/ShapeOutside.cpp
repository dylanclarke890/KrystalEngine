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

#include "Krystal.Web/Css/Modules/Shapes/Computed/ShapeOutside.hpp"
#include "Krystal.Web/Loader/Cache/CachedImage.hpp"

#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/Images/Specified/Image.hpp"
#include "Krystal.Web/Css/Modules/Shapes/Specified/ShapeOutside.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesBlending.hpp"
#include "Krystal.Web/Css/Values/TypedValue.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"

namespace krys::web::css::computed
{
  bool css::computed::ShapeOutside::Image::IsValid() const noexcept
  {
    const auto &styleImage = Value.Value;
    if (styleImage->HasCachedImage())
    {
      auto *cachedImage = styleImage->GetCachedImage();
      return cachedImage && cachedImage->HasImage();
    }
    return styleImage->IsGeneratedImage();
  }
}

namespace krys::web::style
{
  // MARK: - Conversion
  css::computed::ShapeOutside
    CSSValueConversion<css::computed::ShapeOutside>::operator()(BuilderState &state,
                                                                const css::Value &value) noexcept
  {
    const auto &shapeOutside = Downcast<css::TypedValue<css::specified::ShapeOutside>>(value).Get();
    return krys::SwitchOn(
      shapeOutside.Value,
      [](css::keywords::None) -> css::computed::ShapeOutside { return css::keywords::None {}; },
      [&](const css::specified::ShapeOutside::ShapeAndBox &shapeAndBox) -> css::computed::ShapeOutside
      {
        auto box = CSSBoxType::BoxMissing;
        if (shapeAndBox.Box)
        {
          box = krys::SwitchOn(
            *shapeAndBox.Box, [](css::keywords::ContentBox) { return CSSBoxType::ContentBox; },
            [](css::keywords::PaddingBox) { return CSSBoxType::PaddingBox; },
            [](css::keywords::BorderBox) { return CSSBoxType::BorderBox; },
            [](css::keywords::MarginBox) { return CSSBoxType::MarginBox; });
        }
        if (!shapeAndBox.Shape)
        {
          return css::computed::ShapeOutside::ShapeBox {box};
        }
        auto shape = ConvertToStyle(*shapeAndBox.Shape, state, 1.0f);
        if (box == CSSBoxType::BoxMissing)
        {
          return css::computed::ShapeOutside::Shape {krys::move(shape)};
        }
        return css::computed::ShapeOutside::ShapeAndShapeBox {.Shape = krys::move(shape), .Box = box};
      },
      [&](const css::specified::Image &image) -> css::computed::ShapeOutside
      {
        return css::computed::ShapeOutside::Image {
          css::computed::ImageWrapper {Ref<StyleImage> {state.CreateStyleImage(image)}}};
      });
  }

  // MARK: - Blending
  bool Blending<css::computed::ShapeOutside>::CanBlend(const css::computed::ShapeOutside &a,
                                                       const css::computed::ShapeOutside &b) noexcept
  {
    RefPtr aValue = a._value;
    RefPtr bValue = b._value;

    if (!aValue || !bValue)
    {
      return false;
    }

    return std::visit(krys::CreateVisitor([](const css::computed::ShapeOutside::ShapeAndShapeBox &a,
                                             const css::computed::ShapeOutside::ShapeAndShapeBox &b)
                                          { return style::CanBlend(a.Shape, b.Shape) && a.Box == b.Box; },
                                          [](const css::computed::ShapeOutside::Shape &a,
                                             const css::computed::ShapeOutside::Shape &b)
                                          { return style::CanBlend(a, b); },
                                          [](const auto &, const auto &) { return false; }),
                      aValue->Contents, bValue->Contents);
  }

  css::computed::ShapeOutside
    Blending<css::computed::ShapeOutside>::Blend(const css::computed::ShapeOutside &a,
                                                 const css::computed::ShapeOutside &b,
                                                 const BlendingContext &context) noexcept
  {
    if (context.IsDiscrete)
    {
      krys_debug_assert(!context.Progress || context.Progress == 1);
      return context.Progress ? b : a;
    }

    krys_debug_assert(CanBlend(a, b));

    RefPtr aValue = a._value;
    RefPtr bValue = b._value;

    return std::visit(
      krys::CreateVisitor(
        [&](const css::computed::ShapeOutside::ShapeAndShapeBox &a,
            const css::computed::ShapeOutside::ShapeAndShapeBox &b) -> css::computed::ShapeOutside
        {
          return css::computed::ShapeOutside::ShapeAndShapeBox {
            .Shape = style::Blend(a.Shape, b.Shape, context), .Box = a.Box};
        },
        [&](const css::computed::ShapeOutside::Shape &a,
            const css::computed::ShapeOutside::Shape &b) -> css::computed::ShapeOutside
        { return style::Blend(a, b, context); },
        [](const auto &, const auto &) -> css::computed::ShapeOutside { krys_unreachable(); }),
      aValue->Contents, bValue->Contents);
  }
}
