/*
 * Copyright (C) 2019 Apple Inc. All rights reserved.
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
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. AND ITS CONTRIBUTORS ``AS IS''
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
 * THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL APPLE INC. OR ITS CONTRIBUTORS
 * BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF
 * THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/HashMap.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Macros.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Memory/UniquePtr.hpp"
#include "Krystal.Core/Memory/WeakPtr.hpp"
#include "Krystal.Core/Time/Timer.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/Css/Cascade/MatchResult.hpp"

namespace krys::web
{
  class Element;
}

namespace krys::web::css::computed
{
  class CustomPropertyMap;
}

namespace krys::web::css
{
  class StyleResolver;

  /// @brief Caches the styles built from identical matched declarations, so an element whose declarations
  /// match an earlier element's copies its non-inherited properties instead of applying them.
  class MatchedDeclarationsCache
  {
    KRYS_NON_COPY_MOVABLE(MatchedDeclarationsCache);

  public:
    struct Entry
    {
      RefPtr<const css::MatchResult> MatchResult;
      UniquePtr<const ComputedStyle> Style;
      UniquePtr<const ComputedStyle> ParentStyle;

      KRYS_NODISCARD bool IsUsableAfterHighPriorityProperties(const ComputedStyle &) const noexcept;
    };

    struct Result
    {
      const MatchedDeclarationsCache::Entry &Entry;
      bool InheritedEqual;
    };

  private:
    WeakPtr<const StyleResolver> _owner;
    HashMap<uint32, List<Entry>> _entries;
    uint32 _additionsSinceLastSweep {0};
    Timer _sweepTimer;

  public:
    explicit MatchedDeclarationsCache(const StyleResolver &) noexcept;

    ~MatchedDeclarationsCache() noexcept;

    KRYS_NODISCARD static bool IsCacheable(const Element &, const ComputedStyle &,
                                           const ComputedStyle &parentStyle) noexcept;

    KRYS_NODISCARD static uint32
      ComputeHash(const MatchResult &, const computed::CustomPropertyMap &inheritedCustomProperties) noexcept;

    KRYS_NODISCARD Maybe<Result> Find(uint32 hash, const MatchResult &,
                                      const computed::CustomPropertyMap &inheritedCustomProperties,
                                      const ComputedStyle &) noexcept;

    void Add(const ComputedStyle &, const ComputedStyle &parentStyle, uint32 hash,
             const MatchResult &) noexcept;

    void Remove(uint32 hash) noexcept;

    // Every N additions to the matched declaration cache trigger a sweep where entries holding
    // the last reference to a style declaration are garbage collected.
    void Invalidate() noexcept;

    void ClearEntriesAffectedByViewportUnits() noexcept;

  private:
    template <typename TCallback>
    void RemoveAllMatching(const TCallback &matches) noexcept;

    void Sweep() noexcept;
  };
}
