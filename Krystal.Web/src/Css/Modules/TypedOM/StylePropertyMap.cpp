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

#include "Krystal.Web/Css/Modules/TypedOM/StylePropertyMap.hpp"
#include "Krystal.Core/Strings/ASCII.hpp"
#include "Krystal.Web/Css/Internals/KeywordLookup.hpp"
#include "Krystal.Web/Css/Modules/Content/Specified/Content.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/Property.hpp"
#include "Krystal.Web/Css/Modules/Grid/Specified/GridTrackSizes.hpp"
#include "Krystal.Web/Css/Modules/Syntax/ParserContext.hpp"
#include "Krystal.Web/Css/Modules/TypedOM/CSSUnparsedValue.hpp"
#include "Krystal.Web/Css/Modules/Variables/VariableReference.hpp"
#include "Krystal.Web/Css/Properties/PropertyQueries.hpp"

namespace krys::web
{
  namespace
  {
    /// @brief Appends the values of @p added to @p declaration's, both of the same list-valued property.
    /// @return Whether they make a list.
    KRYS_NODISCARD bool AppendValues(css::Property &declaration, const css::Property &added) noexcept
    {
      if (declaration.IsList() && added.IsList())
      {
        declaration.AppendItems(added);
        return true;
      }

      if (const auto *tracks = declaration.TryGet<css::specified::GridTrackSizes>())
      {
        const auto *addedTracks = added.TryGet<css::specified::GridTrackSizes>();
        if (!addedTracks)
        {
          return false;
        }
        auto joined = *tracks;
        joined.Value.insert(joined.Value.end(), addedTracks->Value.begin(), addedTracks->Value.end());
        declaration = css::Property(declaration.Id(), krys::move(joined));
        return true;
      }

      if (const auto *content = declaration.TryGet<css::specified::Content>())
      {
        const auto *addedContent = added.TryGet<css::specified::Content>();
        const auto *list = std::get_if<css::specified::ContentList>(&content->Value);
        const auto *addedList =
          addedContent ? std::get_if<css::specified::ContentList>(&addedContent->Value) : nullptr;
        // Alternative text ends the value.
        if (!list || !addedList || list->AltText)
        {
          return false;
        }
        auto joined = *list;
        joined.Items.Value.insert(joined.Items.Value.end(), addedList->Items.Value.begin(),
                                  addedList->Items.Value.end());
        joined.AltText = addedList->AltText;
        declaration = css::Property(declaration.Id(), css::specified::Content {krys::move(joined)});
        return true;
      }

      return false;
    }

    /// @brief The declaration of longhand @p property with @p values after @p current's, if there is one;
    /// null if it can't have them.
    KRYS_NODISCARD Maybe<css::Property> DeclarationOf(css::PropertyId property,
                                                      const List<Ref<CSSStyleValue>> &values,
                                                      Maybe<css::Property> current = null) noexcept
    {
      for (const auto &value : values)
      {
        auto declaration = value->ToDeclaration(property);
        if (!declaration)
        {
          return null;
        }
        if (!current)
        {
          current = krys::move(declaration);
        }
        else if (!AppendValues(*current, *declaration))
        {
          return null;
        }
      }
      return current;
    }

    /// @brief The property @p property names, if it's one that's exposed in @p document.
    KRYS_NODISCARD css::PropertyId ExposedPropertyId(web::Document &document,
                                                     CSSOMStringView property) noexcept
    {
      auto propertyId = css::PropertyIdFromName(text::ToASCIILower(property));
      if (propertyId == css::PropertyId::Invalid
          || !IsExposed(propertyId, css::ParserContext(document).PropertySettings))
      {
        return css::PropertyId::Invalid;
      }
      return propertyId;
    }
  }

  ExceptionOr<void> StylePropertyMap::Set(CSSOMStringView property,
                                          List<CSSStyleValueOrString> values) noexcept
  {
    // https://drafts.css-houdini.org/css-typed-om/#dom-stylepropertymap-set
    auto *document = Document();
    if (!document)
    {
      return Exception {ExceptionCode::TypeError};
    }

    // A custom property's value is one unparsed value.
    if (css::IsCustomPropertyName(property))
    {
      auto styleValues =
        CSSStyleValueFactory::ListFromStyleValuesOrStrings(*document, property, krys::move(values));
      if (styleValues.HasException())
      {
        return styleValues.ReleaseException();
      }
      const auto &list = styleValues.Value();
      const auto *value = list.size() == 1uz ? DynamicDowncast<CSSUnparsedValue>(*list[0]) : nullptr;
      if (!value)
      {
        return Exception {ExceptionCode::TypeError};
      }
      std::ignore = SetCustomProperty(CSSOMStringAtom(property), value->ToVariableReference());
      return {};
    }

    auto propertyId = ExposedPropertyId(*document, property);
    if (propertyId == css::PropertyId::Invalid)
    {
      return Exception {ExceptionCode::TypeError};
    }

    if (!css::IsListValuedProperty(propertyId) && values.size() > 1)
    {
      return Exception {ExceptionCode::TypeError};
    }

    // A shorthand is set from its one value's serialisation.
    if (IsShorthand(propertyId))
    {
      if (values.size() != 1)
      {
        return Exception {ExceptionCode::TypeError};
      }
      auto value = krys::SwitchOn(
        values[0], [](const RefPtr<CSSStyleValue> &styleValue) { return styleValue->ToString(); },
        [](const CSSOMString &string) { return string; });
      if (value.empty() || !SetShorthandProperty(propertyId, value))
      {
        return Exception {ExceptionCode::TypeError};
      }
      return {};
    }

    auto styleValues =
      CSSStyleValueFactory::ListFromStyleValuesOrStrings(*document, property, krys::move(values));
    if (styleValues.HasException())
    {
      return styleValues.ReleaseException();
    }
    const auto &list = styleValues.Value();
    if (list.size() > 1)
    {
      for (const auto &styleValue : list)
      {
        if (Is<CSSUnparsedValue>(*styleValue))
        {
          return Exception {ExceptionCode::TypeError};
        }
      }
    }

    auto declaration = DeclarationOf(propertyId, list);
    if (!declaration || !SetProperty(*declaration))
    {
      return Exception {ExceptionCode::TypeError};
    }
    return {};
  }

  ExceptionOr<void> StylePropertyMap::Append(CSSOMStringView property,
                                             List<CSSStyleValueOrString> values) noexcept
  {
    // https://drafts.css-houdini.org/css-typed-om/#dom-stylepropertymap-append
    if (values.empty())
    {
      return {};
    }

    auto *document = Document();
    if (!document)
    {
      return Exception {ExceptionCode::TypeError};
    }

    if (css::IsCustomPropertyName(property))
    {
      return Exception {ExceptionCode::TypeError};
    }
    auto propertyId = ExposedPropertyId(*document, property);
    if (propertyId == css::PropertyId::Invalid || !css::IsListValuedProperty(propertyId))
    {
      return Exception {ExceptionCode::TypeError};
    }

    auto styleValues =
      CSSStyleValueFactory::ListFromStyleValuesOrStrings(*document, property, krys::move(values));
    if (styleValues.HasException())
    {
      return styleValues.ReleaseException();
    }
    for (const auto &styleValue : styleValues.Value())
    {
      if (Is<CSSUnparsedValue>(*styleValue))
      {
        return Exception {ExceptionCode::TypeError};
      }
    }

    auto declaration = DeclarationOf(propertyId, styleValues.Value(), GetProperty(propertyId));
    if (!declaration || !SetProperty(*declaration))
    {
      return Exception {ExceptionCode::TypeError};
    }
    return {};
  }

  ExceptionOr<void> StylePropertyMap::Delete(CSSOMStringView property) noexcept
  {
    // https://drafts.css-houdini.org/css-typed-om/#dom-stylepropertymap-delete
    if (css::IsCustomPropertyName(property))
    {
      RemoveCustomProperty(CSSOMStringAtom(property));
      return {};
    }

    auto *document = Document();
    auto propertyId = document ? ExposedPropertyId(*document, property)
                               : css::PropertyIdFromName(text::ToASCIILower(property));
    if (propertyId == css::PropertyId::Invalid)
    {
      return Exception {ExceptionCode::TypeError};
    }
    RemoveProperty(propertyId);
    return {};
  }
}
