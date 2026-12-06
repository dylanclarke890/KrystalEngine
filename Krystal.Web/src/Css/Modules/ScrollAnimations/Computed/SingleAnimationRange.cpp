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
#include "Krystal.Web/Css/Modules/TypedOM/CSSNumericFactory.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/LengthWrapperCSSValueConversion.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/LengthWrapperDeprecatedCSSValueConversion.hpp"
#include "Krystal.Web/Css/Values/ValuePair.hpp"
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
  template <typename Edge>
  KRYS_NODISCARD static Edge ConvertSingleAnimationRangeEdge(BuilderState &state,
                                                             const css::Value &value) noexcept
  {
    if (const auto *primitiveValue = DynamicDowncast<css::PrimitiveValue>(value))
    {
      switch (primitiveValue->ValueId())
      {
        case css::ValueId::Normal:        return css::keywords::Normal {};
        case css::ValueId::Cover:         return css::keywords::Cover {};
        case css::ValueId::Contain:       return css::keywords::Contain {};
        case css::ValueId::Entry:         return css::keywords::Entry {};
        case css::ValueId::Exit:          return css::keywords::Exit {};
        case css::ValueId::EntryCrossing: return css::keywords::EntryCrossing {};
        case css::ValueId::ExitCrossing:  return css::keywords::ExitCrossing {};
        default:                          break;
      }

      return ConvertCSSValueToStyle<css::computed::SingleAnimationRangeLength>(state, *primitiveValue);
    }

    auto pair = RequiredPairDowncast<css::PrimitiveValue>(state, value);
    if (!pair)
    {
      return css::keywords::Normal {};
    }

    auto offset = ConvertCSSValueToStyle<css::computed::SingleAnimationRangeLength>(state, *pair->second);

    switch (pair->first->ValueId())
    {
      case css::ValueId::Cover:         return {css::keywords::Cover {}, krys::move(offset)};
      case css::ValueId::Contain:       return {css::keywords::Contain {}, krys::move(offset)};
      case css::ValueId::Entry:         return {css::keywords::Entry {}, krys::move(offset)};
      case css::ValueId::Exit:          return {css::keywords::Exit {}, krys::move(offset)};
      case css::ValueId::EntryCrossing: return {css::keywords::EntryCrossing {}, krys::move(offset)};
      case css::ValueId::ExitCrossing:  return {css::keywords::ExitCrossing {}, krys::move(offset)};
      default:                          break;
    }

    state.SetCurrentPropertyInvalidAtComputedValueTime();
    return css::keywords::Normal {};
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

    const auto *pair = DynamicDowncast<css::ValuePair>(value);
    if (!pair)
    {
      return {};
    }

    const auto *primitiveValue = DynamicDowncast<css::PrimitiveValue>(pair->Second());
    if (!primitiveValue)
    {
      return {};
    }

    auto offset =
      DeprecatedConvertCSSValueToStyle<css::computed::SingleAnimationRangeLength>(element, *primitiveValue);
    if (!offset)
    {
      return {};
    }

    switch (pair->First().ValueId())
    {
      case css::ValueId::Cover:         return {{css::keywords::Cover {}, krys::move(offset)}};
      case css::ValueId::Contain:       return {{css::keywords::Contain {}, krys::move(offset)}};
      case css::ValueId::Entry:         return {{css::keywords::Entry {}, krys::move(offset)}};
      case css::ValueId::Exit:          return {{css::keywords::Exit {}, krys::move(offset)}};
      case css::ValueId::EntryCrossing: return {{css::keywords::EntryCrossing {}, krys::move(offset)}};
      case css::ValueId::ExitCrossing:  return {{css::keywords::ExitCrossing {}, krys::move(offset)}};
      default:                          break;
    }

    return {};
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
