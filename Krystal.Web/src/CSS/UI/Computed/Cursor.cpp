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

#include "Krystal.Web/CSS/UI/Computed/Cursor.hpp"

#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/CSS/Cascade/Builder/StyleBuilderState.hpp"
#include "Krystal.Web/CSS/UI/Specified/Cursor.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberConversion.hpp"
#include "Krystal.Web/CSS/Values/Computed/Url.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/NumberSerialisation.hpp"
#include "Krystal.Web/Rendering/Style/StyleCursorImage.hpp"
#include "Krystal.Web/Rendering/Style/StyleInvalidImage.hpp"

namespace krys::web::css
{
  /// @brief A computed cursor image as the specified one it came from: its image, and the hot spot it was
  /// given.
  KRYS_NODISCARD static specified::CursorImage SpecifiedCursorImage(const computed::CursorImage &image,
                                                                    const ComputedStyle &style) noexcept
  {
    if (const auto *cursorImage = DynamicDowncast<StyleCursorImage>(image.Image.get()))
    {
      return cursorImage->ToSpecifiedCursorImage(style);
    }
    return specified::CursorImage {image.Image->ToSpecified(style), null};
  }
}

namespace krys::web::css::traits
{
  computed::Cursor ToComputed<computed::Cursor>::operator()(const specified::Cursor &cursor,
                                                            StyleBuilderState &state) noexcept
  {
    auto predefined = *FromKeywordId<computed::CursorType>(cursor.Predefined.Value);
    if (cursor.Images.empty())
    {
      return computed::Cursor {predefined};
    }

    auto images = computed::CursorImageList(
      std::from_range,
      cursor.Images
        | std::views::transform(
          [&](const specified::CursorImage &image)
          {
            auto styleImage = state.CreateStyleImage(image.Source());
            if (!styleImage)
            {
              state.SetCurrentPropertyInvalidAtComputedValueTime();
              return computed::CursorImage {StyleInvalidImage::Create()};
            }

            Maybe<PointI> hotSpot;
            if (image.HotSpot())
            {
              // FIXME: The spec doesn't say how to make a pixel of a fractional or out-of-range coordinate;
              // truncating may not match other engines.
              auto resolve = [&](const specified::Number<> &coordinate)
              {
                return static_cast<int>(css::ToComputed(coordinate, state).Value);
              };
              hotSpot = PointI {resolve((*image.HotSpot())->X()), resolve((*image.HotSpot())->Y())};
            }

            const auto *heldUrl = std::get_if<Indirect<specified::ImageUrl>>(&image.Source());
            const auto *imageUrl = heldUrl ? &**heldUrl : nullptr;
            auto cursorImage = StyleCursorImage::Create(
              Ref<StyleImage> {krys::move(styleImage)}, hotSpot,
              css::ToComputed<computed::Url>(imageUrl ? imageUrl->Location : specified::Url::None(), state));

            // Point outside the image is how we tell the cursor machinery there is no hot spot, and it should
            // generate one (done in the Cursor class).
            // FIXME: Would it be better to extend the concept of "no hot spot" deeper, into CursorImage and
            // beyond, rather than using -1/-1 for it?
            auto computedHotSpot = cursorImage->HotSpot().value_or(PointI {-1, -1});
            return computed::CursorImage {krys::move(cursorImage), computedHotSpot};
          }));

    return {krys::move(images), predefined};
  }

  void Serialise<computed::CursorImage>::operator()(StringBuilder &builder,
                                                    const computed::CursorImage &value,
                                                    const ComputedStyle &style) noexcept
  {
    css::Serialise(builder, css::SpecifiedCursorImage(value, style));
  }
}
