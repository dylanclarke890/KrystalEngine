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

#pragma once

#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/Css/Masking/Computed/MaskBorderOutset.hpp"
#include "Krystal.Web/Css/Masking/Computed/MaskBorderRepeat.hpp"
#include "Krystal.Web/Css/Masking/Computed/MaskBorderSlice.hpp"
#include "Krystal.Web/Css/Masking/Computed/MaskBorderSource.hpp"
#include "Krystal.Web/Css/Masking/Computed/MaskBorderWidth.hpp"

namespace krys::web::css::computed
{
  // <'mask-border'> = <'mask-border-source'> || <'mask-border-slice'> [ / <'mask-border-width'>? [ /
  // <'mask-border-outset'> ]? ]? || <'mask-border-repeat'> || <'mask-border-mode'>
  // FIXME: Add support for `mask-border-mode`.
  // https://drafts.csswg.org/css-masking-1/#propdef-mask-border
  struct MaskBorder
  {
    MaskBorderSource Source;
    MaskBorderSlice Slice;
    MaskBorderWidth Width;
    MaskBorderOutset Outset;
    MaskBorderRepeat Repeat;

    MaskBorder() noexcept;

    MaskBorder(MaskBorderSource &&, MaskBorderSlice &&, MaskBorderWidth &&, MaskBorderOutset &&,
               MaskBorderRepeat &&) noexcept;

    KRYS_NODISCARD bool operator==(const MaskBorder &) const noexcept = default;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Serialise<computed::MaskBorder>
  {
    void operator()(StringBuilder &, const computed::MaskBorder &, const ComputedStyle &) noexcept;
  };
}
