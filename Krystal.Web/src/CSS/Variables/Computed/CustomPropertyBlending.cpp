/*
 * Copyright (C) 2007-2023 Apple Inc. All rights reserved.
 * Copyright (C) 2012, 2013 Adobe Systems Incorporated. All rights reserved.
 * Copyright (C) 2025 Sam Weinig. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * 1.  Redistributions of source code must retain the above copyright
 *     notice, this list of conditions and the following disclaimer.
 * 2.  Redistributions in binary form must reproduce the above copyright
 *     notice, this list of conditions and the following disclaimer in the
 *     documentation and/or other materials provided with the distribution.
 * 3.  Neither the name of Apple Inc. ("Apple") nor the names of
 *     its contributors may be used to endorse or promote products derived
 *     from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY APPLE AND ITS CONTRIBUTORS "AS IS" AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
 * WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED. IN NO EVENT SHALL APPLE OR ITS CONTRIBUTORS BE LIABLE FOR ANY
 * DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
 * (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
 * LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND
 * ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF
 * THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/CSS/Color/Computed/Color.hpp"
#include "Krystal.Web/CSS/Transforms/Computed/TransformList.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/LengthPercentageBlending.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberBlending.hpp"
#include "Krystal.Web/CSS/Values/Interpolation/InterpolationContext.hpp"
#include "Krystal.Web/CSS/Variables/Computed/CustomProperty.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"
#include <algorithm>
#include <ranges>

namespace krys::web::css::traits
{
  namespace
  {
    using computed::CustomPropertyValue;
    using computed::CustomPropertyValueList;

    KRYS_NODISCARD bool HoldsBlendableType(const CustomPropertyValue &value) noexcept
    {
      return value.SwitchOn([]<computed::Numeric T>(const T &) { return true; }, [](const computed::Color &)
                            { return true; }, [](const computed::TransformFunction &) { return true; },
                            [](const auto &) { return false; });
    }

    KRYS_NODISCARD bool IsTransformList(const CustomPropertyValueList &list) noexcept
    {
      return !list.Values.empty() && list.Values.front().HoldsAlternative<computed::TransformFunction>();
    }

    KRYS_NODISCARD computed::TransformList ToTransformList(const CustomPropertyValueList &list) noexcept
    {
      return computed::TransformList {computed::TransformList::Container(
        std::from_range, list.Values
                           | std::views::transform([](const CustomPropertyValue &value)
                                                   { return get<computed::TransformFunction>(value); }))};
    }
  }

  bool Blend<CustomPropertyValue>::CanBlend(const CustomPropertyValue &from,
                                            const CustomPropertyValue &to) noexcept
  {
    if (from.index() != to.index() || !HoldsBlendableType(from))
    {
      return false;
    }
    if (from.HoldsAlternative<computed::Color>())
    {
      return !get<computed::Color>(from).IsCurrentColor() || !get<computed::Color>(to).IsCurrentColor();
    }
    return true;
  }

  bool Blend<CustomPropertyValue>::RequiresInterpolationForAccumulativeIteration(
    const CustomPropertyValue &from, const CustomPropertyValue &to) noexcept
  {
    if (from.index() != to.index())
    {
      return false;
    }
    return from.SwitchOn(
      [&](const computed::LengthPercentage<> &value)
      {
        return css::RequiresInterpolationForAccumulativeIteration(value,
                                                                  get<computed::LengthPercentage<>>(to));
      },
      [](const computed::TransformFunction &) { return true; }, [](const computed::Color &) { return true; },
      [](const auto &) { return false; });
  }

  CustomPropertyValue Blend<CustomPropertyValue>::operator()(const CustomPropertyValue &from,
                                                             const CustomPropertyValue &to,
                                                             const lerp::Context &context) noexcept
  {
    return from.SwitchOn([&]<computed::Numeric T>(const T &value) -> CustomPropertyValue
                         { return css::Blend(value, get<T>(to), context); },
                         [&](const computed::Color &value) -> CustomPropertyValue
                         {
                           // Each colour is resolved against its own style first.
                           return computed::Color {web::Blend(
                             context.FromStyle.ColorResolvingCurrentColor(value),
                             context.ToStyle.ColorResolvingCurrentColor(get<computed::Color>(to)), context)};
                         },
                         [&](const computed::TransformFunction &value) -> CustomPropertyValue
                         { return css::Blend(value, get<computed::TransformFunction>(to), context); },
                         // CanBlend rules out the rest.
                         [&](const auto &) -> CustomPropertyValue { return from; });
  }

  bool Blend<CustomPropertyValueList>::CanBlend(const CustomPropertyValueList &from,
                                                const CustomPropertyValueList &to) noexcept
  {
    if (from.Values.empty() && to.Values.empty())
    {
      return false;
    }
    if (IsTransformList(from) || IsTransformList(to))
    {
      return (from.Values.empty() || IsTransformList(from)) && (to.Values.empty() || IsTransformList(to));
    }
    return std::ranges::equal(from.Values, to.Values,
                              [](const CustomPropertyValue &a, const CustomPropertyValue &b)
                              { return css::CanBlend(a, b); });
  }

  bool Blend<CustomPropertyValueList>::RequiresInterpolationForAccumulativeIteration(
    const CustomPropertyValueList &from, const CustomPropertyValueList &to) noexcept
  {
    // Unlike single values, lists of lengths accumulate without it.
    return std::ranges::equal(from.Values, to.Values,
                              [](const CustomPropertyValue &a, const CustomPropertyValue &b)
                              {
                                return a.index() == b.index()
                                       && (a.HoldsAlternative<computed::TransformFunction>()
                                           || a.HoldsAlternative<computed::Color>());
                              });
  }

  CustomPropertyValueList Blend<CustomPropertyValueList>::operator()(const CustomPropertyValueList &from,
                                                                     const CustomPropertyValueList &to,
                                                                     const lerp::Context &context) noexcept
  {
    CustomPropertyValueList result {.Values = {}, .Separator = from.Separator};
    if (IsTransformList(from) || IsTransformList(to))
    {
      auto blended = css::Blend(ToTransformList(from), ToTransformList(to), context);
      result.Values.reserve(blended.size());
      for (const auto &function : blended)
      {
        result.Values.emplace_back(function);
      }
      return result;
    }

    result.Values.reserve(from.Values.size());
    for (size_t i = 0uz; i < from.Values.size(); ++i)
    {
      result.Values.push_back(css::Blend(from.Values[i], to.Values[i], context));
    }
    return result;
  }
}
