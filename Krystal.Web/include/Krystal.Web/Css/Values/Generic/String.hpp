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
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/CSSOM/CSSOMString.hpp"
#include "Krystal.Web/Css/Values/Traits/CollectDependencies.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/Serialise.hpp"

/// @file
/// @brief Strings as `<string>` values.
/// @see https://drafts.csswg.org/css-values/#strings

namespace krys::web::css
{
  template <>
  struct traits::Parse<CSSOMString>
  {
    KRYS_NODISCARD Maybe<CSSOMString> operator()(TokenRange &, PropertyParserState &,
                                                 const NumberParsingOptions &) noexcept;
  };

  template <>
  struct traits::Serialise<CSSOMString>
  {
    void operator()(StringBuilder &builder, const CSSOMString &value) noexcept;
  };

  template <>
  struct traits::CollectDependencies<CSSOMString>
  {
    constexpr void operator()(ComputedStyleDependencies &, const CSSOMString &) noexcept
    {
    }
  };

  template <>
  struct traits::Parse<CSSOMStringAtom>
  {
    KRYS_NODISCARD Maybe<CSSOMStringAtom> operator()(TokenRange &, PropertyParserState &,
                                                     const NumberParsingOptions &) noexcept;
  };

  template <>
  struct traits::Serialise<CSSOMStringAtom>
  {
    void operator()(StringBuilder &builder, const CSSOMStringAtom &value) noexcept;
  };

  template <>
  struct traits::CollectDependencies<CSSOMStringAtom>
  {
    constexpr void operator()(ComputedStyleDependencies &, const CSSOMStringAtom &) noexcept
    {
    }
  };
}
