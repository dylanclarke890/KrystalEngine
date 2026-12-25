/*
 * Copyright (C) 2011 Google Inc. All rights reserved.
 * Copyright (C) 2025 Apple Inc. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are
 * met:
 *
 *     * Redistributions of source code must retain the above copyright
 * notice, this list of conditions and the following disclaimer.
 *     * Redistributions in binary form must reproduce the above
 * copyright notice, this list of conditions and the following disclaimer
 * in the documentation and/or other materials provided with the
 * distribution.
 *     * Neither the name of Google Inc. nor the names of its
 * contributors may be used to endorse or promote products derived from
 * this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
 * A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
 * OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 * SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
 * LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
 * DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/BoxLayout/Flex/FlexAlignment.hpp"
#include "Krystal.Web/BoxLayout/Columns/ColumnFlow.hpp"
#include "Krystal.Web/BoxLayout/Floats/PlacedFloats.hpp"

#include <algorithm>

namespace krys::web::layout
{
  KRYS_NODISCARD LayoutUnit FlexContentStartOverflow(const css::used::ContentAlignment &alignment,
                                                     LayoutUnit available, bool reversed) noexcept
  {
    if (available >= 0 || alignment.Overflow() == css::used::OverflowAlignment::Safe)
    {
      return 0_lu;
    }
    auto distribution = alignment.Distribution();
    if (distribution == css::used::ContentDistribution::SpaceAround
        || distribution == css::used::ContentDistribution::SpaceEvenly)
    {
      return -available / 2;
    }
    switch (alignment.Position())
    {
      case css::used::ContentPosition::Start:
      case css::used::ContentPosition::Baseline:
      case css::used::ContentPosition::LastBaseline: return 0_lu;
      case css::used::ContentPosition::Center:       return -available / 2;
      case css::used::ContentPosition::End:          return -available;
      default:                                       return reversed ? -available : 0_lu;
    }
  }

  KRYS_NODISCARD LayoutUnit FlexContentStartOffset(const css::used::ContentAlignment &alignment,
                                                   LayoutUnit available, uint32 count, bool reversed,
                                                   bool forLines) noexcept
  {
    auto position = alignment.Position();
    auto distribution = alignment.Distribution();
    if (available < 0 && alignment.Overflow() == css::used::OverflowAlignment::Safe)
    {
      position = css::used::ContentPosition::Start;
    }
    if ((position == css::used::ContentPosition::End && !reversed)
        || (position == css::used::ContentPosition::Start && reversed))
    {
      return available;
    }
    if (position == css::used::ContentPosition::Center)
    {
      return available / 2;
    }
    if (distribution == css::used::ContentDistribution::SpaceAround)
    {
      if (available > 0 && count)
      {
        return available / (2 * count);
      }
      if (!count || (forLines && available < 0))
      {
        return forLines ? std::max(0_lu, available / 2) : available / 2;
      }
      return 0_lu;
    }
    if (distribution == css::used::ContentDistribution::SpaceEvenly)
    {
      if (!count && !forLines)
      {
        return available / 2;
      }
      if (available > 0)
      {
        return available / (count + 1);
      }
      if (forLines)
      {
        // Its fallback is safe centring.
        return std::max(0_lu, available / 2);
      }
      return count ? 0_lu : available / 2;
    }
    return 0_lu;
  }

  KRYS_NODISCARD LayoutUnit FlexContentSpacing(css::used::ContentDistribution distribution,
                                               LayoutUnit available, uint32 count, bool forLines) noexcept
  {
    if (available <= 0 || count < 2)
    {
      return 0_lu;
    }
    switch (distribution)
    {
      case css::used::ContentDistribution::SpaceBetween: return available / (count - 1);
      case css::used::ContentDistribution::SpaceAround:  return available / count;
      case css::used::ContentDistribution::SpaceEvenly:  return available / (count + 1);
      case css::used::ContentDistribution::Stretch:      return forLines ? available / count : 0_lu;
      default:                                           return 0_lu;
    }
  }

  KRYS_NODISCARD LayoutUnit FlexItemAlignmentOffset(LayoutUnit available, css::used::SelfPosition position,
                                                    bool wrapReverse) noexcept
  {
    switch (position)
    {
      case css::used::SelfPosition::Stretch:      return wrapReverse ? available : 0_lu;
      case css::used::SelfPosition::End:          return available;
      case css::used::SelfPosition::Center:
      case css::used::SelfPosition::AnchorCenter: return available / 2;
      default:                                    return 0_lu;
    }
  }

  KRYS_NODISCARD LayoutUnit FlexGap(const css::computed::GapGutter &gap, LayoutUnit basis,
                                    const css::ComputedStyle &style) noexcept
  {
    if (gap.IsNormal())
    {
      return 0_lu;
    }
    return css::ToUsedKeywordsAsZero<LayoutUnit>(gap, basis, style.UsedZoomForLength());
  }
}
