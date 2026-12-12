/*
 * Copyright (C) 2017 Apple Inc. All rights reserved.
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

#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Macros.hpp"
#include "Krystal.Core/Memory/UniquePtr.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/Rendering/RenderPtr.hpp"

namespace krys::web::css
{
  class ComputedStyle;
}

namespace krys::web
{
  class RenderBlock;
  class RenderBox;
  class RenderBoxModelObject;
  class RenderElement;
  class RenderGrid;
  class RenderObject;
  class RenderView;

  /// @brief Builds and tears down the render tree: attaches renderers to their parents, wrapping them in the
  /// anonymous boxes the CSS box tree needs, and detaches and destroys them, cleaning the wrappers up.
  // There are no continuations: blocks in inlines are laid out in inline layout
  // (`blocksInInlineLayoutEnabled`, on by default upstream).
  class RenderTreeBuilder
  {
    KRYS_NON_COPY_MOVABLE(RenderTreeBuilder);

  public:
    enum class IsInternalMove : bool
    {
      No,
      Yes,
    };

    enum class WillBeDestroyed : bool
    {
      No,
      Yes,
    };

    enum class CanCollapseAnonymousBlock : bool
    {
      No,
      Yes,
    };

    enum class TearDownType : uint8
    {
      Root,                         // destroy root renderer
      SubtreeWithRootStillAttached, // subtree teardown when renderers are still attached to the tree (common
                                    // case)
      SubtreeWithRootAlreadyDetached, // subtree teardown when destroy root gets detached first followed by
                                      // destroying renderers (e.g. pseudo subtree)
    };

    // NormalizeAfterInsertion::Yes ensures that the destination subtree is consistent after the insertion
    // (anonymous wrappers etc).
    enum class NormalizeAfterInsertion : bool
    {
      No,
      Yes,
    };

    class Block;
    class BlockFlow;
    class FirstLetter;
    class FormControls;
    class Inline;
    class List;
    class MultiColumn;
    class Ruby;
    class SVG;
    class Table;

  private:
    static RenderTreeBuilder *s_current;

    RenderView &_view;
    RenderTreeBuilder *_previous {nullptr};
    UniquePtr<Table> _tableBuilder;
    UniquePtr<Block> _blockBuilder;
    UniquePtr<BlockFlow> _blockFlowBuilder;
    UniquePtr<Inline> _inlineBuilder;
    UniquePtr<FirstLetter> _firstLetterBuilder;
    UniquePtr<List> _listBuilder;
    UniquePtr<MultiColumn> _multiColumnBuilder;
    UniquePtr<Ruby> _rubyBuilder;
    UniquePtr<FormControls> _formControlsBuilder;
    UniquePtr<SVG> _svgBuilder;
    IsInternalMove _internalMovesType {IsInternalMove::No};
    TearDownType _tearDownType {TearDownType::Root};
    const RenderElement *_subtreeDestroyRoot {nullptr};
    // Note that _anonymousDestroyRoot is not necessarily the root of the subtree being destroyed (it's the
    // root of the anonymous subtree, if any).
    const RenderObject *_anonymousDestroyRoot {nullptr};

  public:
    explicit RenderTreeBuilder(RenderView &view) noexcept;

    ~RenderTreeBuilder() noexcept;

    // This avoids having to convert all sites that need RenderTreeBuilder in one go.
    // FIXME: Remove.
    KRYS_NODISCARD static RenderTreeBuilder *Current() noexcept
    {
      return s_current;
    }

    KRYS_NODISCARD const RenderView &View() const noexcept
    {
      return _view;
    }

    KRYS_NODISCARD static bool IsRebuildRootForChildren(const RenderElement &renderer) noexcept;

    void Attach(RenderElement &parent, RenderPtr<RenderObject> child,
                RenderObject *beforeChild = nullptr) noexcept;

    KRYS_NODISCARD RenderPtr<RenderObject>
      Detach(RenderElement &parent, RenderObject &child, WillBeDestroyed willBeDestroyed,
             CanCollapseAnonymousBlock canCollapseAnonymousBlock = CanCollapseAnonymousBlock::Yes) noexcept;

    void
      Destroy(RenderObject &renderer,
              CanCollapseAnonymousBlock canCollapseAnonymousBlock = CanCollapseAnonymousBlock::Yes) noexcept;

    void Move(RenderBoxModelObject &from, RenderBoxModelObject &to, RenderObject &child,
              NormalizeAfterInsertion normalizeAfterInsertion) noexcept;

    void UpdateAfterDescendants(RenderElement &renderer) noexcept;

    void DestroyAndCleanUpAnonymousWrappers(RenderObject &rendererToDestroy,
                                            const RenderElement *subtreeDestroyRoot) noexcept;

    void NormalizeTreeAfterStyleChange(RenderElement &renderer, css::ComputedStyle &oldStyle) noexcept;

  private:
    static void MarkBoxForRelayoutAfterSplit(RenderBoxModelObject &box) noexcept;

    void AttachInternal(RenderElement &parent, RenderPtr<RenderObject> child,
                        RenderObject *beforeChild) noexcept;

    void ChildFlowStateChangesAndAffectsParentBlock(RenderElement &child) noexcept;

    void ChildFlowStateChangesAndNoLongerAffectsParentBlock(RenderElement &child) noexcept;

    void AttachIgnoringContinuation(RenderElement &parent, RenderPtr<RenderObject> child,
                                    RenderObject *beforeChild = nullptr) noexcept;

    void AttachToRenderGrid(RenderGrid &parent, RenderPtr<RenderObject> child,
                            RenderObject *beforeChild = nullptr) noexcept;

    void AttachToRenderElement(RenderElement &parent, RenderPtr<RenderObject> child,
                               RenderObject *beforeChild = nullptr) noexcept;

    void AttachToRenderElementInternal(RenderElement &parent, RenderPtr<RenderObject> child,
                                       RenderObject *beforeChild = nullptr) noexcept;

    KRYS_NODISCARD RenderPtr<RenderObject> DetachFromRenderElement(RenderElement &parent, RenderObject &child,
                                                                   WillBeDestroyed willBeDestroyed) noexcept;

    KRYS_NODISCARD RenderPtr<RenderObject> DetachFromRenderGrid(RenderGrid &parent, RenderObject &child,
                                                                WillBeDestroyed willBeDestroyed) noexcept;

    void Move(RenderBoxModelObject &from, RenderBoxModelObject &to, RenderObject &child,
              RenderObject *beforeChild, NormalizeAfterInsertion normalizeAfterInsertion) noexcept;

    // Move all of the kids from |startChild| up to but excluding |endChild|. 0 can be passed as the
    // |endChild| to denote that all the kids from |startChild| onwards should be moved.
    void MoveChildren(RenderBoxModelObject &from, RenderBoxModelObject &to, RenderObject *startChild,
                      RenderObject *endChild, NormalizeAfterInsertion normalizeAfterInsertion) noexcept;

    void MoveChildren(RenderBoxModelObject &from, RenderBoxModelObject &to, RenderObject *startChild,
                      RenderObject *endChild, RenderObject *beforeChild,
                      NormalizeAfterInsertion normalizeAfterInsertion) noexcept;

    void MoveAllChildrenIncludingFloats(RenderBlock &from, RenderBlock &toBlock,
                                        NormalizeAfterInsertion normalizeAfterInsertion) noexcept;

    void MoveAllChildren(RenderBoxModelObject &from, RenderBoxModelObject &to,
                         NormalizeAfterInsertion normalizeAfterInsertion) noexcept;

    void MoveAllChildren(RenderBoxModelObject &from, RenderBoxModelObject &to, RenderObject *beforeChild,
                         NormalizeAfterInsertion normalizeAfterInsertion) noexcept;

    static void RemoveFloatingObjects(RenderBlock &renderer) noexcept;

    KRYS_NODISCARD RenderObject *SplitAnonymousBoxesAroundChild(RenderBoxModelObject &parent,
                                                                RenderObject &originalBeforeChild) noexcept;

    void CreateAnonymousWrappersForInlineContent(RenderBlock &parent,
                                                 RenderObject *insertionPoint = nullptr) noexcept;

    void RemoveAnonymousWrappersForInlineChildrenIfNeeded(RenderElement &parent) noexcept;

    KRYS_NODISCARD static RenderPtr<RenderBox>
      CreateAnonymousBoxWithSameTypeAndWithStyle(const RenderBox &renderer,
                                                 const css::ComputedStyle &style) noexcept;

    KRYS_NODISCARD Table &TableBuilder() noexcept
    {
      return *_tableBuilder;
    }

    KRYS_NODISCARD Block &BlockBuilder() noexcept
    {
      return *_blockBuilder;
    }

    KRYS_NODISCARD BlockFlow &BlockFlowBuilder() noexcept
    {
      return *_blockFlowBuilder;
    }

    KRYS_NODISCARD Inline &InlineBuilder() noexcept
    {
      return *_inlineBuilder;
    }

    KRYS_NODISCARD FirstLetter &FirstLetterBuilder() noexcept
    {
      return *_firstLetterBuilder;
    }

    KRYS_NODISCARD List &ListBuilder() noexcept
    {
      return *_listBuilder;
    }

    KRYS_NODISCARD MultiColumn &MultiColumnBuilder() noexcept
    {
      return *_multiColumnBuilder;
    }

    KRYS_NODISCARD Ruby &RubyBuilder() noexcept
    {
      return *_rubyBuilder;
    }

    KRYS_NODISCARD FormControls &FormControlsBuilder() noexcept
    {
      return *_formControlsBuilder;
    }

    KRYS_NODISCARD SVG &SVGBuilder() noexcept
    {
      return *_svgBuilder;
    }
  };
}
