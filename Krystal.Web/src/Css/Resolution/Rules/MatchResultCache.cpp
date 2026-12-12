/*
 * Copyright (C) 2025 Apple Inc. All rights reserved.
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

#include "Krystal.Web/Css/Resolution/Rules/MatchResultCache.hpp"
#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Memory/WeakPtr.hpp"
#include "Krystal.Core/TypeCast.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+SettersInlines.hpp"
#include "Krystal.Web/Css/Cascade/Inheritance.hpp"
#include "Krystal.Web/Css/Cascade/MatchResult.hpp"
#include "Krystal.Web/Css/CSSOM/MutableStyleProperties.hpp"
#include "Krystal.Web/Dom/Nodes/StyledElement.hpp"

namespace krys::web::css
{
  // Cache entries contain a MatchResult object that references element's mutable inline style.
  // As a result the cache entry mutates when element's inline style mutates.
  // We save the original properties and values so we can check which properties have changed.
  // If a property changes we null the value and assume it will change in the future too.
  //
  // It would be nicer if the cache entries were immutable but doing that in a sufficiently
  // performant way is tricky.

  namespace
  {
    struct OriginalInlineProperty
    {
      css::PropertyId PropertyId;
      Maybe<Property> PropertyIfUnchanged;
    };

    KRYS_NODISCARD UnadjustedStyle Copy(const UnadjustedStyle &other) noexcept
    {
      return {.Style = ComputedStyle::ClonePtr(*other.Style),
              .Relations = other.Relations ? CreateUnique<StyleRelationList>(*other.Relations)
                                           : UniquePtr<StyleRelationList> {},
              .MatchResult = other.MatchResult};
    }
  }

  struct MatchResultCache::Entry
  {
    // Entries are keyed by address: the element they were made for, so a new element at the same address
    // doesn't use them.
    WeakPtr<const web::Element> Element;
    css::UnadjustedStyle UnadjustedStyle;
    Ref<const MutableStyleProperties> InlineStyle;
    List<OriginalInlineProperty> OriginalInlineProperties;

    Entry(const web::Element &element, css::UnadjustedStyle &&unadjustedStyle,
          const MutableStyleProperties &inlineStyle) noexcept
        : Element(CreateWeakPtr(&element)), UnadjustedStyle(krys::move(unadjustedStyle)),
          InlineStyle(ShareRef(inlineStyle))
    {
      OriginalInlineProperties.reserve(inlineStyle.size());
      for (const auto &property : inlineStyle)
      {
        OriginalInlineProperties.push_back({.PropertyId = property.Id(), .PropertyIfUnchanged = property});
      }
    }
  };

  MatchResultCache::MatchResultCache() noexcept = default;

  MatchResultCache::~MatchResultCache() noexcept = default;

  bool MatchResultCache::IsUsableAfterInlineStyleChange(const MatchResultCache::Entry &entry,
                                                        const StyleProperties &currentInlineStyle) noexcept
  {
    if (entry.InlineStyle.get() != &currentInlineStyle)
    {
      return false;
    }

    auto &inlineStyle = *entry.InlineStyle;

    // Only allow the same exact properties after a change. This way the previous values in ComputedStyle are
    // guranteed to get overwritten. Adding properties could be allowed without other changes. Removal would
    // require resetting the removed property to initial value in the style builder.

    auto size = entry.OriginalInlineProperties.size();
    if (size != inlineStyle.size())
    {
      return false;
    }

    for (size_t index = 0; index < size; ++index)
    {
      if (entry.OriginalInlineProperties[index].PropertyId
          != inlineStyle.PropertyAt(static_cast<uint32>(index)).Id())
      {
        return false;
      }
    }
    return true;
  }

  PropertyCascade::IncludedProperties
    MatchResultCache::ComputeAndUpdateChangedProperties(MatchResultCache::Entry &entry) noexcept
  {
    auto &originalProperties = entry.OriginalInlineProperties;
    auto &inlineStyle = *entry.InlineStyle;

    PropertyCascade::IncludedProperties result;

    auto size = originalProperties.size();
    for (size_t index = 0; index < size; ++index)
    {
      const auto &currentProperty = inlineStyle.PropertyAt(static_cast<uint32>(index));
      auto propertyId = currentProperty.Id();

      krys_debug_assert(originalProperties[index].PropertyId == propertyId);

      if (originalProperties[index].PropertyIfUnchanged == currentProperty)
      {
        continue;
      }

      // Assume that if a value changes ones then it will change more. Don't track changes anymore.
      originalProperties[index].PropertyIfUnchanged = null;

      // FIXME: Support custom properties.
      if (propertyId == css::PropertyId::Custom)
      {
        return PropertyCascade::NormalProperties();
      }

      // Only use partial applying with low-priority properties since we know changes to them can't
      // affect values of other properties.
      // FIXME: CSSPropertyLineHeight shouldn't be a low-priority property as others can depend on it via `lh`
      // unit.
      if (propertyId < FirstLowPriorityProperty || propertyId == css::PropertyId::LineHeight)
      {
        return PropertyCascade::NormalProperties();
      }

      result.Ids.push_back(propertyId);
    }

    return result;
  }

  auto MatchResultCache::Find(const Element &element) noexcept -> Entry *
  {
    auto it = _entries.find(&element);
    if (it == _entries.end())
    {
      return nullptr;
    }
    if (it->second->Element.get() != &element)
    {
      _entries.erase(it);
      return nullptr;
    }
    return it->second.get();
  }

  Maybe<CachedMatchResult> MatchResultCache::ResultWithCurrentInlineStyle(const Element &element) noexcept
  {
    auto *entry = Find(element);
    if (!entry)
    {
      return {};
    }

    auto *styledElement = DynamicDowncast<StyledElement>(element);
    auto *inlineStyle = styledElement ? styledElement->InlineStyle() : nullptr;

    if (!inlineStyle || !IsUsableAfterInlineStyleChange(*entry, *inlineStyle))
    {
      _entries.erase(&element);
      return {};
    }

    auto changedProperties = ComputeAndUpdateChangedProperties(*entry);

    return CachedMatchResult {.UnadjustedStyle = Copy(entry->UnadjustedStyle),
                              .ChangedProperties = krys::move(changedProperties),
                              .StyleToUpdate = entry->UnadjustedStyle.Style.get()};
  }

  void MatchResultCache::Update(CachedMatchResult &result, const ComputedStyle &style) noexcept
  {
    *result.StyleToUpdate = ComputedStyle::Clone(style);
  }

  void MatchResultCache::UpdateForInheritFastPath(const Element &element,
                                                  const ComputedStyle &parentStyle) noexcept
  {
    auto *entry = Find(element);
    if (!entry)
    {
      return;
    }
    Inheritance::InheritFastPath(*entry->UnadjustedStyle.Style, parentStyle);
  }

  void MatchResultCache::Set(const Element &element, const UnadjustedStyle &unadjustedStyle) noexcept
  {
    // For now we cache match results if there is mutable inline style. This way we can avoid
    // selector matching when it gets mutated again.
    auto *styledElement = DynamicDowncast<StyledElement>(element);
    auto *inlineStyle =
      styledElement ? DynamicDowncast<MutableStyleProperties>(styledElement->InlineStyle()) : nullptr;

    if (inlineStyle)
    {
      _entries.insert_or_assign(&element, CreateUnique<Entry>(element, Copy(unadjustedStyle), *inlineStyle));
      constexpr uint32 setsBetweenPrunes = 64;
      if (++_setsSinceLastPrune >= setsBetweenPrunes)
      {
        PruneDeadEntries();
      }
    }
    else
    {
      _entries.erase(&element);
    }
  }

  void MatchResultCache::PruneDeadEntries() noexcept
  {
    std::erase_if(_entries, [](auto &keyValue) { return keyValue.second->Element.get() != keyValue.first; });
    _setsSinceLastPrune = 0;
  }
}
