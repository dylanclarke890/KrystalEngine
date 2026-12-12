/*
 * Copyright (C) 2000 Lars Knoll (knoll@kde.org)
 *           (C) 2000 Antti Koivisto (koivisto@kde.org)
 *           (C) 2000 Dirk Mueller (mueller@kde.org)
 * Copyright (C) 2003-2023 Apple Inc. All rights reserved.
 * Copyright (C) 2014-2021 Google Inc. All rights reserved.
 * Copyright (C) 2006 Graham Dennis (graham.dennis@gmail.com)
 * Copyright (C) 2025 Samuel Weinig <sam@webkit.org>
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public License
 * along with this library; see the file COPYING.LIB.  If not, write to
 * the Free Software Foundation, Inc., 51 Franklin Street, Fifth Floor,
 * Boston, MA 02110-1301, USA.
 *
 */

#pragma once

#include "Krystal.Maths/Geometry/GeometryForward.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/Css/Color/ColorOptions.hpp"
#include "Krystal.Web/Css/CSS2/Computed/Clear.hpp"
#include "Krystal.Web/Css/CSS2/Computed/Float.hpp"
#include "Krystal.Web/Css/CSS2/Used/Clear.hpp"
#include "Krystal.Web/Css/CSS2/Used/Float.hpp"
#include "Krystal.Web/Graphics/Geometry/BoxExtents.hpp"
#include "Krystal.Web/Rendering/Painting/PaintPhase.hpp"

namespace krys::web::css
{
  class CustomPropertyRegistry;
}

namespace krys::web
{
  class RenderElement;

  /// @brief A computed style, with the values that rendering works out from it.
  // FIXME: The used values belong with the render tree, and the rest with ComputedStyle.
  class RenderStyle final : public css::ComputedStyle
  {
  public:
    RenderStyle(RenderStyle &&) noexcept;

    RenderStyle &operator=(RenderStyle &&) noexcept;

    explicit RenderStyle(CreateDefaultStyleTag) noexcept;

    RenderStyle(const RenderStyle &, CloneTag) noexcept;

    KRYS_NODISCARD RenderStyle Replace(RenderStyle &&) noexcept;

    static RenderStyle &DefaultStyleSingleton() noexcept;

    // MARK: - Initialization

    KRYS_NODISCARD static RenderStyle Create() noexcept;

    KRYS_NODISCARD static UniquePtr<RenderStyle> CreatePtr() noexcept;

    KRYS_NODISCARD static UniquePtr<RenderStyle>
      CreatePtrWithRegisteredInitialValues(const css::CustomPropertyRegistry &) noexcept;

    KRYS_NODISCARD static RenderStyle Clone(const RenderStyle &) noexcept;

    KRYS_NODISCARD static RenderStyle CloneIncludingPseudoElements(const RenderStyle &) noexcept;

    KRYS_NODISCARD static UniquePtr<RenderStyle> ClonePtr(const RenderStyle &) noexcept;

    KRYS_NODISCARD static RenderStyle CreateAnonymousStyleWithDisplay(const RenderStyle &parentStyle,
                                                                      css::computed::Display) noexcept;

    KRYS_NODISCARD static RenderStyle
      CreateStyleInheritingFromPseudoStyle(const RenderStyle &pseudoStyle) noexcept;

    void CopyPseudoElementsFrom(const RenderStyle &) noexcept;

    // MARK: - Specific style change queries

    // MARK: - Logical Values

    // Logical Inset aliases

    // Logical Border (aggregate)
    KRYS_NODISCARD const css::computed::BorderSide &BorderBefore(const WritingMode) const noexcept;

    KRYS_NODISCARD const css::computed::BorderSide &BorderAfter(const WritingMode) const noexcept;

    KRYS_NODISCARD const css::computed::BorderSide &BorderStart(const WritingMode) const noexcept;

    KRYS_NODISCARD const css::computed::BorderSide &BorderEnd(const WritingMode) const noexcept;

    KRYS_NODISCARD inline const css::computed::BorderSide &BorderBefore() const noexcept;

    KRYS_NODISCARD inline const css::computed::BorderSide &BorderAfter() const noexcept;

    KRYS_NODISCARD inline const css::computed::BorderSide &BorderStart() const noexcept;

    KRYS_NODISCARD inline const css::computed::BorderSide &BorderEnd() const noexcept;

    // Logical Aspect Ratio
    KRYS_NODISCARD inline css::computed::Number<css::NonNegative> AspectRatioLogicalWidth() const noexcept;

    KRYS_NODISCARD inline css::computed::Number<css::NonNegative> AspectRatioLogicalHeight() const noexcept;

    KRYS_NODISCARD inline double LogicalAspectRatio() const noexcept;

    KRYS_NODISCARD inline css::computed::BoxSizing BoxSizingForAspectRatio() const noexcept;

    // Logical Grid
    KRYS_NODISCARD inline const css::computed::GridTrackSizes &
      GridAutoList(css::GridTrackSizingDirection) const noexcept;

    KRYS_NODISCARD inline const css::computed::GridTemplateList &
      GridTemplateList(css::GridTrackSizingDirection) const noexcept;

    KRYS_NODISCARD inline const css::computed::GridPosition &
      GridItemStart(css::GridTrackSizingDirection) const noexcept;

    KRYS_NODISCARD inline const css::computed::GridPosition &
      GridItemEnd(css::GridTrackSizingDirection) const noexcept;

    KRYS_NODISCARD inline const css::computed::GapGutter &Gap(css::GridTrackSizingDirection) const noexcept;

    // MARK: - Derived Values

    KRYS_NODISCARD LayoutBoxExtent ImageOutsets(const css::computed::BorderImage &) const noexcept;

    KRYS_NODISCARD LayoutBoxExtent ImageOutsets(const css::computed::MaskBorder &) const noexcept;

    // MARK: - Used Values

    // FIXME: `usedFloat()` and `usedClear()` (logical left/right, block-relative) come with the renderers.

    // MARK: - has*()

    // Whether or not a positioned element requires normal flow x/y to be computed to determine its position.

    // MARK: - Other predicates

    // Return true if any transform related property (currently transform, translate, scale, rotate,
    // transformStyle3D or perspective) indicates that we are transforming. The usedTransformStyle3D is not
    // used here because in many cases (such as for deciding whether or not to establish a containing block),
    // the computed value is what matters.

    // MARK: - Colors

    // Resolves the currentColor keyword, but must not be used for the "color" property which has a different
    // semantic.
    KRYS_NODISCARD Colour ColorResolvingCurrentColor(css::PropertyId colorProperty) const noexcept;

    KRYS_NODISCARD Colour ColorResolvingCurrentColor(const css::computed::Color &) const noexcept;

  private:
    // This constructor is used to implement the replace operation.
    RenderStyle(RenderStyle &, RenderStyle &&) noexcept;

    KRYS_NODISCARD const css::computed::Color &UnresolvedColorForProperty(css::PropertyId) const noexcept;
  };
}
