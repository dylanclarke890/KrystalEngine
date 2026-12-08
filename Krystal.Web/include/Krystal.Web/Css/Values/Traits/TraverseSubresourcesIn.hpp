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

#include "Krystal.Core/Types/Func.hpp"
#include "Krystal.Core/Utils/Apply.hpp"
#include "Krystal.Core/Visitor.hpp"
#include "Krystal.Web/Css/Values/Generic/Conformance.hpp"
#include "Krystal.Web/Css/Values/Internals/Concepts.hpp"

namespace krys::web
{
  class CachedResource;
}

namespace krys::web::css
{
  namespace traits
  {
    /// @brief Calls a handler with the resources loaded for a value of @p CSSType, until it returns true. The
    /// types that keep theirs specialise it; aggregates ask their parts, and other types have none.
    /// @return True if the handler did.
    template <typename CSSType>
    struct TraverseSubresourcesIn;
  }

  struct TraverseSubresourcesInInvoker
  {
    template <typename CSSType>
    KRYS_NODISCARD bool operator()(const Func<bool(const CachedResource &)> &handler,
                                   const CSSType &value) const noexcept
    {
      return traits::TraverseSubresourcesIn<CSSType> {}(handler, value);
    }
  };

  constexpr TraverseSubresourcesInInvoker TraverseSubresourcesIn {};

  template <typename CSSType>
  struct traits::TraverseSubresourcesIn
  {
    KRYS_NODISCARD bool operator()(KRYS_MAYBE_UNUSED const Func<bool(const CachedResource &)> &handler,
                                   KRYS_MAYBE_UNUSED const CSSType &value) const noexcept
    {
      if constexpr (OptionalLike<CSSType>)
      {
        return value && css::TraverseSubresourcesIn(handler, *value);
      }
      else if constexpr (VariantLike<CSSType>)
      {
        return krys::SwitchOn(value, [&](const auto &alternative)
                              { return css::TraverseSubresourcesIn(handler, alternative); });
      }
      else if constexpr (RangeLike<CSSType>)
      {
        for (const auto &element : value)
        {
          if (css::TraverseSubresourcesIn(handler, element))
          {
            return true;
          }
        }
        return false;
      }
      else if constexpr (TupleLike<CSSType>)
      {
        return krys::apply([&](const auto &...part)
                           { return (css::TraverseSubresourcesIn(handler, part) || ...); }, value);
      }
      else
      {
        return false;
      }
    }
  };
}
