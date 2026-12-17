/*
 * Copyright (C) 2019-2023 Apple Inc. All rights reserved.
 * Copyright (C) 2025 Samuel Weinig <sam@webkit.org>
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

#include "Krystal.Core/Containers/HashSet.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Memory/CanMakeCheckedPtr.hpp"
#include "Krystal.Web/CSS/AnchorPosition/Computed/PositionTryFallbackTactic.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/CSS/Cascade/PropertyCascade.hpp"
#include "Krystal.Web/CSS/Fonts/FontBuilder.hpp"
#include "Krystal.Web/CSS/Resolution/StyleTreeResolutionState.hpp"
#include "Krystal.Web/CSS/Selectors/SelectorChecker.hpp"
#include "Krystal.Web/CSS/Values/Traits/ToLengthConversionData.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/Text/TextFlags.hpp"
#include <bitset>

namespace krys::web::css
{
  enum class ApplyValueType : uint8
  {
    Value,
    Initial,
    Inherit,
  };

  struct ComputedStyleBuilderPositionTryFallback
  {
    RefPtr<const StyleProperties> Properties;
    List<computed::PositionTryFallbackTactic> Tactics;
  };

  /// @brief What a style is computed from, besides its declarations.
  struct ComputationInputs
  {
    RefPtr<const web::Document> Document;
    const ComputedStyle *ParentStyle {};
    const ComputedStyle *RootElementStyle {};
    RefPtr<const web::Element> Element;
    StyleTreeResolutionState *TreeResolutionState {};
    Maybe<ComputedStyleBuilderPositionTryFallback> PositionTryFallback;
  };

  /// @brief What computing a property's value can depend on: the style so far, its parent's and root's, the
  /// element and document, and the declaration being applied.
  class ComputationContext : public CanMakeCheckedPtr<ComputationContext>
  {
    friend class ComputedStyleBuilder;
    friend class ValueResolver;
    KRYS_NON_COPY_MOVABLE(ComputationContext);
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(ComputationContext);

  private:
    ComputedStyle &_style;
    ComputationInputs _inputs;

    const css::ToLengthConversionData _toLengthConversionData;

    std::bitset<TotalPropertyIdValues> _invalidAtComputedValueTimeProperties;

    // The declaration being applied, which the builder sets.
    const PropertyCascade::Property *_currentProperty {nullptr};

    FontBuilder _font;

    List<CSSOMStringAtom> _registeredContentAttributes;

  public:
    explicit ComputationContext(ComputedStyle &) noexcept;

    ComputationContext(ComputedStyle &, ComputationInputs &&) noexcept;

    ~ComputationContext() noexcept;

    KRYS_NODISCARD ComputedStyle &Style() noexcept
    {
      return _style;
    }

    KRYS_NODISCARD const ComputedStyle &Style() const noexcept
    {
      return _style;
    }

    KRYS_NODISCARD const ComputedStyle &ParentStyle() const noexcept
    {
      return *_inputs.ParentStyle;
    }

    KRYS_NODISCARD const ComputedStyle *RootElementStyle() const noexcept
    {
      return _inputs.RootElementStyle;
    }

    KRYS_NODISCARD const web::Document &GetDocument() const noexcept
    {
      return *_inputs.Document;
    }

    KRYS_NODISCARD const web::Element *GetElement() const noexcept
    {
      return _inputs.Element.get();
    }

    /// @brief The font of the style, which the font properties are set on.
    KRYS_NODISCARD FontBuilder &Font() noexcept
    {
      return _font;
    }

    /// @brief The frame's text zoom, which the computed font size and spacing include.
    KRYS_NODISCARD float TextZoomFactor() const noexcept;

    /// @brief Whether the style is for an SVG element. SVG scales as a whole when it's drawn, so the font
    /// size and spacing in it don't include the zoom.
    KRYS_NODISCARD bool UseSVGZoomRules() const noexcept;

    /// @brief As `UseSVGZoomRules`, for the lengths of other properties.
    KRYS_NODISCARD bool UseSVGZoomRulesForLength() const noexcept;

    KRYS_NODISCARD ScopeOrdinal StyleScopeOrdinal() const noexcept
    {
      return _currentProperty ? _currentProperty->StyleScopeOrdinal : ScopeOrdinal::Element;
    }

    KRYS_NODISCARD const List<CSSOMStringAtom> &RegisteredContentAttributes() const noexcept
    {
      return _registeredContentAttributes;
    }

    void RegisterContentAttribute(const CSSOMStringAtom &attributeLocalName) noexcept;

    KRYS_NODISCARD const css::ToLengthConversionData &ToLengthConversionData() const noexcept
    {
      return _toLengthConversionData;
    }

    KRYS_NODISCARD bool IsAuthorOrigin() const noexcept
    {
      return _currentProperty && _currentProperty->Origin == PropertyCascade::Origin::Author;
    }

    KRYS_NODISCARD PropertyId CssPropertyId() const noexcept;

    KRYS_NODISCARD bool IsCurrentPropertyInvalidAtComputedValueTime() const noexcept;

    void SetCurrentPropertyInvalidAtComputedValueTime() noexcept;

    void SetUsesViewportUnits() noexcept;

    void SetUsesContainerUnits() noexcept;

    KRYS_NODISCARD css::AnchorPositionedStates *AnchorPositionedStates() noexcept
    {
      return _inputs.TreeResolutionState ? &_inputs.TreeResolutionState->AnchorPositionedStates : nullptr;
    }

    KRYS_NODISCARD const Maybe<ComputedStyleBuilderPositionTryFallback> &
      GetPositionTryFallback() const noexcept
    {
      return _inputs.PositionTryFallback;
    }
  };
}
