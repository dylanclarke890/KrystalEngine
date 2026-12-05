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

#include "Krystal.Web/Style/Values/Shapes/ShapeOutside.hpp"
#include "Krystal.Web/Loader/Cache/CachedImage.hpp"

#include "Krystal.Web/Css/Values/BasicShapeValue.hpp"
#include "Krystal.Web/Css/Values/ValueList.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"
#include "Krystal.Web/Style/Builder/BuilderState.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordCSSValueConversion.hpp"
#include "Krystal.Web/Style/Values/Primitives/NumericTypesBlending.hpp"

namespace krys::web::style
{
  bool ShapeOutside::Image::IsValid() const noexcept
  {
    const auto &styleImage = Value.Value;
    if (styleImage->HasCachedImage())
    {
      auto *cachedImage = styleImage->GetCachedImage();
      return cachedImage && cachedImage->HasImage();
    }
    return styleImage->IsGeneratedImage();
  }

  // MARK: - Conversion

  ShapeOutside CSSValueConversion<ShapeOutside>::operator()(BuilderState &state,
                                                            const css::Value &value) noexcept
  {
    if (auto *primitiveValue = DynamicDowncast<css::PrimitiveValue>(value))
    {
      if (primitiveValue->ValueId() == css::ValueId::None)
      {
        return css::keywords::None {};
      }

      state.SetCurrentPropertyInvalidAtComputedValueTime();
      return css::keywords::None {};
    }

    if (value.IsImage())
    {
      return ShapeOutside::Image {
        css::computed::ImageWrapper {Ref<StyleImage> {state.CreateStyleImage(value)}}};
    }

    Maybe<BasicShape> shape;
    auto referenceBox = CSSBoxType::BoxMissing;

    auto processSingleValue = [&](const css::Value &currentValue)
    {
      if (auto *shapeValue = DynamicDowncast<css::BasicShapeValue>(currentValue))
      {
        shape = ConvertToStyle(shapeValue->GetShape(), state, 1.0f);
      }
      else
      {
        referenceBox = ConvertCSSValueToStyle<CSSBoxType>(state, currentValue);
      }
    };

    if (auto *list = DynamicDowncast<css::ValueList>(value))
    {
      for (const auto &currentValue : *list)
      {
        processSingleValue(currentValue);
      }
    }
    else
    {
      processSingleValue(value);
    }

    if (shape)
    {
      if (referenceBox != CSSBoxType::BoxMissing)
      {
        return ShapeOutside::ShapeAndShapeBox {.Shape = krys::move(*shape), .Box = referenceBox};
      }
      return ShapeOutside::Shape {krys::move(*shape)};
    }

    if (referenceBox != CSSBoxType::BoxMissing)
    {
      return referenceBox;
    }

    state.SetCurrentPropertyInvalidAtComputedValueTime();
    return css::keywords::None {};
  }

  // MARK: - Blending

  bool Blending<ShapeOutside>::CanBlend(const ShapeOutside &a, const ShapeOutside &b) noexcept
  {
    RefPtr aValue = a._value;
    RefPtr bValue = b._value;

    if (!aValue || !bValue)
    {
      return false;
    }

    return std::visit(krys::CreateVisitor(
                        [](const ShapeOutside::ShapeAndShapeBox &a, const ShapeOutside::ShapeAndShapeBox &b)
                        { return style::CanBlend(a.Shape, b.Shape) && a.Box == b.Box; },
                        [](const ShapeOutside::Shape &a, const ShapeOutside::Shape &b)
                        { return style::CanBlend(a, b); }, [](const auto &, const auto &) { return false; }),
                      aValue->Contents, bValue->Contents);
  }

  ShapeOutside Blending<ShapeOutside>::Blend(const ShapeOutside &a, const ShapeOutside &b,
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
        [&](const ShapeOutside::ShapeAndShapeBox &a, const ShapeOutside::ShapeAndShapeBox &b) -> ShapeOutside
        {
          return ShapeOutside::ShapeAndShapeBox {.Shape = style::Blend(a.Shape, b.Shape, context),
                                                 .Box = a.Box};
        },
        [&](const ShapeOutside::Shape &a, const ShapeOutside::Shape &b) -> ShapeOutside
        { return style::Blend(a, b, context); },
        [](const auto &, const auto &) -> ShapeOutside { krys_unreachable(); }),
      aValue->Contents, bValue->Contents);
  }
}
