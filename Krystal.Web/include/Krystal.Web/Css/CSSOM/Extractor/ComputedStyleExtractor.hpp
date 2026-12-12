/*
 * Copyright (C) 2019-2023 Apple Inc. All rights reserved.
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

#include "Krystal.Core/Containers/Span.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Memory/UniquePtr.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/CSSOM/CSSOMString.hpp"
#include "Krystal.Web/Css/CSSOM/Extractor/ComputedStyleExtractorState.hpp"
#include "Krystal.Web/Css/Properties/PropertyId.hpp"
#include "Krystal.Web/Css/Pseudo/PseudoElementIdentifier.hpp"

namespace krys::web
{
  class Element;
  class Node;
  class RenderElement;
}

namespace krys::web::css
{
  class ComputedStyle;
  class MutableStyleProperties;
  class Property;
}

namespace krys::web::css
{
  /// @brief Extracts the computed (or resolved) values of an element's properties.
  class ComputedStyleExtractor
  {
  private:
    RefPtr<Element> _element;
    Maybe<PseudoElementIdentifier> _pseudoElementIdentifier;

  public:
    explicit ComputedStyleExtractor(Node *) noexcept;

    ComputedStyleExtractor(Node *, const Maybe<PseudoElementIdentifier> &) noexcept;

    explicit ComputedStyleExtractor(Element *) noexcept;

    ComputedStyleExtractor(Element *, const Maybe<PseudoElementIdentifier> &) noexcept;

    enum class UpdateLayout : bool
    {
      No,
      Yes,
    };

    /// @brief The value of the specified longhand, as a declaration of it, or null if it has none.
    KRYS_NODISCARD Maybe<Property>
      GetProperty(PropertyId, UpdateLayout = UpdateLayout::Yes,
                  ComputedStyleExtractorState::PropertyValueType =
                    ComputedStyleExtractorState::PropertyValueType::Resolved) const noexcept;

    /// @brief Extract a serialised value for the specified property.
    KRYS_NODISCARD CSSOMString
      PropertyValueSerialisation(PropertyId, UpdateLayout = UpdateLayout::Yes,
                                 ComputedStyleExtractorState::PropertyValueType =
                                   ComputedStyleExtractorState::PropertyValueType::Resolved) const noexcept;

    /// @brief Extract a serialised value for the specified property using the provided ComputedStyle and
    /// RenderElement.
    KRYS_NODISCARD CSSOMString PropertyValueSerialisationInStyle(
      const ComputedStyle &, PropertyId, const RenderElement * = nullptr,
      ComputedStyleExtractorState::PropertyValueType =
        ComputedStyleExtractorState::PropertyValueType::Resolved) const noexcept;

    /// @brief The style that has the element's custom properties, which @p ownedStyle may be made to hold, or
    /// null if there isn't one.
    KRYS_NODISCARD const ComputedStyle *
      ComputeStyleForCustomProperty(UniquePtr<ComputedStyle> &ownedStyle) const noexcept;

    /// @brief Extract a serialised value for the specified custom property.
    KRYS_NODISCARD CSSOMString
      CustomPropertyValueSerialisation(const CSSOMStringAtom &propertyName) const noexcept;

    /// @brief Extract a serialised value for the specified custom property using the provided ComputedStyle.
    KRYS_NODISCARD static CSSOMString
      CustomPropertyValueSerialisationInStyle(const ComputedStyle &,
                                              const CSSOMStringAtom &propertyName) noexcept;

    // Helper methods for HTML editing.
    KRYS_NODISCARD Ref<MutableStyleProperties> CopyProperties(Span<const PropertyId>) const noexcept;

    KRYS_NODISCARD Ref<MutableStyleProperties> CopyProperties() const noexcept;

    KRYS_NODISCARD CSSOMString FontSizeTextPreferringKeyword() const noexcept;

    KRYS_NODISCARD bool UseFixedFontDefaultSize() const noexcept;

    /// @brief Whether the computed value of @p property's longhand is the one it declares.
    KRYS_NODISCARD bool HasSameValue(const Property &property) const noexcept;

    static bool UpdateStyleIfNeededForProperty(Element &, PropertyId) noexcept;

  private:
    /// @brief The renderer we should use for resolving layout-dependent properties.
    KRYS_NODISCARD const RenderElement *ComputeRenderer() const noexcept;

    /// @brief The ComputedStyle we should use for resolving non-layout-dependent properties.
    KRYS_NODISCARD const ComputedStyle *ComputeStyle(PropertyId, UpdateLayout,
                                                     UniquePtr<ComputedStyle> &) const noexcept;
  };
}
