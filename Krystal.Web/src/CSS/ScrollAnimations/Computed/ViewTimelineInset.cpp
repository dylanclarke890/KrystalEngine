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

#include "Krystal.Web/CSS/ScrollAnimations/Computed/ViewTimelineInset.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"

#include "Krystal.Core/Memory/NeverDestroyed.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputationContext.hpp"
#include "Krystal.Web/CSS/ScrollAnimations/Specified/SingleViewTimelineInset.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/LengthPercentageConversion.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberConversion.hpp"

namespace krys::web::css::computed
{
  const SingleViewTimelineInset &ViewTimelineInsetDefaulter::operator()() const noexcept
  {
    static NeverDestroyed<SingleViewTimelineInset> staticValue {keywords::Auto {}};
    return *staticValue;
  }
}

namespace krys::web::css
{
  namespace
  {
    KRYS_NODISCARD computed::SingleViewTimelineInset::Length
      ComputedViewTimelineInset(const css::specified::SingleViewTimelineInset::Inset &inset,
                                const ComputationContext &context) noexcept
    {
      return krys::SwitchOn(
        inset, [](keywords::Auto) -> computed::SingleViewTimelineInset::Length { return keywords::Auto {}; },
        [&](const css::specified::LengthPercentage<> &lengthPercentage)
          -> computed::SingleViewTimelineInset::Length { return {ToComputed(lengthPercentage, context)}; });
    }
  }

  computed::SingleViewTimelineInset ToComputedInsetItem(const css::specified::SingleViewTimelineInset &item,
                                                        const ComputationContext &context) noexcept
  {
    auto start = ComputedViewTimelineInset(item.Start(), context);
    if (!item.End())
    {
      return start;
    }
    return {krys::move(start), ComputedViewTimelineInset(*item.End(), context)};
  }
}

namespace krys::web::css::traits
{
  computed::SingleViewTimelineInset
    ToComputed<computed::SingleViewTimelineInset>::operator()(const specified::SingleViewTimelineInset &value,
                                                              const ComputationContext &context) noexcept
  {
    return css::ToComputedInsetItem(value, context);
  }

  computed::ViewTimelineInset ToComputed<computed::ViewTimelineInset>::operator()(
    const CommaSeparated<SmallList<specified::SingleViewTimelineInset, 0>> &value,
    const ComputationContext &context) noexcept
  {
    return computed::ViewTimelineInsetList(
      std::from_range,
      value
        | std::views::transform([&](const auto &item) { return css::ToComputedInsetItem(item, context); }));
  }
}
