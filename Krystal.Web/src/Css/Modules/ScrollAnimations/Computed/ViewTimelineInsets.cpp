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

#include "Krystal.Web/Css/Modules/ScrollAnimations/Computed/ViewTimelineInsets.hpp"

#include "Krystal.Core/Memory/NeverDestroyed.hpp"
#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/ScrollAnimations/Specified/ViewTimelineInsetItem.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/LengthWrapperCSSValueConversion.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesConversions.hpp"
#include "Krystal.Web/Css/Values/ValueList.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"

namespace krys::web::css::computed
{
  const ViewTimelineInsetItem &ViewTimelineInsetDefaulter::operator()() const noexcept
  {
    static NeverDestroyed<ViewTimelineInsetItem> staticValue {css::keywords::Auto {}};
    return *staticValue;
  }
}

namespace krys::web::style
{
  namespace
  {
    KRYS_NODISCARD css::computed::ViewTimelineInsetItem::Length
      ComputedViewTimelineInset(const css::specified::ViewTimelineInset &inset,
                                const BuilderState &state) noexcept
    {
      return krys::SwitchOn(
        inset, [](css::keywords::Auto) -> css::computed::ViewTimelineInsetItem::Length
        { return css::keywords::Auto {}; },
        [&](const css::specified::LengthPercentage<> &lengthPercentage)
          -> css::computed::ViewTimelineInsetItem::Length
        { return {ConvertToStyle(lengthPercentage, state)}; });
    }

    KRYS_NODISCARD css::specified::ViewTimelineInset
      SpecifiedViewTimelineInset(const css::computed::ViewTimelineInsetItem::Length &inset,
                                 const RenderStyle &style) noexcept
    {
      if (auto lengthPercentage = inset.TrySpecified())
      {
        return ConvertToCSS(*lengthPercentage, style);
      }
      return css::keywords::Auto {};
    }
  }

  // MARK: - Conversion
  css::computed::ViewTimelineInsetItem ToComputedInsetItem(const css::specified::ViewTimelineInsetItem &item,
                                                           const BuilderState &state) noexcept
  {
    auto start = ComputedViewTimelineInset(item.Start, state);
    if (!item.End)
    {
      return start;
    }
    return {krys::move(start), ComputedViewTimelineInset(*item.End, state)};
  }

  css::specified::ViewTimelineInsetItem ToSpecifiedInsetItem(const css::computed::ViewTimelineInsetItem &item,
                                                             const RenderStyle &style) noexcept
  {
    css::specified::ViewTimelineInsetItem specified {.Start =
                                                       SpecifiedViewTimelineInset(item.Start(), style)};
    if (item.End() != item.Start())
    {
      specified.End = SpecifiedViewTimelineInset(item.End(), style);
    }
    return specified;
  }

  css::computed::ViewTimelineInsetItem
    CSSValueConversion<css::computed::ViewTimelineInsetItem>::operator()(BuilderState &state,
                                                                         const css::Value &value) noexcept
  {
    const auto *item = RequiredDowncast<css::TypedValue<css::specified::ViewTimelineInsetItem>>(state, value);
    if (!item)
    {
      return css::keywords::Auto {};
    }
    return ToComputedInsetItem(item->Get(), state);
  }

  Ref<css::Value> CSSValueCreation<css::computed::ViewTimelineInsetItem>::operator()(
    css::ValuePool &, const RenderStyle &style, const css::computed::ViewTimelineInsetItem &value) noexcept
  {
    return css::TypedValue<css::specified::ViewTimelineInsetItem>::Create(ToSpecifiedInsetItem(value, style));
  }

  css::computed::ViewTimelineInsets
    CSSValueConversion<css::computed::ViewTimelineInsets>::operator()(BuilderState &state,
                                                                      const css::Value &value) noexcept
  {
    auto list = RequiredListDowncast<css::ValueList, css::Value>(state, value);
    if (!list)
    {
      return css::keywords::Auto {};
    }

    return css::computed::ViewTimelineInsetList(
      std::from_range,
      *list
        | std::views::transform(
          [&](const auto &element) -> css::computed::ViewTimelineInsetItem
          { return ConvertCSSValueToStyle<css::computed::ViewTimelineInsetItem>(state, element); }));
  }
}
