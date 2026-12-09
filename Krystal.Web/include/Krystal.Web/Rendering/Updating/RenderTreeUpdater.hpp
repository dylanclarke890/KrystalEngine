/*
 * Copyright (C) 2016-2025 Apple Inc. All rights reserved.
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
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Macros.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Memory/UniquePtr.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Resolution/StyleDifference.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyleConstants.hpp"
#include "Krystal.Web/Rendering/Updating/RenderTreePosition.hpp"

namespace krys::web::css
{
  struct ElementStyleUpdate;
  class PostResolutionCallbackDisabler;
  class StyleUpdate;
  struct TextStyleUpdate;
}

namespace krys::web
{
  class ContainerNode;
  class Document;
  class Element;
  class Node;
  class RenderElement;
  class RenderObject;
  class RenderStyle;
  class RenderTreeBuilder;
  class RenderView;
  class Text;

  /// @brief Applies a style update to the render tree.
  class RenderTreeUpdater
  {
    KRYS_NON_COPY_MOVABLE(RenderTreeUpdater);

    class GeneratedContent;

    struct Parent
    {
      web::Element *Element {nullptr};
      const css::ElementStyleUpdate *Update {nullptr};
      Maybe<RenderTreePosition> Position;

      bool DidCreateOrDestroyChildRenderer {false};
      RenderObject *PreviousChildRenderer {nullptr};
      bool HasPrecedingInFlowChild {false};

      explicit Parent(ContainerNode &root) noexcept;

      Parent(web::Element &element, const css::ElementStyleUpdate *update) noexcept;
    };

    enum class TeardownType : uint8
    {
      Full,
      FullAfterSlotOrShadowRootChange,
      RendererUpdate,
      RendererUpdateCancelingAnimations,
    };

  private:
    Ref<Document> _document;
    UniquePtr<css::StyleUpdate> _styleUpdate;
    List<Parent> _parentStack;
    UniquePtr<GeneratedContent> _generatedContent;
    // Null for a document without a render view.
    UniquePtr<RenderTreeBuilder> _builder;

  public:
    /// @brief Adds the renderers of the `content` of @p style to @p pseudoRenderer, which has no
    /// pseudo-element node.
    static void CreateContentRenderers(RenderTreeBuilder &builder, RenderElement &pseudoRenderer,
                                       const RenderStyle &style) noexcept;

    RenderTreeUpdater(Document &document, css::PostResolutionCallbackDisabler &) noexcept;

    ~RenderTreeUpdater() noexcept;

    void Commit(UniquePtr<css::StyleUpdate> styleUpdate) noexcept;

    static void TearDownRenderers(web::Element &root) noexcept;

    static void TearDownRenderersForShadowRootInsertion(web::Element &host) noexcept;

    static void TearDownRenderersAfterSlotChange(web::Element &host) noexcept;

    static void TearDownRenderer(Text &text) noexcept;

  private:
    void UpdateRebuildRoots() noexcept;

    void UpdateRenderTree(ContainerNode &root) noexcept;

    static void UpdateSVGRenderer(web::Element &element) noexcept;

    void UpdateElementRenderer(web::Element &element, const css::ElementStyleUpdate &elementUpdate) noexcept;

    void UpdateRendererStyle(RenderElement &renderer, RenderStyle &&newStyle,
                             css::StyleDifferenceResult minimalStyleDifference) noexcept;

    void CreateRenderer(web::Element &element, RenderStyle &&style) noexcept;

    void UpdateTextRenderer(Text &text, const css::TextStyleUpdate *textUpdate,
                            const ContainerNode *root) noexcept;

    void CreateTextRenderer(Text &textNode, const css::TextStyleUpdate *textUpdate) noexcept;

    KRYS_NODISCARD bool TextRendererIsNeeded(const Text &textNode) noexcept;

    void StorePreviousRenderer(Node &node) noexcept;

    void UpdateRenderViewStyle() noexcept;

    KRYS_NODISCARD Parent &GetParent() noexcept
    {
      return _parentStack.back();
    }

    KRYS_NODISCARD Parent &RenderingParent() noexcept;

    KRYS_NODISCARD RenderTreePosition &GetRenderTreePosition() noexcept;

    KRYS_NODISCARD GeneratedContent &GetGeneratedContent() noexcept
    {
      return *_generatedContent;
    }

    void UpdateBeforeDescendants(web::Element &element, const css::ElementStyleUpdate *update) noexcept;

    void UpdateAfterDescendants(web::Element &element, const css::ElementStyleUpdate *update) noexcept;

    void PushParent(web::Element &element, const css::ElementStyleUpdate *update) noexcept;

    void PopParent() noexcept;

    void PopParentsToDepth(uint32 depth) noexcept;

    KRYS_NODISCARD RenderView &GetRenderView() noexcept;

    static void TearDownRenderers(web::Element &root, TeardownType teardownType) noexcept;

    static void TearDownRenderers(web::Element &root, TeardownType teardownType,
                                  RenderTreeBuilder &builder) noexcept;

    static void TearDownLeftoverChildrenOfComposedTree(web::Element &element,
                                                       RenderTreeBuilder &builder) noexcept;

    enum class NeedsRepaintAndLayout : bool
    {
      No,
      Yes,
    };

    static void
      TearDownTextRenderer(Text &text, const ContainerNode *root, RenderTreeBuilder &builder,
                           NeedsRepaintAndLayout needsRepaintAndLayout = NeedsRepaintAndLayout::Yes) noexcept;
  };
}
