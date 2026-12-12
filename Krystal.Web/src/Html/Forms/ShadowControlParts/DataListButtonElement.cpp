/*
 * Copyright (C) 2018 Apple Inc. All rights reserved.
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

#include "Krystal.Web/Html/Forms/ShadowControlParts/DataListButtonElement.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+SettersInlines.hpp"
#include "Krystal.Web/Css/Resolution/ResolvedStyle.hpp"
#include "Krystal.Web/Css/Selectors/UserAgentParts.hpp"
#include "Krystal.Web/Dom/Traversal/TreeTraversal.hpp"
#include "Krystal.Web/Html/Elements/HTMLDataListElement.hpp"
#include "Krystal.Web/Html/Elements/HTMLInputElement.hpp"
#include "Krystal.Web/Input/PointerEvents/MouseEvent.hpp"

namespace krys::web::html
{
  DataListButtonElement::DataListButtonElement(Document &document, DataListButtonOwner &owner) noexcept
      : HTMLDivElement(document, dom::NodeFlag::HasCustomStyleResolveCallbacks), _owner(&owner)
  {
  }

  Ref<DataListButtonElement> DataListButtonElement::Create(Document &document,
                                                           DataListButtonOwner &owner) noexcept
  {
    auto element = CreateRef<DataListButtonElement>(document, owner);
    element->SetUserAgentPart(css::user_agent_parts::WebkitListButton());
    return element;
  }

  void DataListButtonElement::DefaultEventHandler(Event &event) noexcept
  {
    if (!Is<MouseEvent>(event))
    {
      if (!event.DefaultHandled())
      {
        HTMLDivElement::DefaultEventHandler(event);
      }
      return;
    }

    if (pointer_events::IsAnyClick(event))
    {
      if (_owner)
      {
        _owner->DataListButtonElementWasClicked();
      }
      event.SetDefaultHandled();
    }

    if (!event.DefaultHandled())
    {
      HTMLDivElement::DefaultEventHandler(event);
    }
  }

  Maybe<css::UnadjustedStyle>
    DataListButtonElement::ResolveCustomStyle(const css::StyleResolutionContext &resolutionContext,
                                              const css::ComputedStyle *) noexcept
  {
    auto elementStyle = ResolveStyle(resolutionContext);
    auto *input = DynamicDowncast<HTMLInputElement>(dom::TreeTraversal::ShadowHost(*this));
    if (!input || !input->List())
    {
      elementStyle.Style->SetDisplay(css::computed::Display::None);
    }
    return elementStyle;
  }

  bool DataListButtonElement::IsDisabledFormControl() const noexcept
  {
    auto *host = dom::TreeTraversal::ShadowHost(*this);
    return host && host->IsDisabledFormControl();
  }
}
