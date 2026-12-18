/*
 * Copyright (C) 2022 Apple Inc. All rights reserved.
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
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDER "AS IS" AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER BE
 * LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY,
 * OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR
 * TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF
 * THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
 * SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/FixedList.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Strings/StringAtom.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Maths/Geometry/Point.hpp"
#include "Krystal.Paint/FilterFunction.hpp"
#include "Krystal.Web/CSS/Color/Computed/Color.hpp"
#include "Krystal.Web/CSS/FilterEffects/Computed/FilterValue.hpp"
#include "Krystal.Web/CSS/Values/Computed/Url.hpp"
#include "Krystal.Web/CSS/Values/Generic/ListOrNone.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/CSS/Values/Traits/Blend.hpp"
#include "Krystal.Web/CSS/Values/Traits/Serialise.hpp"
#include "Krystal.Web/CSS/Values/Traits/ToComputed.hpp"
#include "Krystal.Web/CSS/Values/Traits/ToSpecified.hpp"
#include "Krystal.Web/Graphics/Geometry/BoxExtents.hpp"

namespace krys::web::css::lerp
{
  struct Context;
}

namespace krys::web
{
  struct BlendingContext;
}

namespace krys::web::css
{
  class ComputedStyle;
  class ComputationContext;
}

namespace krys::web
{
  namespace css::specified
  {
    struct Filter;
    struct FilterData;
  }
}

namespace krys::web::css::specified
{
  struct Filter;
}

namespace krys::web::css::computed
{
  /// @see https://drafts.csswg.org/filter-effects-1/#typedef-filter-value-list
  using FilterValueList = SpaceSeparated<FixedList<FilterValue>>;

  /// @see https://drafts.csswg.org/filter-effects-1/#propdef-filter
  struct Filter : ListOrNone<FilterValueList>
  {
    friend struct traits::Blend<Filter>;

    using ListOrNone<FilterValueList>::ListOrNone;

    KRYS_NODISCARD bool HasFilterThatRequiresRepaintForCurrentColorChange() const noexcept;

    KRYS_NODISCARD bool HasFilterThatAffectsOpacity() const noexcept;

    KRYS_NODISCARD bool HasFilterThatMovesPixels() const noexcept;

    KRYS_NODISCARD bool HasFilterThatShouldBeRestrictedBySecurityOrigin() const noexcept;

    KRYS_NODISCARD bool HasReferenceFilter() const noexcept;

    KRYS_NODISCARD bool IsReferenceFilter() const noexcept;

    /// @brief How far past what's drawn the functions draw, one after another; references aren't counted.
    /// @brief How far the filter draws outside the box with its lengths used at @p zoom.
    KRYS_NODISCARD IntOutsets Outsets(float zoom) const noexcept;
  };

  KRYS_NODISCARD inline Filter InitialFilter() noexcept
  {
    return keywords::None {};
  }

  KRYS_NODISCARD inline Filter InitialBackdropFilter() noexcept
  {
    return keywords::None {};
  }
}

namespace krys::web::css::traits
{
  template <>
  struct ToSpecified<specified::Filter>
  {
    KRYS_NODISCARD specified::Filter operator()(const computed::Filter &, const ComputedStyle &) noexcept;
  };

  template <>
  struct ToComputed<computed::Filter>
  {
    KRYS_NODISCARD computed::Filter operator()(const specified::Filter &,
                                               const ComputationContext &) noexcept;
  };

  template <>
  struct Serialise<computed::Filter>
  {
    void operator()(StringBuilder &, const computed::Filter &, const ComputedStyle &) noexcept;
  };

  template <>
  struct Blend<computed::Filter>
  {
    KRYS_NODISCARD static bool CanBlend(const computed::Filter &, const computed::Filter &,
                                        const BlendingContext &) noexcept;

    KRYS_NODISCARD static constexpr bool
      RequiresInterpolationForAccumulativeIteration(const computed::Filter &,
                                                    const computed::Filter &) noexcept
    {
      return true;
    }

    KRYS_NODISCARD computed::Filter operator()(const computed::Filter &, const computed::Filter &,
                                               const lerp::Context &) noexcept;
  };
}

namespace krys::web::css
{
  /// @brief @p function with its lengths, a blur's or a drop shadow's, used at @p zoom.
  KRYS_NODISCARD krys::FilterFunction ZoomedFilterFunction(const krys::FilterFunction &function,
                                                           float zoom) noexcept;

  /// @brief The filter functions @p filter applies, its shadows' colours resolved in @p style and its lengths
  /// used at its zoom; none when it refers to an SVG filter, which only painting applies.
  KRYS_NODISCARD Maybe<List<krys::FilterFunction>> ToFilterFunctions(const computed::Filter &filter,
                                                                     const ComputedStyle &style) noexcept;
}
