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

#include "Krystal.Web/Css/Shapes/Computed/ShapeOutside.hpp"
#include "Krystal.Web/Loader/Cache/CachedImage.hpp"

#include "Krystal.Web/Css/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Images/Specified/Image.hpp"
#include "Krystal.Web/Css/Shapes/Specified/ShapeOutside.hpp"
#include "Krystal.Web/Css/Values/Computed/NumericTypesBlending.hpp"
#include "Krystal.Web/Css/Values/Internals/SpecifiedType.hpp"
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

namespace krys::web::css
{
  computed::ShapeOutside
    ToComputed<computed::ShapeOutside>::operator()(const specified::ShapeOutside &shapeOutside,
                                                   const style::BuilderState &state) noexcept
  {
    return krys::SwitchOn(
      shapeOutside.Value, [](keywords::None) -> computed::ShapeOutside { return keywords::None {}; },
      [&](const specified::ShapeOutside::ShapeAndBox &shapeAndBox) -> computed::ShapeOutside
      {
        auto box = CSSBoxType::BoxMissing;
        if (shapeAndBox.Box)
        {
          box = krys::SwitchOn(
            *shapeAndBox.Box, [](keywords::ContentBox) { return CSSBoxType::ContentBox; },
            [](keywords::PaddingBox) { return CSSBoxType::PaddingBox; }, [](keywords::BorderBox)
            { return CSSBoxType::BorderBox; }, [](keywords::MarginBox) { return CSSBoxType::MarginBox; });
        }
        if (!shapeAndBox.Shape)
        {
          return computed::ShapeOutside::ShapeBox {box};
        }
        auto shape = ConvertToComputed<computed::BasicShape>(*shapeAndBox.Shape, state, 1.0f);
        if (box == CSSBoxType::BoxMissing)
        {
          return computed::ShapeOutside::Shape {krys::move(shape)};
        }
        return computed::ShapeOutside::ShapeAndShapeBox {.Shape = krys::move(shape), .Box = box};
      },
      [&](const specified::Image &image) -> computed::ShapeOutside
      {
        return computed::ShapeOutside::Image {
          computed::ImageWrapper {Ref<StyleImage> {state.CreateStyleImage(image)}}};
      });
  }

  bool Blending<computed::ShapeOutside>::CanBlend(const computed::ShapeOutside &a,
                                                  const computed::ShapeOutside &b) noexcept
  {
    RefPtr aValue = a._value;
    RefPtr bValue = b._value;

    if (!aValue || !bValue)
    {
      return false;
    }

    return std::visit(
      krys::CreateVisitor([](const computed::ShapeOutside::ShapeAndShapeBox &a,
                             const computed::ShapeOutside::ShapeAndShapeBox &b)
                          { return css::CanBlend(a.Shape, b.Shape) && a.Box == b.Box; },
                          [](const computed::ShapeOutside::Shape &a, const computed::ShapeOutside::Shape &b)
                          { return css::CanBlend(a, b); }, [](const auto &, const auto &) { return false; }),
      aValue->Contents, bValue->Contents);
  }

  computed::ShapeOutside Blending<computed::ShapeOutside>::Blend(const computed::ShapeOutside &a,
                                                                 const computed::ShapeOutside &b,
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

    return std::visit(krys::CreateVisitor(
                        [&](const computed::ShapeOutside::ShapeAndShapeBox &a,
                            const computed::ShapeOutside::ShapeAndShapeBox &b) -> computed::ShapeOutside
                        {
                          return computed::ShapeOutside::ShapeAndShapeBox {
                            .Shape = css::Blend(a.Shape, b.Shape, context), .Box = a.Box};
                        },
                        [&](const computed::ShapeOutside::Shape &a,
                            const computed::ShapeOutside::Shape &b) -> computed::ShapeOutside
                        { return css::Blend(a, b, context); },
                        [](const auto &, const auto &) -> computed::ShapeOutside { krys_unreachable(); }),
                      aValue->Contents, bValue->Contents);
  }
}
