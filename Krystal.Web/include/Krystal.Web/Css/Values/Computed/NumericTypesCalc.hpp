/*
 * Copyright (C) 2024 Samuel Weinig <sam@webkit.org>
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

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Web/Css/Values/Computed/Calc/Tree.hpp"
#include "Krystal.Web/Css/Values/Computed/Calc/Value.hpp"
#include "Krystal.Web/Css/Values/Computed/NumericTypes.hpp"

namespace krys::web::style
{
  // MARK: - Conversion to `calc::Child`.

  KRYS_NODISCARD inline css::computed::calc::Child
    CopyCalculation(const Ref<css::computed::calc::Value> &value) noexcept
  {
    return value->CopyRoot();
  }

  KRYS_NODISCARD inline css::computed::calc::Child
    CopyCalculation(const css::computed::Calc auto &value) noexcept
  {
    return value.Calculation().CopyRoot();
  }

  KRYS_NODISCARD inline css::computed::calc::Child
    CopyCalculation(const css::computed::Numeric auto &value) noexcept
  {
    using T = remove_cvref_t<decltype(value)>;

    if constexpr (css::computed::DimensionPercentageNumeric<T>)
    {
      return krys::SwitchOn(value, [](const auto &alternative) { return CopyCalculation(alternative); });
    }
    else if constexpr (T::Category == css::Category::Number)
    {
      return css::computed::calc::CreateNumber(value.Value);
    }
    else if constexpr (T::Category == css::Category::Percentage)
    {
      return css::computed::calc::CreatePercentage(value.Value);
    }
    else if constexpr (T::Category == css::Category::Length)
    {
      return css::computed::calc::CreateDimension(value.UnresolvedValue());
    }
    else
    {
      return css::computed::calc::CreateDimension(value.Value);
    }
  }
}
