/*
 * Copyright (C) 2017-2024 Apple Inc. All rights reserved.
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

#include "Krystal.Web/Rendering/Updating/RenderTreeUpdaterGeneratedContent.hpp"
#include "Krystal.Web/Animation/KeyframeEffectStack.hpp"
#include "Krystal.Web/BoxLayout/Tree/AnonymousStyle.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+SettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/Inheritance.hpp"
#include "Krystal.Web/CSS/Pseudo/PseudoElementType.hpp"
#include "Krystal.Web/CSS/Resolution/Styleable.hpp"
#include "Krystal.Web/CSS/Resolution/StyleChange.hpp"
#include "Krystal.Web/CSS/Resolution/StyleUpdate.hpp"
#include "Krystal.Web/DOM/Nodes/PseudoElement.hpp"
#include "Krystal.Web/Rendering/GeneratedContent/RenderCounter.hpp"
#include "Krystal.Web/Rendering/GeneratedContent/RenderQuote.hpp"
#include "Krystal.Web/Rendering/Iterators/RenderDescendantIterator.hpp"
#include "Krystal.Web/Rendering/RenderBlockFlow.hpp"
#include "Krystal.Web/Rendering/RenderElement.hpp"
#include "Krystal.Web/Rendering/RenderPtr.hpp"
#include "Krystal.Web/Rendering/RenderTextFragment.hpp"
#include "Krystal.Web/Rendering/RenderView.hpp"
#include "Krystal.Web/Rendering/Replaced/RenderImage.hpp"
#include "Krystal.Web/Rendering/Updating/RenderTreeBuilder.hpp"

namespace krys::web
{
  RenderTreeUpdater::GeneratedContent::GeneratedContent(RenderTreeUpdater &updater) noexcept
      : _updater(updater)
  {
  }

  void RenderTreeUpdater::GeneratedContent::UpdateRemainingQuotes() noexcept
  {
    if (!_updater.GetRenderView().HasQuotesNeedingUpdate())
    {
      return;
    }
    UpdateQuotesUpTo(nullptr);
    _previousUpdatedQuote = nullptr;
    _updater.GetRenderView().SetHasQuotesNeedingUpdate(false);
  }

  void RenderTreeUpdater::GeneratedContent::UpdateQuotesUpTo(RenderQuote *lastQuote) noexcept
  {
    auto quoteRenderers = DescendantsOfType<RenderQuote>(_updater.GetRenderView());
    auto it = _previousUpdatedQuote ? ++quoteRenderers.at(*_previousUpdatedQuote) : quoteRenderers.begin();
    auto end = quoteRenderers.end();
    for (; it != end; ++it)
    {
      auto &quote = *it;
      // Quote character depends on quote depth so we chain the updates.
      quote.UpdateRenderer(*_updater._builder, _previousUpdatedQuote.get());
      _previousUpdatedQuote = CreateWeakPtr(&quote);
      if (&quote == lastQuote)
      {
        return;
      }
    }
    krys_debug_assert(!lastQuote);
  }

  void RenderTreeUpdater::GeneratedContent::UpdateCounters() noexcept
  {
    auto update = [&]
    {
      auto counters = _updater.GetRenderView().TakeCountersNeedingUpdate();
      for (auto &[address, counter] : counters)
      {
        if (counter)
        {
          counter->UpdateCounter();
        }
      }
    };
    // Update twice and hope it stabilizes.
    update();
    update();
  }

  static RenderPtr<RenderObject> CreateContentRenderer(const css::computed::Content::Text &value,
                                                       const Maybe<utf8_string> &altText, Document &document,
                                                       const css::ComputedStyle &) noexcept
  {
    if (value.Value.empty() && (!altText || altText->empty()))
    {
      return {};
    }

    auto contentRenderer = CreateRenderer<RenderTextFragment>(document, value.Value);
    contentRenderer->SetAltText(altText);
    return contentRenderer;
  }

  static RenderPtr<RenderObject> CreateContentRenderer(const css::computed::Content::Image &value,
                                                       const Maybe<utf8_string> &altText, Document &document,
                                                       const css::ComputedStyle &pseudoStyle) noexcept
  {
    auto contentRenderer =
      CreateRenderer<RenderImage>(RenderObject::Type::Image, document,
                                  CreateStyleInheritingFromPseudoStyle(pseudoStyle), value.Value.Value.get());
    contentRenderer->InitializeStyle();
    contentRenderer->SetAltText(altText.value_or(utf8_string {}));
    return contentRenderer;
  }

  static RenderPtr<RenderObject> CreateContentRenderer(const css::computed::Content::Counter &value,
                                                       const Maybe<utf8_string> &, Document &document,
                                                       const css::ComputedStyle &) noexcept
  {
    return CreateRenderer<RenderCounter>(document, value);
  }

  static RenderPtr<RenderObject> CreateContentRenderer(const css::computed::Content::Quote &value,
                                                       const Maybe<utf8_string> &, Document &document,
                                                       const css::ComputedStyle &pseudoStyle) noexcept
  {
    auto contentRenderer =
      CreateRenderer<RenderQuote>(document, CreateStyleInheritingFromPseudoStyle(pseudoStyle), value.Value);
    contentRenderer->InitializeStyle();
    return contentRenderer;
  }

  static KeyframeEffectStack *
    KeyframeEffectStackForPseudoElement(const Element &element,
                                        css::PseudoElementType pseudoElementType) noexcept
  {
    if (!element.MayHaveKeyframeEffects())
    {
      return nullptr;
    }

    return element.GetKeyframeEffectStack(css::PseudoElementIdentifier {pseudoElementType});
  }

  static bool NeedsPseudoElementForAnimation(const Element &element,
                                             css::PseudoElementType pseudoElementType) noexcept
  {
    auto *stack = KeyframeEffectStackForPseudoElement(element, pseudoElementType);
    if (!stack)
    {
      return false;
    }

    return stack->RequiresPseudoElement() || stack->ContainsProperty(css::PropertyId::Display);
  }

  void RenderTreeUpdater::GeneratedContent::CreateContentRenderers(RenderTreeBuilder &builder,
                                                                   RenderElement &pseudoRenderer,
                                                                   const css::ComputedStyle &style) noexcept
  {
    if (auto *contentData = style.Content().TryData())
    {
      const auto &altText = contentData->AltText;
      for (auto &contentItem : contentData->List)
      {
        krys::SwitchOn(contentItem,
                       [&](const auto &item)
                       {
                         if (auto child =
                               CreateContentRenderer(item, altText, pseudoRenderer.GetDocument(), style);
                             child && pseudoRenderer.IsChildAllowed(*child, style))
                         {
                           builder.Attach(pseudoRenderer, krys::move(child));
                         }
                       });
      }
    }
    // FIXME: Assert that without content, the pseudo-element is only here for animations that require it,
    // once scripts can create animations.
  }

  static void UpdateStyleForContentRenderers(RenderElement &pseudoRenderer,
                                             const css::ComputedStyle &style) noexcept
  {
    for (auto &contentRenderer : DescendantsOfType<RenderElement>(pseudoRenderer))
    {
      // We only manage the style for the generated content which must be images or text.
      if (!Is<RenderImage>(contentRenderer) && !Is<RenderQuote>(contentRenderer))
      {
        continue;
      }
      contentRenderer.SetStyle(CreateStyleInheritingFromPseudoStyle(style));
    }
  }

  void RenderTreeUpdater::GeneratedContent::UpdateBeforeOrAfterPseudoElement(
    Element &current, const css::ElementStyleUpdate &elementUpdate,
    css::PseudoElementType pseudoElementType) noexcept
  {
    krys_debug_assert(pseudoElementType == css::PseudoElementType::Before
                      || pseudoElementType == css::PseudoElementType::After);

    auto *pseudoElement = pseudoElementType == css::PseudoElementType::Before ? current.BeforePseudoElement()
                                                                              : current.AfterPseudoElement();

    if (auto *renderer = pseudoElement ? pseudoElement->Renderer() : nullptr)
    {
      _updater.GetRenderTreePosition().InvalidateNextSibling(*renderer);
    }

    auto *updateStyle =
      elementUpdate.Style ? elementUpdate.Style->GetCachedPseudoStyle({pseudoElementType}) : nullptr;

    // If we end up losing a previous pseudo because the style got removed we need to cancel any animations
    // that were on it so we do not end up thinking we need to keep the renderer around. We cannot completely
    // rely on NeedsPseudoElement because we may need to animate a box with display: none.
    if (!updateStyle)
    {
      css::Styleable {current, css::PseudoElementIdentifier {pseudoElementType}}
        .CancelStyleOriginatedAnimations();
    }

    krys_debug_assert(!Is<PseudoElement>(current));
    if (!NeedsPseudoElement(updateStyle) && !NeedsPseudoElementForAnimation(current, pseudoElementType))
    {
      if (pseudoElement)
      {
        if (pseudoElementType == css::PseudoElementType::Before)
        {
          RemoveBeforePseudoElement(current, *_updater._builder);
        }
        else
        {
          RemoveAfterPseudoElement(current, *_updater._builder);
        }
      }
      return;
    }

    if (!updateStyle)
    {
      return;
    }

    auto *existingStyle = pseudoElement ? pseudoElement->RenderOrDisplayContentsStyle() : nullptr;

    auto styleChanges = existingStyle ? css::DetermineChanges(*updateStyle, *existingStyle)
                                      : EnumSet<css::StyleChange> {css::StyleChange::Renderer};
    if (styleChanges.empty())
    {
      return;
    }

    pseudoElement = &current.EnsurePseudoElement(pseudoElementType);

    if (updateStyle->Display() == css::computed::Display::Contents)
    {
      // For display:contents we create an inline wrapper that inherits its
      // style from the display:contents style.
      auto contentsStyle = css::ComputedStyle::CreatePtr();
      contentsStyle->SetPseudoElementIdentifier(css::PseudoElementIdentifier {pseudoElementType});
      css::Inheritance::Inherit(*contentsStyle, *updateStyle);
      contentsStyle->CopyContentFrom(*updateStyle);
      contentsStyle->CopyPseudoElementsFrom(*updateStyle);

      css::ElementStyleUpdate contentsUpdate {krys::move(contentsStyle), styleChanges,
                                              elementUpdate.RecompositeLayer};
      _updater.UpdateElementRenderer(*pseudoElement, contentsUpdate);
      auto pseudoElementUpdateStyle = css::ComputedStyle::CloneIncludingPseudoElements(*updateStyle);
      pseudoElement->StoreDisplayContentsOrNoneStyle(
        CreateUnique<css::ComputedStyle>(krys::move(pseudoElementUpdateStyle)));
    }
    else
    {
      auto pseudoElementUpdateStyle = css::ComputedStyle::CloneIncludingPseudoElements(*updateStyle);
      css::ElementStyleUpdate pseudoElementUpdate {
        CreateUnique<css::ComputedStyle>(krys::move(pseudoElementUpdateStyle)), styleChanges,
        elementUpdate.RecompositeLayer};
      _updater.UpdateElementRenderer(*pseudoElement, pseudoElementUpdate);
      if (updateStyle->Display() == css::computed::Display::None)
      {
        auto displayNoneStyle = css::ComputedStyle::CloneIncludingPseudoElements(*updateStyle);
        pseudoElement->StoreDisplayContentsOrNoneStyle(
          CreateUnique<css::ComputedStyle>(krys::move(displayNoneStyle)));
      }
      else
      {
        pseudoElement->ClearDisplayContentsOrNoneStyle();
      }
    }

    auto *pseudoElementRenderer = pseudoElement->Renderer();
    if (!pseudoElementRenderer)
    {
      return;
    }

    if (styleChanges.contains(css::StyleChange::Renderer))
    {
      CreateContentRenderers(*_updater._builder, *pseudoElementRenderer, *updateStyle);
    }
    else
    {
      UpdateStyleForContentRenderers(*pseudoElementRenderer, *updateStyle);
    }

    if (_updater.GetRenderView().HasQuotesNeedingUpdate())
    {
      for (auto &child : DescendantsOfType<RenderQuote>(*pseudoElementRenderer))
      {
        UpdateQuotesUpTo(&child);
      }
    }
    _updater._builder->UpdateAfterDescendants(*pseudoElementRenderer);
  }

  void RenderTreeUpdater::GeneratedContent::UpdateBackdropRenderer(
    RenderElement &renderer, css::StyleDifferenceResult minimalStyleDifference) noexcept
  {
    auto destroyBackdropIfNeeded = [&renderer, this]
    {
      if (auto *backdropRenderer = renderer.BackdropRenderer())
      {
        _updater._builder->Destroy(*backdropRenderer);
      }
    };

    // Intentionally bail out early here to avoid computing the style.
    if (!renderer.GetElement() || !renderer.GetElement()->IsInTopLayer())
    {
      destroyBackdropIfNeeded();
      return;
    }

    const auto *style = renderer.GetCachedPseudoStyle({css::PseudoElementType::Backdrop}, &renderer.Style());
    if (!style || style->Display() == css::computed::Display::None)
    {
      destroyBackdropIfNeeded();
      return;
    }

    auto newStyle = css::ComputedStyle::Clone(*style);
    if (auto *backdropRenderer = renderer.BackdropRenderer())
    {
      backdropRenderer->SetStyle(krys::move(newStyle), minimalStyleDifference);
    }
    else
    {
      auto newBackdropRenderer = web::CreateRenderer<RenderBlockFlow>(
        RenderObject::Type::BlockFlow, renderer.GetDocument(), krys::move(newStyle));
      newBackdropRenderer->InitializeStyle();
      renderer.SetBackdropRenderer(*newBackdropRenderer.get());
      _updater._builder->Attach(renderer.View(), krys::move(newBackdropRenderer));
    }
  }

  bool RenderTreeUpdater::GeneratedContent::NeedsPseudoElement(const css::ComputedStyle *style) noexcept
  {
    if (!style)
    {
      return false;
    }
    if (!_updater.GetRenderTreePosition().Parent().CanHaveGeneratedChildren())
    {
      return false;
    }
    if (!PseudoElementRendererIsNeeded(style))
    {
      return false;
    }
    return true;
  }

  void RenderTreeUpdater::GeneratedContent::RemoveBeforePseudoElement(Element &element,
                                                                      RenderTreeBuilder &builder) noexcept
  {
    auto *pseudoElement = element.BeforePseudoElement();
    if (!pseudoElement)
    {
      return;
    }
    TearDownRenderers(*pseudoElement, TeardownType::Full, builder);
    element.ClearBeforePseudoElement();
  }

  void RenderTreeUpdater::GeneratedContent::RemoveAfterPseudoElement(Element &element,
                                                                     RenderTreeBuilder &builder) noexcept
  {
    auto *pseudoElement = element.AfterPseudoElement();
    if (!pseudoElement)
    {
      return;
    }
    TearDownRenderers(*pseudoElement, TeardownType::Full, builder);
    element.ClearAfterPseudoElement();
  }

  void RenderTreeUpdater::CreateContentRenderers(RenderTreeBuilder &builder, RenderElement &pseudoRenderer,
                                                 const css::ComputedStyle &style) noexcept
  {
    GeneratedContent::CreateContentRenderers(builder, pseudoRenderer, style);
  }

  bool PseudoElementRendererIsNeeded(const css::ComputedStyle *style) noexcept
  {
    return style && style->Display() != css::computed::Display::None && style->Content().IsData();
  }
}
