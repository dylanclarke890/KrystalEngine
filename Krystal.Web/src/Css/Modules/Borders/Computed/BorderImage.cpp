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

#include "Krystal.Web/Css/Modules/Borders/Computed/BorderImage.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/Css/Modules/Borders/Specified/BorderImage.hpp"
#include "Krystal.Web/Css/Modules/Cascade/ComputedStyle/ComputedStyle+InitialInlines.hpp"
#include "Krystal.Web/Css/Modules/Images/Specified/Image.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesCSSValueCreation.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordCSSValueCreation.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordSerialisation.hpp"

namespace krys::web::css::computed
{
  BorderImage::BorderImage() noexcept
      : Source {style::ComputedStyle::InitialBorderImageSource()},
        Slice {style::ComputedStyle::InitialBorderImageSlice()},
        Width {style::ComputedStyle::InitialBorderImageWidth()},
        Outset {style::ComputedStyle::InitialBorderImageOutset()},
        Repeat {style::ComputedStyle::InitialBorderImageRepeat()}
  {
  }

  BorderImage::BorderImage(BorderImageSource &&source, BorderImageSlice &&slice, BorderImageWidth &&width,
                           BorderImageOutset &&outset, BorderImageRepeat &&repeat) noexcept
      : Source {krys::move(source)}, Slice {krys::move(slice)}, Width {krys::move(width)},
        Outset {krys::move(outset)}, Repeat {krys::move(repeat)}
  {
  }
}

namespace krys::web::style
{
  // MARK: - Conversion
  Ref<css::Value>
    CSSValueCreation<css::computed::BorderImage>::operator()(css::ValuePool &pool, const RenderStyle &style,
                                                             const css::computed::BorderImage &value) noexcept
  {
    // The specified value of each part, from the value its computed value creates.
    auto partOf = [&]<typename T>(Ref<css::Value> &&value) -> T
    {
      return Downcast<css::TypedValue<T>>(*value).Get();
    };
    auto source = CreateCSSValue(pool, style, value.Source);
    auto imageOrNone =
      source->ValueId() == css::ValueId::None
        ? css::specified::ImageOrNone {css::keywords::None {}}
        : css::specified::ImageOrNone {partOf.template operator()<css::specified::Image>(krys::move(source))};
    return css::TypedValue<css::specified::BorderImage>::Create(css::specified::BorderImage {
      .Source = krys::move(imageOrNone),
      .Slice = partOf.template operator()<css::specified::BorderImageSlice>(
        CreateCSSValue(pool, style, value.Slice)),
      .Width = partOf.template operator()<css::specified::BorderImageWidth>(
        CreateCSSValue(pool, style, value.Width)),
      .Outset = partOf.template operator()<css::specified::BorderImageOutset>(
        CreateCSSValue(pool, style, value.Outset)),
      .Repeat = partOf.template operator()<css::specified::BorderImageRepeat>(
        CreateCSSValue(pool, style, value.Repeat)),
    });
  }

  // MARK: - Serialization
  void Serialiser<css::computed::BorderImage>::operator()(StringBuilder &builder,
                                                          const css::SerialisationContext &context,
                                                          const RenderStyle &style,
                                                          const css::computed::BorderImage &value) noexcept
  {
    if (value.Source.IsNone())
    {
      Serialise(builder, context, style, value.Source);
      return;
    }

    // FIXME: Omit values that have their initial value.
    Serialise(builder, context, style, value.Source);
    builder.Append(u8' ');
    Serialise(builder, context, style, value.Slice);
    builder.Append(u8" / ");
    Serialise(builder, context, style, value.Width);
    builder.Append(u8" / ");
    Serialise(builder, context, style, value.Outset);
    builder.Append(u8' ');
    Serialise(builder, context, style, value.Repeat);
  }
}
