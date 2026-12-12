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
#include "Krystal.Web/Css/Align/Computed/ItemPosition.hpp"
#include "Krystal.Web/Css/Align/Computed/OverflowAlignment.hpp"

namespace krys::web::css::computed
{
  StyleSelfAlignmentData ResolveSelfAlignment(const AlignmentParts &parts,
                                              Maybe<StyleSelfAlignmentData> valueForDefault) noexcept
  {
    auto positioned = [&](css::computed::ItemPosition position) -> StyleSelfAlignmentData
    {
      return {position, ToOverflowAlignment(parts.Overflow)};
    };

    switch (parts.Keyword)
    {
      case KeywordId::Auto:    return valueForDefault.value_or(css::computed::ItemPosition::Auto);
      case KeywordId::Normal:  return valueForDefault.value_or(css::computed::ItemPosition::Normal);
      case KeywordId::Stretch: return {css::computed::ItemPosition::Stretch};
      case KeywordId::Baseline:
        return {parts.Baseline == BaselineAlignmentPreferenceKind::Last
                  ? css::computed::ItemPosition::LastBaseline
                  : css::computed::ItemPosition::Baseline};
      case KeywordId::Center:       return positioned(css::computed::ItemPosition::Center);
      case KeywordId::Start:        return positioned(css::computed::ItemPosition::Start);
      case KeywordId::End:          return positioned(css::computed::ItemPosition::End);
      case KeywordId::SelfStart:    return positioned(css::computed::ItemPosition::SelfStart);
      case KeywordId::SelfEnd:      return positioned(css::computed::ItemPosition::SelfEnd);
      case KeywordId::FlexStart:    return positioned(css::computed::ItemPosition::FlexStart);
      case KeywordId::FlexEnd:      return positioned(css::computed::ItemPosition::FlexEnd);
      case KeywordId::Left:         return positioned(css::computed::ItemPosition::Left);
      case KeywordId::Right:        return positioned(css::computed::ItemPosition::Right);
      case KeywordId::AnchorCenter: return positioned(css::computed::ItemPosition::AnchorCenter);
      case KeywordId::Legacy:
        switch (parts.Legacy)
        {
          case LegacyPositionKind::None: return valueForDefault.value_or(css::computed::ItemPosition::Legacy);
          case LegacyPositionKind::Left:
            return {css::computed::ItemPosition::Left, css::computed::OverflowAlignment::Default,
                    css::computed::ItemPositionType::Legacy};
          case LegacyPositionKind::Right:
            return {css::computed::ItemPosition::Right, css::computed::OverflowAlignment::Default,
                    css::computed::ItemPositionType::Legacy};
          case LegacyPositionKind::Center:
            return {css::computed::ItemPosition::Center, css::computed::OverflowAlignment::Default,
                    css::computed::ItemPositionType::Legacy};
        }
        break;
      default: break;
    }
    krys_unreachable();
  }
}
