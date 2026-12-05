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

#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/Css/Values/KeywordMappings.hpp"

namespace krys::web::css::computed
{
  /// @brief Which of its parent's baselines an inline-level box aligns to.
  // <'alignment-baseline'> = baseline | text-bottom | alphabetic | ideographic | middle | central |
  // mathematical | text-top
  // https://drafts.csswg.org/css-inline-3/#propdef-alignment-baseline
  enum class AlignmentBaseline : uint8
  {
    Baseline,
    BeforeEdge,
    TextBeforeEdge,
    Middle,
    Central,
    AfterEdge,
    TextAfterEdge,
    Ideographic,
    Alphabetic,
    Hanging,
    Mathematical,
  };

  consteval AlignmentBaseline MaxEnumValue(AlignmentBaseline) noexcept
  {
    return AlignmentBaseline::Mathematical;
  }
}

namespace krys::web
{
#define KRYS_MAPPING_TYPE css::computed::AlignmentBaseline
#define KRYS_MAPPING_FOR_EACH(CASE)                                                                          \
  CASE(AfterEdge)                                                                                            \
  CASE(Alphabetic)                                                                                           \
  CASE(Baseline)                                                                                             \
  CASE(BeforeEdge)                                                                                           \
  CASE(Central)                                                                                              \
  CASE(Hanging) CASE(Ideographic) CASE(Mathematical) CASE(Middle) CASE(TextAfterEdge) CASE(TextBeforeEdge)
  KRYS_DEFINE_TO_FROM_VALUE_ID_FUNCTIONS
#undef KRYS_MAPPING_TYPE
#undef KRYS_MAPPING_FOR_EACH
}
