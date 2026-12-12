/*
 * Copyright (C) 2012 Google Inc. All rights reserved.
 * Copyright (C) 2017 Apple Inc. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are
 * met:
 *
 *     * Redistributions of source code must retain the above copyright
 * notice, this list of conditions and the following disclaimer.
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

#include "Krystal.Web/Dom/Nodes/PseudoElement.hpp"
#include "Krystal.Core/Memory/NeverDestroyed.hpp"
#include "Krystal.Web/Animation/KeyframeEffectStack.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Css/Pseudo/PseudoElementType.hpp"
#include "Krystal.Web/Css/Resolution/Styleable.hpp"
#include "Krystal.Web/Dom/Nodes/Document.hpp"
#include "Krystal.Web/Rendering/Updating/RenderTreeUpdaterGeneratedContent.hpp"

namespace krys::web
{
  const QualifiedName &dom::PseudoElementTagName() noexcept
  {
    static NeverDestroyed<const QualifiedName> name {null, null, u8"<pseudo>"};
    return name;
  }

  PseudoElement::PseudoElement(Element &host, css::PseudoElementType pseudoElementType) noexcept
      : Element(host.NodeDocument(), dom::PseudoElementTagName(), dom::NodeFlag::IsPseudoElement),
        _hostElement(CreateWeakPtr(&host)), _pseudoElementType(pseudoElementType)
  {
    _nodeFlags.Add(dom::NodeFlag::IsConnected);
    krys_debug_assert(pseudoElementType == css::PseudoElementType::Before
                      || pseudoElementType == css::PseudoElementType::After);
  }

  PseudoElement::~PseudoElement() noexcept
  {
    krys_debug_assert(!_hostElement);
  }

  Ref<PseudoElement> PseudoElement::Create(Element &host, css::PseudoElementType pseudoElementType) noexcept
  {
    return CreateRef<PseudoElement>(host, pseudoElementType);
  }

  void PseudoElement::ClearHostElement() noexcept
  {
    css::Styleable::FromElement(*this).ElementWasRemoved();

    _hostElement = nullptr;
  }

  bool PseudoElement::RendererIsNeeded(const css::ComputedStyle &style) noexcept
  {
    if (PseudoElementRendererIsNeeded(&style))
    {
      return true;
    }

    if (RefPtr element = ShareRefPtr(_hostElement.get()))
    {
      if (auto *stack =
            element->GetKeyframeEffectStack(css::PseudoElementIdentifier {GetPseudoElementType()}))
      {
        return stack->RequiresPseudoElement();
      }
    }

    return false;
  }
}
