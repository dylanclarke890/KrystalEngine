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
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/Css/Modules/UI/Computed/Cursor.hpp"

#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/UI/Specified/Cursor.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesConversions.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/Url.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValueMappings.hpp"
#include "Krystal.Web/Css/Values/ValueList.hpp"
#include "Krystal.Web/Rendering/Style/StyleCursorImage.hpp"
#include "Krystal.Web/Rendering/Style/StyleInvalidImage.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesSerialisation.hpp"

namespace krys::web::style
{
  /// @brief A computed cursor image as the specified one it came from: its image, and the hot spot it was
  /// given.
  KRYS_NODISCARD static css::specified::CursorImage
    SpecifiedCursorImage(const css::computed::CursorImage &image, const RenderStyle &style) noexcept
  {
    if (const auto *cursorImage = DynamicDowncast<StyleCursorImage>(image.Image.get()))
    {
      return cursorImage->ToSpecifiedCursorImage(style);
    }
    return css::specified::CursorImage {.Source = image.Image->ToSpecified(style), .HotSpot = {}};
  }

  // MARK: - Conversion
  css::computed::Cursor
    CSSValueConversion<css::computed::Cursor>::operator()(BuilderState &state,
                                                          const css::Value &value) noexcept
  {
    const auto &cursor = Downcast<css::TypedValue<css::specified::Cursor>>(value).Get();
    auto predefined = web::FromValueId<css::computed::CursorType>(cursor.Predefined.Value);
    if (cursor.Images.Value.empty())
    {
      return css::computed::Cursor {predefined};
    }

    auto images = css::computed::CursorImageList(
      std::from_range,
      cursor.Images.Value
        | std::views::transform(
          [&](const css::specified::CursorImage &image)
          {
            auto styleImage = state.CreateStyleImage(image.Source);
            if (!styleImage)
            {
              state.SetCurrentPropertyInvalidAtComputedValueTime();
              return css::computed::CursorImage {StyleInvalidImage::Create()};
            }

            Maybe<PointI> hotSpot;
            if (image.HotSpot)
            {
              // FIXME: The spec doesn't say how to make a pixel of a fractional or out-of-range coordinate;
              // truncating may not match other engines.
              auto resolve = [&](const css::specified::Number<> &coordinate)
              {
                return static_cast<int>(ConvertToStyle(coordinate, state).Value);
              };
              hotSpot = PointI {resolve(image.HotSpot->Value[0uz]), resolve(image.HotSpot->Value[1uz])};
            }

            const auto *imageUrl = std::get_if<css::specified::ImageUrl>(&image.Source.Value);
            auto cursorImage = StyleCursorImage::Create(
              Ref<StyleImage> {krys::move(styleImage)}, hotSpot,
              ConvertToStyle(imageUrl ? imageUrl->Location : css::specified::Url::None(), state));

            // Point outside the image is how we tell the cursor machinery there is no hot spot, and it should
            // generate one (done in the Cursor class).
            // FIXME: Would it be better to extend the concept of "no hot spot" deeper, into CursorImage and
            // beyond, rather than using -1/-1 for it?
            auto computedHotSpot = cursorImage->HotSpot().value_or(PointI {-1, -1});
            return css::computed::CursorImage {krys::move(cursorImage), computedHotSpot};
          }));

    return {krys::move(images), predefined};
  }

  Ref<css::Value>
    CSSValueCreation<css::computed::Cursor>::operator()(css::ValuePool &, const RenderStyle &style,
                                                        const css::computed::Cursor &value) noexcept
  {
    css::CommaSeparatedList<css::specified::CursorImage> images;
    if (value.Images)
    {
      for (const auto &image : *value.Images)
      {
        images.Value.push_back(SpecifiedCursorImage(image, style));
      }
    }
    return css::TypedValue<css::specified::Cursor>::Create(
      css::specified::Cursor {.Images = krys::move(images), .Predefined = {ToValueId(value.Predefined)}});
  }

  // MARK: - Serialization
  void Serialiser<css::computed::CursorImage>::operator()(StringBuilder &builder,
                                                          const css::SerialisationContext &context,
                                                          const RenderStyle &style,
                                                          const css::computed::CursorImage &value) noexcept
  {
    css::Serialise(builder, context, SpecifiedCursorImage(value, style));
  }
}
