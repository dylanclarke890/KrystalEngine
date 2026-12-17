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

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/Array.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/Number.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Coalescing.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"

namespace krys::web::css::specified
{
  struct InitialLetter;
}

namespace krys::web::css::computed
{
  // NOTE: There is a standard `initial-letter` property with a different grammar that is not yet implemented.
  /// @see https://drafts.csswg.org/css-inline/#propdef-initial-letter
  struct InitialLetter
  {
    constexpr InitialLetter(keywords::Normal) noexcept
    {
    }

    constexpr InitialLetter(computed::Number<NonNegative, float> height) noexcept : _value {height, height}
    {
    }

    constexpr InitialLetter(computed::Number<NonNegative, float> height,
                            computed::Number<NonNegative, float> drop) noexcept
        : _value {height, drop}
    {
    }

    KRYS_NODISCARD constexpr bool IsNormal() const noexcept
    {
      return css::GetPart<0>(_value).IsZero() && css::GetPart<1>(_value).IsZero();
    }

    KRYS_NODISCARD constexpr float Height() const noexcept
    {
      return css::GetPart<0>(_value).Value;
    }

    KRYS_NODISCARD constexpr float Drop() const noexcept
    {
      return css::GetPart<1>(_value).Value;
    }

    template <typename... F>
    decltype(auto) SwitchOn(F &&...f) const noexcept
    {
      auto visitor = krys::CreateVisitor(std::forward<F>(f)...);

      if (IsNormal())
      {
        return visitor(keywords::Normal {});
      }
      return visitor(_value);
    }

    KRYS_NODISCARD bool operator==(const InitialLetter &) const noexcept = default;

  private:
    SpaceSeparated<Coalescing<Array<computed::Number<NonNegative, float>, 2>>> _value {0, 0};
  };

  KRYS_NODISCARD constexpr InitialLetter InitialInitialLetter() noexcept
  {
    return keywords::Normal {};
  }
}

namespace krys::web::css::traits
{
  template <>
  struct ToComputed<computed::InitialLetter>
  {
    KRYS_NODISCARD computed::InitialLetter operator()(const specified::InitialLetter &,
                                                      const ComputationContext &) noexcept;
  };

  template <>
  struct Shape<computed::InitialLetter> : VariantShape
  {
  };
}
