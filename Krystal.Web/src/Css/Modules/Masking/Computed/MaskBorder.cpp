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

#include "Krystal.Web/Css/Modules/Masking/Computed/MaskBorder.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/Css/Modules/Borders/Specified/BorderImage.hpp"
#include "Krystal.Web/Css/Modules/Borders/Specified/BorderImageRepeat.hpp"
#include "Krystal.Web/Css/Modules/Borders/Specified/BorderImageSlice.hpp"
#include "Krystal.Web/Css/Modules/Borders/Specified/BorderImageWidth.hpp"
#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/Cascade/ComputedStyle/ComputedStyle+InitialInlines.hpp"
#include "Krystal.Web/Css/Modules/Images/Specified/Image.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesCSSValueCreation.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Css/Values/ValueList.hpp"
#include "Krystal.Web/Style/Values/CSSValueConversion.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordCSSValueCreation.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordSerialisation.hpp"

namespace krys::web::css::computed
{
  MaskBorder::MaskBorder() noexcept
      : Source {style::ComputedStyle::InitialMaskBorderSource()},
        Slice {style::ComputedStyle::InitialMaskBorderSlice()},
        Width {style::ComputedStyle::InitialMaskBorderWidth()},
        Outset {style::ComputedStyle::InitialMaskBorderOutset()},
        Repeat {style::ComputedStyle::InitialMaskBorderRepeat()}
  {
  }

  MaskBorder::MaskBorder(MaskBorderSource &&source, MaskBorderSlice &&slice, MaskBorderWidth &&width,
                         MaskBorderOutset &&outset, MaskBorderRepeat &&repeat) noexcept
      : Source {krys::move(source)}, Slice {krys::move(slice)}, Width {krys::move(width)},
        Outset {krys::move(outset)}, Repeat {krys::move(repeat)}
  {
  }
}

namespace krys::web::style
{
  // MARK: - Conversion
  css::computed::MaskBorder CSSValueConversion<css::computed::MaskBorder>::operator()(
    BuilderState &state, const css::Value &value,
    css::computed::MaskBorderSliceOverride maskBorderSliceOverride) noexcept
  {
    css::computed::MaskBorder result {};

    const auto *maskBorder = RequiredDowncast<css::ValueList>(state, value);
    if (!maskBorder)
    {
      return result;
    }

    for (const auto &current : *maskBorder)
    {
      if (css::specified::IsImage(current))
      {
        result.Source = ConvertCSSValueToStyle<css::computed::MaskBorderSource>(state, current);
      }
      else if (Is<css::TypedValue<css::specified::BorderImageSlice>>(current))
      {
        result.Slice = ConvertCSSValueToStyle<css::computed::MaskBorderSlice>(state, current);
      }
      else if (const auto *slashList = DynamicDowncast<css::ValueList>(current))
      {
        // `slice / width / outset`, of which the later parts may be left out.
        auto size = slashList->size();
        if (size > 0u && Is<css::TypedValue<css::specified::BorderImageSlice>>((*slashList)[0u]))
        {
          result.Slice = ConvertCSSValueToStyle<css::computed::MaskBorderSlice>(state, (*slashList)[0u]);
        }
        if (size > 1u && Is<css::TypedValue<css::specified::BorderImageWidth>>((*slashList)[1u]))
        {
          result.Width = ConvertCSSValueToStyle<css::computed::MaskBorderWidth>(state, (*slashList)[1u]);
        }
        if (size > 2u)
        {
          result.Outset = ConvertCSSValueToStyle<css::computed::MaskBorderOutset>(state, (*slashList)[2u]);
        }
      }
      else if (Is<css::TypedValue<css::specified::BorderImageRepeat>>(current))
      {
        result.Repeat = ConvertCSSValueToStyle<css::computed::MaskBorderRepeat>(state, current);
      }
    }

    if (maskBorderSliceOverride == css::computed::MaskBorderSliceOverride::AlwaysFill)
    {
      result.Slice.Fill = css::keywords::Fill {};
    }

    return result;
  }

  Ref<css::Value>
    CSSValueCreation<css::computed::MaskBorder>::operator()(css::ValuePool &pool, const RenderStyle &style,
                                                            const css::computed::MaskBorder &value) noexcept
  {
    return css::specified::CreateBorderImageValue({
      .Source = CreateCSSValue(pool, style, value.Source),
      .Slice = CreateCSSValue(pool, style, value.Slice),
      .Width = CreateCSSValue(pool, style, value.Width),
      .Outset = CreateCSSValue(pool, style, value.Outset),
      .Repeat = CreateCSSValue(pool, style, value.Repeat),
    });
  }

  // MARK: - Serialization
  void Serialiser<css::computed::MaskBorder>::operator()(StringBuilder &builder,
                                                         const css::SerialisationContext &context,
                                                         const RenderStyle &style,
                                                         const css::computed::MaskBorder &value) noexcept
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
