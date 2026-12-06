/*
 * Copyright (C) 2021 Apple Inc. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1.  Redistributions of source code must retain the above copyright
 *     notice, this list of conditions and the following disclaimer.
 * 2.  Redistributions in binary form must reproduce the above copyright
 *     notice, this list of conditions and the following disclaimer in the
 *     documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. AND ITS CONTRIBUTORS ``AS IS'' AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
 * WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED. IN NO EVENT SHALL APPLE INC. OR ITS CONTRIBUTORS BE LIABLE FOR ANY
 * DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
 * (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
 * LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON
 * ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
 * SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Enum.hpp"
#include "Krystal.Core/Hashing/FastHash.hpp"
#include "Krystal.Core/Memory/RefCounted.hpp"
#include "Krystal.Web/Css/Internals/Rules/RuleSet.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/StyleProperties.hpp"
#include "Krystal.Web/Css/Modules/Pseudo/PropertyAllowlist.hpp"
#include "Krystal.Web/Css/Modules/Scoping/ScopeOrdinal.hpp"
#include "Krystal.Web/Css/Modules/Selectors/SelectorChecker.hpp"
#include "Krystal.Web/Css/Properties/PropertyId.hpp"
#include <algorithm>

namespace krys::web::style
{
  enum class FromStyleAttribute : bool
  {
    No,
    Yes,
  };

  enum class IsCacheable : uint8
  {
    No,
    Partially,
    Yes,
  };

  /// @brief A declaration block that applies to an element, with where it came from.
  struct MatchedProperties
  {
    Ref<const css::StyleProperties> Properties;
    PropertyAllowlist AllowlistType {PropertyAllowlist::None};
    ScopeOrdinal StyleScopeOrdinal {ScopeOrdinal::Element};
    style::FromStyleAttribute FromStyleAttribute {style::FromStyleAttribute::No};
    style::CascadeLayerPriority CascadeLayerPriority {RuleSet::CascadeLayerPriorityForUnlayered};
    EnumSet<UsedRuleType> UsedRuleTypes;
    style::IsCacheable IsCacheable {style::IsCacheable::Yes};

    KRYS_NODISCARD friend bool operator==(const MatchedProperties &a, const MatchedProperties &b) noexcept
    {
      return a.Properties.get() == b.Properties.get() && a.AllowlistType == b.AllowlistType
             && a.StyleScopeOrdinal == b.StyleScopeOrdinal && a.FromStyleAttribute == b.FromStyleAttribute
             && a.CascadeLayerPriority == b.CascadeLayerPriority && a.UsedRuleTypes == b.UsedRuleTypes
             && a.IsCacheable == b.IsCacheable;
    }
  };

  /// @brief The declaration blocks that apply to an element, per origin, in cascade order.
  struct MatchResult : RefCounted<MatchResult>
  {
    bool IsForLink {false};
    bool IsCompletelyNonCacheable {false};
    EnumSet<UsedRuleType> UsedRuleTypes;
    List<MatchedProperties> UserAgentDeclarations;
    List<MatchedProperties> UserDeclarations;
    List<MatchedProperties> AuthorDeclarations;
    SmallList<css::PropertyId, 4> NonCacheablePropertyIds;

    KRYS_NODISCARD static Ref<MatchResult> Create(bool isForLink = false) noexcept
    {
      return AdoptRef(*new MatchResult(isForLink));
    }

    KRYS_NODISCARD bool IsEmpty() const noexcept
    {
      return UserAgentDeclarations.empty() && UserDeclarations.empty() && AuthorDeclarations.empty();
    }

    KRYS_NODISCARD bool CacheablePropertiesEqual(const MatchResult &other) const noexcept;

  private:
    explicit MatchResult(bool isForLink) noexcept : IsForLink(isForLink)
    {
    }
  };

  inline bool MatchResult::CacheablePropertiesEqual(const MatchResult &other) const noexcept
  {
    if (IsForLink != other.IsForLink || UsedRuleTypes != other.UsedRuleTypes)
    {
      return false;
    }

    // Only author style can be non-cacheable.
    if (UserAgentDeclarations != other.UserAgentDeclarations)
    {
      return false;
    }
    if (UserDeclarations != other.UserDeclarations)
    {
      return false;
    }

    // Currently the cached style contains also the non-cacheable property values from when the entry was made
    // so we can only allow styles that override the same exact properties. Content usually animates or varies
    // the same small set of properties so this doesn't make a significant difference.
    auto nonCacheableEqual =
      std::ranges::equal(NonCacheablePropertyIds, other.NonCacheablePropertyIds,
                         [](css::PropertyId idA, css::PropertyId idB)
                         {
                           // This would need to check the custom property names for
                           // equality.
                           if (idA == css::PropertyId::Custom || idB == css::PropertyId::Custom)
                           {
                             return false;
                           }
                           return idA == idB;
                         });
    if (!nonCacheableEqual)
    {
      return false;
    }

    return std::ranges::equal(AuthorDeclarations, other.AuthorDeclarations,
                              [](const MatchedProperties &propertiesA, const MatchedProperties &propertiesB)
                              {
                                if (propertiesA.IsCacheable == IsCacheable::Partially
                                    && propertiesB.IsCacheable == IsCacheable::Partially)
                                {
                                  return true;
                                }
                                return propertiesA == propertiesB;
                              });
  }
}

namespace krys
{
  template <>
  struct FastHash<web::style::MatchedProperties>
  {
    KRYS_NODISCARD size_t operator()(const web::style::MatchedProperties &matchedProperties) const noexcept
    {
      // Ignore non-cacheable properties when computing hash.
      if (matchedProperties.IsCacheable == web::style::IsCacheable::Partially)
      {
        return 0;
      }
      krys_debug_assert(matchedProperties.IsCacheable == web::style::IsCacheable::Yes);

      return krys::CombineFastHashes(
        matchedProperties.Properties.get(), ToUnderlying(matchedProperties.AllowlistType),
        ToUnderlying(matchedProperties.StyleScopeOrdinal), ToUnderlying(matchedProperties.FromStyleAttribute),
        matchedProperties.CascadeLayerPriority, matchedProperties.UsedRuleTypes.ToRaw());
    }
  };

  /// @brief Hashes the cacheable part of a match result; results with equal hashes are compared with
  /// `CacheablePropertiesEqual`.
  template <>
  struct FastHash<web::style::MatchResult>
  {
    KRYS_NODISCARD size_t operator()(const web::style::MatchResult &matchResult) const noexcept
    {
      krys_debug_assert(!matchResult.IsCompletelyNonCacheable);

      size_t seed =
        krys::CombineFastHashes(matchResult.IsForLink, matchResult.NonCacheablePropertyIds.size());
      for (auto id : matchResult.NonCacheablePropertyIds)
      {
        seed = krys::CombineFastHashes(seed, ToUnderlying(id));
      }
      for (auto *declarations : {&matchResult.UserAgentDeclarations, &matchResult.UserDeclarations,
                                 &matchResult.AuthorDeclarations})
      {
        seed = krys::CombineFastHashes(seed, declarations->size());
        for (auto &matchedProperties : *declarations)
        {
          seed = krys::CombineFastHashes(seed, FastHash<web::style::MatchedProperties> {}(matchedProperties));
        }
      }
      return seed;
    }
  };
}
