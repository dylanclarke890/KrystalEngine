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

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Func.hpp"

namespace krys::web
{
  class CachedResource;
}

namespace krys::web::css
{
  namespace traits
  {
    /// @brief Calls a handler with the resources loaded for a value of @p CSSType, until it returns true. The
    /// types that keep theirs specialise it; the ones with parts ask those, and other types have none.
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
}

namespace krys::web::css::traits
{
  template <typename CSSType>
  struct TraverseSubresourcesIn
  {
    KRYS_NODISCARD bool operator()(const Func<bool(const CachedResource &)> &, const CSSType &) const noexcept
    {
      return false;
    }
  };
}
