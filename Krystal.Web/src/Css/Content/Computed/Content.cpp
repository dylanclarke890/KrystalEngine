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

#include "Krystal.Web/Css/Content/Computed/Content.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+SettersInlines.hpp"

#include "Krystal.Web/Css/Cascade/Builder/StyleBuilderState.hpp"
#include "Krystal.Web/Css/Content/Specified/Content.hpp"
#include "Krystal.Web/Css/Images/Specified/Image.hpp"

namespace krys::web::css::traits
{
  computed::Content ToComputed<computed::Content>::operator()(const specified::Content &value,
                                                              StyleBuilderState &state) noexcept
  {
    using Computed = computed::Content;

    // FIXME: Replace with support for CSS Values 5 attr() substitution function.
    auto attributeText = [&](const specified::AttrFunction &attr) -> CSSOMString
    {
      if (!state.Style().GetPseudoElementType())
      {
        state.Style().SetHasAttrContent();
      }
      else
      {
        const_cast<ComputedStyle &>(state.ParentStyle()).SetHasAttrContent();
      }

      const auto &name = attr.Parameters.Name.Value;
      const auto *element = state.GetElement();
      auto attributeValue = element ? element->GetAttributeNS(null, name) : null;

      // Register the fact that the attribute value affects the style.
      state.RegisterContentAttribute(name);

      if (!attributeValue)
      {
        return get<1>(attr.Parameters).value_or(CSSOMString {});
      }
      return *attributeValue;
    };

    auto computedStyle = [](const Maybe<CustomIdentifier> &style)
    {
      return computed::CounterStyle {style ? *style
                                           : CustomIdentifier {CSSOMStringAtom {ToString(ValueId::Decimal)}}};
    };

    auto computedItem = [&](const specified::ContentItem &item) -> Computed::ListItem
    {
      return krys::SwitchOn(
        item, [](const CSSOMString &string) -> Computed::ListItem { return Computed::Text {string}; },
        [&](const specified::AttrFunction &attr) -> Computed::ListItem
        { return Computed::Text {attributeText(attr)}; },
        [&](const specified::Image &specifiedImage) -> Computed::ListItem
        {
          if (auto image = state.CreateStyleImage(specifiedImage))
          {
            return Computed::Image {computed::ImageWrapper {Ref<StyleImage> {krys::move(image)}}};
          }
          state.SetCurrentPropertyInvalidAtComputedValueTime();
          return Computed::Text {CSSOMString {}};
        },
        [&](const specified::CounterFunction &counter) -> Computed::ListItem
        {
          return Computed::Counter {get<0>(counter.Parameters).Value, null,
                                    computedStyle(get<1>(counter.Parameters))};
        },
        [&](const specified::CountersFunction &counters) -> Computed::ListItem
        {
          return Computed::Counter {get<0>(counters.Parameters).Value, get<1>(counters.Parameters),
                                    computedStyle(get<2>(counters.Parameters))};
        },
        [](keywords::OpenQuote) -> Computed::ListItem
        { return Computed::Quote {css::computed::QuoteType::OpenQuote}; },
        [](keywords::CloseQuote) -> Computed::ListItem
        { return Computed::Quote {css::computed::QuoteType::CloseQuote}; },
        [](keywords::NoOpenQuote) -> Computed::ListItem
        { return Computed::Quote {css::computed::QuoteType::NoOpenQuote}; },
        [](keywords::NoCloseQuote) -> Computed::ListItem
        { return Computed::Quote {css::computed::QuoteType::NoCloseQuote}; });
    };

    return krys::SwitchOn(
      value.Value, [](keywords::Normal keyword) -> Computed { return keyword; },
      [](keywords::None keyword) -> Computed { return keyword; },
      [&](const specified::ContentList &content) -> Computed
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
              [&](const specified::AttrFunction &attr) { *altText += attributeText(attr); });
          }
        }
        return Computed::Data {krys::move(items), krys::move(altText)};
      });
  }
}
