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
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Web/Css/ScrollAnimations/Computed/SingleViewTimelineInset.hpp"
#include "Krystal.Web/Css/ScrollAnimations/Specified/SingleViewTimelineInset.hpp"
#include "Krystal.Web/Css/Values/Computed/LengthPercentage.hpp"
#include "Krystal.Web/Css/Values/Generic/ListOrDefault.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Coalescing.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Traits/Conversions.hpp"

namespace krys::web::css
{
  class StyleBuilderState;
}

namespace krys::web::css::computed
{
  // <view-timeline-inset-list> = <single-view-timeline-inset>#
  using ViewTimelineInsetList = css::CommaSeparated<FixedList<SingleViewTimelineInset>>;

  // Default value for <'view-timeline-inset'> is 'auto'.
  struct ViewTimelineInsetDefaulter
  {
    KRYS_NODISCARD const SingleViewTimelineInset &operator()() const noexcept;

    KRYS_NODISCARD bool operator==(const ViewTimelineInsetDefaulter &) const noexcept = default;
  };

  // <'view-timeline-inset'> = <view-timeline-inset-list>
  // https://drafts.csswg.org/scroll-animations-1/#propdef-view-timeline-inset
  struct ViewTimelineInset : css::ListOrDefault<ViewTimelineInsetList, ViewTimelineInsetDefaulter>
  {
    using css::ListOrDefault<ViewTimelineInsetList, ViewTimelineInsetDefaulter>::ListOrDefault;

    // Special constructor for use constructing initial 'auto' value.
    ViewTimelineInset(css::keywords::Auto) noexcept
        : css::ListOrDefault<ViewTimelineInsetList, ViewTimelineInsetDefaulter> {DefaultValue}
    {
    }
  };
}

namespace krys::web::css::traits
{
  template <>
  struct ToComputed<computed::ViewTimelineInset>
  {
    KRYS_NODISCARD computed::ViewTimelineInset
      operator()(const CommaSeparated<SmallList<specified::SingleViewTimelineInset, 0>> &,
                 const css::StyleBuilderState &) noexcept;
  };
}

KRYS_DEFINE_RANGE_LIKE_CONFORMANCE(krys::web::css::computed::ViewTimelineInset)
