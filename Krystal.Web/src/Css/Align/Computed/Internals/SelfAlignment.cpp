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

#include "Krystal.Web/Css/Align/Computed/Internals/SelfAlignment.hpp"
#include "Krystal.Core/Assert.hpp"
#include "Krystal.Web/Css/Align/Used/ItemPosition.hpp"
#include "Krystal.Web/Css/Align/Used/OverflowAlignment.hpp"

namespace krys::web::css::computed
{
  css::used::SelfAlignment ResolveSelfAlignment(const AlignmentParts &parts,
                                                Maybe<css::used::SelfAlignment> valueForDefault) noexcept
  {
    auto positioned = [&](css::used::ItemPosition position) -> css::used::SelfAlignment
    {
      return {position, ToOverflowAlignment(parts.Overflow)};
    };

    switch (parts.Keyword)
    {
      case KeywordId::Auto: return valueForDefault.value_or(css::used::ItemPosition::Auto);
      case KeywordId::Normal:
      {
        // `safe normal` and `unsafe normal` keep what `normal` resolves to, with their overflow alignment.
        auto alignment = valueForDefault.value_or(css::used::ItemPosition::Normal);
        if (parts.Overflow != OverflowPositionKind::None)
        {
          alignment.SetOverflow(ToOverflowAlignment(parts.Overflow));
        }
        return alignment;
      }
      case KeywordId::Stretch: return {css::used::ItemPosition::Stretch};
      case KeywordId::Baseline:
        return {parts.Baseline == BaselineAlignmentPreferenceKind::Last
                  ? css::used::ItemPosition::LastBaseline
                  : css::used::ItemPosition::Baseline};
      case KeywordId::Center:       return positioned(css::used::ItemPosition::Center);
      case KeywordId::Start:        return positioned(css::used::ItemPosition::Start);
      case KeywordId::End:          return positioned(css::used::ItemPosition::End);
      case KeywordId::SelfStart:    return positioned(css::used::ItemPosition::SelfStart);
      case KeywordId::SelfEnd:      return positioned(css::used::ItemPosition::SelfEnd);
      case KeywordId::FlowStart:    return positioned(css::used::ItemPosition::FlowStart);
      case KeywordId::FlowEnd:      return positioned(css::used::ItemPosition::FlowEnd);
      case KeywordId::Left:         return positioned(css::used::ItemPosition::Left);
      case KeywordId::Right:        return positioned(css::used::ItemPosition::Right);
      case KeywordId::AnchorCenter: return positioned(css::used::ItemPosition::AnchorCenter);
      case KeywordId::Legacy:
        switch (parts.Legacy)
        {
          case LegacyPositionKind::None: return valueForDefault.value_or(css::used::ItemPosition::Legacy);
          case LegacyPositionKind::Left:
            return {css::used::ItemPosition::Left, css::used::OverflowAlignment::Default,
                    css::used::ItemPositionType::Legacy};
          case LegacyPositionKind::Right:
            return {css::used::ItemPosition::Right, css::used::OverflowAlignment::Default,
                    css::used::ItemPositionType::Legacy};
          case LegacyPositionKind::Center:
            return {css::used::ItemPosition::Center, css::used::OverflowAlignment::Default,
                    css::used::ItemPositionType::Legacy};
        }
        break;
      default: break;
    }
    krys_unreachable();
  }
}
