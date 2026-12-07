/*
 * Copyright (C) 2018 Apple Inc. All rights reserved.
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
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/EnumSet.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Enum.hpp"
#include "Krystal.Core/Memory/RefCounted.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Memory/UniquePtr.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Core/TypeCast.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/CSSOMString.hpp"
#include "Krystal.Web/Css/Properties/PropertyId.hpp"
#include "Krystal.Web/Dom/Types/ExceptionOr.hpp"

namespace krys::web
{
  class Document;

  /// @brief The kinds of Typed OM values.
  enum class CSSStyleValueType : uint8
  {
    CSSStyleValue,
    CSSImageValue,
    CSSTransformValue,
    CSSMathClamp,
    CSSMathInvert,
    CSSMathMin,
    CSSMathMax,
    CSSMathNegate,
    CSSMathProduct,
    CSSMathSum,
    CSSColor,
    CSSHSL,
    CSSHWB,
    CSSLab,
    CSSLCH,
    CSSOKLCH,
    CSSOKLab,
    CSSRGB,
    CSSUnitValue,
    CSSUnparsedValue,
    CSSKeywordValue,
  };
}

namespace krys::web::css
{
  class Property;

  KRYS_NODISCARD constexpr bool IsCSSNumericValue(CSSStyleValueType type) noexcept
  {
    switch (type)
    {
      case CSSStyleValueType::CSSMathClamp:
      case CSSStyleValueType::CSSMathInvert:
      case CSSStyleValueType::CSSMathMin:
      case CSSStyleValueType::CSSMathMax:
      case CSSStyleValueType::CSSMathNegate:
      case CSSStyleValueType::CSSMathProduct:
      case CSSStyleValueType::CSSMathSum:
      case CSSStyleValueType::CSSUnitValue:
      {
        return true;
      }
      case CSSStyleValueType::CSSStyleValue:
      case CSSStyleValueType::CSSImageValue:
      case CSSStyleValueType::CSSTransformValue:
      case CSSStyleValueType::CSSUnparsedValue:
      case CSSStyleValueType::CSSKeywordValue:
      case CSSStyleValueType::CSSColor:
      case CSSStyleValueType::CSSHSL:
      case CSSStyleValueType::CSSHWB:
      case CSSStyleValueType::CSSLab:
      case CSSStyleValueType::CSSLCH:
      case CSSStyleValueType::CSSOKLab:
      case CSSStyleValueType::CSSOKLCH:
      case CSSStyleValueType::CSSRGB:
      {
        break;
      }
    }
    return false;
  }

  KRYS_NODISCARD constexpr bool IsCSSMathValue(CSSStyleValueType type) noexcept
  {
    switch (type)
    {
      case CSSStyleValueType::CSSMathClamp:
      case CSSStyleValueType::CSSMathInvert:
      case CSSStyleValueType::CSSMathMin:
      case CSSStyleValueType::CSSMathMax:
      case CSSStyleValueType::CSSMathNegate:
      case CSSStyleValueType::CSSMathProduct:
      case CSSStyleValueType::CSSMathSum:
      {
        return true;
      }
      case CSSStyleValueType::CSSUnitValue:
      case CSSStyleValueType::CSSStyleValue:
      case CSSStyleValueType::CSSImageValue:
      case CSSStyleValueType::CSSTransformValue:
      case CSSStyleValueType::CSSUnparsedValue:
      case CSSStyleValueType::CSSKeywordValue:
      case CSSStyleValueType::CSSColor:
      case CSSStyleValueType::CSSHSL:
      case CSSStyleValueType::CSSHWB:
      case CSSStyleValueType::CSSLab:
      case CSSStyleValueType::CSSLCH:
      case CSSStyleValueType::CSSOKLab:
      case CSSStyleValueType::CSSOKLCH:
      case CSSStyleValueType::CSSRGB:
      {
        break;
      }
    }
    return false;
  }

  KRYS_NODISCARD constexpr bool IsCSSColorValue(CSSStyleValueType type) noexcept
  {
    switch (type)
    {
      case CSSStyleValueType::CSSColor:
      case CSSStyleValueType::CSSHSL:
      case CSSStyleValueType::CSSHWB:
      case CSSStyleValueType::CSSLab:
      case CSSStyleValueType::CSSLCH:
      case CSSStyleValueType::CSSOKLab:
      case CSSStyleValueType::CSSOKLCH:
      case CSSStyleValueType::CSSRGB:
      {
        return true;
      }
      case CSSStyleValueType::CSSMathClamp:
      case CSSStyleValueType::CSSMathInvert:
      case CSSStyleValueType::CSSMathMin:
      case CSSStyleValueType::CSSMathMax:
      case CSSStyleValueType::CSSMathNegate:
      case CSSStyleValueType::CSSMathProduct:
      case CSSStyleValueType::CSSMathSum:
      case CSSStyleValueType::CSSUnitValue:
      case CSSStyleValueType::CSSStyleValue:
      case CSSStyleValueType::CSSImageValue:
      case CSSStyleValueType::CSSTransformValue:
      case CSSStyleValueType::CSSUnparsedValue:
      case CSSStyleValueType::CSSKeywordValue:
      {
        break;
      }
    }
    return false;
  }
}

namespace krys::web
{
  /// @brief How a value nested in a math value is serialised.
  enum class SerialisationArguments : uint8
  {
    Nested,
    WithoutParentheses,
  };

  consteval SerialisationArguments MaxEnumValue(SerialisationArguments) noexcept
  {
    return SerialisationArguments::WithoutParentheses;
  }

  /// @brief A CSS value as the Typed OM represents it.
  /// @see https://drafts.css-houdini.org/css-typed-om/#cssstylevalue
  class CSSStyleValue : public RefCounted<CSSStyleValue>
  {
    KRYS_NON_COPY_MOVABLE(CSSStyleValue);

  private:
    // A value that the Typed OM has no class for has one of these.

    /// @brief The declaration of a longhand that the value is of.
    /// @see https://drafts.css-houdini.org/css-typed-om/#dom-cssstylevalue-associatedproperty-slot
    UniquePtr<const css::Property> _declaration;
    /// @brief The text of a value that isn't a longhand's, such as a shorthand's.
    CSSOMString _cssText;

  public:
    virtual ~CSSStyleValue() noexcept;

    /// @brief @p declaration's value, which the Typed OM has no class for. Only its property can be set to
    /// it.
    KRYS_NODISCARD static Ref<CSSStyleValue> Create(const css::Property &declaration) noexcept;

    /// @brief A value that the Typed OM has no class for and that isn't a longhand's, from its serialisation.
    KRYS_NODISCARD static Ref<CSSStyleValue> Create(CSSOMString cssText) noexcept;

    /// @brief Parses @p cssText as a value of @p property, reified.
    /// @return A `TypeError` if @p property isn't a property or @p cssText doesn't parse as its value.
    /// @see https://drafts.css-houdini.org/css-typed-om/#dom-cssstylevalue-parse
    KRYS_NODISCARD static ExceptionOr<Ref<CSSStyleValue>> Parse(Document &document, CSSOMStringView property,
                                                                CSSOMStringView cssText) noexcept;

    /// @brief Parses @p cssText as a value of @p property, each of its iterations reified.
    /// @see https://drafts.css-houdini.org/css-typed-om/#dom-cssstylevalue-parseall
    KRYS_NODISCARD static ExceptionOr<List<Ref<CSSStyleValue>>>
      ParseAll(Document &document, CSSOMStringView property, CSSOMStringView cssText) noexcept;

    /// @see https://drafts.css-houdini.org/css-typed-om/#stylevalue-serialization
    KRYS_NODISCARD CSSOMString ToString() const noexcept;

    virtual void Serialise(StringBuilder &builder,
                           EnumSet<SerialisationArguments> arguments = {}) const noexcept;

    KRYS_NODISCARD virtual CSSStyleValueType StyleValueType() const noexcept
    {
      return CSSStyleValueType::CSSStyleValue;
    }

    /// @brief The declaration of longhand @p property with this value, or null if it can't have it.
    /// @see https://drafts.css-houdini.org/css-typed-om/#create-an-internal-representation
    KRYS_NODISCARD virtual Maybe<css::Property> ToDeclaration(css::PropertyId property) const noexcept;

  protected:
    explicit CSSStyleValue(const css::Property &declaration) noexcept;

    explicit CSSStyleValue(CSSOMString cssText) noexcept;

    CSSStyleValue() noexcept;
  };
}
