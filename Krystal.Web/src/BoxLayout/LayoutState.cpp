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

#include "Krystal.Web/BoxLayout/LayoutState.hpp"
#include "Krystal.Web/BoxLayout/Block/BlockFormattingState.hpp"
#include "Krystal.Web/BoxLayout/Inline/InlineContentCache.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutInitialContainingBlock.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"

namespace krys::web::layout
{
  LayoutState::LayoutState(const Document &document, const ElementBox &rootContainer, Type type,
                           FormattingContextLayoutFunction &&formattingContextLayoutFunction,
                           FormattingContextLogicalWidthFunction &&formattingContextLogicalWidthFunction,
                           FormattingContextLogicalHeightFunction &&formattingContextLogicalHeightFunction,
                           FormattingContextLayoutForBlockInInlineFunction
                             &&formattingContextLayoutForBlockInInlineFunction) noexcept
      : _type(type), _rootContainer(ShareCheckedRef(rootContainer)),
        _formattingContextLayoutFunction(krys::move(formattingContextLayoutFunction)),
        _formattingContextLogicalWidthFunction(krys::move(formattingContextLogicalWidthFunction)),
        _formattingContextLogicalHeightFunction(krys::move(formattingContextLogicalHeightFunction)),
        _formattingContextLayoutForBlockInInlineFunction(
          krys::move(formattingContextLayoutForBlockInInlineFunction))
  {
    // It makes absolutely no sense to construct a dedicated layout state for a non-formatting context root
    // (layout would be a no-op).
    krys_debug_assert(Root().EstablishesFormattingContext());
    UpdateQuirksMode(document);
  }

  LayoutState::~LayoutState() noexcept = default;

  void LayoutState::UpdateQuirksMode(const Document &document) noexcept
  {
    auto quirksMode = [&]
    {
      if (document.InLimitedQuirksMode())
      {
        return LayoutState::QuirksMode::Limited;
      }
      if (document.InQuirksMode())
      {
        return LayoutState::QuirksMode::Yes;
      }
      return LayoutState::QuirksMode::No;
    };
    SetQuirksMode(quirksMode());
  }

  BoxGeometry &LayoutState::GeometryForRootBox() noexcept
  {
    return EnsureGeometryForBox(Root());
  }

  BoxGeometry &LayoutState::EnsureGeometryForBoxSlow(const Box &layoutBox) noexcept
  {
    if (_type == Type::Primary) KRYS_LIKELY
    {
#if KRYS_DEBUG
      krys_debug_assert(!layoutBox._hasGeometryForPrimaryLayoutState);
      krys_debug_assert(!layoutBox._primaryLayoutState);
      layoutBox._primaryLayoutState = CreateWeakPtr(this);
#endif
      if (layoutBox._cachedGeometryForPrimaryLayoutState)
      {
        *layoutBox._cachedGeometryForPrimaryLayoutState = BoxGeometry {};
      }
      else
      {
        layoutBox._cachedGeometryForPrimaryLayoutState = CreateUnique<BoxGeometry>();
      }
      layoutBox._hasGeometryForPrimaryLayoutState = true;
      return *layoutBox._cachedGeometryForPrimaryLayoutState;
    }

    auto &boxGeometry = _layoutBoxToBoxGeometry[&layoutBox];
    if (!boxGeometry)
    {
      boxGeometry = CreateUnique<BoxGeometry>();
    }
    return *boxGeometry;
  }

  BoxGeometry *LayoutState::FirstLineGeometryForBox(const Box &inlineBox) const noexcept
  {
    if (_firstLineGeometries.empty()) KRYS_LIKELY
    {
      return nullptr;
    }
    auto it = _firstLineGeometries.find(&inlineBox);
    return it != _firstLineGeometries.end() ? it->second.get() : nullptr;
  }

  void LayoutState::SetFirstLineGeometryForBox(const Box &inlineBox,
                                               UniquePtr<BoxGeometry> &&geometry) noexcept
  {
    if (geometry)
    {
      _firstLineGeometries.insert_or_assign(&inlineBox, krys::move(geometry));
    }
    else if (!_firstLineGeometries.empty())
    {
      _firstLineGeometries.erase(&inlineBox);
    }
  }

  bool LayoutState::HasFormattingState(const ElementBox &formattingContextRoot) const noexcept
  {
    krys_debug_assert(formattingContextRoot.EstablishesFormattingContext());
    return _blockFormattingStates.contains(&formattingContextRoot);
  }

  FormattingState &
    LayoutState::FormattingStateForFormattingContext(const ElementBox &formattingContextRoot) const noexcept
  {
    krys_debug_assert(formattingContextRoot.EstablishesFormattingContext());

    if (formattingContextRoot.EstablishesBlockFormattingContext())
    {
      return FormattingStateForBlockFormattingContext(formattingContextRoot);
    }

    // FIXME: The table formatting state, once there's a table formatting context.
    krys_unreachable();
  }

  BlockFormattingState &LayoutState::FormattingStateForBlockFormattingContext(
    const ElementBox &blockFormattingContextRoot) const noexcept
  {
    krys_debug_assert(blockFormattingContextRoot.EstablishesBlockFormattingContext());
    return *_blockFormattingStates.at(&blockFormattingContextRoot);
  }

  InlineContentCache &LayoutState::GetInlineContentCache(const ElementBox &formattingContextRoot) noexcept
  {
    krys_debug_assert(formattingContextRoot.EstablishesInlineFormattingContext());
    if (_type == Type::Primary) KRYS_LIKELY
    {
      return formattingContextRoot.EnsureInlineContent();
    }
    if (_boxesWithInlineContent)
    {
      auto &content = formattingContextRoot.EnsureInlineContent();
      if (_boxesWithInlineContent->insert(&formattingContextRoot).second)
      {
        // Its text is as wide as it was, but how wide all of it is can depend on what's around it.
        content.ResetMinimumMaximumContentSizes();
      }
      return content;
    }
    auto &inlineContentCache = _inlineContentCaches[&formattingContextRoot];
    if (!inlineContentCache)
    {
      inlineContentCache = CreateUnique<InlineContentCache>();
    }
    return *inlineContentCache;
  }

  BlockFormattingState &
    LayoutState::EnsureBlockFormattingState(const ElementBox &formattingContextRoot) noexcept
  {
    krys_debug_assert(formattingContextRoot.EstablishesBlockFormattingContext());

    auto &formattingState = _blockFormattingStates[&formattingContextRoot];
    if (!formattingState)
    {
      formattingState = CreateUnique<BlockFormattingState>(*this, formattingContextRoot);
    }
    return *formattingState;
  }

  void LayoutState::DestroyBlockFormattingState(const ElementBox &formattingContextRoot) noexcept
  {
    krys_debug_assert(formattingContextRoot.EstablishesBlockFormattingContext());
    _blockFormattingStates.erase(&formattingContextRoot);
  }

  void LayoutState::DestroyInlineContentCache(const ElementBox &formattingContextRoot) noexcept
  {
    krys_debug_assert(formattingContextRoot.EstablishesInlineFormattingContext());
    if (_type == Type::Primary || _boxesWithInlineContent)
    {
      // Only its own: the render tree holds on to that of what it's in.
      formattingContextRoot.ForgetInlineContent();
      return;
    }
    _inlineContentCaches.erase(&formattingContextRoot);
  }

  void LayoutState::LayoutWithFormattingContextForBox(const ElementBox &box,
                                                      Maybe<LayoutUnit> widthConstraint,
                                                      Maybe<LayoutUnit> heightConstraint) const noexcept
  {
    auto &layoutState = const_cast<LayoutState &>(*this);
    layoutState._formattingContextLayoutFunction(box, widthConstraint, heightConstraint, layoutState);
  }

  LayoutUnit LayoutState::LogicalWidthWithFormattingContextForBox(
    const ElementBox &box, layout_integration::LogicalWidthType logicalWidthType) const noexcept
  {
    return const_cast<LayoutState &>(*this)._formattingContextLogicalWidthFunction(box, logicalWidthType);
  }

  LayoutUnit LayoutState::LogicalHeightWithFormattingContextForBox(
    const ElementBox &box, layout_integration::LogicalHeightType logicalHeightType) const noexcept
  {
    return const_cast<LayoutState &>(*this)._formattingContextLogicalHeightFunction(box, logicalHeightType);
  }

  void LayoutState::LayoutWithFormattingContextForBlockInInline(
    const ElementBox &block, LayoutPoint blockLineLogicalTopLeft,
    const InlineLayoutState &inlineLayoutState) const noexcept
  {
    auto &layoutState = const_cast<LayoutState &>(*this);
    layoutState._formattingContextLayoutForBlockInInlineFunction(
      block, blockLineLogicalTopLeft, const_cast<InlineLayoutState &>(inlineLayoutState), layoutState);
  }
}
