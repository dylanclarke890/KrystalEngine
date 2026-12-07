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
#include "Krystal.Web/Css/Modules/Content/Specified/Content.hpp"
#include "Krystal.Web/Css/Modules/Images/Specified/Image.hpp"
#include "Krystal.Web/Dom/Nodes/Element.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"

namespace krys::web::style
{
  // MARK: - Conversion

  css::computed::Content
    CSSValueConversion<css::computed::Content>::operator()(BuilderState &state,
                                                           const css::Value &value) noexcept
  {
    using Computed = css::computed::Content;
    const auto *typed = RequiredDowncast<css::TypedValue<css::specified::Content>>(state, value);
    if (!typed)
    {
      return css::keywords::Normal {};
    }

    // FIXME: Replace with support for CSS Values 5 attr() substitution function.
    auto attributeText = [&](const css::specified::AttrFunction &attr) -> CSSOMString
    {
      if (!state.Style().GetPseudoElementType())
      {
        state.Style().SetHasAttrContent();
      }
      else
      {
        const_cast<RenderStyle &>(state.ParentStyle()).SetHasAttrContent();
      }

      const auto &name = get<0>(attr.Parameters).Value;
      const auto *element = state.GetElement();
      auto attributeValue = element ? element->GetAttributeNS(null, name) : std::nullopt;

      // Register the fact that the attribute value affects the style.
      state.RegisterContentAttribute(name);

      if (!attributeValue)
      {
        return get<1>(attr.Parameters).value_or(CSSOMString {});
      }
      return *attributeValue;
    };

    auto computedStyle = [](const Maybe<css::CustomIdentifier> &style)
    {
      return css::computed::CounterStyle {
        style ? *style : css::CustomIdentifier {CSSOMStringAtom {css::ToString(css::ValueId::Decimal)}}};
    };

    auto computedItem = [&](const css::specified::ContentItem &item) -> Computed::ListItem
    {
      return krys::SwitchOn(
        item, [](const CSSOMString &string) -> Computed::ListItem { return Computed::Text {string}; },
        [&](const css::specified::AttrFunction &attr) -> Computed::ListItem
        { return Computed::Text {attributeText(attr)}; },
        [&](const css::specified::Image &specifiedImage) -> Computed::ListItem
        {
          if (auto image = state.CreateStyleImage(specifiedImage))
          {
            return Computed::Image {css::computed::ImageWrapper {Ref<StyleImage> {krys::move(image)}}};
          }
          state.SetCurrentPropertyInvalidAtComputedValueTime();
          return Computed::Text {CSSOMString {}};
        },
        [&](const css::specified::CounterFunction &counter) -> Computed::ListItem
        {
          return Computed::Counter {get<0>(counter.Parameters).Value, null,
                                    computedStyle(get<1>(counter.Parameters))};
        },
        [&](const css::specified::CountersFunction &counters) -> Computed::ListItem
        {
          return Computed::Counter {get<0>(counters.Parameters).Value, get<1>(counters.Parameters),
                                    computedStyle(get<2>(counters.Parameters))};
        },
        [](css::keywords::OpenQuote) -> Computed::ListItem { return Computed::Quote {QuoteType::OpenQuote}; },
        [](css::keywords::CloseQuote) -> Computed::ListItem
        { return Computed::Quote {QuoteType::CloseQuote}; },
        [](css::keywords::NoOpenQuote) -> Computed::ListItem
        { return Computed::Quote {QuoteType::NoOpenQuote}; },
        [](css::keywords::NoCloseQuote) -> Computed::ListItem
        { return Computed::Quote {QuoteType::NoCloseQuote}; });
    };

    return krys::SwitchOn(
      typed->Get().Value, [](css::keywords::Normal keyword) -> Computed { return keyword; },
      [](css::keywords::None keyword) -> Computed { return keyword; },
      [&](const css::specified::ContentList &content) -> Computed
      {
        Computed::ListType items(std::from_range, content.Items | std::views::transform(computedItem));
        Maybe<CSSOMString> altText;
        if (content.AltText)
        {
          altText.emplace();
          for (const auto &item : *content.AltText)
          {
            krys::SwitchOn(
              item, [&](const CSSOMString &string) { *altText += string; },
              [&](const css::specified::AttrFunction &attr) { *altText += attributeText(attr); });
          }
        }
        return Computed::Data {krys::move(items), krys::move(altText)};
      });
  }
}
