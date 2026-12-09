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

namespace krys::web::css::computed
{
  StyleSelfAlignmentData ResolveSelfAlignment(const AlignmentParts &parts,
                                              Maybe<StyleSelfAlignmentData> valueForDefault) noexcept
  {
    auto positioned = [&](ItemPosition position) -> StyleSelfAlignmentData
    {
      return {position, ToOverflowAlignment(parts.Overflow)};
    };

    switch (parts.Keyword)
    {
      case ValueId::Auto:    return valueForDefault.value_or(ItemPosition::Auto);
      case ValueId::Normal:  return valueForDefault.value_or(ItemPosition::Normal);
      case ValueId::Stretch: return {ItemPosition::Stretch};
      case ValueId::Baseline:
        return {parts.Baseline == BaselineAlignmentPreferenceKind::Last ? ItemPosition::LastBaseline
                                                                        : ItemPosition::Baseline};
      case ValueId::Center:       return positioned(ItemPosition::Center);
      case ValueId::Start:        return positioned(ItemPosition::Start);
      case ValueId::End:          return positioned(ItemPosition::End);
      case ValueId::SelfStart:    return positioned(ItemPosition::SelfStart);
      case ValueId::SelfEnd:      return positioned(ItemPosition::SelfEnd);
      case ValueId::FlexStart:    return positioned(ItemPosition::FlexStart);
      case ValueId::FlexEnd:      return positioned(ItemPosition::FlexEnd);
      case ValueId::Left:         return positioned(ItemPosition::Left);
      case ValueId::Right:        return positioned(ItemPosition::Right);
      case ValueId::AnchorCenter: return positioned(ItemPosition::AnchorCenter);
      case ValueId::Legacy:
        switch (parts.Legacy)
        {
          case LegacyPositionKind::None: return valueForDefault.value_or(ItemPosition::Legacy);
          case LegacyPositionKind::Left:
            return {ItemPosition::Left, OverflowAlignment::Default, ItemPositionType::Legacy};
          case LegacyPositionKind::Right:
            return {ItemPosition::Right, OverflowAlignment::Default, ItemPositionType::Legacy};
          case LegacyPositionKind::Center:
            return {ItemPosition::Center, OverflowAlignment::Default, ItemPositionType::Legacy};
        }
        break;
      default: break;
    }
    krys_unreachable();
  }
}
