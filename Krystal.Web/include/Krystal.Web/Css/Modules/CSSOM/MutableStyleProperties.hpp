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

#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Memory/UniquePtr.hpp"
#include "Krystal.Web/Css/Modules/Cascade/PropertyShorthand.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/ParsedPropertyList.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/StyleProperties.hpp"
#include "Krystal.Web/Css/Modules/Values/UnitType.hpp"

namespace krys::web
{
  class CSSStyleProperties;
  class StyledElement;
}

namespace krys::web::css
{
  struct ParserContext;

  /// @brief A declaration block that can be changed in place.
  class MutableStyleProperties final : public StyleProperties
  {
    friend class StyleProperties;

  private:
    SmallList<Property, 4uz> _propertyVector;
    UniquePtr<CSSStyleProperties> _cssomWrapper;

    explicit MutableStyleProperties(css::ParserMode mode) noexcept;

    explicit MutableStyleProperties(const StyleProperties &other) noexcept;

    explicit MutableStyleProperties(List<Property> properties) noexcept;

  public:
    ~MutableStyleProperties() noexcept;

    void SubRef() const noexcept
    {
      if (SubRefBase())
      {
        delete this;
      }
    }

    KRYS_NODISCARD static Ref<MutableStyleProperties> Create(css::ParserMode mode) noexcept;

    KRYS_NODISCARD static Ref<MutableStyleProperties> Create() noexcept;

    KRYS_NODISCARD static Ref<MutableStyleProperties> Create(List<Property> properties) noexcept;

    KRYS_NODISCARD static Ref<MutableStyleProperties> CreateEmpty() noexcept;

    KRYS_NODISCARD Ref<ImmutableStyleProperties> ImmutableCopy() const noexcept;

    KRYS_NODISCARD Ref<ImmutableStyleProperties> ImmutableDeduplicatedCopy() const noexcept;

    /// @brief The CSSOM view of this declaration block, if one has been created.
    KRYS_NODISCARD CSSStyleProperties *CssStyleProperties() noexcept;

    KRYS_NODISCARD CSSStyleProperties &EnsureCSSStyleProperties() noexcept;

    KRYS_NODISCARD CSSStyleProperties &EnsureInlineCSSStyleProperties(StyledElement &parentElement) noexcept;

    KRYS_NODISCARD uint32 size() const noexcept
    {
      return static_cast<uint32>(_propertyVector.size());
    }

    KRYS_NODISCARD bool empty() const noexcept
    {
      return !size();
    }

    KRYS_NODISCARD const Property &PropertyAt(uint32 index) const noexcept KRYS_LIFETIME_BOUND
    {
      return _propertyVector[index];
    }

    KRYS_NODISCARD const Property *begin() const noexcept KRYS_LIFETIME_BOUND
    {
      return _propertyVector.data();
    }

    KRYS_NODISCARD const Property *end() const noexcept KRYS_LIFETIME_BOUND
    {
      return begin() + size();
    }

    bool AddParsedProperties(const ParsedPropertyList &properties) noexcept;

    bool AddParsedProperty(const Property &property) noexcept;

    // These expand shorthand properties into multiple properties.
    bool SetProperty(PropertyId property, CSSOMStringView value, ParserContext context,
                     IsImportant important = IsImportant::No, bool *didFailParsing = nullptr) noexcept;

    bool SetProperty(PropertyId property, CSSOMStringView value, IsImportant important = IsImportant::No,
                     bool *didFailParsing = nullptr) noexcept;

    /// @brief Sets @p property, or each longhand if it's a shorthand, to @p value.
    /// @pre @p value is of the specified type of @p property, or of each longhand.
    template <typename T>
    void SetSpecifiedProperty(PropertyId property, const T &value,
                              IsImportant important = IsImportant::No) noexcept
    {
      if (IsLonghand(property))
      {
        (void)SetProperty(Property(property, value, important));
        return;
      }
      for (auto longhand : ShorthandForProperty(property))
      {
        (void)SetProperty(Property(longhand, value, important));
      }
    }

    /// @brief Sets @p property to @p identifier as a UA sheet would, so it may be one authors can't write.
    bool SetProperty(PropertyId property, ValueId identifier,
                     IsImportant important = IsImportant::No) noexcept;

    /// @brief Sets @p property to the number @p value with @p unit, as a UA sheet would.
    bool SetProperty(PropertyId property, double value, UnitType unit,
                     IsImportant important = IsImportant::No) noexcept;

    // This does not expand shorthands. FIXME: This is too messy, we can do better.
    bool SetProperty(const Property &property, Property *slot = nullptr) noexcept;

    bool RemoveProperty(PropertyId property, CSSOMString *returnText = nullptr) noexcept;

    bool RemoveProperties(Span<const PropertyId> properties) noexcept;

    bool MergeAndOverrideOnConflict(const StyleProperties &other) noexcept;

    void Clear() noexcept;

    bool ParseDeclaration(const CSSOMString &styleDeclaration, ParserContext context) noexcept;

    KRYS_NODISCARD Maybe<uint32> FindPropertyIndex(PropertyId property) const noexcept;

    KRYS_NODISCARD Maybe<uint32> FindCustomPropertyIndex(CSSOMStringView propertyName) const noexcept;

    // Methods for querying and altering CSS custom properties.
    bool SetCustomProperty(const CSSOMString &propertyName, const CSSOMString &value, ParserContext context,
                           IsImportant important = IsImportant::No) noexcept;

    bool RemoveCustomProperty(CSSOMStringView propertyName, CSSOMString *returnText = nullptr) noexcept;

  private:
    bool RemoveLonghandProperty(PropertyId property, CSSOMString *returnText) noexcept;

    bool RemoveShorthandProperty(PropertyId property, CSSOMString *returnText) noexcept;

    bool RemovePropertyAtIndex(Maybe<uint32> index, CSSOMString *returnText) noexcept;

    KRYS_NODISCARD Property *FindCSSPropertyWithId(PropertyId property) noexcept;

    KRYS_NODISCARD Property *FindCustomCSSPropertyWithName(CSSOMStringView propertyName) noexcept;

    KRYS_NODISCARD bool CanUpdateInPlace(const Property &property, const Property *toReplace) const noexcept;
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::css::MutableStyleProperties)
  KRYS_NODISCARD static bool IsType(const krys::web::css::StyleProperties &properties) noexcept
  {
    return properties.IsMutable();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END()
