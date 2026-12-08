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

#include "Krystal.Web/Css/ScrollAnimations/Computed/ViewTimelineInsets.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"

#include "Krystal.Core/Memory/NeverDestroyed.hpp"
#include "Krystal.Web/Css/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/ScrollAnimations/Specified/ViewTimelineInsetItem.hpp"
#include "Krystal.Web/Css/Values/Computed/LengthPercentageConversion.hpp"
#include "Krystal.Web/Css/Values/Computed/NumberConversion.hpp"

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
        { return {css::ToComputed(lengthPercentage, state)}; });
    }

    KRYS_NODISCARD css::specified::ViewTimelineInset
      SpecifiedViewTimelineInset(const css::computed::ViewTimelineInsetItem::Length &inset,
                                 const RenderStyle &style) noexcept
    {
      if (auto lengthPercentage = inset.TryLengthPercentage())
      {
        return css::ToSpecified(*lengthPercentage, style);
      }
      return css::keywords::Auto {};
    }
  }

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
}

namespace krys::web::css::traits
{
  computed::ViewTimelineInsetItem
    ToComputed<computed::ViewTimelineInsetItem>::operator()(const specified::ViewTimelineInsetItem &value,
                                                            const style::BuilderState &state) noexcept
  {
    return style::ToComputedInsetItem(value, state);
  }

  computed::ViewTimelineInsets ToComputed<computed::ViewTimelineInsets>::operator()(
    const CommaSeparated<SmallList<specified::ViewTimelineInsetItem, 0>> &value,
    const style::BuilderState &state) noexcept
  {
    return computed::ViewTimelineInsetList(
      std::from_range,
      value
        | std::views::transform([&](const auto &item) { return style::ToComputedInsetItem(item, state); }));
  }
}
