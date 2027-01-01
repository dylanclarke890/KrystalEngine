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

#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Align/Used/ContentAlignment.hpp"
#include "Krystal.Web/CSS/Align/Used/SelfPosition.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutUnit.hpp"

namespace krys::web::layout
{
  /// @brief How far a flex container's content overflows its start edge on an axis, for
  /// `justify-content` (or `align-content`, for the lines) @p alignment with free space @p available,
  /// along an axis that @p reversed runs from the end to the start, as the render tree has it: what an
  /// unsafe alignment pushes out of the start, which scrolling can reach.
  /// @see https://drafts.csswg.org/css-align-3/#overflow-scroll-position
  KRYS_NODISCARD LayoutUnit FlexContentStartOverflow(const css::used::ContentAlignment &alignment,
                                                     LayoutUnit available, bool reversed) noexcept;

  /// @brief How far into a flex line's free space @p available the first item goes, for
  /// `justify-content` (or `align-content`, for the lines) @p alignment, with @p count items or lines,
  /// along an axis that @p reversed runs from the end to the start, as the render tree has it.
  /// @see https://drafts.csswg.org/css-flexbox-1/#justify-content-property
  KRYS_NODISCARD LayoutUnit FlexContentStartOffset(const css::used::ContentAlignment &alignment,
                                                   LayoutUnit available, uint32 count, bool reversed,
                                                   bool forLines = false) noexcept;

  /// @brief The space between each two of @p count flex items or lines sharing @p available for the
  /// distribution @p distribution.
  KRYS_NODISCARD LayoutUnit FlexContentSpacing(css::used::ContentDistribution distribution,
                                               LayoutUnit available, uint32 count,
                                               bool forLines = false) noexcept;

  /// @brief How far into @p available, the room a flex item's margin box leaves in its line, alignment
  /// @p position puts it: at the end for a stretched item in a `wrap-reverse` container (@p wrapReverse),
  /// as it may not stretch all the way.
  /// @see https://drafts.csswg.org/css-flexbox-1/#align-items-property
  KRYS_NODISCARD LayoutUnit FlexItemAlignmentOffset(LayoutUnit available, css::used::SelfPosition position,
                                                    bool wrapReverse) noexcept;

  /// @brief The used gap between flex items or lines, @p gap, with percentages of @p basis.
  KRYS_NODISCARD LayoutUnit FlexGap(const css::computed::GapGutter &gap, LayoutUnit basis,
                                    const css::ComputedStyle &style) noexcept;
}
