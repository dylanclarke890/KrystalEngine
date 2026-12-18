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

#include "Krystal.Core/Containers/Array.hpp"
#include "Krystal.Core/Containers/FixedList.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Web/CSS/ScrollAnimations/Specified/SingleViewTimelineInset.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/LengthPercentage.hpp"
#include "Krystal.Web/CSS/Values/Generic/ListOrDefault.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Coalescing.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/CSS/Values/Traits/Internals/TupleLike.hpp"
#include "Krystal.Web/CSS/Values/Traits/Internals/VariantLike.hpp"
#include "Krystal.Web/CSS/Values/Traits/ToComputed.hpp"
#include "Krystal.Web/CSS/Values/Traits/ToSpecified.hpp"

namespace krys::web::css
{
  class ComputedStyle;
  class ComputationContext;
}

namespace krys::web::css::computed
{
  /// @see https://drafts.csswg.org/scroll-animations-1/#propdef-view-timeline-inset
  struct SingleViewTimelineInset
  {
    struct Length : computed::LengthPercentageOrKeyword<All, keywords::Auto>
    {
      using Base::Base;

      KRYS_NODISCARD bool IsAuto() const noexcept
      {
        return HoldsAlternative<keywords::Auto>();
      }
    };

    SpaceSeparated<Coalescing<Array<Length, 2>>> Value;

    SingleViewTimelineInset(keywords::Auto keyword) noexcept : Value {Length {keyword}, Length {keyword}}
    {
    }

    SingleViewTimelineInset(const Length &length) noexcept : Value {length, length}
    {
    }

    SingleViewTimelineInset(Length &&first, Length &&second) noexcept
        : Value {krys::move(first), krys::move(second)}
    {
    }

    KRYS_NODISCARD const Length &Start() const noexcept
    {
      return css::GetPart<0>(Value);
    }

    KRYS_NODISCARD const Length &End() const noexcept
    {
      return css::GetPart<1>(Value);
    }

    KRYS_NODISCARD bool operator==(const SingleViewTimelineInset &) const noexcept = default;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct ToComputed<computed::SingleViewTimelineInset>
  {
    KRYS_NODISCARD computed::SingleViewTimelineInset operator()(const specified::SingleViewTimelineInset &,
                                                                const ComputationContext &) noexcept;
  };
}

namespace krys::web::css
{
  KRYS_NODISCARD computed::SingleViewTimelineInset
    ToComputedInsetItem(const specified::SingleViewTimelineInset &item,
                        const ComputationContext &context) noexcept;
}

namespace krys::web::css::traits
{
  template <>
  struct Shape<computed::SingleViewTimelineInset::Length> : VariantShape
  {
  };

  template <>
  struct Shape<computed::SingleViewTimelineInset> : TupleShape<&computed::SingleViewTimelineInset::Value>
  {
  };
}
