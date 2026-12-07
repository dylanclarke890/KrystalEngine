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

#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/TypeCast.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/RuleCSSDescriptors.hpp"

namespace krys::web::css
{
  class FontFaceRule;

  enum class DescriptorId : uint8;
}

namespace krys::web
{
  class CSSFontFaceRule;

  /// @brief The descriptors of an `@font-face` rule, exposed to scripts.
  /// @see https://drafts.csswg.org/css-fonts/#cssfontfacedescriptors
  class CSSFontFaceDescriptors final : public RuleCSSDescriptors
  {
  private:
    Ref<css::FontFaceRule> _rule;

    CSSFontFaceDescriptors(css::FontFaceRule &rule, CSSFontFaceRule &parentRule) noexcept;

  public:
    ~CSSFontFaceDescriptors() noexcept override;

    KRYS_NODISCARD static Ref<CSSFontFaceDescriptors> Create(css::FontFaceRule &rule,
                                                             CSSFontFaceRule &parentRule) noexcept;

    KRYS_NODISCARD StyleDeclarationType GetStyleDeclarationType() const noexcept final
    {
      return StyleDeclarationType::FontFace;
    }

    KRYS_NODISCARD CSSOMString Src() const noexcept;

    ExceptionOr<void> SetSrc(const CSSOMString &value) noexcept;

    KRYS_NODISCARD CSSOMString FontFamily() const noexcept;

    ExceptionOr<void> SetFontFamily(const CSSOMString &value) noexcept;

    KRYS_NODISCARD CSSOMString FontStyle() const noexcept;

    ExceptionOr<void> SetFontStyle(const CSSOMString &value) noexcept;

    KRYS_NODISCARD CSSOMString FontWeight() const noexcept;

    ExceptionOr<void> SetFontWeight(const CSSOMString &value) noexcept;

    KRYS_NODISCARD CSSOMString FontWidth() const noexcept;

    ExceptionOr<void> SetFontWidth(const CSSOMString &value) noexcept;

    KRYS_NODISCARD CSSOMString SizeAdjust() const noexcept;

    ExceptionOr<void> SetSizeAdjust(const CSSOMString &value) noexcept;

    KRYS_NODISCARD CSSOMString UnicodeRange() const noexcept;

    ExceptionOr<void> SetUnicodeRange(const CSSOMString &value) noexcept;

    KRYS_NODISCARD CSSOMString FontFeatureSettings() const noexcept;

    ExceptionOr<void> SetFontFeatureSettings(const CSSOMString &value) noexcept;

    KRYS_NODISCARD CSSOMString FontDisplay() const noexcept;

    ExceptionOr<void> SetFontDisplay(const CSSOMString &value) noexcept;

    void Reattach(css::FontFaceRule &rule) noexcept;

  private:
    KRYS_NODISCARD uint32 Length() const noexcept final;

    KRYS_NODISCARD CSSOMString Item(uint32 index) const noexcept final;

    KRYS_NODISCARD CSSOMString GetPropertyValue(const CSSOMString &propertyName) noexcept final;

    KRYS_NODISCARD CSSOMString GetPropertyPriority(const CSSOMString &propertyName) noexcept final;

    ExceptionOr<void> SetProperty(const CSSOMString &propertyName, const CSSOMString &value,
                                  const CSSOMString &priority) noexcept final;

    ExceptionOr<CSSOMString> RemoveProperty(const CSSOMString &propertyName) noexcept final;

    KRYS_NODISCARD CSSOMString CssText() const noexcept final;

    ExceptionOr<void> SetCssText(const CSSOMString &text) noexcept final;

    KRYS_NODISCARD CSSOMString GetDescriptor(css::DescriptorId id) const noexcept;

    ExceptionOr<void> SetDescriptor(css::DescriptorId id, const CSSOMString &value) noexcept;

    KRYS_NODISCARD css::RuleType GetRuleType() const noexcept final;
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::CSSFontFaceDescriptors)
  KRYS_NODISCARD static bool IsType(const krys::web::CSSStyleDeclaration &declaration) noexcept
  {
    return declaration.GetStyleDeclarationType() == krys::web::StyleDeclarationType::FontFace;
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END()
