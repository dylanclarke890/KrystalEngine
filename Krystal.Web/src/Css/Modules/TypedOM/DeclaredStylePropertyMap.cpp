/*
 * Copyright (C) 2022 Apple Inc. All rights reserved.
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

#include "Krystal.Web/Css/Modules/TypedOM/DeclaredStylePropertyMap.hpp"
#include "Krystal.Web/Css/Internals/Rules/Rule.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/CSSStyleRule.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/CSSStyleSheet.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/MutableStyleProperties.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/Property.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/StylePropertiesInlines.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/SerialisationContext.hpp"
#include "Krystal.Web/Css/Modules/Variables/Specified/CustomProperty.hpp"
#include "Krystal.Web/Css/Modules/Variables/VariableReference.hpp"

namespace krys::web
{
  Ref<DeclaredStylePropertyMap> DeclaredStylePropertyMap::Create(CSSStyleRule &ownerRule) noexcept
  {
    return AdoptRef(*new DeclaredStylePropertyMap(ownerRule));
  }

  DeclaredStylePropertyMap::DeclaredStylePropertyMap(CSSStyleRule &ownerRule) noexcept
      : _ownerRule(CreateWeakPtr(&ownerRule))
  {
  }

  DeclaredStylePropertyMap::~DeclaredStylePropertyMap() noexcept = default;

  css::StyleRule *DeclaredStylePropertyMap::GetStyleRule() const noexcept
  {
    return _ownerRule ? &_ownerRule->GetStyleRule() : nullptr;
  }

  web::Document *DeclaredStylePropertyMap::Document() const noexcept
  {
    auto *sheet = _ownerRule ? _ownerRule->ParentStyleSheet() : nullptr;
    return sheet ? sheet->OwnerDocument() : nullptr;
  }

  size_t DeclaredStylePropertyMap::Size() const noexcept
  {
    auto *styleRule = GetStyleRule();
    return styleRule ? styleRule->Properties().size() : 0;
  }

  auto DeclaredStylePropertyMap::Entries() const noexcept -> List<Entry>
  {
    List<Entry> entries;
    auto *styleRule = GetStyleRule();
    auto *document = Document();
    if (!styleRule || !document)
    {
      return entries;
    }
    for (const auto &property : styleRule->Properties())
    {
      entries.push_back(Entry {property.CssName(), ReifyValueToList(*document, property)});
    }
    return entries;
  }

  Maybe<css::Property> DeclaredStylePropertyMap::GetProperty(css::PropertyId property) const noexcept
  {
    auto *styleRule = GetStyleRule();
    return styleRule ? styleRule->Properties().GetProperty(property) : null;
  }

  CSSOMString
    DeclaredStylePropertyMap::ShorthandPropertySerialisation(css::PropertyId property) const noexcept
  {
    auto *styleRule = GetStyleRule();
    return styleRule ? styleRule->Properties().GetPropertyValue(property) : CSSOMString();
  }

  RefPtr<CSSStyleValue>
    DeclaredStylePropertyMap::CustomPropertyValue(web::Document &document,
                                                  const CSSOMStringAtom &property) const noexcept
  {
    auto *styleRule = GetStyleRule();
    return styleRule ? ReifyValue(document, styleRule->Properties().GetCustomProperty(property.View()))
                     : nullptr;
  }

  bool DeclaredStylePropertyMap::SetShorthandProperty(css::PropertyId property,
                                                      const CSSOMString &value) noexcept
  {
    if (!_ownerRule)
    {
      return false;
    }
    // The scope may copy the sheet's contents before they change, so the rule is found after it.
    CSSStyleSheet::RuleMutationScope mutationScope(_ownerRule.get());
    auto *styleRule = GetStyleRule();
    bool didFailParsing = false;
    std::ignore =
      styleRule->MutableProperties().SetProperty(property, value, css::IsImportant::No, &didFailParsing);
    return !didFailParsing;
  }

  bool DeclaredStylePropertyMap::SetProperty(const css::Property &property) noexcept
  {
    if (!_ownerRule)
    {
      return false;
    }
    // The scope may copy the sheet's contents before they change, so the rule is found after it.
    CSSStyleSheet::RuleMutationScope mutationScope(_ownerRule.get());
    auto *styleRule = GetStyleRule();
    bool didFailParsing = false;
    std::ignore = styleRule->MutableProperties().SetProperty(
      property.Id(), property.CssText(css::DefaultSerialisationContext()), css::IsImportant::No,
      &didFailParsing);
    return !didFailParsing;
  }

  bool DeclaredStylePropertyMap::SetCustomProperty(const CSSOMStringAtom &property,
                                                   Ref<css::VariableReference> value) noexcept
  {
    if (!_ownerRule)
    {
      return false;
    }
    // The scope may copy the sheet's contents before they change, so the rule is found after it.
    CSSStyleSheet::RuleMutationScope mutationScope(_ownerRule.get());
    auto *styleRule = GetStyleRule();
    std::ignore = styleRule->MutableProperties().AddParsedProperty(
      css::Property(css::PropertyId::Custom,
                    css::specified::CustomProperty {.Name = property, .Value = krys::move(value)}));
    return true;
  }

  void DeclaredStylePropertyMap::RemoveProperty(css::PropertyId property) noexcept
  {
    if (!_ownerRule)
    {
      return;
    }
    // The scope may copy the sheet's contents before they change, so the rule is found after it.
    CSSStyleSheet::RuleMutationScope mutationScope(_ownerRule.get());
    auto *styleRule = GetStyleRule();
    std::ignore = styleRule->MutableProperties().RemoveProperty(property);
  }

  void DeclaredStylePropertyMap::RemoveCustomProperty(const CSSOMStringAtom &property) noexcept
  {
    if (!_ownerRule)
    {
      return;
    }
    // The scope may copy the sheet's contents before they change, so the rule is found after it.
    CSSStyleSheet::RuleMutationScope mutationScope(_ownerRule.get());
    auto *styleRule = GetStyleRule();
    std::ignore = styleRule->MutableProperties().RemoveCustomProperty(property.View());
  }

  void DeclaredStylePropertyMap::Clear() noexcept
  {
    if (!_ownerRule)
    {
      return;
    }
    // The scope may copy the sheet's contents before they change, so the rule is found after it.
    CSSStyleSheet::RuleMutationScope mutationScope(_ownerRule.get());
    auto *styleRule = GetStyleRule();
    styleRule->MutableProperties().Clear();
  }
}
