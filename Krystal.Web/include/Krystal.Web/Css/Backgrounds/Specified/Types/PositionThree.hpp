/*
 * Copyright (C) 2024-2025 Samuel Weinig <sam@webkit.org>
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

#pragma once

#include "Krystal.Web/Css/Backgrounds/Specified/Types/ThreeComponentPositionHorizontal.hpp"
#include "Krystal.Web/Css/Backgrounds/Specified/Types/ThreeComponentPositionVertical.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/Css/Values/Specified/Pair.hpp"
#include "Krystal.Web/Css/Values/Specified/Types/FourComponentPositionHorizontal.hpp"
#include "Krystal.Web/Css/Values/Specified/Types/FourComponentPositionVertical.hpp"

namespace krys::web::css::specified
{
  /// @brief An edge and the offset from it on one axis, and a keyword on the other, such as `left 10px top`.
  // <position-three> = [
  //   [ left | center | right ] && [ [ top | bottom ] <length-percentage> ]
  // |
  //   [ [ left | right ] <length-percentage> ] && [ top | center | bottom ]
  // ]
  // https://drafts.csswg.org/css-backgrounds-4/#typedef-position-three
  // FIXME: The spec's <position-three> doesn't take x-start, x-end, y-start or y-end; ours does, as the other
  // forms of <position> do.
  struct PositionThree
      : OneOf<SpaceSeparated<Pair<FourComponentPositionHorizontal, ThreeComponentPositionVertical>>,
              SpaceSeparated<Pair<ThreeComponentPositionHorizontal, FourComponentPositionVertical>>>
  {
    /// @brief The offset is from a horizontal edge, as in `left 10px top`.
    using HorizontalOffset =
      SpaceSeparated<Pair<FourComponentPositionHorizontal, ThreeComponentPositionVertical>>;

    /// @brief The offset is from a vertical edge, as in `left top 10px`.
    using VerticalOffset =
      SpaceSeparated<Pair<ThreeComponentPositionHorizontal, FourComponentPositionVertical>>;

    using OneOf::OneOf;
  };
}
