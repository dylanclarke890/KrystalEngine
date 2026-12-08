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

#include "Krystal.Web/Css/Masking/Computed/MaskBorder.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/Css/Borders/Specified/BorderImage.hpp"
#include "Krystal.Web/Css/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+InitialInlines.hpp"
#include "Krystal.Web/Css/Images/Specified/Image.hpp"
#include "Krystal.Web/Css/Values/Computed/NumberSerialisation.hpp"
#include "Krystal.Web/Css/Values/Generic/ValueOrKeywordConversion.hpp"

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

namespace krys::web::css
{
  void traits::Serialise<computed::MaskBorder>::operator()(StringBuilder &builder,
                                                           const computed::MaskBorder &value,
                                                           const RenderStyle &style) noexcept
  {
    if (value.Source.IsNone())
    {
      css::Serialise(builder, value.Source, style);
      return;
    }

    // FIXME: Omit values that have their initial value.

    css::Serialise(builder, value.Source, style);
    builder.Append(u8' ');
    css::Serialise(builder, value.Slice, style);
    builder.Append(u8" / ");
    css::Serialise(builder, value.Width, style);
    builder.Append(u8" / ");
    css::Serialise(builder, value.Outset, style);
    builder.Append(u8' ');
    css::Serialise(builder, value.Repeat, style);
  }
}
