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
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordEnum.hpp"

namespace krys::web::css::computed
{
  /// @brief Whether and how white space is collapsed.
  /// @see https://drafts.csswg.org/css-text-4/#propdef-white-space-collapse
  enum class WhiteSpaceCollapse : uint8
  {
    Collapse,
    Preserve,
    PreserveBreaks,
    PreserveSpaces,
    BreakSpaces,
  };

  consteval WhiteSpaceCollapse MaxEnumValue(WhiteSpaceCollapse) noexcept
  {
    return WhiteSpaceCollapse::BreakSpaces;
  }

  consteval auto EnumKeywords(WhiteSpaceCollapse) noexcept
  {
    return KeywordTable<WhiteSpaceCollapse>({
      {WhiteSpaceCollapse::Collapse, KeywordId::Collapse},
      {WhiteSpaceCollapse::Preserve, KeywordId::Preserve},
      {WhiteSpaceCollapse::PreserveBreaks, KeywordId::PreserveBreaks},
      {WhiteSpaceCollapse::PreserveSpaces, KeywordId::PreserveSpaces},
      {WhiteSpaceCollapse::BreakSpaces, KeywordId::BreakSpaces},
    });
  }

  /// @brief Whether @p collapse keeps segment breaks, which `preserve-spaces` turns into spaces.
  KRYS_NODISCARD constexpr bool PreservesNewlines(WhiteSpaceCollapse collapse) noexcept
  {
    return collapse == WhiteSpaceCollapse::Preserve || collapse == WhiteSpaceCollapse::PreserveBreaks
           || collapse == WhiteSpaceCollapse::BreakSpaces;
  }

  /// @brief Whether @p collapse collapses spaces and tabs.
  KRYS_NODISCARD constexpr bool CollapsesWhiteSpace(WhiteSpaceCollapse collapse) noexcept
  {
    return collapse == WhiteSpaceCollapse::Collapse || collapse == WhiteSpaceCollapse::PreserveBreaks;
  }

  KRYS_NODISCARD constexpr WhiteSpaceCollapse InitialWhiteSpaceCollapse() noexcept
  {
    return WhiteSpaceCollapse::Collapse;
  }
}
