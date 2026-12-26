/*
 * Copyright (C) 2010 Google Inc. All rights reserved.
 * Copyright (C) 2015-2025 Apple Inc. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are
 * met:
 *
 *     * Redistributions of source code must retain the above copyright
 * notice, this list of conditions and the following disclaimer.
 *     * Redistributions in binary form must reproduce the above
 * copyright notice, this list of conditions and the following disclaimer
 * in the documentation and/or other materials provided with the
 * distribution.
 *     * Neither the name of Google Inc. nor the names of its
 * contributors may be used to endorse or promote products derived from
 * this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
 * A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
 * OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 * SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
 * LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
 * DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/HTML/Forms/InputTypes/ColorInputType.hpp"
#include "Krystal.Colour/ColourSerialisation.hpp"
#include "Krystal.Web/Accessibility/AXObjectCache.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Color/ColorParsingInlines.hpp"
#include "Krystal.Web/CSS/Color/PlatformColorResolutionState.hpp"
#include "Krystal.Web/CSS/Resolution/Invalidation/PseudoClassChangeInvalidation.hpp"
#include "Krystal.Web/CSS/Selectors/UserAgentParts.hpp"
#include "Krystal.Web/CSS/Syntax/ParserContext.hpp"
#include "Krystal.Web/DOM/Events/Event.hpp"
#include "Krystal.Web/DOM/Events/ScopedEventQueue.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/ShadowRoot.hpp"
#include "Krystal.Web/Editing/RenderedContent.hpp"
#include "Krystal.Web/HTML/Elements/HTMLDataListElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLDivElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLInputElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLOptionElement.hpp"
#include "Krystal.Web/Page/Clients/WebClient.hpp"
#include "Krystal.Web/Page/Frame.hpp"
#include "Krystal.Web/Page/FrameView.hpp"
#include "Krystal.Web/Painting/FormControls/RenderTheme.hpp"
#include "Krystal.Web/Rendering/RenderElement.hpp"

namespace krys::web::html
{
  namespace
  {
    // https://html.spec.whatwg.org/multipage/input.html#update-a-color-well-control-color
    // 3. Let color be the result of parsing value.
    // (As a CSS <color>, with currentcolor as black, as WebKit does.)
    KRYS_NODISCARD Maybe<Colour> ParseColorValue(DOMStringView string, const HTMLInputElement &input) noexcept
    {
      using namespace css::parse_property;
      auto context = input.NodeDocument().CssParserContext();
      context.Mode = css::ParserMode::HTMLStandard;
      auto color = ParseColorRawSimple(string, context);
      if (color.IsValid())
      {
        return color;
      }

      ColorParsingOptions options;
      css::PlatformColorResolutionState state {.ResolvedCurrentColor = Colour::black};
      color = ParseColorRawGeneral(string, context, options, state);
      if (color.IsValid())
      {
        return color;
      }
      return null;
    }

    // https://html.spec.whatwg.org/multipage/input.html#serialize-a-color-well-control-color
    KRYS_NODISCARD DOMString SerializeColorValue(Colour color, const HTMLInputElement &element) noexcept
    {
      // 1. Assert: element is an input element whose type attribute is in the Color state.
      // 2. Let htmlCompatible be false.
      // 3. If element's alpha attribute is not specified, then set color's alpha component to be fully
      // opaque.
      bool alpha = element.Alpha();
      if (!alpha)
      {
        color = color.OpaqueColour();
      }

      // 4. If element's colorspace attribute is in the Limited sRGB state:
      if (element.ColourSpace() == u8"limited-srgb")
      {
        // 4a. Set color to color converted to the 'srgb' color space.
        // 4b. Round each of color's components so they are in the range 0 to 255, inclusive. Components are
        //     to be rounded towards +∞.
        // (Rounded to the nearest, as WebKit does.)
        auto rgba = color.ToColourTypeLossy<SRGBA<uint8>>();
        // 4c. If element's alpha attribute is not specified, then set htmlCompatible to true.
        // 4d. Otherwise, set color to color converted using the 'color()' function.
        color =
          alpha ? Colour(rgba, ColourFlag::UseColorFunctionSerialisation) : Colour(ResolvedColour(rgba));
      }
      // 5. Otherwise:
      else
      {
        // 5a. Assert: element's colorspace attribute is in the Display P3 state.
        krys_debug_assert(element.ColourSpace() == u8"display-p3");
        // 5b. Set color to color converted to the 'display-p3' color space.
        color = ResolvedColour(color.ToColourTypeLossy<ExtendedDisplayP3<float>>());
      }

      // 6. Return the result of serializing color. If htmlCompatible is true, then do so with HTML-compatible
      //    serialization requested.
      // (An opaque sRGB colour serialises as # and six lowercase hexadecimal digits.)
      return DOMString(SerialisationForHtml(color));
    }
  }

  ColorInputType::~ColorInputType() noexcept
  {
    EndColorChooser();
  }

  bool ColorInputType::IsPresentingAttachedView() const noexcept
  {
    return !!_chooser;
  }

  bool ColorInputType::SupportsRequired() const noexcept
  {
    return false;
  }

  Maybe<DOMString> ColorInputType::FallbackValue() const noexcept
  {
    krys_debug_assert(Element());
    return SerializeColorValue(Colour::black, *Element());
  }

  DOMString ColorInputType::SanitizeValue(DOMStringView proposedValue) const noexcept
  {
    // https://html.spec.whatwg.org/multipage/input.html#update-a-color-well-control-color
    krys_debug_assert(Element());
    auto color = ParseColorValue(proposedValue, *Element());

    // 4. If color is failure, then set color to opaque black.
    if (!color)
    {
      return *FallbackValue();
    }

    // 5. Set element's value to the result of serializing a color well control color given element and color.
    return SerializeColorValue(*color, *Element());
  }

  Colour ColorInputType::ValueAsColor() const noexcept
  {
    krys_debug_assert(Element());
    auto color = ParseColorValue(Element()->Value(), *Element());
    krys_debug_assert(!!color);
    if (!color)
    {
      return Colour::black;
    }
    return *color;
  }

  void ColorInputType::CreateShadowSubtree() noexcept
  {
    krys_debug_assert(NeedsShadowSubtree());
    krys_debug_assert(Element());
    krys_debug_assert(Element()->UserAgentShadowRoot());

    auto &document = Element()->NodeDocument();
    auto wrapperElement = CreateRef<HTMLDivElement>(document);
    auto colorSwatch = CreateRef<HTMLDivElement>(document);

    auto &shadowRoot = *Element()->UserAgentShadowRoot();
    (void)shadowRoot.AppendChild(*wrapperElement);

    (void)wrapperElement->AppendChild(*colorSwatch);
    wrapperElement->SetUserAgentPart(css::user_agent_parts::WebkitColorSwatchWrapper());
    colorSwatch->SetUserAgentPart(css::user_agent_parts::WebkitColorSwatch());

    RenderTheme::Singleton().CreateColorWellSwatchSubtree(*colorSwatch);

    UpdateColorSwatch();
  }

  void ColorInputType::SetValue(DOMStringView value, bool valueChanged, TextFieldEventBehavior eventBehavior,
                                TextControlSetValueSelection selection) noexcept
  {
    InputType::SetValue(value, valueChanged, eventBehavior, selection);

    if (!valueChanged)
    {
      return;
    }

    UpdateColorSwatch();
    if (RefPtr<ColorChooser> chooser = _chooser)
    {
      chooser->SetSelectedColor(ValueAsColor());
    }
  }

  void ColorInputType::AttributeChanged(const DOMStringAtom &name) noexcept
  {
    if (name == u8"value")
    {
      UpdateColorSwatch();
      if (auto *input = Element())
      {
        if (auto *cache = input->NodeDocument().ExistingAXObjectCache())
        {
          cache->ValueChanged(*input);
        }
      }
    }

    InputType::AttributeChanged(name);
  }

  void ColorInputType::HandleActivationBehavior(Event &event) noexcept
  {
    krys_debug_assert(Element());
    if (Element()->IsDisabledFormControl() || !RenderedStyleOf(*Element()))
    {
      return;
    }

    // Only for a user's click or key.
    if (!HasTransientActivation())
    {
      return;
    }

    ShowPicker();
    event.SetDefaultHandled();
  }

  void ColorInputType::ShowPicker() noexcept
  {
    if (auto *webClient = GetWebClient())
    {
      if (RefPtr<ColorChooser> chooser = _chooser)
      {
        chooser->ReattachColorChooser(ValueAsColor());
      }
      else
      {
        Maybe<css::PseudoClassChangeInvalidation> styleInvalidation;
        if (auto *element = Element())
        {
          if (auto *frame = element->NodeDocument().Frame())
          {
            frame->NotifyPopupOpeningObservers();
          }
          styleInvalidation.emplace(*element, css::SelectorPseudoClass::Open, true);
        }
        _chooser = webClient->CreateColorChooser(*this, ValueAsColor());
      }
    }
  }

  void ColorInputType::Detach() noexcept
  {
    EndColorChooser();
  }

  void ColorInputType::ElementDidBlur() noexcept
  {
    EndColorChooser();
  }

  void ColorInputType::DidChooseColor(const Colour &color) noexcept
  {
    auto *element = Element();
    if (!element || element->IsDisabledFormControl())
    {
      return;
    }

    Ref<HTMLInputElement> input = ShareRef(*element);
    auto serializedColor = SerializeColorValue(color, *input);
    if (serializedColor == input->Value())
    {
      return;
    }

    // input and change wait until the swatch shows the new value.
    dom::EventQueueScope eventQueue;
    input->SetValueFromRenderer(serializedColor);
    UpdateColorSwatch();
    input->DispatchFormControlChangeEvent();
    if (auto *cache = input->NodeDocument().ExistingAXObjectCache())
    {
      cache->ValueChanged(*input);
    }
  }

  void ColorInputType::DidEndChooser() noexcept
  {
    {
      Maybe<css::PseudoClassChangeInvalidation> styleInvalidation;
      if (auto *element = Element())
      {
        styleInvalidation.emplace(*element, css::SelectorPseudoClass::Open, false);
      }
      _chooser = nullptr;
    }
    if (auto *element = Element())
    {
      if (auto *renderer = element->Renderer())
      {
        renderer->Repaint();
      }
    }
  }

  void ColorInputType::EndColorChooser() noexcept
  {
    if (RefPtr<ColorChooser> chooser = _chooser)
    {
      chooser->EndChooser();
    }
  }

  void ColorInputType::UpdateColorSwatch() noexcept
  {
    auto *colorSwatch = ShadowColorSwatch();
    if (!colorSwatch)
    {
      return;
    }

    RenderTheme::Singleton().SetColorWellSwatchBackground(*colorSwatch, ValueAsColor());
  }

  HTMLElement *ColorInputType::ShadowColorSwatch() const noexcept
  {
    krys_debug_assert(Element());
    auto *shadow = Element()->UserAgentShadowRoot();
    if (!shadow)
    {
      return nullptr;
    }

    auto *wrapper = shadow->FirstChild();
    return wrapper ? DynamicDowncast<HTMLElement>(wrapper->FirstChild()) : nullptr;
  }

  RectI ColorInputType::ElementRectRelativeToRootView() const noexcept
  {
    krys_debug_assert(Element());
    auto &element = *Element();
    auto *view = element.NodeDocument().View();
    if (!RenderedStyleOf(element) || !view)
    {
      return RectI();
    }
    return view->ContentsToView(EnclosingRectI(RenderedBoundsInDocument(element)));
  }

  bool ColorInputType::IsElementRTL() const noexcept
  {
    krys_debug_assert(Element());
    const auto *style = RenderedStyleOf(*Element());
    return style && style->GetWritingMode().ComputedTextDirection() == text::TextDirection::RTL;
  }

  bool ColorInputType::SupportsAlpha() const noexcept
  {
    krys_debug_assert(Element());
    return Element()->Alpha();
  }

  List<Colour> ColorInputType::SuggestedColors() const noexcept
  {
    // The datalist's suggestions that are colours.
    List<Colour> suggestions;
    krys_debug_assert(Element());
    if (auto dataList = Element()->List())
    {
      for (auto &option : dataList->Suggestions())
      {
        if (auto color = ParseColorValue(option->Value(), *Element()))
        {
          suggestions.push_back(*color);
        }
      }
    }
    return suggestions;
  }
}
