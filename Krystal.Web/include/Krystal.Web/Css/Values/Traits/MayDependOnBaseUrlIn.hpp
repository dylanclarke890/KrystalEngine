/*
 * Copyright (C) 2024-2025 Samuel Weinig <sam@webkit.org>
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

#include "Krystal.Core/Utils/Apply.hpp"
#include "Krystal.Core/Visitor.hpp"
#include "Krystal.Web/Css/Values/Generic/Conformance.hpp"
#include "Krystal.Web/Css/Values/Internals/Concepts.hpp"

namespace krys::web::css
{
  namespace traits
  {
    /// @brief Whether a value of @p CSSType may resolve differently against another base URL: whether it
    /// holds a relative URL. The URL types specialise it; aggregates ask their parts, and other types have
    /// none.
    template <typename CSSType>
    struct MayDependOnBaseUrlIn;
  }

  struct MayDependOnBaseUrlInInvoker
  {
    template <typename CSSType>
    KRYS_NODISCARD bool operator()(const CSSType &value) const noexcept
    {
      return traits::MayDependOnBaseUrlIn<CSSType> {}(value);
    }
  };

  constexpr MayDependOnBaseUrlInInvoker MayDependOnBaseUrlIn {};

  template <typename CSSType>
  struct traits::MayDependOnBaseUrlIn
  {
    KRYS_NODISCARD bool operator()(const CSSType &value) const noexcept
    {
      if constexpr (OptionalLike<CSSType>)
      {
        return value && css::MayDependOnBaseUrlIn(*value);
      }
      else if constexpr (VariantLike<CSSType>)
      {
        return krys::SwitchOn(value,
                              [](const auto &alternative) { return css::MayDependOnBaseUrlIn(alternative); });
      }
      else if constexpr (RangeLike<CSSType>)
      {
        for (const auto &element : value)
        {
          if (css::MayDependOnBaseUrlIn(element))
          {
            return true;
          }
        }
        return false;
      }
      else if constexpr (TupleLike<CSSType>)
      {
        return krys::apply([](const auto &...part) { return (css::MayDependOnBaseUrlIn(part) || ...); },
                           value);
      }
      else
      {
        return false;
      }
    }
  };
}
