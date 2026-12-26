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
  class DOMRectReadOnly;
  class Frame;
  struct ImageNaturalDimensions;
  class SVGAngle;
  class SVGLength;
  class SVGMatrix;
  class SVGNumber;
  class SVGRect;
  class SVGTransform;
  class SVGViewElement;

  /// @brief The `<svg>` element: it establishes a viewport, and the outermost one starts an SVG document
  /// fragment and runs its SMIL animations.
  /// @see https://svgwg.org/svg2-draft/struct.html#InterfaceSVGSVGElement
  class SVGSvgElement final : public SVGGraphicsElement, public SVGFitToViewBox
  {
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(SVGSvgElement);

  private:
    Ref<SVGAnimatedLength> _x;
    Ref<SVGAnimatedLength> _y;
    Ref<SVGAnimatedLength> _width;
    Ref<SVGAnimatedLength> _height;

    // The current translate point object: writable only while the element is the outermost <svg>.
    Ref<SVGPoint> _currentTranslate;

    // The view a fragment identifier (an `svgView(...)` or a <view>'s id) gives the element, and the <view>
    // the identifier named, if it named one.
    Maybe<svg::ViewSpecification> _currentView;
    DOMString _currentViewFragmentIdentifier;
    WeakPtr<SVGViewElement> _currentViewElement;

    /// @brief The `preserveAspectRatio` of the `<image>` that shows the image it's the root of.
    Maybe<svg::PreserveAspectRatio> _imagePreserveAspectRatio;
    SizeI _imageSize;

    Ref<svg::SMILTimeContainer> _timeContainer;

  public:
    explicit SVGSvgElement(Document &document) noexcept;

    ~SVGSvgElement() noexcept override;

#pragma region SVGSVGElement

    /// @see https://svgwg.org/svg2-draft/struct.html#__svg__SVGSVGElement__x
    KRYS_NODISCARD SVGAnimatedLength &XAnimated() noexcept
    {
      return *_x;
    }

    /// @see https://svgwg.org/svg2-draft/struct.html#__svg__SVGSVGElement__y
    KRYS_NODISCARD SVGAnimatedLength &YAnimated() noexcept
    {
      return *_y;
    }

    /// @see https://svgwg.org/svg2-draft/struct.html#__svg__SVGSVGElement__width
    KRYS_NODISCARD SVGAnimatedLength &WidthAnimated() noexcept
    {
      return *_width;
    }

    /// @see https://svgwg.org/svg2-draft/struct.html#__svg__SVGSVGElement__height
    KRYS_NODISCARD SVGAnimatedLength &HeightAnimated() noexcept
    {
      return *_height;
    }

    /// @brief The scale of the document's magnification and panning transform: the standalone SVG document's
    /// page zoom, or 1 for an `<svg>` that isn't its root.
    /// @see https://svgwg.org/svg2-draft/struct.html#__svg__SVGSVGElement__currentScale
    KRYS_NODISCARD float CurrentScale() const noexcept;

    /// @see https://svgwg.org/svg2-draft/struct.html#__svg__SVGSVGElement__currentScale
    void SetCurrentScale(float scale) noexcept;

    /// @see https://svgwg.org/svg2-draft/struct.html#__svg__SVGSVGElement__currentTranslate
    KRYS_NODISCARD SVGPoint &CurrentTranslate() noexcept
    {
      return *_currentTranslate;
    }

    /// @brief The graphics elements in the `<svg>` whose region sensitive to hit testing intersects @p rect,
    /// in the `<svg>`'s user space; only those inside @p referenceElement, if it isn't null.
    /// @see https://svgwg.org/svg2-draft/struct.html#__svg__SVGSVGElement__getIntersectionList
    KRYS_NODISCARD Ref<NodeList> GetIntersectionList(const DOMRectReadOnly &rect,
                                                     SVGElement *referenceElement) noexcept;

    /// @brief As `GetIntersectionList`, for regions @p rect encloses.
    /// @see https://svgwg.org/svg2-draft/struct.html#__svg__SVGSVGElement__getEnclosureList
    KRYS_NODISCARD Ref<NodeList> GetEnclosureList(const DOMRectReadOnly &rect,
                                                  SVGElement *referenceElement) noexcept;

    /// @brief Whether @p element's graphics elements all intersect @p rect, and there are some.
    /// @see https://svgwg.org/svg2-draft/struct.html#__svg__SVGSVGElement__checkIntersection
    KRYS_NODISCARD bool CheckIntersection(SVGElement &element, const DOMRectReadOnly &rect) noexcept;

    /// @brief Whether @p rect encloses @p element's graphics elements, and there are some.
    /// @see https://svgwg.org/svg2-draft/struct.html#__svg__SVGSVGElement__checkEnclosure
    KRYS_NODISCARD bool CheckEnclosure(SVGElement &element, const DOMRectReadOnly &rect) noexcept;

    /// @brief Removes the document's selection.
    /// @see https://svgwg.org/svg2-draft/struct.html#__svg__SVGSVGElement__deselectAll
    void DeselectAll() noexcept;

    /// @see https://svgwg.org/svg2-draft/struct.html#__svg__SVGSVGElement__createSVGNumber
    KRYS_NODISCARD static Ref<SVGNumber> CreateSVGNumber() noexcept;

    /// @see https://svgwg.org/svg2-draft/struct.html#__svg__SVGSVGElement__createSVGLength
    KRYS_NODISCARD static Ref<SVGLength> CreateSVGLength() noexcept;

    /// @see https://svgwg.org/svg2-draft/struct.html#__svg__SVGSVGElement__createSVGAngle
    KRYS_NODISCARD static Ref<SVGAngle> CreateSVGAngle() noexcept;

    /// @see https://svgwg.org/svg2-draft/struct.html#__svg__SVGSVGElement__createSVGPoint
    KRYS_NODISCARD static Ref<SVGPoint> CreateSVGPoint() noexcept;

    /// @see https://svgwg.org/svg2-draft/struct.html#__svg__SVGSVGElement__createSVGMatrix
    KRYS_NODISCARD static Ref<SVGMatrix> CreateSVGMatrix() noexcept;

    /// @see https://svgwg.org/svg2-draft/struct.html#__svg__SVGSVGElement__createSVGRect
    KRYS_NODISCARD static Ref<SVGRect> CreateSVGRect() noexcept;

    /// @see https://svgwg.org/svg2-draft/struct.html#__svg__SVGSVGElement__createSVGTransform
    KRYS_NODISCARD static Ref<SVGTransform> CreateSVGTransform() noexcept;

    /// @see https://svgwg.org/svg2-draft/struct.html#__svg__SVGSVGElement__createSVGTransformFromMatrix
    KRYS_NODISCARD static Ref<SVGTransform>
      CreateSVGTransformFromMatrix(DOMMatrix2DInit matrix = {}) noexcept;

    /// @brief The first element in tree order among the `<svg>`'s descendants whose id is @p id.
    /// @see https://svgwg.org/svg2-draft/struct.html#__svg__SVGSVGElement__getElementById
    KRYS_NODISCARD RefPtr<Element> GetElementById(DOMStringView id) noexcept;

#pragma endregion

#pragma region SVG Animations - https://svgwg.org/specs/animations/#InterfaceSVGSVGElement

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

    KRYS_NODISCARD PointF CurrentTranslateValue() const noexcept
    {
      return _currentTranslate->Value();
    }

    /// @brief Pans the outermost `<svg>` to @p translation.
    void SetCurrentTranslate(const PointF &translation) noexcept;

    KRYS_NODISCARD svg::SMILTimeContainer &TimeContainer() noexcept
    {
      return *_timeContainer;
    }

    /// @brief Whether an animation in the `<svg>`'s time container is active.
    KRYS_NODISCARD bool HasActiveAnimation() const noexcept;

#pragma region Viewport

    /// @brief Whether `width` is a length rather than a percentage, which the viewport's would resolve.
    KRYS_NODISCARD bool HasIntrinsicWidth() const noexcept;

    KRYS_NODISCARD bool HasIntrinsicHeight() const noexcept;

    /// @brief The resolved `width` if it's intrinsic, else 0.
    KRYS_NODISCARD float IntrinsicWidth() const noexcept;

    KRYS_NODISCARD float IntrinsicHeight() const noexcept;

    /// @brief Its natural dimensions, as a replaced element or the root of an image.
    /// @see https://svgwg.org/svg2-draft/coords.html#SizingSVGInCSS
    KRYS_NODISCARD ImageNaturalDimensions NaturalDimensions() const noexcept;

    /// @brief The size of the viewport the `<svg>` establishes, without the zoom.
    KRYS_NODISCARD SizeF CurrentViewportSizeExcludingZoom() const noexcept;

    /// @brief The view box in effect: the current view's, the `viewBox` attribute's, or one made from the
    /// intrinsic size for the root of an SVG image; empty for none.
    KRYS_NODISCARD RectF CurrentViewBoxRect() const noexcept;

    /// @brief The transform from the view box to a viewport of the given size, with `preserveAspectRatio` and
    /// the current view's transform.
    KRYS_NODISCARD AffineTransform ViewBoxToViewTransform(float viewWidth, float viewHeight) const noexcept;

    KRYS_NODISCARD bool HasTransformRelatedAttributes() const noexcept final;

#pragma endregion

#pragma region Views - https://svgwg.org/svg2-draft/linking.html#LinksIntoSVG

    /// @brief Whether a fragment identifier gave the `<svg>` a view.
    KRYS_NODISCARD bool UseCurrentView() const noexcept
    {
      return _currentView.has_value();
    }

    /// @brief The view a fragment identifier gave the `<svg>`, if it gave one.
    /// @brief Has its view box fitted by @p preserveAspectRatio, the `<image>`'s that shows the image it's
    /// the root of, rather than its own, or by its own again if that's null.
    /// @see https://svgwg.org/svg2-draft/embedded.html#ImageElement
    void SetImagePreserveAspectRatio(const Maybe<svg::PreserveAspectRatio> &preserveAspectRatio) noexcept;

    /// @brief The size that what shows the image it's the root of gives it, whatever its own properties say;
    /// empty if it hasn't been given one.
    KRYS_NODISCARD SizeI ImageSize() const noexcept
    {
      return _imageSize;
    }

    void SetImageSize(SizeI size) noexcept
    {
      _imageSize = size;
    }

    KRYS_NODISCARD const Maybe<svg::ViewSpecification> &CurrentView() const noexcept
    {
      return _currentView;
    }

    /// @brief Shows the view @p fragmentIdentifier gives: an `svgView(...)` specification for this `<svg>`,
    /// or a `<view>` element's id for the document's root `<svg>`.
    /// @return Whether the identifier gave a view.
    bool ScrollToFragment(DOMStringView fragmentIdentifier) noexcept;

    /// @brief Goes back to the `<svg>`'s own view.
    void ResetScrollAnchor() noexcept;

    /// @brief Takes the `viewBox` and `preserveAspectRatio` that @p view has as the current view.
    void InheritViewAttributes(const SVGViewElement &view) noexcept;

#pragma endregion

    using PropertyRegistry = svg::PropertyOwnerRegistry<SVGSvgElement, SVGGraphicsElement, SVGFitToViewBox>;

    void CommitPropertyChange(svg::Property *property) noexcept override;

    KRYS_NODISCARD bool IsReplaced(const css::ComputedStyle * = nullptr) const noexcept final;

    KRYS_NODISCARD bool RendererIsNeeded(const css::ComputedStyle &style) noexcept override;

    KRYS_NODISCARD RenderPtr<RenderElement>
      CreateElementRenderer(css::ComputedStyle &&style) noexcept override;

  private:
    void OnInsert() noexcept override;

    void OnRemove(bool isSubtreeRoot, ContainerNode &oldAncestor) noexcept override;

    void OnAdopt(Document &oldDocument) noexcept override;

    void PrepareForDocumentSuspension() noexcept override;

    void ResumeFromDocumentSuspension() noexcept override;

    KRYS_NODISCARD AffineTransform
      LocalCoordinateSpaceTransform(svg::TransformScope scope) const noexcept override;

    void AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                          Maybe<DOMStringView> value) noexcept override;

    void SVGAttributeChanged(const QualifiedName &attributeName) noexcept override;

    KRYS_NODISCARD bool SelfHasRelativeLengths() const noexcept override;

    KRYS_NODISCARD bool IsValid() const noexcept override
    {
      return SVGTests::IsValid();
    }

    /// @brief The frame whose page zoom is the magnification, if the `<svg>` is a standalone document's root.
    KRYS_NODISCARD Frame *FrameForCurrentScale() const noexcept;

    /// @brief Makes the current translate point writable while the `<svg>` is outermost, and resets it to the
    /// origin and makes it read-only otherwise.
    void UpdateCurrentTranslateAccess() noexcept;

    /// @brief Redraws the `<svg>` after its current translation changed.
    void CurrentTranslateDidChange() noexcept;

    /// @brief The `<view>` whose id is @p fragmentIdentifier, if there's one.
    KRYS_NODISCARD RefPtr<SVGViewElement> FindViewAnchor(DOMStringView fragmentIdentifier) const noexcept;

    /// @brief The root `<svg>` of @p view's document, which a `<view>` gives its view to.
    KRYS_NODISCARD static SVGSvgElement *ViewTargetElement(const SVGViewElement &view) noexcept;
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::SVGSvgElement)
  KRYS_NODISCARD static bool IsType(const krys::web::SVGElement &target) noexcept
  {
    return target.IsSVGSvgElement();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END();
