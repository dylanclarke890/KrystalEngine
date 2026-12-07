/*
 * Copyright (C) 2018 Apple Inc. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * 1. Redistributions of source code must retain the above
 *    copyright notice, this list of conditions and the following
 *    disclaimer.
 * 2. Redistributions in binary form must reproduce the above
 *    copyright notice, this list of conditions and the following
 *    disclaimer in the documentation and/or other materials
 *    provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDER “AS IS” AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER BE
 * LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY,
 * OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR
 * TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF
 * THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
 * SUCH DAMAGE.
 */

#include "Krystal.Web/Css/Modules/TypedOM/StylePropertyMapReadOnly.hpp"
#include "Krystal.Core/Strings/ASCII.hpp"
#include "Krystal.Web/Css/Internals/KeywordLookup.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/Property.hpp"
#include "Krystal.Web/Css/Modules/Syntax/ParserContext.hpp"
#include "Krystal.Web/Css/Modules/TypedOM/CSSStyleValueFactory.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Properties/PropertyQueries.hpp"
#include "Krystal.Web/Dom/Nodes/Document.hpp"

namespace krys::web
{
  StylePropertyMapReadOnly::~StylePropertyMapReadOnly() noexcept = default;

  RefPtr<CSSStyleValue> StylePropertyMapReadOnly::ReifyValue(web::Document &document,
                                                             const Maybe<css::Property> &property) noexcept
  {
    if (!property)
    {
      return nullptr;
    }
    auto result = CSSStyleValueFactory::ReifyValue(document, *property);
    if (result.HasException())
    {
      return nullptr;
    }
    return result.ReleaseValue();
  }

  List<Ref<CSSStyleValue>>
    StylePropertyMapReadOnly::ReifyValueToList(web::Document &document,
                                               const Maybe<css::Property> &property) noexcept
  {
    List<Ref<CSSStyleValue>> values;
    if (property && css::IsListValuedProperty(property->Id()))
    {
      for (const auto &item : property->Items())
      {
        if (auto reified = ReifyValue(document, item))
        {
          values.emplace_back(krys::move(reified));
        }
      }
      return values;
    }
    if (auto reified = ReifyValue(document, property))
    {
      values.emplace_back(krys::move(reified));
    }
    return values;
  }

  ExceptionOr<RefPtr<CSSStyleValue>> StylePropertyMapReadOnly::Get(CSSOMStringView property) const noexcept
  {
    // https://drafts.css-houdini.org/css-typed-om/#dom-stylepropertymapreadonly-get
    auto *document = Document();
    if (!document)
    {
      return RefPtr<CSSStyleValue>();
    }

    if (css::IsCustomPropertyName(property))
    {
      return CustomPropertyValue(*document, CSSOMStringAtom(property));
    }

    auto propertyId = css::PropertyIdFromName(text::ToASCIILower(property));
    if (propertyId == css::PropertyId::Invalid
        || !IsExposed(propertyId, css::ParserContext(*document).PropertySettings))
    {
      return Exception {ExceptionCode::TypeError};
    }

    // A shorthand's value is its serialisation.
    if (IsShorthand(propertyId))
    {
      return CSSStyleValueFactory::ConstructStyleValueForShorthandSerialisation(
        ShorthandPropertySerialisation(propertyId));
    }

    return ReifyValue(*document, GetProperty(propertyId));
  }

  ExceptionOr<List<Ref<CSSStyleValue>>>
    StylePropertyMapReadOnly::GetAll(CSSOMStringView property) const noexcept
  {
    // https://drafts.css-houdini.org/css-typed-om/#dom-stylepropertymapreadonly-getall
    auto *document = Document();
    if (!document)
    {
      return List<Ref<CSSStyleValue>> {};
    }

    if (css::IsCustomPropertyName(property))
    {
      List<Ref<CSSStyleValue>> values;
      if (auto value = CustomPropertyValue(*document, CSSOMStringAtom(property)))
      {
        values.emplace_back(krys::move(value));
      }
      return values;
    }

    auto propertyId = css::PropertyIdFromName(text::ToASCIILower(property));
    if (propertyId == css::PropertyId::Invalid
        || !IsExposed(propertyId, css::ParserContext(*document).PropertySettings))
    {
      return Exception {ExceptionCode::TypeError};
    }

    if (IsShorthand(propertyId))
    {
      List<Ref<CSSStyleValue>> values;
      if (auto value = CSSStyleValueFactory::ConstructStyleValueForShorthandSerialisation(
            ShorthandPropertySerialisation(propertyId)))
      {
        values.emplace_back(krys::move(value));
      }
      return values;
    }

    return ReifyValueToList(*document, GetProperty(propertyId));
  }

  ExceptionOr<bool> StylePropertyMapReadOnly::Has(CSSOMStringView property) const noexcept
  {
    // https://drafts.css-houdini.org/css-typed-om/#dom-stylepropertymapreadonly-has
    auto result = Get(property);
    if (result.HasException())
    {
      return result.ReleaseException();
    }
    return static_cast<bool>(result.Value());
  }
}
