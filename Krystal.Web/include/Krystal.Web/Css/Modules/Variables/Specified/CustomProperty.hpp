/*
 * Copyright (C) 2015-2021 Apple Inc. All rights reserved.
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
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Modules/Values/GlobalKeyword.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Modules/Variables/VariableData.hpp"
#include "Krystal.Web/Css/Modules/Variables/VariableReference.hpp"

namespace krys::web::css::specified
{
  /// @brief What is declared for a custom property (`--name`): unresolved references, tokens, or a CSS-wide
  /// keyword.
  struct CustomProperty
  {
    CSSOMStringAtom Name;
    Variant<Ref<VariableReference>, Ref<VariableData>, GlobalKeyword> Value;

    /// @brief A declaration of @p name without any tokens.
    KRYS_NODISCARD static CustomProperty CreateEmpty(const CSSOMStringAtom &name) noexcept;

    KRYS_NODISCARD bool IsVariableReference() const noexcept
    {
      return std::holds_alternative<Ref<VariableReference>>(Value);
    }

    KRYS_NODISCARD Maybe<GlobalKeyword> TryGlobalKeyword() const noexcept;

    KRYS_NODISCARD bool IsCurrentColor() const noexcept;

    KRYS_NODISCARD bool operator==(const CustomProperty &other) const noexcept;
  };
}

namespace krys::web::css
{
  template <>
  struct Serialiser<specified::CustomProperty>
  {
    void operator()(StringBuilder &builder, const SerialisationContext &context,
                    const specified::CustomProperty &value) noexcept;
  };

  template <>
  struct ComputedStyleDependenciesCollector<specified::CustomProperty>
  {
    void operator()(ComputedStyleDependencies &, const specified::CustomProperty &) noexcept
    {
    }
  };

  extern template struct SpecifiedType<specified::CustomProperty>;
}
