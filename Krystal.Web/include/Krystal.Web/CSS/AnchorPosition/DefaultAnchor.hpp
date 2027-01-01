/*
 * Copyright (C) 2024 Apple Inc. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1.  Redistributions of source code must retain the above copyright
 *     notice, this list of conditions and the following disclaimer.
 * 2.  Redistributions in binary form must reproduce the above copyright
 *     notice, this list of conditions and the following disclaimer in the
 *     documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. AND ITS CONTRIBUTORS ``AS IS'' AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
 * WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED. IN NO EVENT SHALL APPLE INC. OR ITS CONTRIBUTORS BE LIABLE FOR ANY
 * DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
 * (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
 * LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON
 * ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
 * SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/AnchorPosition/AnchorResolution.hpp"
#include "Krystal.Web/CSS/Shadow/Computed/ScopedName.hpp"

namespace krys::web
{
  class Element;
  class RenderBox;
  class RenderBoxModelObject;
}

namespace krys::web::css
{
  class ComputedStyle;

  /// @brief The name that a box with @p style finds its default anchor by: its `position-anchor`.
  /// @see https://drafts.csswg.org/css-anchor-position-1/#default-anchor-element
  KRYS_NODISCARD computed::ScopedName DefaultAnchorName(const ComputedStyle &style) noexcept;

  /// @brief The element whose box is the default anchor box of @p element's, which has @p style, if it has
  /// one.
  KRYS_NODISCARD const web::Element *DefaultAnchorElementFor(const web::Element &element,
                                                             const ComputedStyle &style) noexcept;

  /// @brief @p box's default anchor box, if it has one.
  KRYS_NODISCARD RenderBoxModelObject *DefaultAnchorForBox(const RenderBox &box) noexcept;

  /// @brief Whether a box with @p style is the implicit anchor of an anchor-positioned box.
  /// @see https://drafts.csswg.org/css-anchor-position-1/#implicit-anchor-element
  KRYS_NODISCARD bool IsImplicitAnchor(const ComputedStyle &style) noexcept;

  /// @brief Records the default anchor that @p element refers to, if it's anchor-positioned, and the state
  /// `position-visibility: no-overflow` needs, in @p states.
  void UpdateAnchorPositionedStateForDefaultAnchorAndPositionVisibility(
    web::Element &element, const ComputedStyle &style, AnchorPositionedStates &states) noexcept;
}
