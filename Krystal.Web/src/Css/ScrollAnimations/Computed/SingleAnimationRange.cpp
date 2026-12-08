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
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/Css/ScrollAnimations/Computed/SingleAnimationRange.hpp"

#include "Krystal.Web/Css/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/ScrollAnimations/Specified/SingleAnimationRange.hpp"
#include "Krystal.Web/Css/TypedOM/CSSNumericFactory.hpp"
#include "Krystal.Web/Css/Values/Computed/LengthPercentageConversion.hpp"
#include "Krystal.Web/Css/Values/Computed/LengthPercentageConversionWithoutElement.hpp"
#include "Krystal.Web/Css/Values/Computed/NumberConversion.hpp"

namespace krys::web::style
{
  using namespace css::literals;

  KRYS_NODISCARD static RefPtr<CSSNumericValue>
    ToCSSNumericValue(const css::computed::SingleAnimationRangeLength &offset) noexcept
  {
    // FIXME: A calculated offset (calc()) has no numeric value yet, so it's left out.
    if (offset.IsCalculated())
    {
      return nullptr;
    }
    return offset.IsPercent()
             ? RefPtr<CSSNumericValue> {CSSNumericFactory::Percent(offset.TryPercentage()->Value)}
             : RefPtr<CSSNumericValue> {CSSNumericFactory::Px(offset.TryFixed()->ResolveZoom(ZoomNeeded {}))};
  }

  /// @brief The edge @p range names, its offset through @p offsetOf.
  template <typename Edge, typename F>
  KRYS_NODISCARD static Maybe<Edge>
    ComputedSingleAnimationRangeEdge(const css::specified::SingleAnimationRange &range, F &&offsetOf) noexcept
  {
    return krys::SwitchOn(
      range.Value, [](css::keywords::Normal) -> Maybe<Edge> { return Edge {css::keywords::Normal {}}; },
      [&](const css::specified::LengthPercentage<> &offset) -> Maybe<Edge>
      {
        auto computed = offsetOf(offset);
        if (!computed)
        {
          return null;
        }
        return Edge {krys::move(*computed)};
      },
      [&](const css::specified::NamedAnimationRange &named) -> Maybe<Edge>
      {
        Maybe<css::computed::SingleAnimationRangeLength> offset;
        if (named.Offset)
        {
          offset = offsetOf(*named.Offset);
          if (!offset)
          {
            return null;
          }
        }
        return krys::SwitchOn(named.Name, [&](auto keyword) -> Maybe<Edge>
                              { return Edge {keyword, krys::move(offset)}; });
      });
  }

  template <typename Edge>
  Maybe<Edge> ConvertRangeEdgeWithoutElement(const css::specified::SingleAnimationRange &value) noexcept
  {
    return ComputedSingleAnimationRangeEdge<Edge>(
      value, [](const css::specified::LengthPercentage<> &offset)
      { return ConvertToComputedWithoutElement<css::computed::SingleAnimationRangeLength>(offset); });
  }

  template Maybe<css::computed::SingleAnimationRangeStart>
    ConvertRangeEdgeWithoutElement<css::computed::SingleAnimationRangeStart>(
      const css::specified::SingleAnimationRange &) noexcept;

  template Maybe<css::computed::SingleAnimationRangeEnd>
    ConvertRangeEdgeWithoutElement<css::computed::SingleAnimationRangeEnd>(
      const css::specified::SingleAnimationRange &) noexcept;
}

namespace krys::web::css::computed
{
  SingleAnimationRangeLength SingleAnimationRangeLength::DefaultValue(SingleAnimationRangeType type) noexcept
  {
    return type == SingleAnimationRangeType::Start ? 0_css_percentage : 100_css_percentage;
  }

  bool SingleAnimationRangeLength::IsDefault(SingleAnimationRangeType type) const noexcept
  {
    return *this == DefaultValue(type);
  }

  TimelineRangeValue SingleAnimationRangeStart::ToTimelineRangeValue() const noexcept
  {
    if (_name == SingleAnimationRangeName::Normal)
    {
      return style::ConvertSingleAnimationRangeNameToRangeString(_name);
    }

    return TimelineRangeOffset {
      style::ConvertSingleAnimationRangeNameToRangeString(_name),
      style::ToCSSNumericValue(_offset),
    };
  }

  TimelineRangeValue SingleAnimationRangeEnd::ToTimelineRangeValue() const noexcept
  {
    if (_name == SingleAnimationRangeName::Normal)
    {
      return style::ConvertSingleAnimationRangeNameToRangeString(_name);
    }

    return TimelineRangeOffset {
      style::ConvertSingleAnimationRangeNameToRangeString(_name),
      style::ToCSSNumericValue(_offset),
    };
  }

  SingleAnimationRange SingleAnimationRange::DefaultForScrollTimeline() noexcept
  {
    return {
      .Start = {0_css_percentage},
      .End = {100_css_percentage},
    };
  }

  SingleAnimationRange SingleAnimationRange::DefaultForViewTimeline() noexcept
  {
    return {
      .Start = {css::keywords::Cover {}, 0_css_percentage},
      .End = {css::keywords::Cover {}, 100_css_percentage},
    };
  }
}

namespace krys::web::css
{
  template <typename Edge>
  KRYS_NODISCARD static Edge
    ConvertSingleAnimationRangeEdge(const style::BuilderState &state,
                                    const specified::SingleAnimationRange &value) noexcept
  {
    return *style::ComputedSingleAnimationRangeEdge<Edge>(
      value, [&](const specified::LengthPercentage<> &offset) -> Maybe<computed::SingleAnimationRangeLength>
      { return computed::SingleAnimationRangeLength {ToComputed(offset, state)}; });
  }
}

namespace krys::web::css::traits
{
  computed::SingleAnimationRangeStart
    ToComputed<computed::SingleAnimationRangeStart>::operator()(const specified::SingleAnimationRange &value,
                                                                const style::BuilderState &state) noexcept
  {
    return ConvertSingleAnimationRangeEdge<computed::SingleAnimationRangeStart>(state, value);
  }

  computed::SingleAnimationRangeEnd
    ToComputed<computed::SingleAnimationRangeEnd>::operator()(const specified::SingleAnimationRange &value,
                                                              const style::BuilderState &state) noexcept
  {
    return ConvertSingleAnimationRangeEdge<computed::SingleAnimationRangeEnd>(state, value);
  }
}
