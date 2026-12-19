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
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/CSS/PropertiesValuesApi/CustomPropertyRegistry.hpp"
#include "Krystal.Core/Assert.hpp"
#include "Krystal.Web/Animation/KeyframeEffect.hpp"
#include "Krystal.Web/Animation/WebAnimation.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputationContext.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+SettersInlines.hpp"
#include "Krystal.Web/CSS/PropertiesValuesApi/CustomPropertyParsing.hpp"
#include "Krystal.Web/CSS/Resolution/TreeScopeStyle.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordLookup.hpp"
#include "Krystal.Web/CSS/Variables/Computed/CustomProperty.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"

namespace krys::web::css
{
  CustomPropertyRegistry::CustomPropertyRegistry(TreeScopeStyle &scope) noexcept
      : _scope(scope), _initialValuePrototypeStyle(ComputedStyle::CreatePtr())
  {
  }

  CustomPropertyRegistry::~CustomPropertyRegistry() noexcept = default;

  const RegisteredCustomProperty *CustomPropertyRegistry::Get(const CSSOMStringAtom &name) const noexcept
  {
    krys_debug_assert(css::IsCustomPropertyName(name.View()));

    // API wins.
    // @see https://drafts.css-houdini.org/css-properties-values-api/#determining-registration
    if (auto it = _propertiesFromAPI.find(name); it != _propertiesFromAPI.end())
    {
      return it->second.get();
    }

    if (auto it = _propertiesFromStylesheet.find(name); it != _propertiesFromStylesheet.end())
    {
      return it->second.get();
    }
    return nullptr;
  }

  bool CustomPropertyRegistry::IsInherited(const CSSOMStringAtom &name) const noexcept
  {
    const auto *registered = Get(name);
    return registered ? registered->Inherits : true;
  }

  bool CustomPropertyRegistry::RegisterFromAPI(RegisteredCustomProperty &&property) noexcept
  {
    // First registration wins.
    // @see https://drafts.css-houdini.org/css-properties-values-api/#determining-registration
    auto name = property.Name;
    auto success =
      _propertiesFromAPI.try_emplace(name, CreateUnique<RegisteredCustomProperty>(krys::move(property)))
        .second;

    if (success)
    {
      Invalidate(name);
      _scope.DidChangeStyleSheetEnvironment();
    }

    return success;
  }

  void CustomPropertyRegistry::RegisterFromStylesheet(const PropertyRule::Descriptor &descriptor) noexcept
  {
    auto syntax = CustomPropertySyntax::Parse(descriptor.Syntax);
    krys_debug_assert(syntax);
    if (!syntax)
    {
      return;
    }

    auto &document = _scope.Document();

    RefPtr<const computed::CustomProperty> initialValue;
    RefPtr<const VariableData> initialValueTokensForViewportUnits;

    if (descriptor.InitialValue)
    {
      auto tokenRange = descriptor.InitialValue->TokenRange();

      auto parsedInitialValue = ParseInitialValue(document, descriptor.Name, *syntax, tokenRange);
      if (!parsedInitialValue)
      {
        return;
      }

      initialValue = parsedInitialValue->first;
      if (parsedInitialValue->second == ViewportUnitDependency::Yes)
      {
        initialValueTokensForViewportUnits = VariableData::Create(tokenRange);
        document.SetHasStyleWithViewportUnits();
      }
    }
    else if (syntax->IsUniversal())
    {
      // "If the value of the syntax descriptor is the universal syntax definition, then the initial-value
      // descriptor is optional. If omitted, the initial value of the property is the guaranteed-invalid
      // value."
      // @see https://drafts.css-houdini.org/css-properties-values-api/#initial-value-descriptor
      initialValue = computed::CustomProperty::CreateForGuaranteedInvalid(descriptor.Name);
    }
    else
    {
      // Should have been discarded at parse-time.
      krys_debug_assert_msg(false, "a non-universal @property without an initial value");
      return;
    }

    auto property = RegisteredCustomProperty {
      .Name = descriptor.Name,
      .Syntax = krys::move(*syntax),
      .Inherits = *descriptor.Inherits,
      .InitialValue = krys::move(initialValue),
      .InitialValueTokensForViewportUnits = krys::move(initialValueTokensForViewportUnits),
    };

    // Last rule wins.
    // @see https://drafts.css-houdini.org/css-properties-values-api/#determining-registration
    auto name = property.Name;
    _propertiesFromStylesheet.insert_or_assign(name,
                                               CreateUnique<RegisteredCustomProperty>(krys::move(property)));

    Invalidate(name);
  }

  void CustomPropertyRegistry::ClearRegisteredFromStylesheets() noexcept
  {
    if (_propertiesFromStylesheet.empty())
    {
      return;
    }

    _propertiesFromStylesheet.clear();
    Invalidate(null);
  }

  const ComputedStyle &CustomPropertyRegistry::InitialValuePrototypeStyle() const noexcept
  {
    if (_hasInvalidPrototypeStyle)
    {
      _hasInvalidPrototypeStyle = false;

      auto oldStyle = std::exchange(_initialValuePrototypeStyle, ComputedStyle::CreatePtr());

      auto initializeToStyle = [&](auto &map)
      {
        for (auto &[name, property] : map)
        {
          if (property->InitialValue && !property->InitialValue->IsGuaranteedInvalid())
          {
            Ref<const computed::CustomProperty> initialValue = property->InitialValue;
            _initialValuePrototypeStyle->SetCustomPropertyValue(krys::move(initialValue), property->Inherits);
          }
        }
      };

      initializeToStyle(_propertiesFromStylesheet);
      initializeToStyle(_propertiesFromAPI);

      _initialValuePrototypeStyle->DeduplicateCustomProperties(*oldStyle);
    }

    return *_initialValuePrototypeStyle;
  }

  void CustomPropertyRegistry::Invalidate(const CSSOMStringAtom &customProperty) noexcept
  {
    _hasInvalidPrototypeStyle = true;
    // Changing property registration may affect computed property values in the cache.
    _scope.InvalidateMatchedDeclarationsCache();

    // FIXME: Invalidate all?
    if (customProperty != null)
    {
      NotifyAnimationsOfCustomPropertyRegistration(customProperty);
    }
  }

  void CustomPropertyRegistry::NotifyAnimationsOfCustomPropertyRegistration(
    const CSSOMStringAtom &customProperty) noexcept
  {
    auto &document = _scope.Document();
    for (auto *animation : WebAnimation::Instances())
    {
      if (auto *keyframeEffect = animation->GetKeyframeEffect())
      {
        if (auto *target = keyframeEffect->Target(); target && &target->NodeDocument() == &document)
        {
          keyframeEffect->CustomPropertyRegistrationDidChange(customProperty);
        }
      }
    }
  }

  auto CustomPropertyRegistry::ParseInitialValue(const Document &document,
                                                 const CSSOMStringAtom &propertyName,
                                                 const CustomPropertySyntax &syntax,
                                                 TokenRange tokenRange) noexcept
    -> Expected<Pair<RefPtr<const computed::CustomProperty>, ViewportUnitDependency>, ParseInitialValueError>
  {
    // FIXME: This parses twice.
    auto dependencies =
      css::CollectCustomPropertyValueDependencies(syntax, tokenRange, document.CssParserContext());
    if (!dependencies.IsComputationallyIndependent())
    {
      return Unexpected<ParseInitialValueError> {ParseInitialValueError::NotComputationallyIndependent};
    }

    // We don't need to provide a real context style since only computationally independent values are allowed
    // (no 'em' etc).
    auto placeholderStyle = ComputedStyle::Create();
    auto dummyState =
      CreateUnique<ComputationContext>(placeholderStyle, ComputationInputs {.Document = ShareRef(document)});

    auto initialValue = css::ParseCustomPropertyInitialValue(propertyName, syntax, tokenRange, *dummyState,
                                                             document.CssParserContext());
    if (!initialValue)
    {
      return Unexpected<ParseInitialValueError> {ParseInitialValueError::DidNotParse};
    }

    return Pair {krys::move(initialValue),
                 dependencies.ViewportDimensions ? ViewportUnitDependency::Yes : ViewportUnitDependency::No};
  }

  bool CustomPropertyRegistry::InvalidatePropertiesWithViewportUnits(Document &document) noexcept
  {
    bool invalidatedAny = false;

    auto invalidatePropertiesWithViewportUnits = [&](auto &map)
    {
      for (auto &[name, property] : map)
      {
        if (!property->InitialValueTokensForViewportUnits)
        {
          continue;
        }

        auto tokenRange = property->InitialValueTokensForViewportUnits->TokenRange();
        auto parsedInitialValue = ParseInitialValue(document, property->Name, property->Syntax, tokenRange);
        if (!parsedInitialValue)
        {
          krys_debug_assert_msg(false, "a registered initial value no longer parses");
          continue;
        }
        property->InitialValue = krys::move(parsedInitialValue->first);
        krys_debug_assert(parsedInitialValue->second == ViewportUnitDependency::Yes);

        Invalidate(property->Name);
        invalidatedAny = true;
      }
    };

    invalidatePropertiesWithViewportUnits(_propertiesFromAPI);
    invalidatePropertiesWithViewportUnits(_propertiesFromStylesheet);

    return invalidatedAny;
  }
}
