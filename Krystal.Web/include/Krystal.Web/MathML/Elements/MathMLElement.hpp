/*
 * Copyright (C) 2009 Alex Milowski (alex@milowski.com). All rights reserved.
 * Copyright (C) 2010 Apple Inc. All rights reserved.
 * Copyright (C) 2010 François Sausset (sausset@gmail.com). All rights reserved.
 * Copyright (C) 2016 Igalia S.L.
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

#pragma once

#include "Krystal.Core/Enum.hpp"
#include "Krystal.Web/DOM/Nodes/StyledElement.hpp"
#include "Krystal.Web/HTML/Attributes/EventHandlerAttributes.hpp"
#include "Krystal.Web/HTML/Mixins/HTMLOrSVGOrMathMLElement.hpp"

namespace krys::web
{
  /// @brief The class a MathML element is made as, which its tag name selects.
  enum class MathMLElementInterface : uint8
  {
    None,
    Fraction,
    Math,
    Menclose,
    Operator,
    Padded,
    Presentation,
    Root,
    Row,
    Scripts,
    Space,
    Token,
    UnderOver,
    Unknown,
  };

  consteval MathMLElementInterface MaxEnumValue(MathMLElementInterface) noexcept
  {
    return MathMLElementInterface::Unknown;
  }

  /// @see https://w3c.github.io/mathml-core/#dom-and-javascript
  /// @note Subclasses react to their attributes in `AttributeChanged`, then call their base's.
  class MathMLElement : public StyledElement
  {
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(MathMLElement);

  private:
    MathMLElementInterface _interface {MathMLElementInterface::None};

  public:
    explicit MathMLElement(Document &document,
                           MathMLElementInterface interface = MathMLElementInterface::None,
                           dom::NodeFlags nodeFlags = dom::NodeFlags {}) noexcept;

    /// @brief The element's interface, which its tag name selects.
    KRYS_NODISCARD MathMLElementInterface Interface() const noexcept
    {
      return _interface;
    }

    KRYS_NODISCARD bool HasTagName(web::TagName name) const noexcept
    {
      return TagQualifiedName().TagName() == name;
    }

    /// @brief The number of columns an `<mtd>` spans; 1 for other elements.
    KRYS_NODISCARD uint32 ColSpan() const noexcept;

    /// @brief The number of rows an `<mtd>` spans; 1 for other elements.
    KRYS_NODISCARD uint32 RowSpan() const noexcept;

    KRYS_NODISCARD virtual bool IsMathMLToken() const noexcept
    {
      return false;
    }

    KRYS_NODISCARD virtual bool IsMathMLRow() const noexcept
    {
      return false;
    }

    KRYS_NODISCARD virtual bool IsPresentationMathML() const noexcept
    {
      return false;
    }

    // MathML lengths (https://www.w3.org/TR/MathML3/chapter2.html#fund.units)
    // TeX's Math Unit is used internally for named spaces (1 mu = 1/18 em).
    // Unitless values are interpreted as a multiple of a reference value.
    enum class LengthType : uint8
    {
      Cm,
      Em,
      Ex,
      In,
      MathUnit,
      Mm,
      ParsingFailed,
      Pc,
      Percentage,
      Pt,
      Px,
      UnitLess,
    };

    struct Length
    {
      LengthType Type {LengthType::ParsingFailed};
      float Value {0};

      KRYS_NODISCARD bool operator==(const Length &) const noexcept = default;
    };

    enum class BooleanValue : uint8
    {
      True,
      False,
      Default,
    };

#pragma region GlobalEventHandlers, DocumentAndElementEventHandlers - https://html.spec.whatwg.org/multipage/webappapis.html#event-handler-attributes

    KRYS_GLOBAL_EVENT_HANDLERS(KRYS_DECLARE_EVENT_HANDLER)
    KRYS_DOCUMENT_AND_ELEMENT_EVENT_HANDLERS(KRYS_DECLARE_EVENT_HANDLER)

#pragma endregion

#pragma region HTMLOrSVGOrMathMLElement Mixin - https://html.spec.whatwg.org/#htmlorsvgormathmlelement

    /// @see https://html.spec.whatwg.org/multipage/interaction.html#dom-tabindex
    KRYS_NODISCARD int32 TabIndex() const noexcept
    {
      return html::mixins::HTMLOrSVGOrMathMLElement::TabIndex(*this);
    }

    /// @see https://html.spec.whatwg.org/multipage/interaction.html#dom-tabindex
    void TabIndex(int32 value) noexcept
    {
      html::mixins::HTMLOrSVGOrMathMLElement::TabIndex(*this, value);
    }

    /// @see https://html.spec.whatwg.org/multipage/dom.html#dom-fe-autofocus
    KRYS_NODISCARD bool Autofocus() const noexcept
    {
      return html::mixins::HTMLOrSVGOrMathMLElement::Autofocus(*this);
    }

    /// @see https://html.spec.whatwg.org/multipage/dom.html#dom-fe-autofocus
    void Autofocus(bool value) noexcept
    {
      html::mixins::HTMLOrSVGOrMathMLElement::Autofocus(*this, value);
    }

    /// @see https://html.spec.whatwg.org/multipage/interaction.html#dom-focus
    void Focus(const html::FocusOptions &options = {}) noexcept
    {
      html::mixins::HTMLOrSVGOrMathMLElement::Focus(*this, options);
    }

    /// @see https://html.spec.whatwg.org/multipage/interaction.html#dom-blur
    void Blur() noexcept
    {
      html::mixins::HTMLOrSVGOrMathMLElement::Blur(*this);
    }

#pragma endregion

  protected:
    /// @brief The attribute change steps of MathML elements, run for every change to one of the element's
    /// attributes. Overrides drop what they cached from the attribute, then call their base's.
    /// @param oldValue The previous value, or null if the attribute was added.
    /// @param value The new value, or null if the attribute was removed.
    virtual void AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                                  Maybe<DOMStringView> value) noexcept;

    void OnInsert() noexcept override;

    KRYS_NODISCARD bool ChildShouldCreateRenderer(const Node &child) const noexcept override;

    KRYS_NODISCARD bool
      HasPresentationalHintsForAttribute(const DOMStringAtom &localName,
                                         const DOMStringAtom &namespaceURI) const noexcept override;

    void CollectPresentationalHintsForAttribute(const DOMStringAtom &localName,
                                                const DOMStringAtom &namespaceURI, DOMStringView value,
                                                css::MutableStyleProperties &style) noexcept override;

    /// @brief The value of the attribute @p name, or null if the element doesn't have it.
    KRYS_NODISCARD Maybe<DOMString> AttributeValue(const QualifiedName &name) const noexcept;

  private:
    void OnAttributeChanged(const DOMStringAtom &localName, Maybe<DOMStringView> oldValue,
                            Maybe<DOMStringView> value, const DOMStringAtom &namespaceURI) noexcept final;
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::MathMLElement)
  KRYS_NODISCARD static bool IsType(const krys::web::Node &node) noexcept
  {
    return node.IsMathMLElement();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END();
