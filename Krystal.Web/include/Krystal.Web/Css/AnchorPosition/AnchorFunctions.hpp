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
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/AnchorPosition/Specified/Types/AnchorSize.hpp"
#include "Krystal.Web/Css/Properties/PropertyQueries.hpp"
#include "Krystal.Web/Css/Shadow/Computed/ScopedName.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutRect.hpp"

namespace krys::web
{
  class RenderBox;
  class RenderBoxModelObject;
  class RenderElement;
}

namespace krys::web::css
{
  class StyleBuilderState;

  /// @brief An `anchor()` function's `<anchor-side>`: a keyword, or a percentage as a fraction.
  using AnchorFunctionSide = Variant<KeywordId, double>;

  /// @brief Whether @p property takes `anchor()`: the inset properties.
  KRYS_NODISCARD inline bool PropertyAllowsAnchorFunction(PropertyId property) noexcept
  {
    return css::IsInsetProperty(property);
  }

  /// @brief Whether @p property takes `anchor-size()`: the sizing, inset and margin properties.
  KRYS_NODISCARD inline bool PropertyAllowsAnchorSizeFunction(PropertyId property) noexcept
  {
    return css::IsSizingProperty(property) || css::IsInsetProperty(property)
           || css::IsMarginProperty(property);
  }

  /// @brief The length `anchor(elementName side)` resolves to in the property being built; null if its anchor
  /// isn't found yet or isn't acceptable, so the fallback applies.
  /// @see https://drafts.csswg.org/css-anchor-position-1/#anchor-pos
  KRYS_NODISCARD Maybe<double> EvaluateAnchorFunction(StyleBuilderState &builderState,
                                                      Maybe<computed::ScopedName> elementName,
                                                      AnchorFunctionSide side) noexcept;

  /// @brief The length `anchor-size(elementName dimension)` resolves to in the property being built; null if
  /// its anchor isn't found yet or isn't acceptable, so the fallback applies.
  /// @see https://drafts.csswg.org/css-anchor-position-1/#anchor-size-fn
  KRYS_NODISCARD Maybe<double> EvaluateAnchorSizeFunction(StyleBuilderState &builderState,
                                                          Maybe<computed::ScopedName> elementName,
                                                          Maybe<specified::AnchorSize> dimension) noexcept;

  /// @brief @p anchorBox's border box, in @p containingBlock's coordinates, as @p anchoredBox sees it.
  KRYS_NODISCARD LayoutRect ComputeAnchorRectRelativeToContainingBlock(const RenderBoxModelObject &anchorBox,
                                                                       const RenderElement &containingBlock,
                                                                       const RenderBox &anchoredBox) noexcept;
}
