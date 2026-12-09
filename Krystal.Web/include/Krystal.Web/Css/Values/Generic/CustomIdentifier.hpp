/*
 * Copyright (C) 2024-2025 Samuel Weinig <sam@webkit.org>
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
#include "Krystal.Core/Hashing/FastHash.hpp"
#include "Krystal.Core/Types/Markable.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/CSSOM/CSSOMString.hpp"
#include "Krystal.Web/Css/Values/Traits/CollectDependencies.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/Serialise.hpp"

namespace krys::web::css
{
  /// @brief An identifier that the author chose, such as the name of an animation.
  struct CustomIdentifier
  {
    CSSOMStringAtom Value;

    KRYS_NODISCARD bool operator==(const CustomIdentifier &) const noexcept = default;

    KRYS_NODISCARD bool operator==(const CSSOMStringAtom &other) const noexcept
    {
      return Value == other;
    }
  };
}

namespace krys::web::css::traits
{
  /// @note The keywords that are valid wherever a value is, and `default`, aren't identifiers. A property
  /// that has keywords of its own has to rule those out.
  template <>
  struct Parse<CustomIdentifier>
  {
    KRYS_NODISCARD Maybe<CustomIdentifier> operator()(TokenRange &, PropertyParserState &,
                                                      const NumberParsingOptions &) noexcept;
  };

  template <>
  struct Serialise<CustomIdentifier>
  {
    void operator()(StringBuilder &builder, const CustomIdentifier &value) noexcept;
  };

  template <>
  struct CollectDependencies<CustomIdentifier>
  {
    constexpr void operator()(ComputedStyleDependencies &, const CustomIdentifier &) noexcept
    {
    }
  };
}

namespace krys
{
  template <>
  struct MarkableTraits<web::css::CustomIdentifier>
  {
    KRYS_NODISCARD static bool IsEmptyValue(const web::css::CustomIdentifier &identifier) noexcept
    {
      return identifier.Value == null;
    }

    KRYS_NODISCARD static web::css::CustomIdentifier EmptyValue() noexcept
    {
      return {null};
    }
  };

  template <>
  struct FastHash<web::css::CustomIdentifier>
  {
    KRYS_NODISCARD size_t operator()(const web::css::CustomIdentifier &identifier) const noexcept
    {
      return FastHash<web::CSSOMStringAtom> {}(identifier.Value);
    }
  };
}
