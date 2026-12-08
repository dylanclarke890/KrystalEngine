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

#pragma once

#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/Css/Values/Computed/NumericTypes.hpp"
#include "Krystal.Web/Css/Values/Computed/NumericTypesConversions.hpp"
#include "Krystal.Web/Css/Values/Specified/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Style/Values/Types.hpp"

namespace krys::web::css
{
  template <computed::Numeric T>
  struct Serialiser<T>
  {
    void operator()(StringBuilder &builder, const T &value) noexcept
    {
      Serialise(builder, typename T::Raw {value.Unit, static_cast<double>(value.Value)});
    }
  };

  // A computed length is zoomed, and its text isn't.
  template <auto R, typename V>
  struct Serialiser<computed::Length<R, V>>
  {
    void operator()(StringBuilder &builder, const computed::Length<R, V> &value,
                    const RenderStyle &style) noexcept
    {
      Serialise(builder, LengthRaw<R, V> {value.Unit, style::UnzoomedLength(value, style)});
    }
  };

  template <computed::DimensionPercentageNumeric T>
  struct Serialiser<T>
  {
    void operator()(StringBuilder &builder, const T &value, const RenderStyle &style) noexcept
    {
      SerialiseOnVariantLike(builder, value, style);
    }
  };

  template <computed::Calc T>
  struct Serialiser<T>
  {
    void operator()(StringBuilder &builder, const T &value, const RenderStyle &style) noexcept
    {
      // FIXME: Serialise the computed calculation without making a specified one of it.
      Serialise(builder, ConvertToSpecified<typename T::CSS::Calc>(value, style));
    }
  };

  template <auto nR, auto pR, typename V>
  struct Serialiser<computed::NumberOrPercentage<nR, pR, V>>
  {
    void operator()(StringBuilder &builder, const computed::NumberOrPercentage<nR, pR, V> &value) noexcept
    {
      SerialiseOnVariantLike(builder, value);
    }
  };

  template <auto nR, auto pR, typename V>
  struct Serialiser<computed::NumberOrPercentageResolvedToNumber<nR, pR, V>>
  {
    void operator()(StringBuilder &builder,
                    const computed::NumberOrPercentageResolvedToNumber<nR, pR, V> &value) noexcept
    {
      Serialise(builder, value.Value);
    }
  };
}
