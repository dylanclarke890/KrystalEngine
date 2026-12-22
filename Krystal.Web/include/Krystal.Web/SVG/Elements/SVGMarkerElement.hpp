#pragma once

#include "Krystal.Web/SVG/Elements/SVGElement.hpp"
#include "Krystal.Web/SVG/MarkerTypes.hpp"
#include "Krystal.Web/SVG/Properties/AnimatedPropertyImpl.hpp"
#include "Krystal.Web/SVG/SVGFitToViewBox.hpp"

namespace krys::web
{
  class SVGAngle;

  /// @brief The `<marker>` element: graphics drawn at the vertices of the shapes that reference it.
  /// @see https://svgwg.org/svg2-draft/painting.html#InterfaceSVGMarkerElement
  class SVGMarkerElement final : public SVGElement, public SVGFitToViewBox
  {
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(SVGMarkerElement);

  private:
    Ref<SVGAnimatedLength> _refX;
    Ref<SVGAnimatedLength> _refY;
    Ref<SVGAnimatedEnumeration> _markerUnits;
    Ref<SVGAnimatedLength> _markerWidth;
    Ref<SVGAnimatedLength> _markerHeight;
    Ref<svg::AnimatedOrientType> _orientType;
    Ref<SVGAnimatedAngle> _orientAngle;

  public:
    enum : uint16
    {
      SVG_MARKERUNITS_UNKNOWN = ToUnderlying(svg::MarkerUnits::Unknown),
      SVG_MARKERUNITS_USERSPACEONUSE = ToUnderlying(svg::MarkerUnits::UserSpaceOnUse),
      SVG_MARKERUNITS_STROKEWIDTH = ToUnderlying(svg::MarkerUnits::StrokeWidth),
    };

    enum : uint16
    {
      SVG_MARKER_ORIENT_UNKNOWN = ToUnderlying(svg::MarkerOrient::Unknown),
      SVG_MARKER_ORIENT_AUTO = ToUnderlying(svg::MarkerOrient::Auto),
      SVG_MARKER_ORIENT_ANGLE = ToUnderlying(svg::MarkerOrient::Angle),
      SVG_MARKER_ORIENT_AUTO_START_REVERSE = ToUnderlying(svg::MarkerOrient::AutoStartReverse),
    };

    explicit SVGMarkerElement(Document &document) noexcept;

#pragma region SVGMarkerElement

    /// @see https://svgwg.org/svg2-draft/painting.html#__svg__SVGMarkerElement__refX
    KRYS_NODISCARD SVGAnimatedLength &RefXAnimated() noexcept
    {
      return *_refX;
    }

    /// @see https://svgwg.org/svg2-draft/painting.html#__svg__SVGMarkerElement__refY
    KRYS_NODISCARD SVGAnimatedLength &RefYAnimated() noexcept
    {
      return *_refY;
    }

    /// @see https://svgwg.org/svg2-draft/painting.html#__svg__SVGMarkerElement__markerUnits
    KRYS_NODISCARD SVGAnimatedEnumeration &MarkerUnitsAnimated() noexcept
    {
      return *_markerUnits;
    }

    /// @see https://svgwg.org/svg2-draft/painting.html#__svg__SVGMarkerElement__markerWidth
    KRYS_NODISCARD SVGAnimatedLength &MarkerWidthAnimated() noexcept
    {
      return *_markerWidth;
    }

    /// @see https://svgwg.org/svg2-draft/painting.html#__svg__SVGMarkerElement__markerHeight
    KRYS_NODISCARD SVGAnimatedLength &MarkerHeightAnimated() noexcept
    {
      return *_markerHeight;
    }

    /// @see https://svgwg.org/svg2-draft/painting.html#__svg__SVGMarkerElement__orientType
    KRYS_NODISCARD SVGAnimatedEnumeration &OrientTypeAnimated() noexcept
    {
      return *_orientType;
    }

    /// @see https://svgwg.org/svg2-draft/painting.html#__svg__SVGMarkerElement__orientAngle
    KRYS_NODISCARD SVGAnimatedAngle &OrientAngleAnimated() noexcept
    {
      return *_orientAngle;
    }

    /// @brief The `orient` content attribute, or the empty string when it's absent.
    /// @see https://svgwg.org/svg2-draft/painting.html#__svg__SVGMarkerElement__orient
    KRYS_NODISCARD DOMString Orient() const noexcept;

    /// @see https://svgwg.org/svg2-draft/painting.html#__svg__SVGMarkerElement__orient
    void Orient(DOMString value) noexcept;

    /// @brief Sets `orient` to `auto`.
    /// @see https://svgwg.org/svg2-draft/painting.html#__svg__SVGMarkerElement__setOrientToAuto
    void SetOrientToAuto() noexcept;

    /// @brief Sets `orient` to @p angle, serialised.
    /// @see https://svgwg.org/svg2-draft/painting.html#__svg__SVGMarkerElement__setOrientToAngle
    void SetOrientToAngle(const SVGAngle &angle) noexcept;

#pragma endregion

    /// @brief The reference point's x; the keywords `left`, `center` and `right` are 0%, 50% and 100%.
    KRYS_NODISCARD const svg::Length &RefX() const noexcept
    {
      return _refX->CurrentValue();
    }

    /// @brief The reference point's y; the keywords `top`, `center` and `bottom` are 0%, 50% and 100%.
    KRYS_NODISCARD const svg::Length &RefY() const noexcept
    {
      return _refY->CurrentValue();
    }

    KRYS_NODISCARD svg::MarkerUnits MarkerUnits() const noexcept
    {
      return _markerUnits->CurrentValue<svg::MarkerUnits>();
    }

    KRYS_NODISCARD const svg::Length &MarkerWidth() const noexcept
    {
      return _markerWidth->CurrentValue();
    }

    KRYS_NODISCARD const svg::Length &MarkerHeight() const noexcept
    {
      return _markerHeight->CurrentValue();
    }

    KRYS_NODISCARD svg::MarkerOrient OrientType() const noexcept
    {
      return _orientType->CurrentValue<svg::MarkerOrient>();
    }

    KRYS_NODISCARD const svg::Angle &OrientAngle() const noexcept
    {
      return _orientAngle->CurrentValue();
    }

    /// @brief The transform fitting the view box into a viewport of the size given.
    KRYS_NODISCARD AffineTransform ViewBoxToViewTransform(float viewWidth, float viewHeight) const noexcept;

    using PropertyRegistry = svg::PropertyOwnerRegistry<SVGMarkerElement, SVGElement, SVGFitToViewBox>;

  private:
    void AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                          Maybe<DOMStringView> value) noexcept final;

    void SVGAttributeChanged(const QualifiedName &attributeName) noexcept final;

    void OnChildrenChanged() noexcept final;

    // It can be referred to whatever its `display`, which doesn't apply to it.
    KRYS_NODISCARD bool RendererIsNeeded(const css::ComputedStyle &) noexcept final
    {
      return HasSVGParent();
    }

    KRYS_NODISCARD RenderPtr<RenderElement> CreateElementRenderer(css::ComputedStyle &&style) noexcept final;

    // A marker that doesn't exist yet isn't drawn.
    KRYS_NODISCARD bool NeedsPendingResourceHandling() const noexcept final
    {
      return false;
    }

    KRYS_NODISCARD bool SelfHasRelativeLengths() const noexcept final;
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::SVGMarkerElement)
  KRYS_NODISCARD static bool IsType(const krys::web::SVGElement &target) noexcept
  {
    return target.IsSVGMarkerElement();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END();
