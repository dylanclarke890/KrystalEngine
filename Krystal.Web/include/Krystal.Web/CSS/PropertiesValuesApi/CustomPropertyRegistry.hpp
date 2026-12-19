/*
 * Copyright (C) 2022 Apple Inc. All rights reserved.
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
#include "Krystal.Core/Containers/HashMap.hpp"
#include "Krystal.Core/Macros.hpp"
#include "Krystal.Core/Memory/UniquePtr.hpp"
#include "Krystal.Core/Types/Expected.hpp"
#include "Krystal.Core/Types/Pair.hpp"
#include "Krystal.Web/CSS/CSSOM/Rule.hpp"
#include "Krystal.Web/CSS/PropertiesValuesApi/RegisteredCustomProperty.hpp"

namespace krys::web::css
{
  class ComputedStyle;
}

namespace krys::web
{
  class Document;
}

namespace krys::web::css::computed
{
  class CustomProperty;
}

namespace krys::web::css
{
  class TreeScopeStyle;

  /// @brief The custom properties registered in a scope, from the API and from `@property` rules, and a style
  /// holding their initial values.
  class CustomPropertyRegistry
  {
    KRYS_NON_COPY_MOVABLE(CustomPropertyRegistry);

  public:
    enum class ViewportUnitDependency : bool
    {
      No,
      Yes,
    };

    enum class ParseInitialValueError : uint8
    {
      NotComputationallyIndependent,
      DidNotParse,
    };

  private:
    TreeScopeStyle &_scope;

    HashMap<CSSOMStringAtom, UniquePtr<RegisteredCustomProperty>> _propertiesFromAPI;
    HashMap<CSSOMStringAtom, UniquePtr<RegisteredCustomProperty>> _propertiesFromStylesheet;

    mutable UniquePtr<ComputedStyle> _initialValuePrototypeStyle;
    mutable bool _hasInvalidPrototypeStyle {false};

  public:
    explicit CustomPropertyRegistry(TreeScopeStyle &) noexcept;

    ~CustomPropertyRegistry() noexcept;

    KRYS_NODISCARD const RegisteredCustomProperty *Get(const CSSOMStringAtom &) const noexcept;

    KRYS_NODISCARD bool IsInherited(const CSSOMStringAtom &) const noexcept;

    bool RegisterFromAPI(RegisteredCustomProperty &&) noexcept;

    void RegisterFromStylesheet(const PropertyRule::Descriptor &) noexcept;

    void ClearRegisteredFromStylesheets() noexcept;

    KRYS_NODISCARD const ComputedStyle &InitialValuePrototypeStyle() const noexcept;

    bool InvalidatePropertiesWithViewportUnits(Document &) noexcept;

    KRYS_NODISCARD static Expected<Pair<RefPtr<const computed::CustomProperty>, ViewportUnitDependency>,
                                   ParseInitialValueError>
      ParseInitialValue(const Document &, const CSSOMStringAtom &propertyName, const CustomPropertySyntax &,
                        TokenRange) noexcept;

  private:
    void Invalidate(const CSSOMStringAtom &) noexcept;

    void NotifyAnimationsOfCustomPropertyRegistration(const CSSOMStringAtom &) noexcept;
  };
}
