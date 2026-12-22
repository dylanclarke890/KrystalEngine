#pragma once

#include "Krystal.Web/SVG/Elements/SVGElement.hpp"
#include "Krystal.Web/SVG/Properties/AnimatedPropertyImpl.hpp"
#include "Krystal.Web/SVG/SVGFitToViewBox.hpp"
#include "Krystal.Web/SVG/SVGTests.hpp"
#include "Krystal.Web/SVG/SVGTransformList.hpp"
#include "Krystal.Web/SVG/SVGUnitTypes.hpp"
#include "Krystal.Web/SVG/SVGURIReference.hpp"

namespace krys::web::svg
{
  class PatternAttributes;
}

namespace krys::web
{
  /// @brief The `<pattern>` element: a tile of graphics repeated to fill or stroke a shape.
  /// @note It has SVGTests' attributes, as in Chrome, where SVG 2 gives `<pattern>` no conditional processing
  /// attributes (see DIFFERENCES.md).
  /// @see https://svgwg.org/svg2-draft/pservers.html#InterfaceSVGPatternElement
  class SVGPatternElement final : public SVGElement,
                                  public SVGFitToViewBox,
                                  public SVGTests,
                                  public SVGURIReference
  {
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(SVGPatternElement);

  private:
    Ref<SVGAnimatedEnumeration> _patternUnits;
    Ref<SVGAnimatedEnumeration> _patternContentUnits;
    Ref<SVGAnimatedTransformList> _patternTransform;
    Ref<SVGAnimatedLength> _x;
    Ref<SVGAnimatedLength> _y;
    Ref<SVGAnimatedLength> _width;
    Ref<SVGAnimatedLength> _height;

  public:
    explicit SVGPatternElement(Document &document) noexcept;

#pragma region SVGPatternElement

    /// @see https://svgwg.org/svg2-draft/pservers.html#__svg__SVGPatternElement__patternUnits
    KRYS_NODISCARD SVGAnimatedEnumeration &PatternUnitsAnimated() noexcept
    {
      return *_patternUnits;
    }

    /// @see https://svgwg.org/svg2-draft/pservers.html#__svg__SVGPatternElement__patternContentUnits
    KRYS_NODISCARD SVGAnimatedEnumeration &PatternContentUnitsAnimated() noexcept
    {
      return *_patternContentUnits;
    }

    /// @see https://svgwg.org/svg2-draft/pservers.html#__svg__SVGPatternElement__patternTransform
    KRYS_NODISCARD SVGAnimatedTransformList &PatternTransformAnimated() noexcept
    {
      return *_patternTransform;
    }

    /// @see https://svgwg.org/svg2-draft/pservers.html#__svg__SVGPatternElement__x
    KRYS_NODISCARD SVGAnimatedLength &XAnimated() noexcept
    {
      return *_x;
    }

    /// @see https://svgwg.org/svg2-draft/pservers.html#__svg__SVGPatternElement__y
    KRYS_NODISCARD SVGAnimatedLength &YAnimated() noexcept
    {
      return *_y;
    }

    /// @see https://svgwg.org/svg2-draft/pservers.html#__svg__SVGPatternElement__width
    KRYS_NODISCARD SVGAnimatedLength &WidthAnimated() noexcept
    {
      return *_width;
    }

    /// @see https://svgwg.org/svg2-draft/pservers.html#__svg__SVGPatternElement__height
    KRYS_NODISCARD SVGAnimatedLength &HeightAnimated() noexcept
    {
      return *_height;
    }

#pragma endregion

    KRYS_NODISCARD SVGUnitTypes::SVGUnitType PatternUnits() const noexcept
    {
      return _patternUnits->CurrentValue<SVGUnitTypes::SVGUnitType>();
    }

    KRYS_NODISCARD SVGUnitTypes::SVGUnitType PatternContentUnits() const noexcept
    {
      return _patternContentUnits->CurrentValue<SVGUnitTypes::SVGUnitType>();
    }

    KRYS_NODISCARD const SVGTransformList &PatternTransform() const noexcept
    {
      return _patternTransform->CurrentValue();
    }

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

    /// @brief This pattern, then the patterns its `href` references as templates in turn, up to one that
    /// references no pattern, one already listed or, as in Chrome, one that isn't rendered.
    /// @see https://svgwg.org/svg2-draft/pservers.html#PaintServerTemplates
    KRYS_NODISCARD List<Ref<const SVGPatternElement>> TemplateChain() const noexcept;

    /// @brief Whether the pattern has content of its own, rather than its template's: child elements other
    /// than descriptive ones (`desc`, `title` and `metadata`).
    KRYS_NODISCARD bool HasContent() const noexcept;

    /// @brief Sets the attributes that @p attributes doesn't have yet from this pattern, and makes it the
    /// content element if it has content and none was found yet.
    void CollectPatternAttributes(svg::PatternAttributes &attributes) const noexcept;

    KRYS_NODISCARD AffineTransform LocalCoordinateSpaceTransform(svg::TransformScope) const noexcept final;

    using PropertyRegistry =
      svg::PropertyOwnerRegistry<SVGPatternElement, SVGElement, SVGFitToViewBox, SVGTests, SVGURIReference>;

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

    KRYS_NODISCARD bool IsValid() const noexcept final
    {
      return SVGTests::IsValid();
    }

    // A pattern whose template doesn't exist yet is drawn without it.
    KRYS_NODISCARD bool NeedsPendingResourceHandling() const noexcept final
    {
      return false;
    }

    // The tile's lengths can be relative to the viewport.
    KRYS_NODISCARD bool SelfHasRelativeLengths() const noexcept final
    {
      return true;
    }
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::SVGPatternElement)
  KRYS_NODISCARD static bool IsType(const krys::web::SVGElement &target) noexcept
  {
    return target.IsSVGPatternElement();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END();
