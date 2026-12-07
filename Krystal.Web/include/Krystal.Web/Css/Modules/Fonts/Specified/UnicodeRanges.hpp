/*
 * Copyright (C) 2008 Apple Inc. All rights reserved.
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

#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/Css/Values/Aggregates.hpp"
#include "Krystal.Web/Css/Values/TypedValue.hpp"
#include "Krystal.Web/Css/Values/Types.hpp"

namespace krys::web::css::specified
{
  // <urange>
  /// @brief The code points from @p From to @p To, inclusive.
  // https://drafts.csswg.org/css-syntax-3/#urange-syntax
  struct UnicodeRange
  {
    char32 From;
    char32 To;

    KRYS_NODISCARD bool operator==(const UnicodeRange &) const noexcept = default;
  };

  // <'unicode-range'> = <urange>#
  // https://drafts.csswg.org/css-fonts-4/#descdef-font-face-unicode-range
  using UnicodeRanges = CommaSeparatedList<UnicodeRange>;
}

namespace krys::web::css
{
  template <>
  struct Serialiser<specified::UnicodeRange>
  {
    void operator()(StringBuilder &builder, const SerialisationContext &context,
                    const specified::UnicodeRange &value) noexcept;
  };

  template <>
  struct ComputedStyleDependenciesCollector<specified::UnicodeRange>
  {
    constexpr void operator()(ComputedStyleDependencies &, const specified::UnicodeRange &) noexcept
    {
    }
  };

  template <>
  struct ValueChildrenVisitor<specified::UnicodeRange>
  {
    KRYS_NODISCARD constexpr IterationStatus operator()(KRYS_NOESCAPE const Func<IterationStatus(Value &)> &,
                                                        const specified::UnicodeRange &) noexcept
    {
      return IterationStatus::Continue;
    }
  };

  // Instantiated in UnicodeRanges.cpp.
  extern template class TypedValue<specified::UnicodeRanges>;
}
