/*
 * Copyright (C) 2004, 2005, 2007 Nikolas Zimmermann <zimmermann@kde.org>
 * Copyright (C) 2004, 2005, 2007 Rob Buis <buis@kde.org>
 * Copyright (C) 2009-2018 Google, Inc. All rights reserved.
 * Copyright (C) 2009-2025 Apple Inc. All rights reserved.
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
 */

#pragma once

#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Memory/WeakPtr.hpp"
#include "Krystal.Core/Types/Markable.hpp"
#include "Krystal.Maths/Geometry/AffineTransform.hpp"
#include "Krystal.Maths/Geometry/Size.hpp"
#include "Krystal.Web/Rendering/Replaced/RenderReplaced.hpp"

namespace krys::web
{
  class LegacyRenderSVGResourceContainer;
  class SVGSvgElement;

  /// @brief The renderer of an outermost `<svg>`: a replaced box that lays out and paints its SVG children.
  class LegacyRenderSVGRoot final : public RenderReplaced
  {
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(LegacyRenderSVGRoot);

  private:
    SizeI _containerSize;
    RectF _repaintBoundingBox {};
    Markable<RectF> _objectBoundingBox;
    mutable Markable<RectF> _strokeBoundingBox;
    mutable Markable<RectF> _accurateRepaintBoundingBox;
    mutable AffineTransform _localToParentTransform {};
    AffineTransform _localToBorderBoxTransform {};
    List<WeakPtr<LegacyRenderSVGResourceContainer>> _resourcesNeedingToInvalidateClients;

    bool _inLayout {false};
    bool _isLayoutSizeChanged : 1 {false};
    bool _needsBoundariesOrTransformUpdate : 1 {true};
    bool _hasBoxDecorations : 1 {false};

  public:
    LegacyRenderSVGRoot(SVGSvgElement &, css::ComputedStyle &&) noexcept;

    ~LegacyRenderSVGRoot() noexcept override;

    KRYS_NODISCARD SVGSvgElement &SvgSvgElement() const noexcept;

    KRYS_NODISCARD bool IsEmbeddedThroughSVGImage() const noexcept;

    KRYS_NODISCARD SizeF ComputeIntrinsicSize() const noexcept final;

    KRYS_NODISCARD SizeF PreferredAspectRatio() const noexcept final;

    KRYS_NODISCARD bool HasIntrinsicAspectRatio() const noexcept final;

    KRYS_NODISCARD bool IsLayoutSizeChanged() const noexcept
    {
      return _isLayoutSizeChanged;
    }

    KRYS_NODISCARD bool IsInLayout() const noexcept
    {
      return _inLayout;
    }

    void SetNeedsBoundariesUpdate() noexcept override
    {
      _needsBoundariesOrTransformUpdate = true;
    }

    void SetNeedsTransformUpdate() noexcept override
    {
      _needsBoundariesOrTransformUpdate = true;
    }

    KRYS_NODISCARD SizeI ContainerSize() const noexcept
    {
      return _containerSize;
    }

    void SetContainerSize(const SizeI &containerSize) noexcept
    {
      _containerSize = containerSize;
    }

    KRYS_NODISCARD bool HasRelativeDimensions() const noexcept override;

    // localToBorderBoxTransform maps local SVG viewport coordinates to local CSS box coordinates.
    KRYS_NODISCARD const AffineTransform &LocalToBorderBoxTransform() const noexcept
    {
      return _localToBorderBoxTransform;
    }

    static void AddResourceForClientInvalidation(LegacyRenderSVGResourceContainer *) noexcept;

    void GetElement() const = delete;

  private:
    // Intentially left 'RenderSVGRoot' instead of 'LegacyRenderSVGRoot', to avoid breaking layout tests.
    KRYS_NODISCARD utf8_stringview RenderName() const noexcept override
    {
      return u8"RenderSVGRoot";
    }

    KRYS_NODISCARD LayoutUnit ComputeReplacedLogicalWidth(
      ShouldComputePreferred = ShouldComputePreferred::ComputeActual) const noexcept override;

    KRYS_NODISCARD LayoutUnit
      ComputeReplacedLogicalHeight(Maybe<LayoutUnit> estimatedUsedWidth = null) const noexcept override;

    void Layout() noexcept override;

    void PaintReplaced(PaintInfo &, const LayoutPoint &) noexcept override;

    void WillBeDestroyed() noexcept override;

    void InsertedIntoTree() noexcept override;

    void WillBeRemovedFromTree() noexcept override;

    void StyleDidChange(css::StyleDifference, const css::ComputedStyle *oldStyle) noexcept override;

    KRYS_NODISCARD const AffineTransform &LocalToParentTransform() const noexcept override;

    KRYS_NODISCARD RectF ObjectBoundingBox() const noexcept override
    {
      return _objectBoundingBox.value_or(RectF());
    }

    KRYS_NODISCARD RectF StrokeBoundingBox() const noexcept override;

    KRYS_NODISCARD RectF RepaintRectInLocalCoordinates(
      RepaintRectCalculation = RepaintRectCalculation::Fast) const noexcept override;

    KRYS_NODISCARD RectF DecoratedBoundingBox() const noexcept override;

    bool NodeAtPoint(const HitTestRequest &, HitTestResult &, const HitTestLocation &locationInContainer,
                     const LayoutPoint &accumulatedOffset, HitTestAction) noexcept override;

    KRYS_NODISCARD LayoutRect ClippedOverflowRect(const RenderLayerModelObject *repaintContainer,
                                                  VisibleRectContext) const noexcept override;

    KRYS_NODISCARD RepaintRects RectsForRepaintingAfterLayout(const RenderLayerModelObject *repaintContainer,
                                                              RepaintOutlineBounds) const noexcept override;

    KRYS_NODISCARD LayoutRect LocalClippedOverflowRect(RepaintRectCalculation) const noexcept;

    KRYS_NODISCARD LayoutRect ComputeContentsInkOverflow() const noexcept;

    KRYS_NODISCARD Maybe<RectF>
      ComputeFloatVisibleRectInContainer(const RectF &, const RenderLayerModelObject *container,
                                         VisibleRectContext) const noexcept override;

    void MapLocalToContainer(const RenderLayerModelObject *ancestorContainer, TransformState &,
                             EnumSet<MapCoordinatesMode>, bool *wasFixed) const noexcept override;

    const RenderElement *PushMappingToContainer(const RenderLayerModelObject *ancestorToStopAt,
                                                RenderGeometryMap &) const noexcept override;

    KRYS_NODISCARD bool CanBeSelectionLeaf() const noexcept override
    {
      return false;
    }

    KRYS_NODISCARD bool CanHaveChildren() const noexcept override
    {
      return true;
    }

    KRYS_NODISCARD bool ShouldApplyViewportClip() const noexcept;

    void UpdateCachedBoundaries() noexcept;

    void BuildLocalToBorderBoxTransform() noexcept;
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::LegacyRenderSVGRoot)
  KRYS_NODISCARD static bool IsType(const krys::web::RenderObject &renderer) noexcept
  {
    return renderer.IsLegacyRenderSVGRoot();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END()
