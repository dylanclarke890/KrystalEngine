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
#include "Krystal.Core/Containers/FixedList.hpp"
#include "Krystal.Web/CSS/Values/Generic/ListOrNone.hpp"
#include "Krystal.Web/CSS/Values/Identifiers/CustomIdentifier.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/CSS/Values/Traits/Internals/TupleLike.hpp"
#include "Krystal.Web/CSS/Values/Traits/ToComputed.hpp"

namespace krys::web::css::specified
{
  struct SingleScrollTimelineName;
}

namespace krys::web::css::computed
{
  // FIXME: This should actually model the union of css::keywords::None and css::CustomIdentifier to match the
  // @see https://bugs.webkit.org/show_bug.cgi?id=295467
  struct ProgressTimelineName
  {
    CustomIdentifier Value;

    KRYS_NODISCARD bool operator==(const ProgressTimelineName &) const noexcept = default;
  };

  using ProgressTimelineNameList = CommaSeparated<FixedList<ProgressTimelineName>>;

  /// @see https://drafts.csswg.org/scroll-animations-1/#propdef-scroll-timeline-name
  /// @see https://drafts.csswg.org/scroll-animations-1/#propdef-view-timeline-name
  struct ProgressTimelineNames : ListOrNone<ProgressTimelineNameList>
  {
    using ListOrNone<ProgressTimelineNameList>::ListOrNone;
  };

  KRYS_NODISCARD inline ProgressTimelineNames InitialScrollTimelineNames() noexcept
  {
    return keywords::None {};
  }

  KRYS_NODISCARD inline ProgressTimelineNames InitialViewTimelineNames() noexcept
  {
    return keywords::None {};
  }
}

namespace krys::web::css::traits
{
  template <>
  struct ToComputed<computed::ProgressTimelineName>
  {
    KRYS_NODISCARD computed::ProgressTimelineName
      operator()(const specified::SingleScrollTimelineName &) noexcept;
  };

  template <>
  struct Shape<computed::ProgressTimelineName> : TupleShape<&computed::ProgressTimelineName::Value>
  {
  };
}
