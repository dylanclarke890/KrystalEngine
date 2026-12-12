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

#include "Krystal.Web/Css/Align/Computed/Internals/ContentAlignment.hpp"
#include "Krystal.Core/Assert.hpp"
#include "Krystal.Web/Css/Align/Used/ContentDistribution.hpp"
#include "Krystal.Web/Css/Align/Used/ContentPosition.hpp"

namespace krys::web::css::computed
{
  StyleContentAlignmentData ResolveContentAlignment(const AlignmentParts &parts,
                                                    Maybe<StyleContentAlignmentData> valueForNormal) noexcept
  {
    auto positioned = [&](css::used::ContentPosition position) -> StyleContentAlignmentData
    {
      return {position, css::used::ContentDistribution::Default, ToOverflowAlignment(parts.Overflow)};
    };

    switch (parts.Keyword)
    {
      case KeywordId::Normal: return valueForNormal.value_or(css::used::ContentPosition::Normal);
      case KeywordId::Baseline:
        return {parts.Baseline == BaselineAlignmentPreferenceKind::Last
                  ? css::used::ContentPosition::LastBaseline
                  : css::used::ContentPosition::Baseline};
      case KeywordId::SpaceBetween:
        return {css::used::ContentPosition::Normal, css::used::ContentDistribution::SpaceBetween};
      case KeywordId::SpaceAround:
        return {css::used::ContentPosition::Normal, css::used::ContentDistribution::SpaceAround};
      case KeywordId::SpaceEvenly:
        return {css::used::ContentPosition::Normal, css::used::ContentDistribution::SpaceEvenly};
      case KeywordId::Stretch:
        return {css::used::ContentPosition::Normal, css::used::ContentDistribution::Stretch};
      case KeywordId::Center:    return positioned(css::used::ContentPosition::Center);
      case KeywordId::Start:     return positioned(css::used::ContentPosition::Start);
      case KeywordId::End:       return positioned(css::used::ContentPosition::End);
      case KeywordId::FlowStart: return positioned(css::used::ContentPosition::FlowStart);
      case KeywordId::FlowEnd:   return positioned(css::used::ContentPosition::FlowEnd);
      case KeywordId::Left:      return positioned(css::used::ContentPosition::Left);
      case KeywordId::Right:     return positioned(css::used::ContentPosition::Right);
      default:                   break;
    }
    krys_unreachable();
  }
}
