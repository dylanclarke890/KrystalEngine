/*
 * Copyright (C) 2021-2022 Apple Inc. All rights reserved.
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
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/Css/Modules/TypedOM/InlineStylePropertyMap.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/StyleAttributeMutationScope.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/StyleProperties.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/StylePropertiesInlines.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/SerialisationContext.hpp"
#include "Krystal.Web/Css/Modules/Variables/Specified/CustomProperty.hpp"
#include "Krystal.Web/Css/Modules/Variables/VariableReference.hpp"
#include "Krystal.Web/Dom/Nodes/Document.hpp"
#include "Krystal.Web/Dom/Nodes/StyledElement.hpp"

namespace krys::web
{
  Ref<InlineStylePropertyMap> InlineStylePropertyMap::Create(StyledElement &element) noexcept
  {
    return AdoptRef(*new InlineStylePropertyMap(element));
  }

  InlineStylePropertyMap::InlineStylePropertyMap(StyledElement &element) noexcept
      : _element(CreateWeakPtr(&element))
  {
  }

  InlineStylePropertyMap::~InlineStylePropertyMap() noexcept = default;

  web::Document *InlineStylePropertyMap::Document() const noexcept
  {
    return _element ? &_element->NodeDocument() : nullptr;
  }

  Maybe<css::Property> InlineStylePropertyMap::GetProperty(css::PropertyId property) const noexcept
  {
    const auto *inlineStyle = _element ? _element->InlineStyle() : nullptr;
    return inlineStyle ? inlineStyle->GetProperty(property) : null;
  }

  CSSOMString InlineStylePropertyMap::ShorthandPropertySerialisation(css::PropertyId property) const noexcept
  {
    const auto *inlineStyle = _element ? _element->InlineStyle() : nullptr;
    return inlineStyle ? inlineStyle->GetPropertyValue(property) : CSSOMString();
  }

  RefPtr<CSSStyleValue>
    InlineStylePropertyMap::CustomPropertyValue(web::Document &document,
                                                const CSSOMStringAtom &property) const noexcept
  {
    const auto *inlineStyle = _element ? _element->InlineStyle() : nullptr;
    return inlineStyle ? ReifyValue(document, inlineStyle->GetCustomProperty(property.View())) : nullptr;
  }

  size_t InlineStylePropertyMap::Size() const noexcept
  {
    const auto *inlineStyle = _element ? _element->InlineStyle() : nullptr;
    return inlineStyle ? inlineStyle->size() : 0;
  }

  auto InlineStylePropertyMap::Entries() const noexcept -> List<Entry>
  {
    List<Entry> entries;
    const auto *inlineStyle = _element ? _element->InlineStyle() : nullptr;
    if (!inlineStyle)
    {
      return entries;
    }
    auto &document = _element->NodeDocument();
    for (const auto &property : *inlineStyle)
    {
      entries.push_back(Entry {property.CssName(), ReifyValueToList(document, property)});
    }
    return entries;
  }

  void InlineStylePropertyMap::RemoveProperty(css::PropertyId property) noexcept
  {
    if (!_element)
    {
      return;
    }
    StyleAttributeMutationScope mutationScope(_element.get());
    if (_element->RemoveInlineStyleProperty(property))
    {
      mutationScope.EnqueueMutationRecord();
    }
  }

  bool InlineStylePropertyMap::SetShorthandProperty(css::PropertyId property,
                                                    const CSSOMString &value) noexcept
  {
    if (!_element)
    {
      return false;
    }
    StyleAttributeMutationScope mutationScope(_element.get());
    bool didFailParsing = false;
    std::ignore = _element->SetInlineStyleProperty(property, value, css::IsImportant::No, &didFailParsing);
    if (!didFailParsing)
    {
      mutationScope.EnqueueMutationRecord();
    }
    return !didFailParsing;
  }

  bool InlineStylePropertyMap::SetProperty(const css::Property &property) noexcept
  {
    if (!_element)
    {
      return false;
    }
    StyleAttributeMutationScope mutationScope(_element.get());
    bool didFailParsing = false;
    // FIXME: Validating the value without serialising it and parsing the text.
    std::ignore =
      _element->SetInlineStyleProperty(property.Id(), property.CssText(css::DefaultSerialisationContext()),
                                       css::IsImportant::No, &didFailParsing);
    if (!didFailParsing)
    {
      std::ignore = _element->SetInlineStyleProperty(property);
      mutationScope.EnqueueMutationRecord();
    }
    return !didFailParsing;
  }

  bool InlineStylePropertyMap::SetCustomProperty(const CSSOMStringAtom &property,
                                                 Ref<css::VariableReference> value) noexcept
  {
    if (!_element)
    {
      return false;
    }
    StyleAttributeMutationScope mutationScope(_element.get());
    if (_element->SetInlineStyleProperty(
          css::Property(css::PropertyId::Custom,
                        css::specified::CustomProperty {.Name = property, .Value = krys::move(value)})))
    {
      mutationScope.EnqueueMutationRecord();
    }
    return true;
  }

  void InlineStylePropertyMap::RemoveCustomProperty(const CSSOMStringAtom &property) noexcept
  {
    if (!_element)
    {
      return;
    }
    StyleAttributeMutationScope mutationScope(_element.get());
    if (_element->RemoveInlineStyleCustomProperty(property))
    {
      mutationScope.EnqueueMutationRecord();
    }
  }

  void InlineStylePropertyMap::Clear() noexcept
  {
    if (!_element)
    {
      return;
    }
    StyleAttributeMutationScope mutationScope(_element.get());
    _element->RemoveAllInlineStyleProperties();
    mutationScope.EnqueueMutationRecord();
  }
}
