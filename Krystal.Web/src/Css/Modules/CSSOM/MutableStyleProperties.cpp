/**
 * Copyright (C) 2023 Apple Inc. All rights reserved.
 * Copyright (C) 2014 Google Inc. All rights reserved.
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

#include "Krystal.Web/Css/Modules/CSSOM/MutableStyleProperties.hpp"
#include "Krystal.Web/Css/Modules/Cascade/PropertyShorthand.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/CSSStyleProperties.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/ImmutableStyleProperties.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/StylePropertiesInlines.hpp"
#include "Krystal.Web/Css/Modules/Syntax/Parser.hpp"
#include "Krystal.Web/Css/Modules/Syntax/ParserContext.hpp"
#include "Krystal.Web/Css/Modules/Syntax/ParserMode.hpp"
#include "Krystal.Web/Css/Modules/Syntax/Token.hpp"
#include "Krystal.Web/Css/Modules/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParser.hpp"
#include "Krystal.Web/Css/Properties/PropertyQueries.hpp"
#include "Krystal.Web/Css/Values/CustomPropertyValue.hpp"
#include "Krystal.Web/Css/Values/SerialisationContext.hpp"
#include "Krystal.Web/Css/Values/ValuePool.hpp"
#include "Krystal.Web/Dom/Nodes/StyledElement.hpp"
#include <algorithm>
#include <cmath>
#include <iterator>

namespace krys::web::css
{
  MutableStyleProperties::MutableStyleProperties(css::ParserMode mode) noexcept : StyleProperties(mode)
  {
  }

  MutableStyleProperties::MutableStyleProperties(List<Property> properties) noexcept
      : StyleProperties(css::ParserMode::HTMLStandard),
        _propertyVector(std::make_move_iterator(properties.begin()),
                        std::make_move_iterator(properties.end()))
  {
  }

  MutableStyleProperties::~MutableStyleProperties() noexcept = default;

  MutableStyleProperties::MutableStyleProperties(const StyleProperties &other) noexcept
      : StyleProperties(other.ParserMode())
  {
    if (auto *mutableProperties = DynamicDowncast<MutableStyleProperties>(other))
    {
      _propertyVector = mutableProperties->_propertyVector;
    }
    else
    {
      for (auto property : Downcast<ImmutableStyleProperties>(other))
      {
        _propertyVector.push_back(property.ToProperty());
      }
    }
  }

  CSSStyleProperties *MutableStyleProperties::CssStyleProperties() noexcept
  {
    return _cssomWrapper.get();
  }

  CSSStyleProperties &MutableStyleProperties::EnsureCSSStyleProperties() noexcept
  {
    if (_cssomWrapper)
    {
      krys_debug_assert(!_cssomWrapper->ParentRule());
      krys_debug_assert(!_cssomWrapper->ParentElement());
      return *_cssomWrapper;
    }
    _cssomWrapper = CreateUnique<PropertySetCSSStyleProperties>(*this);
    return *_cssomWrapper;
  }

  CSSStyleProperties &
    MutableStyleProperties::EnsureInlineCSSStyleProperties(StyledElement &parentElement) noexcept
  {
    if (!_cssomWrapper)
    {
      _cssomWrapper = CreateUnique<InlineCSSStyleProperties>(*this, parentElement);
    }
    krys_debug_assert(_cssomWrapper->ParentElement() == &parentElement);
    return *_cssomWrapper;
  }

  Ref<MutableStyleProperties> MutableStyleProperties::Create() noexcept
  {
    return AdoptRef(*new MutableStyleProperties(css::ParserMode::HTMLQuirks));
  }

  Ref<MutableStyleProperties> MutableStyleProperties::Create(css::ParserMode mode) noexcept
  {
    return AdoptRef(*new MutableStyleProperties(mode));
  }

  Ref<MutableStyleProperties> MutableStyleProperties::Create(List<Property> properties) noexcept
  {
    return AdoptRef(*new MutableStyleProperties(krys::move(properties)));
  }

  Ref<MutableStyleProperties> MutableStyleProperties::CreateEmpty() noexcept
  {
    return AdoptRef(*new MutableStyleProperties(List<Property> {}));
  }

  Ref<ImmutableStyleProperties> MutableStyleProperties::ImmutableCopy() const noexcept
  {
    return ImmutableStyleProperties::Create(
      Span<const Property>(_propertyVector.data(), _propertyVector.size()), ParserMode());
  }

  Ref<ImmutableStyleProperties> MutableStyleProperties::ImmutableDeduplicatedCopy() const noexcept
  {
    return ImmutableStyleProperties::CreateDeduplicating(
      Span<const Property>(_propertyVector.data(), _propertyVector.size()), ParserMode());
  }

  bool MutableStyleProperties::RemoveShorthandProperty(PropertyId property, CSSOMString *returnText) noexcept
  {
    // The value is read before its longhands go, as a longhand's is.
    if (returnText)
    {
      *returnText = GetPropertyValue(property);
    }

    return RemoveProperties(ShorthandForProperty(property).Properties());
  }

  bool MutableStyleProperties::RemovePropertyAtIndex(Maybe<uint32> index, CSSOMString *returnText) noexcept
  {
    if (!index)
    {
      if (returnText)
      {
        *returnText = CSSOMString();
      }

      return false;
    }

    if (returnText)
    {
      auto property = PropertyAt(*index);
      *returnText =
        css::SerialiseLonghandValue(DefaultSerialisationContext(), property.Id(), *property.Value());
    }

    // A more efficient removal strategy would involve marking entries as empty
    // and sweeping them when the vector grows too big.
    _propertyVector.erase(_propertyVector.begin() + *index);
    return true;
  }

  bool MutableStyleProperties::RemoveLonghandProperty(PropertyId property, CSSOMString *returnText) noexcept
  {
    return RemovePropertyAtIndex(FindPropertyIndex(property), returnText);
  }

  bool MutableStyleProperties::RemoveProperty(PropertyId property, CSSOMString *returnText) noexcept
  {
    return IsLonghand(property) ? RemoveLonghandProperty(property, returnText)
                                : RemoveShorthandProperty(property, returnText);
  }

  bool MutableStyleProperties::RemoveCustomProperty(CSSOMStringView propertyName,
                                                    CSSOMString *returnText) noexcept
  {
    return RemovePropertyAtIndex(FindCustomPropertyIndex(propertyName), returnText);
  }

  bool MutableStyleProperties::SetProperty(PropertyId property, CSSOMStringView value, ParserContext context,
                                           IsImportant important, bool *didFailParsing) noexcept
  {
    if (!IsExposed(property, &context.PropertySettings) && !IsInternal(property))
    {
      // Allow internal properties as we use them to handle certain DOM-exposed values.
      return false;
    }

    // Setting the value to an empty string just removes the property in both IE and Gecko.
    // Setting it to null seems to produce less consistent results, but we treat it just the same.
    if (value.empty())
    {
      return RemoveProperty(property);
    }

    // When replacing an existing property value, this moves the property to the end of the list.
    // Firefox preserves the position, and MSIE moves the property to the beginning.
    context.Mode = ParserMode();
    auto parseResult = Parser::ParseValue(*this, property, value, important, context);
    if (didFailParsing)
    {
      *didFailParsing = parseResult == Parser::ParseResult::Error;
    }
    return parseResult == Parser::ParseResult::Changed;
  }

  bool MutableStyleProperties::SetProperty(PropertyId property, CSSOMStringView value, IsImportant important,
                                           bool *didFailParsing) noexcept
  {
    ParserContext context {ParserMode()};
    return SetProperty(property, value, context, important, didFailParsing);
  }

  bool MutableStyleProperties::SetCustomProperty(const CSSOMString &propertyName, const CSSOMString &value,
                                                 ParserContext context, IsImportant important) noexcept
  {
    // Setting the value to an empty string just removes the property in both IE and Gecko.
    // Setting it to null seems to produce less consistent results, but we treat it just the same.
    if (value.empty())
    {
      return RemoveCustomProperty(propertyName);
    }

    // When replacing an existing property value, this moves the property to the end of the list.
    // Firefox preserves the position, and MSIE moves the property to the beginning.
    context.Mode = ParserMode();
    return Parser::ParseCustomPropertyValue(*this, CSSOMStringAtom(propertyName), value, important, context)
           == Parser::ParseResult::Changed;
  }

  void MutableStyleProperties::SetProperty(PropertyId property, Ref<css::Value> &&value,
                                           IsImportant important) noexcept
  {
    if (IsLonghand(property))
    {
      SetProperty(Property(property, krys::move(value), important));
      return;
    }

    auto shorthand = ShorthandForProperty(property);
    RemoveProperties(shorthand.Properties());
    for (auto longhand : shorthand)
    {
      _propertyVector.push_back(Property(longhand, Ref<css::Value>(value), important));
    }
  }

  bool MutableStyleProperties::CanUpdateInPlace(const Property &property,
                                                const Property *toReplace) const noexcept
  {
    // If the property is in a logical property group, we can't just update the value in-place,
    // because afterwards there might be another property of the same group but different mapping logic.
    // In that case the latter might override the former, so setProperty would have no effect.
    auto id = property.Id();
    if (IsInLogicalPropertyGroup(id))
    {
      krys_debug_assert(toReplace >= _propertyVector.data());
      krys_debug_assert(toReplace < _propertyVector.data() + _propertyVector.size());
      for (auto *other = toReplace + 1; other != _propertyVector.data() + _propertyVector.size(); ++other)
      {
        if (AreInSameLogicalPropertyGroupWithDifferentMappingLogic(id, other->Id()))
        {
          return false;
        }
      }
    }

    return true;
  }

  bool MutableStyleProperties::SetProperty(const Property &property, Property *slot) noexcept
  {
    krys_debug_assert(property.Id() == PropertyId::Custom || IsLonghand(property.Id()));
    auto *toReplace = slot;
    if (!slot)
    {
      if (property.Id() == PropertyId::Custom)
      {
        toReplace =
          FindCustomCSSPropertyWithName(Downcast<CustomPropertyValue>(property.Value()).Name().View());
      }
      else
      {
        toReplace = FindCSSPropertyWithId(property.Id());
      }
    }

    if (toReplace)
    {
      if (CanUpdateInPlace(property, toReplace))
      {
        if (*toReplace == property)
        {
          return false;
        }

        *toReplace = property;
        return true;
      }

      _propertyVector.erase(_propertyVector.begin() + (toReplace - _propertyVector.data()));
    }

    _propertyVector.push_back(property);
    return true;
  }

  bool MutableStyleProperties::SetProperty(PropertyId property, ValueId identifier,
                                           IsImportant important) noexcept
  {
    if (IsShorthand(property))
    {
      auto result =
        Parser::ParseValue(*this, property, ToString(identifier), important, UASheetParserContext());
      krys_debug_assert(result != Parser::ParseResult::Error);
      return result == Parser::ParseResult::Changed;
    }

    auto value = PropertyParser::ParseStylePropertyLonghand(property, CSSOMString(ToString(identifier)),
                                                            UASheetParserContext());
    krys_debug_assert(value);
    return value && SetProperty(Property(property, Ref<Value> {krys::move(value)}, important));
  }

  bool MutableStyleProperties::SetProperty(PropertyId property, double value, UnitType unit,
                                           IsImportant important) noexcept
  {
    // Parsed from a token rather than text, which would round the number.
    auto type = unit == UnitType::Number       ? TokenType::Number
                : unit == UnitType::Percentage ? TokenType::Percentage
                                               : TokenType::Dimension;
    Token token(type);
    token.NumericValue(NumericValue {
      .Value = value,
      .Type = std::trunc(value) == value ? NumericValueType::Integer : NumericValueType::Number,
    });
    if (type == TokenType::Dimension)
    {
      auto name = UnitTypeString(unit);
      token.Unit(utf32_string(name.begin(), name.end()));
    }

    ParsedPropertyList properties;
    bool parsed = PropertyParser::ParseValue(property, important, TokenRange(Span<const Token>(&token, 1uz)),
                                             UASheetParserContext(), properties, RuleType::Style);
    krys_debug_assert(parsed);
    return parsed && AddParsedProperties(properties);
  }

  bool MutableStyleProperties::ParseDeclaration(const CSSOMString &styleDeclaration,
                                                ParserContext context) noexcept
  {
    auto oldProperties = krys::move(_propertyVector);
    _propertyVector.clear();

    context.Mode = ParserMode();
    Parser::ParseDeclarationList(*this, styleDeclaration, context);

    // We could do better. Just changing property order does not require style invalidation.
    return oldProperties != _propertyVector;
  }

  bool MutableStyleProperties::AddParsedProperties(const ParsedPropertyList &properties) noexcept
  {
    bool anyChanged = false;
    _propertyVector.reserve(_propertyVector.size() + properties.size());
    for (const auto &property : properties)
    {
      if (AddParsedProperty(property))
      {
        anyChanged = true;
      }
    }

    return anyChanged;
  }

  bool MutableStyleProperties::AddParsedProperty(const Property &property) noexcept
  {
    if (property.Id() == PropertyId::Custom)
    {
      if (!CustomPropertyIsImportant(Downcast<CustomPropertyValue>(property.Value()).Name().View())
          || property.Important() == IsImportant::Yes)
      {
        return SetProperty(property);
      }

      return false;
    }

    return SetProperty(property);
  }

  bool MutableStyleProperties::MergeAndOverrideOnConflict(const StyleProperties &other) noexcept
  {
    bool changed = false;
    for (auto property : other)
    {
      changed |= AddParsedProperty(property.ToProperty());
    }

    return changed;
  }

  void MutableStyleProperties::Clear() noexcept
  {
    _propertyVector.clear();
  }

  bool MutableStyleProperties::RemoveProperties(Span<const PropertyId> properties) noexcept
  {
    if (_propertyVector.empty())
    {
      return false;
    }

    auto removed =
      std::remove_if(_propertyVector.begin(), _propertyVector.end(), [&](const Property &property)
                     { return std::ranges::find(properties, property.Id()) != properties.end(); });
    if (removed == _propertyVector.end())
    {
      return false;
    }

    _propertyVector.erase(removed, _propertyVector.end());
    return true;
  }

  Maybe<uint32> MutableStyleProperties::FindPropertyIndex(PropertyId property) const noexcept
  {
    for (auto n = size(); n--;)
    {
      if (_propertyVector[n].Id() == property)
      {
        return n;
      }
    }

    return null;
  }

  Maybe<uint32> MutableStyleProperties::FindCustomPropertyIndex(CSSOMStringView propertyName) const noexcept
  {
    for (auto n = size(); n--;)
    {
      auto &property = _propertyVector[n];
      if (property.Id() == PropertyId::Custom)
      {
        // We found a custom property. See if the name matches.
        if (Downcast<CustomPropertyValue>(property.Value()).Name().View() == propertyName)
        {
          return n;
        }
      }
    }

    return null;
  }

  Property *MutableStyleProperties::FindCSSPropertyWithId(PropertyId property) noexcept
  {
    auto foundPropertyIndex = FindPropertyIndex(property);
    if (!foundPropertyIndex)
    {
      return nullptr;
    }

    return &_propertyVector[*foundPropertyIndex];
  }

  Property *MutableStyleProperties::FindCustomCSSPropertyWithName(CSSOMStringView propertyName) noexcept
  {
    auto foundPropertyIndex = FindCustomPropertyIndex(propertyName);
    if (!foundPropertyIndex)
    {
      return nullptr;
    }

    return &_propertyVector[*foundPropertyIndex];
  }
}
