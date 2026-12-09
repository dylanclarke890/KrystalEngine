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

#include "Krystal.Core/Containers/FixedList.hpp"
#include "Krystal.Web/Css/Values/Generic/CustomIdentifier.hpp"
#include "Krystal.Web/Css/Values/Generic/ListOrNone.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Traits/Conversions.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  struct SingleScrollTimelineName;
}

namespace krys::web::css::computed
{
  // <single-progress-timeline-name> = none | <dashed-ident>
  // FIXME: This should actually model the union of css::keywords::None and css::CustomIdentifier to match the
  // spec - https://bugs.webkit.org/show_bug.cgi?id=295467.
  struct ProgressTimelineName
  {
    css::CustomIdentifier Value;

    KRYS_NODISCARD bool operator==(const ProgressTimelineName &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(ProgressTimelineName, Value);

  // <progress-timeline-name-list> = <single-progress-timeline-name>#
  using ProgressTimelineNameList = css::CommaSeparated<FixedList<ProgressTimelineName>>;

  // <'scroll-timeline-name'> = <progress-timeline-name-list>
  // https://drafts.csswg.org/scroll-animations-1/#propdef-scroll-timeline-name
  // <'view-timeline-name'> = <progress-timeline-name-list>
  // https://drafts.csswg.org/scroll-animations-1/#propdef-view-timeline-name
  struct ProgressTimelineNames : css::ListOrNone<ProgressTimelineNameList>
  {
    using css::ListOrNone<ProgressTimelineNameList>::ListOrNone;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct ToComputed<computed::ProgressTimelineName>
  {
    KRYS_NODISCARD computed::ProgressTimelineName
      operator()(const specified::SingleScrollTimelineName &) noexcept;
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::computed::ProgressTimelineName, 1)
KRYS_DEFINE_VARIANT_LIKE_CONFORMANCE(krys::web::css::computed::ProgressTimelineNames)
