/**
 * Copyright (C) 2023 Apple Inc. All rights reserved.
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

#include "Krystal.Web/Css/Modules/CSSOM/ImmutableStyleProperties.hpp"
#include "Krystal.Core/Containers/HashMap.hpp"
#include "Krystal.Core/Hashing/FastHash.hpp"
#include "Krystal.Core/Memory/NeverDestroyed.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/StylePropertiesInlines.hpp"
#include "Krystal.Web/Css/Modules/Variables/Specified/CustomProperty.hpp"
#include <algorithm>
#include <memory>
#include <new>

namespace krys::web::css
{
  ImmutableStyleProperties::ImmutableStyleProperties(Span<const Property> properties,
                                                     css::ParserMode mode) noexcept
      : StyleProperties(mode, static_cast<uint32>(properties.size()))
  {
    std::ranges::uninitialized_copy(properties, Span<Property> {const_cast<Property *>(begin()), size()});
  }

  ImmutableStyleProperties::~ImmutableStyleProperties() noexcept
  {
    std::destroy_n(const_cast<Property *>(begin()), size());
  }

  Ref<ImmutableStyleProperties> ImmutableStyleProperties::Create(Span<const Property> properties,
                                                                 css::ParserMode mode) noexcept
  {
    void *slot = ::operator new(ObjectSize(static_cast<uint32>(properties.size())));
    return AdoptRef(*new (slot) ImmutableStyleProperties(properties, mode));
  }

  KRYS_NODISCARD static HashMap<size_t, Ref<ImmutableStyleProperties>> &DeduplicationMap() noexcept
  {
    static NeverDestroyed<HashMap<size_t, Ref<ImmutableStyleProperties>>> map;
    return *map;
  }

  Ref<ImmutableStyleProperties> ImmutableStyleProperties::CreateDeduplicating(Span<const Property> properties,
                                                                              css::ParserMode mode) noexcept
  {
    constexpr static auto maximumDeduplicationMapSize = 1'024uz;
    auto &map = DeduplicationMap();
    if (map.size() >= maximumDeduplicationMapSize)
    {
      map.erase(map.begin());
    }

    auto computeHash = [&]() -> size_t
    {
      auto seed = CombineFastHashes(mode);
      for (auto &property : properties)
      {
        if (!property.AddHash(seed))
        {
          return 0uz;
        }
      }

      return seed;
    };

    auto hash = computeHash();
    if (!hash)
    {
      return Create(properties, mode);
    }

    auto iterator = map.find(hash);
    if (iterator == map.end())
    {
      return map.emplace(hash, Create(properties, mode)).first->second;
    }

    auto isEqual = [&](const ImmutableStyleProperties &existingValue)
    {
      if (existingValue.size() != properties.size())
      {
        return false;
      }

      if (existingValue.ParserMode() != mode)
      {
        return false;
      }

      return std::ranges::equal(existingValue, properties);
    };

    if (!isEqual(*iterator->second))
    {
      return Create(properties, mode);
    }

    return iterator->second;
  }

  void ImmutableStyleProperties::ClearDeduplicationMap() noexcept
  {
    DeduplicationMap().clear();
  }

  Maybe<uint32> ImmutableStyleProperties::FindPropertyIndex(PropertyId property) const noexcept
  {
    for (auto n = size(); n--;)
    {
      if (begin()[n].Id() == property)
      {
        return n;
      }
    }

    return null;
  }

  Maybe<uint32> ImmutableStyleProperties::FindCustomPropertyIndex(CSSOMStringView propertyName) const noexcept
  {
    for (auto n = size(); n--;)
    {
      const auto &property = begin()[n];
      if (property.Id() == PropertyId::Custom
          && property.Get<specified::CustomProperty>().Name.View() == propertyName)
      {
        return n;
      }
    }

    return null;
  }
}
