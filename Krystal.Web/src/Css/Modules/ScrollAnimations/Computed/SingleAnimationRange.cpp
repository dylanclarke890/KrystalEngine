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

#include "Krystal.Web/Css/Modules/ScrollAnimations/Computed/SingleAnimationRange.hpp"

#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/ScrollAnimations/Specified/SingleAnimationRange.hpp"
#include "Krystal.Web/Css/Modules/TypedOM/CSSNumericFactory.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/LengthWrapperCSSValueConversion.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/LengthWrapperDeprecatedCSSValueConversion.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesConversions.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesValueCreation.hpp"
#include "Krystal.Web/Css/Values/ValuePool.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"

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

  // MARK: - Conversion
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
  KRYS_NODISCARD static Edge ConvertSingleAnimationRangeEdge(BuilderState &state,
                                                             const css::Value &value) noexcept
  {
    const auto *range = RequiredDowncast<css::TypedValue<css::specified::SingleAnimationRange>>(state, value);
    if (!range)
    {
      return css::keywords::Normal {};
    }
    return *ComputedSingleAnimationRangeEdge<Edge>(
      range->Get(),
      [&](
        const css::specified::LengthPercentage<> &offset) -> Maybe<css::computed::SingleAnimationRangeLength>
      { return css::computed::SingleAnimationRangeLength {ConvertToStyle(offset, state)}; });
  }

  template <typename Edge>
  KRYS_NODISCARD static Ref<css::Value> CreateSingleAnimationRangeEdge(const Edge &value,
                                                                       const RenderStyle &style) noexcept
  {
    using css::specified::SingleAnimationRange;
    auto offsetOf =
      [&](const css::computed::SingleAnimationRangeLength &offset) -> css::specified::LengthPercentage<>
    {
      return ConvertToCSS(*offset.TrySpecified(), style);
    };
    auto range = value.SwitchOn(
      [](css::keywords::Normal) -> SingleAnimationRange { return {css::keywords::Normal {}}; },
      [&](const css::computed::SingleAnimationRangeLength &offset) -> SingleAnimationRange
      { return {offsetOf(offset)}; },
      [&]<typename K, typename O>(const css::SpaceSeparatedTuple<K, O> &named) -> SingleAnimationRange
      {
        return {
          css::specified::NamedAnimationRange {.Name = get<0>(named), .Offset = offsetOf(get<1>(named))}};
      },
      [](const auto &keyword) -> SingleAnimationRange
      { return {css::specified::NamedAnimationRange {.Name = keyword}}; });
    return css::TypedValue<SingleAnimationRange>::Create(krys::move(range));
  }

  css::computed::SingleAnimationRangeStart
    CSSValueConversion<css::computed::SingleAnimationRangeStart>::operator()(BuilderState &state,
                                                                             const css::Value &value) noexcept
  {
    return ConvertSingleAnimationRangeEdge<css::computed::SingleAnimationRangeStart>(state, value);
  }

  css::computed::SingleAnimationRangeEnd
    CSSValueConversion<css::computed::SingleAnimationRangeEnd>::operator()(BuilderState &state,
                                                                           const css::Value &value) noexcept
  {
    return ConvertSingleAnimationRangeEdge<css::computed::SingleAnimationRangeEnd>(state, value);
  }

  Ref<css::Value> CSSValueCreation<css::computed::SingleAnimationRangeStart>::operator()(
    css::ValuePool &, const RenderStyle &style,
    const css::computed::SingleAnimationRangeStart &value) noexcept
  {
    return CreateSingleAnimationRangeEdge(value, style);
  }

  Ref<css::Value> CSSValueCreation<css::computed::SingleAnimationRangeEnd>::operator()(
    css::ValuePool &, const RenderStyle &style, const css::computed::SingleAnimationRangeEnd &value) noexcept
  {
    return CreateSingleAnimationRangeEdge(value, style);
  }

  // MARK: - Deprecated Conversions
  template <typename Edge>
  KRYS_NODISCARD static Maybe<Edge>
    DeprecatedConvertSingleAnimationRangeEdge(const RefPtr<Element> &element,
                                              const css::Value &value) noexcept
  {
    if (const auto *primitiveValue = DynamicDowncast<css::PrimitiveValue>(value))
    {
      switch (primitiveValue->ValueId())
      {
        case css::ValueId::Cover:         return {css::keywords::Cover {}};
        case css::ValueId::Contain:       return {css::keywords::Contain {}};
        case css::ValueId::Entry:         return {css::keywords::Entry {}};
        case css::ValueId::Exit:          return {css::keywords::Exit {}};
        case css::ValueId::EntryCrossing: return {css::keywords::EntryCrossing {}};
        case css::ValueId::ExitCrossing:  return {css::keywords::ExitCrossing {}};
        default:                          break;
      }

      auto offset =
        DeprecatedConvertCSSValueToStyle<css::computed::SingleAnimationRangeLength>(element, *primitiveValue);
      if (!offset)
      {
        return {};
      }

      return {krys::move(*offset)};
    }

    const auto *range = DynamicDowncast<css::TypedValue<css::specified::SingleAnimationRange>>(value);
    if (!range)
    {
      return {};
    }
    // FIXME: Convert the typed offset directly once there's an element-based conversion for it.
    return ComputedSingleAnimationRangeEdge<Edge>(
      range->Get(),
      [&](
        const css::specified::LengthPercentage<> &offset) -> Maybe<css::computed::SingleAnimationRangeLength>
      {
        auto primitiveValue =
          DynamicDowncast<css::PrimitiveValue>(css::CreateValue(css::ValuePool::MainThreadPool(), offset));
        if (!primitiveValue)
        {
          return null;
        }
        return DeprecatedConvertCSSValueToStyle<css::computed::SingleAnimationRangeLength>(element,
                                                                                           *primitiveValue);
      });
  }

  Maybe<css::computed::SingleAnimationRangeStart>
    DeprecatedCSSValueConversion<css::computed::SingleAnimationRangeStart>::operator()(
      const RefPtr<Element> &element, const css::Value &value) noexcept
  {
    return DeprecatedConvertSingleAnimationRangeEdge<css::computed::SingleAnimationRangeStart>(element,
                                                                                               value);
  }

  Maybe<css::computed::SingleAnimationRangeEnd>
    DeprecatedCSSValueConversion<css::computed::SingleAnimationRangeEnd>::operator()(
      const RefPtr<Element> &element, const css::Value &value) noexcept
  {
    return DeprecatedConvertSingleAnimationRangeEdge<css::computed::SingleAnimationRangeEnd>(element, value);
  }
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
