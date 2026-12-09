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

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Traits/CollectDependencies.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/Serialise.hpp"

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
  using UnicodeRanges = CommaSeparated<SmallList<UnicodeRange, 0>>;
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::UnicodeRange>
  {
    KRYS_NODISCARD Maybe<specified::UnicodeRange> operator()(TokenRange &, PropertyParserState &,
                                                             const NumberParsingOptions &) noexcept;
  };

  template <>
  struct Serialise<specified::UnicodeRange>
  {
    void operator()(StringBuilder &builder, const specified::UnicodeRange &value) noexcept;
  };

  template <>
  struct CollectDependencies<specified::UnicodeRange>
  {
    constexpr void operator()(ComputedStyleDependencies &, const specified::UnicodeRange &) noexcept
    {
    }
  };
}
