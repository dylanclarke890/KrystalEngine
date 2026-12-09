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
#include "Krystal.Web/Css/ScrollAnimations/Specified/SingleViewTimelineInset.hpp"
#include "Krystal.Web/Css/Values/Computed/LengthPercentage.hpp"
#include "Krystal.Web/Css/Values/Generic/ListOrDefault.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Coalescing.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Traits/Conversions.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web
{
  class RenderStyle;
}

namespace krys::web::css
{
  class StyleBuilderState;
}

namespace krys::web::css::computed
{
  // <single-view-timeline-inset> = [ [ auto | <length-percentage> ]{1,2} ]
  struct SingleViewTimelineInset
  {
    struct Length : css::computed::LengthPercentageOrKeyword<css::All, css::keywords::Auto>
    {
      using Base::Base;

      KRYS_NODISCARD bool IsAuto() const noexcept
      {
        return HoldsAlternative<css::keywords::Auto>();
      }
    };

    css::SpaceSeparated<css::Coalescing<Array<Length, 2>>> Value;

    SingleViewTimelineInset(css::keywords::Auto keyword) noexcept : Value {Length {keyword}, Length {keyword}}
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
      return css::get<0>(Value);
    }

    KRYS_NODISCARD const Length &End() const noexcept
    {
      return css::get<1>(Value);
    }

    KRYS_NODISCARD bool operator==(const SingleViewTimelineInset &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(SingleViewTimelineInset, Value);
}

namespace krys::web::css::traits
{
  template <>
  struct ToComputed<computed::SingleViewTimelineInset>
  {
    KRYS_NODISCARD computed::SingleViewTimelineInset operator()(const specified::SingleViewTimelineInset &,
                                                                const css::StyleBuilderState &) noexcept;
  };
}

namespace krys::web::css
{
  KRYS_NODISCARD css::computed::SingleViewTimelineInset
    ToComputedInsetItem(const css::specified::SingleViewTimelineInset &item,
                        const StyleBuilderState &state) noexcept;

  KRYS_NODISCARD css::specified::SingleViewTimelineInset
    ToSpecifiedInsetItem(const css::computed::SingleViewTimelineInset &item,
                         const RenderStyle &style) noexcept;
}

KRYS_DEFINE_VARIANT_LIKE_CONFORMANCE(krys::web::css::computed::SingleViewTimelineInset::Length)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::computed::SingleViewTimelineInset)
