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

#include "Krystal.Web/Css/Modules/Align/Computed/AlignContent.hpp"

#include "Krystal.Web/Css/Modules/Align/Computed/AlignmentConversion.hpp"
#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesCSSValueConversion.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"

namespace krys::web::css::computed
{
  StyleContentAlignmentData
    AlignContent::Resolve(Maybe<StyleContentAlignmentData> valueForNormal) const noexcept
  {
    auto resolveOverflowPosition = [&](auto contentPosition) -> StyleContentAlignmentData
    {
      switch (GetOverflowPosition())
      {
        case OverflowPositionKind::None: return {contentPosition, ContentDistribution::Default};
        case OverflowPositionKind::Unsafe:
          return {contentPosition, ContentDistribution::Default, OverflowAlignment::Unsafe};
        case OverflowPositionKind::Safe:
          return {contentPosition, ContentDistribution::Default, OverflowAlignment::Safe};
      }
      krys_unreachable();
    };

    switch (Primary())
    {
      case PrimaryKind::Normal: return valueForNormal.value_or(ContentPosition::Normal);
      case PrimaryKind::Baseline:
        if (GetBaselineAlignmentPreference() == BaselineAlignmentPreferenceKind::Last)
        {
          return {ContentPosition::LastBaseline, ContentDistribution::Default};
        }
        return {ContentPosition::Baseline, ContentDistribution::Default};
      case PrimaryKind::SpaceBetween: return {ContentPosition::Normal, ContentDistribution::SpaceBetween};
      case PrimaryKind::SpaceAround:  return {ContentPosition::Normal, ContentDistribution::SpaceAround};
      case PrimaryKind::SpaceEvenly:  return {ContentPosition::Normal, ContentDistribution::SpaceEvenly};
      case PrimaryKind::Stretch:      return {ContentPosition::Normal, ContentDistribution::Stretch};
      case PrimaryKind::Center:       return resolveOverflowPosition(ContentPosition::Center);
      case PrimaryKind::Start:        return resolveOverflowPosition(ContentPosition::Start);
      case PrimaryKind::End:          return resolveOverflowPosition(ContentPosition::End);
      case PrimaryKind::FlexStart:    return resolveOverflowPosition(ContentPosition::FlexStart);
      case PrimaryKind::FlexEnd:      return resolveOverflowPosition(ContentPosition::FlexEnd);
    }
    krys_unreachable();
  }
}

namespace krys::web::style
{
  // MARK: - Conversion

  css::computed::AlignContent
    CSSValueConversion<css::computed::AlignContent>::operator()(BuilderState &state,
                                                                const css::Value &value) noexcept
  {
    return ConvertAlignment<css::computed::AlignContent, css::specified::AlignContent>(
      state, value, css::keywords::Normal {}, [](const auto &position) { return position; });
  }

  Ref<css::Value> CSSValueCreation<css::computed::AlignContent>::operator()(
    css::ValuePool &, const RenderStyle &, const css::computed::AlignContent &value) noexcept
  {
    return CreateAlignment<css::specified::AlignContent>(value);
  }
}
