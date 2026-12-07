/*
 * Copyright (C) 2021 Apple Inc. All rights reserved.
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

#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Modules/TypedOM/CSSStyleValue.hpp"
#include "Krystal.Web/Css/Properties/PropertyId.hpp"
#include "Krystal.Web/Dom/Types/ExceptionOr.hpp"

namespace krys::web::css
{
  class Property;
  struct ValueNumber;
}

namespace krys::web::style
{
  class CustomProperty;
}

namespace krys::web
{
  class CSSNumericValue;
  class Document;
  class RenderStyle;

  /// @brief A style value, or a string to parse as one or more.
  using CSSStyleValueOrString = Variant<RefPtr<CSSStyleValue>, CSSOMString>;

  /// @brief Parses CSS text into Typed OM values, and reifies CSS values as them.
  struct CSSStyleValueFactory
  {
    /// @brief Reifies @p number, giving null if its unit isn't one the Typed OM can name.
    KRYS_NODISCARD static ExceptionOr<RefPtr<CSSNumericValue>>
      ReifyNumber(const css::ValueNumber &number) noexcept;

    /// @brief Reifies the value @p property declares, or its first item if it's a list-valued property's.
    /// @see https://drafts.css-houdini.org/css-typed-om/#reify-as-a-cssstylevalue
    KRYS_NODISCARD static ExceptionOr<Ref<CSSStyleValue>> ReifyValue(Document &document,
                                                                     const css::Property &property) noexcept;

    /// @brief Reifies @p property's computed value in @p style, or gives null if it's the guaranteed-invalid
    /// value.
    KRYS_NODISCARD static RefPtr<CSSStyleValue> ReifyCustomProperty(Document &document,
                                                                    const style::CustomProperty &property,
                                                                    const RenderStyle &style) noexcept;

    /// @brief Parses @p cssText as a value of @p property, then reifies its first iteration, or each of them
    /// if
    /// @p parseMultiple.
    /// @return A `TypeError` if @p property isn't a property or @p cssText doesn't parse as its value.
    /// @see https://drafts.css-houdini.org/css-typed-om/#parse-a-cssstylevalue
    KRYS_NODISCARD static ExceptionOr<List<Ref<CSSStyleValue>>> ParseStyleValue(Document &document,
                                                                                CSSOMStringView property,
                                                                                CSSOMStringView cssText,
                                                                                bool parseMultiple) noexcept;

    /// @brief A shorthand's value, from its serialisation: an unparsed value if it references variables,
    /// otherwise a generic style value. Null if @p serialisation is.
    KRYS_NODISCARD static RefPtr<CSSStyleValue>
      ConstructStyleValueForShorthandSerialisation(const CSSOMString &serialisation) noexcept;

    /// @brief @p values as style values for @p property, the strings among them parsed as each of their
    /// iterations.
    KRYS_NODISCARD static ExceptionOr<List<Ref<CSSStyleValue>>>
      ListFromStyleValuesOrStrings(Document &document, CSSOMStringView property,
                                   List<CSSStyleValueOrString> values) noexcept;
  };
}
