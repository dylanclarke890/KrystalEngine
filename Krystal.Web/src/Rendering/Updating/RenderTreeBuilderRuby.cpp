/*
 * Copyright (C) 20170-2024 Apple Inc. All rights reserved.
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

#include "Krystal.Web/Rendering/Updating/RenderTreeBuilderRuby.hpp"
#include "Krystal.Web/BoxLayout/Tree/AnonymousStyle.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+SettersInlines.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/Rendering/RenderBlock.hpp"
#include "Krystal.Web/Rendering/RenderInline.hpp"
#include "Krystal.Web/Rendering/Updating/RenderTreeBuilderInline.hpp"

namespace krys::web
{
  RenderTreeBuilder::Ruby::Ruby(RenderTreeBuilder &builder) noexcept : _builder(builder)
  {
  }

  css::ComputedStyle CreateAnonymousStyleForRuby(const css::ComputedStyle &parentStyle,
                                                 css::computed::Display display) noexcept
  {
    krys_debug_assert(display == css::computed::Display::Ruby || display == css::computed::Display::RubyBase);

    auto style = CreateAnonymousStyleWithDisplay(parentStyle, display);
    style.SetUnicodeBidi(css::computed::UnicodeBidi::Isolate);
    if (display == css::computed::Display::RubyBase)
    {
      style.SetTextWrapMode(css::computed::TextWrapMode::NoWrap);
    }
    return style;
  }

  namespace
  {
    KRYS_NODISCARD RenderPtr<RenderElement>
      CreateAnonymousRendererForRuby(RenderElement &parent, css::computed::Display display) noexcept
    {
      auto style = CreateAnonymousStyleForRuby(parent.Style(), display);
      auto ruby =
        CreateRenderer<RenderInline>(RenderObject::Type::Inline, parent.GetDocument(), krys::move(style));
      ruby->InitializeStyle();
      return ruby;
    }
  }

  RenderElement &RenderTreeBuilder::Ruby::FindOrCreateParentForStyleBasedRubyChild(
    RenderElement &parent, const RenderObject &child, RenderObject *&beforeChild) noexcept
  {
    // There are no continuations, so the before child's ancestor is the parent.
    RenderElement *beforeChildAncestor = &parent;

    if (!child.IsRenderText() && child.Style().Display() == css::computed::Display::Ruby
        && beforeChildAncestor->Style().Display() == css::computed::Display::RubyBlock)
    {
      return *beforeChildAncestor;
    }

    if (beforeChildAncestor->Style().Display() == css::computed::Display::RubyBlock)
    {
      // See if we have an anonymous ruby box already.
      for (auto *first = beforeChildAncestor->FirstChild(); first; first = first->FirstChildSlow())
      {
        if (!first->IsAnonymous())
        {
          // <ruby blockified><ruby> is valid and still requires construction of an anonymous inline ruby box.
          krys_debug_assert(first->Style().Display() == css::computed::Display::Ruby);
          break;
        }
        if (first->Style().Display() == css::computed::Display::Ruby)
        {
          return Downcast<RenderElement>(*first);
        }
      }
    }

    if (beforeChildAncestor->Style().Display() != css::computed::Display::Ruby)
    {
      auto rubyContainer = CreateAnonymousRendererForRuby(*beforeChildAncestor, css::computed::Display::Ruby);
      auto *newParent = rubyContainer.get();
      _builder.Attach(parent, krys::move(rubyContainer), beforeChild);
      beforeChild = nullptr;
      return *newParent;
    }

    if (!child.IsRenderText()
        && (child.Style().Display() == css::computed::Display::RubyBase
            || child.Style().Display() == css::computed::Display::RubyAnnotation))
    {
      return *beforeChildAncestor;
    }

    if (beforeChild && beforeChild->Parent()->Style().Display() == css::computed::Display::RubyBase)
    {
      return *beforeChild->Parent();
    }

    auto *previous = beforeChild ? beforeChild->PreviousSibling() : beforeChildAncestor->LastChild();
    if (previous && previous->Style().Display() == css::computed::Display::RubyBase)
    {
      beforeChild = nullptr;
      return Downcast<RenderElement>(*previous);
    }

    auto rubyBase = CreateAnonymousRendererForRuby(*beforeChildAncestor, css::computed::Display::RubyBase);
    rubyBase->InitializeStyle();
    auto *newParent = rubyBase.get();
    _builder.InlineBuilder().Attach(Downcast<RenderInline>(parent), krys::move(rubyBase), beforeChild);
    beforeChild = nullptr;
    return *newParent;
  }

  void RenderTreeBuilder::Ruby::AttachForStyleBasedRuby(RenderElement &parent, RenderPtr<RenderObject> child,
                                                        RenderObject *beforeChild) noexcept
  {
    if (parent.Style().Display() == css::computed::Display::RubyBlock)
    {
      krys_debug_assert(child->Style().Display() == css::computed::Display::Ruby);
      _builder.AttachToRenderElementInternal(parent, krys::move(child), beforeChild);
      return;
    }
    krys_debug_assert(parent.Style().Display() == css::computed::Display::Ruby);
    krys_debug_assert(child->Style().Display() == css::computed::Display::RubyBase
                      || child->Style().Display() == css::computed::Display::RubyAnnotation);

    while (beforeChild && beforeChild->Parent() && beforeChild->Parent() != &parent)
    {
      beforeChild = beforeChild->Parent();
    }

    if (child->Style().Display() == css::computed::Display::RubyAnnotation)
    {
      // Create an empty anonymous base if it is missing.
      auto *previous = beforeChild ? beforeChild->PreviousSibling() : parent.LastChild();
      if (!previous || previous->Style().Display() != css::computed::Display::RubyBase)
      {
        auto rubyBase = CreateAnonymousRendererForRuby(parent, css::computed::Display::RubyBase);
        _builder.AttachToRenderElementInternal(parent, krys::move(rubyBase), beforeChild);
      }
    }
    _builder.AttachToRenderElementInternal(parent, krys::move(child), beforeChild);
  }
}
