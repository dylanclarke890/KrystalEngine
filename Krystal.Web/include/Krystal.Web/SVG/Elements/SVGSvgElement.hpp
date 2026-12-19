/*
 * Copyright (C) 2004, 2005, 2006 Nikolas Zimmermann <zimmermann@kde.org>
 * Copyright (C) 2004, 2005, 2006, 2007, 2010 Rob Buis <buis@kde.org>
 * Copyright (C) 2015-2019 Apple Inc. All rights reserved.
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

#include "Krystal.Maths/Geometry/Point.hpp"
#include "Krystal.Web/SVG/Elements/SVGGraphicsElement.hpp"
#include "Krystal.Web/SVG/SVGFitToViewBox.hpp"
#include "Krystal.Web/SVG/SVGPoint.hpp"
#include "Krystal.Web/SVG/ViewSpecification.hpp"

namespace krys::web::svg
{
  class SMILTimeContainer;
}

namespace krys::web
{
  struct DOMMatrix2DInit;
  class Frame;
  class SVGAngle;
  class SVGLength;
  class SVGMatrix;
  class SVGNumber;
  class SVGRect;
  class SVGTransform;
  class SVGViewElement;

  /// @brief The `<svg>` element: a viewport, the root of an SVG document fragment when it's outermost.
  /// @see https://svgwg.org/svg2-draft/struct.html#InterfaceSVGSVGElement
  class SVGSvgElement final : public SVGGraphicsElement, public SVGFitToViewBox
  {
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(SVGSvgElement);

  private:
    Ref<SVGPoint> _currentTranslate {SVGPoint::Create()};

    Ref<SVGAnimatedLength> _x;
    Ref<SVGAnimatedLength> _y;
    Ref<SVGAnimatedLength> _width;
    Ref<SVGAnimatedLength> _height;

    Maybe<svg::ViewSpecification> _currentView;
    DOMString _currentViewFragmentIdentifier;
    WeakPtr<SVGViewElement> _currentViewElement;
    Ref<svg::SMILTimeContainer> _timeContainer;

  public:
    explicit SVGSvgElement(Document &document) noexcept;

    ~SVGSvgElement() noexcept override;

#pragma region DOM

    /// @see https://svgwg.org/svg2-draft/struct.html#__svg__SVGSVGElement__currentScale
    KRYS_NODISCARD float CurrentScale() const noexcept;

    void SetCurrentScale(float scale) noexcept;

    /// @see https://svgwg.org/svg2-draft/struct.html#__svg__SVGSVGElement__currentTranslate
    KRYS_NODISCARD SVGPoint &CurrentTranslate() noexcept
    {
      return *_currentTranslate;
    }

    KRYS_NODISCARD PointF CurrentTranslateValue() const noexcept
    {
      return _currentTranslate->Value();
    }

    /// @see https://svgwg.org/svg2-draft/struct.html#__svg__SVGSVGElement__getIntersectionList
    KRYS_NODISCARD Ref<NodeList> GetIntersectionList(SVGRect &, SVGElement *referenceElement) noexcept;

    /// @see https://svgwg.org/svg2-draft/struct.html#__svg__SVGSVGElement__getEnclosureList
    KRYS_NODISCARD Ref<NodeList> GetEnclosureList(SVGRect &, SVGElement *referenceElement) noexcept;

    /// @see https://svgwg.org/svg2-draft/struct.html#__svg__SVGSVGElement__checkIntersection
    KRYS_NODISCARD static bool CheckIntersection(const Ref<SVGElement> &, SVGRect &) noexcept;

    /// @see https://svgwg.org/svg2-draft/struct.html#__svg__SVGSVGElement__checkEnclosure
    KRYS_NODISCARD static bool CheckEnclosure(const Ref<SVGElement> &, SVGRect &) noexcept;

    /// @see https://svgwg.org/svg2-draft/struct.html#__svg__SVGSVGElement__deselectAll
    void DeselectAll() noexcept;

    KRYS_NODISCARD static Ref<SVGNumber> CreateSVGNumber() noexcept;

    KRYS_NODISCARD static Ref<SVGLength> CreateSVGLength() noexcept;

    KRYS_NODISCARD static Ref<SVGAngle> CreateSVGAngle() noexcept;

    KRYS_NODISCARD static Ref<SVGPoint> CreateSVGPoint() noexcept;

    KRYS_NODISCARD static Ref<SVGMatrix> CreateSVGMatrix() noexcept;

    KRYS_NODISCARD static Ref<SVGRect> CreateSVGRect() noexcept;

    KRYS_NODISCARD static Ref<SVGTransform> CreateSVGTransform() noexcept;

    KRYS_NODISCARD static Ref<SVGTransform> CreateSVGTransformFromMatrix(DOMMatrix2DInit matrixInit) noexcept;

    /// @brief The first element in the subtree of the `<svg>` element whose id is @p id.
    /// @see https://svgwg.org/svg2-draft/struct.html#__svg__SVGSVGElement__getElementById
    KRYS_NODISCARD RefPtr<Element> GetElementById(DOMStringView id) noexcept;

    /// @see https://svgwg.org/svg2-draft/struct.html#__svg__SVGSVGElement__suspendRedraw
    KRYS_NODISCARD static uint32 SuspendRedraw(uint32) noexcept
    {
      return 1;
    }

    void UnsuspendRedraw(uint32) noexcept
    {
    }

    void UnsuspendRedrawAll() noexcept
    {
    }

    void ForceRedraw() noexcept
    {
    }

    /// @see https://svgwg.org/specs/animations/#__svg__SVGSVGElement__pauseAnimations
    void PauseAnimations() noexcept;

    /// @see https://svgwg.org/specs/animations/#__svg__SVGSVGElement__unpauseAnimations
    void UnpauseAnimations() noexcept;

    /// @see https://svgwg.org/specs/animations/#__svg__SVGSVGElement__animationsPaused
    KRYS_NODISCARD bool AnimationsPaused() const noexcept;

    /// @see https://svgwg.org/specs/animations/#__svg__SVGSVGElement__getCurrentTime
    KRYS_NODISCARD float GetCurrentTime() const noexcept;

    /// @see https://svgwg.org/specs/animations/#__svg__SVGSVGElement__setCurrentTime
    void SetCurrentTime(float seconds) noexcept;

#pragma endregion

    KRYS_NODISCARD bool HasActiveAnimation() const noexcept;

    KRYS_NODISCARD svg::SMILTimeContainer &TimeContainer() noexcept
    {
      return *_timeContainer;
    }

    using PropertyRegistry = svg::PropertyOwnerRegistry<SVGSvgElement, SVGGraphicsElement, SVGFitToViewBox>;

    /// @brief Whether the `<svg>` is shown with the view a fragment identifier gave it.
    KRYS_NODISCARD bool UseCurrentView() const noexcept
    {
      return _currentView.has_value();
    }

    /// @brief The view a fragment identifier gives the `<svg>`, if it has one.
    KRYS_NODISCARD const Maybe<svg::ViewSpecification> &CurrentView() const noexcept
    {
      return _currentView;
    }

    bool ScrollToFragment(DOMStringView fragmentIdentifier) noexcept;

    void ResetScrollAnchor() noexcept;

    void SetCurrentTranslate(const PointF &translation) noexcept; // Used to pan.

    void UpdateCurrentTranslate() noexcept;

    KRYS_NODISCARD bool HasIntrinsicWidth() const noexcept;

    KRYS_NODISCARD bool HasIntrinsicHeight() const noexcept;

    KRYS_NODISCARD float IntrinsicWidth() const noexcept;

    KRYS_NODISCARD float IntrinsicHeight() const noexcept;

    KRYS_NODISCARD SizeF CurrentViewportSizeExcludingZoom() const noexcept;

    KRYS_NODISCARD RectF CurrentViewBoxRect() const noexcept;

    KRYS_NODISCARD AffineTransform ViewBoxToViewTransform(float viewWidth, float viewHeight) const noexcept;

    KRYS_NODISCARD bool HasTransformRelatedAttributes() const noexcept final;

    void InheritViewAttributes(const SVGViewElement &) noexcept;

    KRYS_NODISCARD const svg::Length &X() const noexcept
    {
      return _x->CurrentValue();
    }

    KRYS_NODISCARD const svg::Length &Y() const noexcept
    {
      return _y->CurrentValue();
    }

    KRYS_NODISCARD const svg::Length &Width() const noexcept
    {
      return _width->CurrentValue();
    }

    KRYS_NODISCARD const svg::Length &Height() const noexcept
    {
      return _height->CurrentValue();
    }

    KRYS_NODISCARD SVGAnimatedLength &XAnimated() noexcept
    {
      return *_x;
    }

    KRYS_NODISCARD SVGAnimatedLength &YAnimated() noexcept
    {
      return *_y;
    }

    KRYS_NODISCARD SVGAnimatedLength &WidthAnimated() noexcept
    {
      return *_width;
    }

    KRYS_NODISCARD SVGAnimatedLength &HeightAnimated() noexcept
    {
      return *_height;
    }

    KRYS_NODISCARD bool IsReplaced(const css::ComputedStyle * = nullptr) const noexcept final;

    KRYS_NODISCARD bool RendererIsNeeded(const css::ComputedStyle &) noexcept override;

    KRYS_NODISCARD RenderPtr<RenderElement> CreateElementRenderer(css::ComputedStyle &&) noexcept override;

  private:
    void OnInsert() noexcept override;

    void OnRemove(bool isSubtreeRoot, ContainerNode &oldAncestor) noexcept override;

    void OnAdopt(Document &oldDocument) noexcept override;

    void PrepareForDocumentSuspension() noexcept override;

    void ResumeFromDocumentSuspension() noexcept override;

    KRYS_NODISCARD AffineTransform LocalCoordinateSpaceTransform(svg::TransformScope) const noexcept override;

    void AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                          Maybe<DOMStringView> value) noexcept override;

    void SVGAttributeChanged(const QualifiedName &attributeName) noexcept override;

    KRYS_NODISCARD bool SelfHasRelativeLengths() const noexcept override;

    KRYS_NODISCARD bool IsValid() const noexcept override;

    KRYS_NODISCARD Frame *FrameForCurrentScale() const noexcept;

    KRYS_NODISCARD Ref<NodeList>
      CollectIntersectionOrEnclosureList(SVGRect &, SVGElement *,
                                         bool (*checkFunction)(SVGElement &, SVGRect &)) noexcept;

    KRYS_NODISCARD RefPtr<SVGViewElement> FindViewAnchor(DOMStringView fragmentIdentifier) const noexcept;

    KRYS_NODISCARD static SVGSvgElement *FindRootAnchor(const SVGViewElement *) noexcept;

    KRYS_NODISCARD SVGSvgElement *FindRootAnchor(DOMStringView) const noexcept;
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::SVGSvgElement)
  KRYS_NODISCARD static bool IsType(const krys::web::SVGElement &target) noexcept
  {
    return target.IsSVGSvgElement();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END();
