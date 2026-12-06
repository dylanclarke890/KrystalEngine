/*
 * Copyright (C) 2025 Samuel Weinig <sam@webkit.org>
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

#include "Krystal.Web/Css/Modules/Content/Computed/Content.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+SettersInlines.hpp"

#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/Images/Specified/Image.hpp"
#include "Krystal.Web/Css/Values/AttrValue.hpp"
#include "Krystal.Web/Css/Values/CounterValue.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValue.hpp"
#include "Krystal.Web/Css/Values/ValueList.hpp"
#include "Krystal.Web/Css/Values/ValuePair.hpp"
#include "Krystal.Web/Dom/Nodes/Element.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"

namespace krys::web::style
{
  // MARK: - Conversion

  css::computed::Content
    CSSValueConversion<css::computed::Content>::operator()(BuilderState &state,
                                                           const css::Value &value) noexcept
  {
    if (const auto *primitiveValue = DynamicDowncast<css::PrimitiveValue>(value))
    {
      switch (primitiveValue->ValueId())
      {
        case css::ValueId::Normal: return css::keywords::Normal {};
        case css::ValueId::None:   return css::keywords::None {};
        default:                   break;
      }

      state.SetCurrentPropertyInvalidAtComputedValueTime();
      return css::keywords::Normal {};
    }

    const auto *contentListAltTextPair = DynamicDowncast<css::ValuePair>(value);
    const auto *contentList = RequiredDowncast<css::ValueList>(
      state, contentListAltTextPair ? contentListAltTextPair->First() : value);
    if (!contentList)
    {
      return css::keywords::Normal {};
    }

    // FIXME: Replace with support for CSS Values 5 attr() substitution function.
    auto processAttrContent = [&](const css::AttrValue &attrValue) -> CSSOMString
    {
      if (!state.Style().GetPseudoElementType())
      {
        state.Style().SetHasAttrContent();
      }
      else
      {
        const_cast<RenderStyle &>(state.ParentStyle()).SetHasAttrContent();
      }

      CSSOMStringAtom attributeLocalName {attrValue.AttributeName()};
      const auto *element = state.GetElement();
      auto attributeValue = element ? element->GetAttributeNS(null, attributeLocalName) : std::nullopt;

      // Register the fact that the attribute value affects the style.
      state.RegisterContentAttribute(attributeLocalName);

      if (!attributeValue)
      {
        const auto *fallback = DynamicDowncast<css::PrimitiveValue>(attrValue.Fallback());
        return fallback && fallback->IsString() ? fallback->StringValue() : CSSOMString {};
      }
      return *attributeValue;
    };

    auto computeContentList = [&]() -> css::computed::Content::ListType
    {
      return css::computed::Content::ListType(
        std::from_range,
        *contentList
          | std::views::transform(
            [&](const css::Value &item) -> css::computed::Content::ListItem
            {
              if (css::specified::IsImage(item))
              {
                if (auto image = state.CreateStyleImage(item))
                {
                  return css::computed::Content::Image {
                    css::computed::ImageWrapper {Ref<StyleImage> {krys::move(image)}}};
                }
                state.SetCurrentPropertyInvalidAtComputedValueTime();
                return css::computed::Content::Text {CSSOMString {}};
              }
              if (const auto *attr = DynamicDowncast<css::AttrValue>(item))
              {
                return css::computed::Content::Text {processAttrContent(*attr)};
              }
              if (const auto *primitive = DynamicDowncast<css::PrimitiveValue>(item))
              {
                switch (primitive->ValueId())
                {
                  case css::ValueId::OpenQuote:  return css::computed::Content::Quote {QuoteType::OpenQuote};
                  case css::ValueId::CloseQuote: return css::computed::Content::Quote {QuoteType::CloseQuote};
                  case css::ValueId::NoOpenQuote:
                    return css::computed::Content::Quote {QuoteType::NoOpenQuote};
                  case css::ValueId::NoCloseQuote:
                    return css::computed::Content::Quote {QuoteType::NoCloseQuote};
                  default: break;
                }
                if (primitive->IsString())
                {
                  return css::computed::Content::Text {primitive->StringValue()};
                }
                state.SetCurrentPropertyInvalidAtComputedValueTime();
                return css::computed::Content::Text {CSSOMString {}};
              }
              if (const auto *counter = DynamicDowncast<css::CounterValue>(item))
              {
                return css::computed::Content::Counter {
                  counter->Identifier(), counter->Separator(),
                  ConvertCSSValueToStyle<css::computed::CounterStyle>(state, *counter->CounterStyle())};
              }
              state.SetCurrentPropertyInvalidAtComputedValueTime();
              return css::computed::Content::Text {CSSOMString {}};
            }));
    };

    auto computeAltText = [&]() -> Maybe<CSSOMString>
    {
      if (!contentListAltTextPair)
      {
        return {};
      }

      auto *altTextList = RequiredDowncast<css::ValueList>(state, contentListAltTextPair->Second());
      if (!altTextList)
      {
        return {};
      }

      CSSOMString altText;
      for (const auto &item : *altTextList)
      {
        if (const auto *attr = DynamicDowncast<css::AttrValue>(item))
        {
          altText += processAttrContent(*attr);
        }
        else if (const auto *string = DynamicDowncast<css::PrimitiveValue>(item);
                 string && string->IsString())
        {
          altText += string->StringValue();
        }
      }
      return altText;
    };

    return css::computed::Content::Data {computeContentList(), computeAltText()};
  }

  Ref<css::Value> CSSValueCreation<css::computed::Content::Counter>::operator()(
    css::ValuePool &pool, const RenderStyle &style, const css::computed::Content::Counter &value) noexcept
  {
    return css::CounterValue::Create(value.Identifier, value.Separator,
                                     CreateCSSValue(pool, style, value.Style));
  }
}
