/*
 * Copyright (C) 2020 Apple Inc. All rights reserved.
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
#include "Krystal.Core/Memory/CheckedPtr.hpp"
#include "Krystal.Core/Memory/UniquePtr.hpp"

namespace krys::web::css
{
  class ComputedStyle;
}

namespace krys::web
{
  class Document;
  class RenderBlock;
  class RenderElement;
  class RenderObject;
  class RenderText;
}

namespace krys::web::layout
{
  class Box;
  class ElementBox;
  class InitialContainingBlock;
}

namespace krys::web::layout_integration
{
  /// @brief Builds and updates the layout boxes for the content of a formatting context root renderer, which
  /// the layout formatting contexts lay out.
  class BoxTreeUpdater
  {
  private:
    RenderBlock &_rootRenderer;
    CheckedPtr<const Document> _document;

  public:
    explicit BoxTreeUpdater(RenderBlock &rootRenderer) noexcept;

    BoxTreeUpdater(RenderBlock &rootRenderer, const Document &document) noexcept;

    ~BoxTreeUpdater() noexcept;

    CheckedRef<layout::ElementBox> Build() noexcept;

    void TearDown() noexcept;

    static void UpdateStyle(const RenderObject &renderer) noexcept;

    static void UpdateContent(const RenderText &textRenderer) noexcept;

    const layout::Box &Insert(const RenderElement &parent, RenderObject &child,
                              const RenderObject *beforeChild = nullptr) noexcept;

    static UniquePtr<layout::Box> Remove(const RenderElement &parent, RenderObject &child) noexcept;

  private:
    KRYS_NODISCARD const RenderBlock &RootRenderer() const noexcept
    {
      return _rootRenderer;
    }

    KRYS_NODISCARD RenderBlock &RootRenderer() noexcept
    {
      return _rootRenderer;
    }

    KRYS_NODISCARD const layout::ElementBox &RootLayoutBox() const noexcept;

    KRYS_NODISCARD layout::ElementBox &RootLayoutBox() noexcept;

    KRYS_NODISCARD layout::InitialContainingBlock &GetInitialContainingBlock() noexcept;

    KRYS_NODISCARD static UniquePtr<layout::Box> CreateLayoutBox(RenderObject &renderer) noexcept;

    static void AdjustStyleIfNeeded(const RenderElement &renderer, css::ComputedStyle &style,
                                    css::ComputedStyle *firstLineStyle) noexcept;

    void BuildTreeForInlineContent() noexcept;

    void BuildTreeForFlexContent() noexcept;

    void BuildTreeForGridContent() noexcept;

    static void InsertChild(UniquePtr<layout::Box> childBox, RenderObject &childRenderer,
                            const RenderObject *beforeChild = nullptr) noexcept;
  };
}
