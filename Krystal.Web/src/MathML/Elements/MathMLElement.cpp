/*
 * Copyright (C) 2009 Alex Milowski (alex@milowski.com). All rights reserved.
 * Copyright (C) 2010-2025 Apple Inc. All rights reserved.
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

#include "Krystal.Web/MathML/Elements/MathMLElement.hpp"
#include "Krystal.Core/Strings/ASCII.hpp"
#include "Krystal.Web/CSS/CSSOM/MutableStyleProperties.hpp"
#include "Krystal.Web/DOM/Nodes/Algorithms/ElementAlgorithms.hpp"
#include "Krystal.Web/DOM/Types/LayoutMark.hpp"
#include "Krystal.Web/HTML/Interaction/Focus/FocusAlgorithms.hpp"
#include "Krystal.Web/HTML/Microsyntaxes/Numbers.hpp"
#include "Krystal.Web/Infra/StringAlgorithms.hpp"
#include "Krystal.Web/MathML/MathMLNames.hpp"
#include "Krystal.Web/Rendering/Tables/RenderTableCell.hpp"
#include <algorithm>
#include <charconv>

namespace krys::web
{
  namespace
  {
    // The largest value a non-negative integer reflects as.
    // https://html.spec.whatwg.org/multipage/common-dom-interfaces.html#reflecting-content-attributes-in-idl-attributes:idl-unsigned-long
    constexpr uint32 MaxHTMLNonNegativeInteger = 2'147'483'647;
    // The largest rowspan a table cell takes, as HTML's.
    constexpr uint32 MaxMathMLRowspan = 65'534;

    KRYS_NODISCARD uint32 LimitToOnlyHTMLNonNegative(DOMStringView value, uint32 defaultValue) noexcept
    {
      auto result = html::Numbers::ParseNonNegativeInteger(value);
      if (!result.Success() || result.Value > MaxHTMLNonNegativeInteger)
      {
        return defaultValue;
      }
      return static_cast<uint32>(result.Value);
    }
  }

  MathMLElement::MathMLElement(Document &document, MathMLElementInterface interface,
                               dom::NodeFlags nodeFlags) noexcept
      : StyledElement(document, dom::NullQualifiedName(), nodeFlags | dom::NodeFlag::IsMathMLElement),
        _interface(interface)
  {
  }

  uint32 MathMLElement::ColSpan() const noexcept
  {
    if (!HasTagName(TagName::mtd))
    {
      return 1u;
    }
    auto colSpanValue = AttributeValue(MathMLNames::ColumnspanAttr()).value_or(DOMString {});
    return std::max(1u, LimitToOnlyHTMLNonNegative(colSpanValue, 1u));
  }

  uint32 MathMLElement::RowSpan() const noexcept
  {
    if (!HasTagName(TagName::mtd))
    {
      return 1u;
    }
    auto rowSpanValue = AttributeValue(MathMLNames::RowspanAttr()).value_or(DOMString {});
    return std::max(1u, std::min(LimitToOnlyHTMLNonNegative(rowSpanValue, 1u), MaxMathMLRowspan));
  }

  Maybe<DOMString> MathMLElement::AttributeValue(const QualifiedName &name) const noexcept
  {
    return GetAttributeNS(name.NamespaceURI(), name.LocalName());
  }

  void MathMLElement::OnAttributeChanged(const DOMStringAtom &localName, Maybe<DOMStringView> oldValue,
                                         Maybe<DOMStringView> value,
                                         const DOMStringAtom &namespaceURI) noexcept
  {
    AttributeChanged(QualifiedName {namespaceURI, null, localName}, oldValue, value);
  }

  void MathMLElement::AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                                       Maybe<DOMStringView> value) noexcept
  {
    if (name == MathMLNames::ColumnspanAttr() || name == MathMLNames::RowspanAttr())
    {
      if (auto *cell = DynamicDowncast<RenderTableCell>(Renderer()); cell && HasTagName(TagName::mtd))
      {
        cell->ColSpanOrRowSpanChanged();
        MarkForLayout(dom::LayoutMark::NeedsBoxes);
      }
    }

    StyledElement::OnAttributeChanged(name.LocalName(), oldValue, value, name.NamespaceURI());
  }

#pragma region Presentational hints

  namespace
  {
    KRYS_NODISCARD bool EndsWithIgnoringASCIICase(DOMStringView value, DOMStringView suffix) noexcept
    {
      return value.size() >= suffix.size()
             && infra::StringAlgorithms::ASCIICaseInsensitiveMatch(value.substr(value.size() - suffix.size()),
                                                                   suffix);
    }

    KRYS_NODISCARD bool IsDisallowedMathSizeAttribute(DOMStringView value) noexcept
    {
      // FIXME: The CSS parser sometimes accept non-zero <number> font-size values on MathML elements, so
      // explicitly disallow them.
      auto number = value;
      while (!number.empty() && text::IsUnicodeCompatibleASCIIWhitespace(number.front()))
      {
        number.remove_prefix(1);
      }
      double unused {};
      const auto *first = reinterpret_cast<const char *>(number.data());
      const auto *last = first + number.size();
      auto result = std::from_chars(first, last, unused);
      if (!number.empty() && result.ec == std::errc {} && result.ptr == last && value != u8"0")
      {
        return true;
      }

      // Keywords from CSS font-size are disallowed.
      return infra::StringAlgorithms::ASCIICaseInsensitiveMatch(value, u8"medium")
             || EndsWithIgnoringASCIICase(value, u8"large") || EndsWithIgnoringASCIICase(value, u8"small")
             || infra::StringAlgorithms::ASCIICaseInsensitiveMatch(value, u8"smaller")
             || infra::StringAlgorithms::ASCIICaseInsensitiveMatch(value, u8"larger")
             || infra::StringAlgorithms::ASCIICaseInsensitiveMatch(value, u8"math");
    }

    enum class ScriptLevelSyntax : uint8
    {
      Unsigned,
      AddUnsigned,
      AddMinusUnsigned,
    };
  }

  bool MathMLElement::HasPresentationalHintsForAttribute(const DOMStringAtom &localName,
                                                         const DOMStringAtom &namespaceURI) const noexcept
  {
    if (namespaceURI == null
        && (localName == MathMLNames::DirAttr().LocalName()
            || localName == MathMLNames::MathbackgroundAttr().LocalName()
            || localName == MathMLNames::MathcolorAttr().LocalName()
            || localName == MathMLNames::MathsizeAttr().LocalName()
            || localName == MathMLNames::DisplaystyleAttr().LocalName()
            || localName == MathMLNames::ScriptlevelAttr().LocalName()))
    {
      return true;
    }
    return StyledElement::HasPresentationalHintsForAttribute(localName, namespaceURI);
  }

  void MathMLElement::CollectPresentationalHintsForAttribute(const DOMStringAtom &localName,
                                                             const DOMStringAtom &namespaceURI,
                                                             DOMStringView value,
                                                             css::MutableStyleProperties &style) noexcept
  {
    if (namespaceURI != null)
    {
      StyledElement::CollectPresentationalHintsForAttribute(localName, namespaceURI, value, style);
      return;
    }

    auto string = CSSOMString(value);
    if (localName == MathMLNames::MathbackgroundAttr().LocalName())
    {
      AddPropertyToPresentationalHintStyle(style, css::PropertyId::BackgroundColor, string);
      return;
    }
    if (localName == MathMLNames::MathsizeAttr().LocalName())
    {
      if (!IsDisallowedMathSizeAttribute(value))
      {
        AddPropertyToPresentationalHintStyle(style, css::PropertyId::FontSize, string);
      }
      return;
    }
    if (localName == MathMLNames::MathcolorAttr().LocalName())
    {
      AddPropertyToPresentationalHintStyle(style, css::PropertyId::Color, string);
      return;
    }
    if (localName == MathMLNames::DirAttr().LocalName())
    {
      AddPropertyToPresentationalHintStyle(style, css::PropertyId::Direction, string);
      return;
    }
    if (localName == MathMLNames::DisplaystyleAttr().LocalName())
    {
      if (infra::StringAlgorithms::ASCIICaseInsensitiveMatch(value, u8"false"))
      {
        AddPropertyToPresentationalHintStyle(style, css::PropertyId::MathStyle, css::KeywordId::Compact);
      }
      else if (infra::StringAlgorithms::ASCIICaseInsensitiveMatch(value, u8"true"))
      {
        AddPropertyToPresentationalHintStyle(style, css::PropertyId::MathStyle, css::KeywordId::Normal);
      }
      return;
    }
    // https://w3c.github.io/mathml-core/#dfn-scriptlevel
    if (localName == MathMLNames::ScriptlevelAttr().LocalName())
    {
      auto view = value;

      ScriptLevelSyntax syntax;
      if (value.starts_with(u8'+'))
      {
        syntax = ScriptLevelSyntax::AddUnsigned;
      }
      else if (value.starts_with(u8'-'))
      {
        syntax = ScriptLevelSyntax::AddMinusUnsigned;
      }
      else
      {
        syntax = ScriptLevelSyntax::Unsigned;
      }

      if (syntax == ScriptLevelSyntax::AddUnsigned || syntax == ScriptLevelSyntax::AddMinusUnsigned)
      {
        view = view.substr(1);
      }

      // Validate that the value (excluding an optional '+' or '-' initial character) is an integer
      if (view.empty() || !std::ranges::all_of(view, [](char8 c) { return text::IsASCIIDigit(c); }))
      {
        return;
      }

      switch (syntax)
      {
        case ScriptLevelSyntax::AddUnsigned:
        case ScriptLevelSyntax::AddMinusUnsigned:
        {
          StringBuilder builder;
          builder.Append(u8"add(");
          if (syntax == ScriptLevelSyntax::AddMinusUnsigned)
          {
            builder.Append(u8'-');
          }
          builder.Append(view);
          builder.Append(u8')');
          AddPropertyToPresentationalHintStyle(style, css::PropertyId::MathDepth, builder.ToString());
          break;
        }
        case ScriptLevelSyntax::Unsigned:
        {
          AddPropertyToPresentationalHintStyle(style, css::PropertyId::MathDepth, string);
          break;
        }
      }
      return;
    }

    StyledElement::CollectPresentationalHintsForAttribute(localName, namespaceURI, value, style);
  }

#pragma endregion

  void MathMLElement::OnInsert() noexcept
  {
    StyledElement::OnInsert();
    html::FocusAlgorithms::AutofocusInsertionSteps(*this);
  }

  bool MathMLElement::ChildShouldCreateRenderer(const Node &child) const noexcept
  {
    // In general, only MathML children are allowed. Text nodes are only visible in token MathML elements.
    return Is<MathMLElement>(child);
  }
}
