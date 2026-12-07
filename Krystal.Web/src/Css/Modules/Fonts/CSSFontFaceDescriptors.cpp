/*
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
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. ``AS IS'' AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL APPLE INC. OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/Css/Modules/Fonts/CSSFontFaceDescriptors.hpp"
#include "Krystal.Core/Strings/ASCII.hpp"
#include "Krystal.Web/Css/Internals/Rules/Rule.hpp"
#include "Krystal.Web/Css/Modules/Fonts/CSSFontFaceRule.hpp"
#include "Krystal.Web/Css/Modules/Syntax/Parser.hpp"
#include "Krystal.Web/Css/Modules/Syntax/ParserContext.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/SerialisationContext.hpp"
#include "Krystal.Web/Css/Properties/Descriptors.hpp"
#include "Krystal.Web/Dom/Types/ExceptionOr.hpp"

namespace krys::web
{
  CSSFontFaceDescriptors::CSSFontFaceDescriptors(css::FontFaceRule &rule,
                                                 CSSFontFaceRule &parentRule) noexcept
      : RuleCSSDescriptors(parentRule), _rule(ShareRef(rule))
  {
  }

  CSSFontFaceDescriptors::~CSSFontFaceDescriptors() noexcept = default;

  Ref<CSSFontFaceDescriptors> CSSFontFaceDescriptors::Create(css::FontFaceRule &rule,
                                                             CSSFontFaceRule &parentRule) noexcept
  {
    return AdoptRef(*new CSSFontFaceDescriptors(rule, parentRule));
  }

  css::RuleType CSSFontFaceDescriptors::GetRuleType() const noexcept
  {
    return css::RuleType::FontFace;
  }

  void CSSFontFaceDescriptors::Reattach(css::FontFaceRule &rule) noexcept
  {
    _rule = ShareRef(rule);
  }

  CSSOMString CSSFontFaceDescriptors::GetDescriptor(css::DescriptorId id) const noexcept
  {
    return _rule->DescriptorText(id, css::DefaultSerialisationContext());
  }

  ExceptionOr<void> CSSFontFaceDescriptors::SetDescriptor(css::DescriptorId id,
                                                          const CSSOMString &value) noexcept
  {
    if (WillMutate())
    {
      _rule->SetDescriptor(id, value, CssParserContext());
      DidMutate();
    }
    return {};
  }

#pragma region CSSStyleDeclaration

  uint32 CSSFontFaceDescriptors::Length() const noexcept
  {
    return static_cast<uint32>(_rule->Descriptors().Order.size());
  }

  CSSOMString CSSFontFaceDescriptors::Item(uint32 index) const noexcept
  {
    const auto &order = _rule->Descriptors().Order;
    return index < order.size() ? CSSOMString(css::ToString(order[index])) : CSSOMString();
  }

  CSSOMString CSSFontFaceDescriptors::GetPropertyValue(const CSSOMString &propertyName) noexcept
  {
    return GetDescriptor(css::specified::FontFaceDescriptors::Find(propertyName));
  }

  CSSOMString CSSFontFaceDescriptors::GetPropertyPriority(const CSSOMString &) noexcept
  {
    // Descriptors don't allow !important.
    return {};
  }

  ExceptionOr<void> CSSFontFaceDescriptors::SetProperty(const CSSOMString &propertyName,
                                                        const CSSOMString &value,
                                                        const CSSOMString &priority) noexcept
  {
    auto id = css::specified::FontFaceDescriptors::Find(propertyName);
    if (id == css::DescriptorId::Invalid
        || (!priority.empty() && !text::IsASCIICaselessEqual(CSSOMStringView(priority), u8"important")))
    {
      return {};
    }
    return SetDescriptor(id, value);
  }

  ExceptionOr<CSSOMString> CSSFontFaceDescriptors::RemoveProperty(const CSSOMString &propertyName) noexcept
  {
    auto id = css::specified::FontFaceDescriptors::Find(propertyName);
    if (id == css::DescriptorId::Invalid || !WillMutate())
    {
      return CSSOMString();
    }

    auto value = GetDescriptor(id);
    _rule->RemoveDescriptor(id);
    DidMutate();
    return value;
  }

  CSSOMString CSSFontFaceDescriptors::CssText() const noexcept
  {
    return _rule->DescriptorsText(css::DefaultSerialisationContext());
  }

  ExceptionOr<void> CSSFontFaceDescriptors::SetCssText(const CSSOMString &text) noexcept
  {
    if (WillMutate())
    {
      _rule->SetDescriptors(css::Parser::ParseFontFaceDescriptors(text, CssParserContext()));
      DidMutate();
    }
    return {};
  }

#pragma endregion

#pragma region Descriptors

  // @font-face 'src'
  CSSOMString CSSFontFaceDescriptors::Src() const noexcept
  {
    return GetDescriptor(css::DescriptorId::FontFaceSrc);
  }

  ExceptionOr<void> CSSFontFaceDescriptors::SetSrc(const CSSOMString &value) noexcept
  {
    return SetDescriptor(css::DescriptorId::FontFaceSrc, value);
  }

  // @font-face 'fontFamily'
  CSSOMString CSSFontFaceDescriptors::FontFamily() const noexcept
  {
    return GetDescriptor(css::DescriptorId::FontFaceFontFamily);
  }

  ExceptionOr<void> CSSFontFaceDescriptors::SetFontFamily(const CSSOMString &value) noexcept
  {
    return SetDescriptor(css::DescriptorId::FontFaceFontFamily, value);
  }

  // @font-face 'font-style'
  CSSOMString CSSFontFaceDescriptors::FontStyle() const noexcept
  {
    return GetDescriptor(css::DescriptorId::FontFaceFontStyle);
  }

  ExceptionOr<void> CSSFontFaceDescriptors::SetFontStyle(const CSSOMString &value) noexcept
  {
    return SetDescriptor(css::DescriptorId::FontFaceFontStyle, value);
  }

  // @font-face 'font-weight'
  CSSOMString CSSFontFaceDescriptors::FontWeight() const noexcept
  {
    return GetDescriptor(css::DescriptorId::FontFaceFontWeight);
  }

  ExceptionOr<void> CSSFontFaceDescriptors::SetFontWeight(const CSSOMString &value) noexcept
  {
    return SetDescriptor(css::DescriptorId::FontFaceFontWeight, value);
  }

  // @font-face 'font-width'
  CSSOMString CSSFontFaceDescriptors::FontWidth() const noexcept
  {
    return GetDescriptor(css::DescriptorId::FontFaceFontWidth);
  }

  ExceptionOr<void> CSSFontFaceDescriptors::SetFontWidth(const CSSOMString &value) noexcept
  {
    return SetDescriptor(css::DescriptorId::FontFaceFontWidth, value);
  }

  // @font-face 'size-adjust'
  CSSOMString CSSFontFaceDescriptors::SizeAdjust() const noexcept
  {
    return GetDescriptor(css::DescriptorId::FontFaceSizeAdjust);
  }

  ExceptionOr<void> CSSFontFaceDescriptors::SetSizeAdjust(const CSSOMString &value) noexcept
  {
    return SetDescriptor(css::DescriptorId::FontFaceSizeAdjust, value);
  }

  // @font-face 'unicode-range'
  CSSOMString CSSFontFaceDescriptors::UnicodeRange() const noexcept
  {
    return GetDescriptor(css::DescriptorId::FontFaceUnicodeRange);
  }

  ExceptionOr<void> CSSFontFaceDescriptors::SetUnicodeRange(const CSSOMString &value) noexcept
  {
    return SetDescriptor(css::DescriptorId::FontFaceUnicodeRange, value);
  }

  // @font-face 'font-feature-settings'
  CSSOMString CSSFontFaceDescriptors::FontFeatureSettings() const noexcept
  {
    return GetDescriptor(css::DescriptorId::FontFaceFontFeatureSettings);
  }

  ExceptionOr<void> CSSFontFaceDescriptors::SetFontFeatureSettings(const CSSOMString &value) noexcept
  {
    return SetDescriptor(css::DescriptorId::FontFaceFontFeatureSettings, value);
  }

  // @font-face 'font-display'
  CSSOMString CSSFontFaceDescriptors::FontDisplay() const noexcept
  {
    return GetDescriptor(css::DescriptorId::FontFaceFontDisplay);
  }

  ExceptionOr<void> CSSFontFaceDescriptors::SetFontDisplay(const CSSOMString &value) noexcept
  {
    return SetDescriptor(css::DescriptorId::FontFaceFontDisplay, value);
  }

#pragma endregion
}
