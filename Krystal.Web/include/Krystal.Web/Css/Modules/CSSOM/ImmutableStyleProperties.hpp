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

#pragma once

#include "Krystal.Core/Containers/Span.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/StyleProperties.hpp"
#include <new>

namespace krys::web::css
{
  /// @brief A declaration block that can't be changed, whose declarations follow the object in memory.
  class ImmutableStyleProperties final : public StyleProperties
  {
  private:
    ImmutableStyleProperties(Span<const Property> properties, css::ParserMode mode) noexcept;

  public:
    ~ImmutableStyleProperties() noexcept;

    /// @brief The storage is allocated with the object (see `ObjectSize`), so it's freed unsized.
    static void operator delete(void *pointer) noexcept
    {
      ::operator delete(pointer);
    }

    void SubRef() const noexcept
    {
      if (SubRefBase())
      {
        delete this;
      }
    }

    KRYS_NODISCARD static Ref<ImmutableStyleProperties> Create(Span<const Property> properties,
                                                               css::ParserMode mode) noexcept;

    KRYS_NODISCARD static Ref<ImmutableStyleProperties> CreateDeduplicating(Span<const Property> properties,
                                                                            css::ParserMode mode) noexcept;

    KRYS_NODISCARD uint32 size() const noexcept
    {
      return _arraySize;
    }

    KRYS_NODISCARD bool empty() const noexcept
    {
      return !size();
    }

    KRYS_NODISCARD const Property &PropertyAt(uint32 index) const noexcept KRYS_LIFETIME_BOUND
    {
      krys_debug_assert(index < size());
      return begin()[index];
    }

    KRYS_NODISCARD const Property *begin() const noexcept KRYS_LIFETIME_BOUND
    {
      return std::launder(reinterpret_cast<const Property *>(this + 1));
    }

    KRYS_NODISCARD const Property *end() const noexcept KRYS_LIFETIME_BOUND
    {
      return begin() + size();
    }

    KRYS_NODISCARD Maybe<uint32> FindPropertyIndex(PropertyId property) const noexcept;

    KRYS_NODISCARD Maybe<uint32> FindCustomPropertyIndex(CSSOMStringView propertyName) const noexcept;

    KRYS_NODISCARD constexpr static size_t ObjectSize(uint32 propertyCount) noexcept;

    static void ClearDeduplicationMap() noexcept;
  };

  constexpr size_t ImmutableStyleProperties::ObjectSize(uint32 count) noexcept
  {
    static_assert(sizeof(ImmutableStyleProperties) % alignof(Property) == 0uz,
                  "the declarations follow the object");
    return sizeof(ImmutableStyleProperties) + sizeof(Property) * count;
  }
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::css::ImmutableStyleProperties)
  KRYS_NODISCARD static bool IsType(const krys::web::css::StyleProperties &properties) noexcept
  {
    return !properties.IsMutable();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END()
