/*
 * Copyright (C) 2019 Apple Inc. All rights reserved.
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
#include "Krystal.Core/Containers/EnumSet.hpp"
#include "Krystal.Core/Memory/CheckedPtr.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Memory/UniquePtr.hpp"
#include "Krystal.Web/Animation/WebAnimationTypes.hpp"

namespace krys::web::css
{
  class ComputedStyle;
}

namespace krys::web
{
  class Document;
  class Element;
  class EventTarget;
  class SVGElement;
}

namespace krys::web::css
{
  /// @brief Adjusts a computed style for its element and parent: blockification and inlinification, used
  /// z-index, overflow, text decorations in effect, and the element-specific rules.
  class StyleAdjuster
  {
    CheckedRef<const Document> _document;
    const ComputedStyle &_parentStyle;
    const ComputedStyle &_parentBoxStyle;
    RefPtr<Element> _element;

  public:
    StyleAdjuster(const Document &document, const ComputedStyle &parentStyle,
                  const ComputedStyle *parentBoxStyle, Element *element) noexcept;

    static void AdjustFromBuilder(ComputedStyle &style) noexcept;

    void Adjust(ComputedStyle &style) const noexcept;

    void AdjustAnimatedStyle(ComputedStyle &style, EnumSet<AnimationImpact> impact) const noexcept;

    static void AdjustFirstLetterStyle(ComputedStyle &style) noexcept;

    static void AdjustFirstLineStyle(ComputedStyle &style) noexcept;

    static void AdjustSVGElementStyle(ComputedStyle &style, const SVGElement &svgElement) noexcept;

  private:
    void AdjustInternal(ComputedStyle &style) const noexcept;

    /// @brief Adjusts the style of an element that generates a box.
    void AdjustBox(ComputedStyle &style, bool isDocumentElement) const noexcept;

    static void AdjustOverflow(ComputedStyle &style) noexcept;

    void AdjustThemeStyle(ComputedStyle &style, const ComputedStyle &parentStyle) const noexcept;
  };
}
