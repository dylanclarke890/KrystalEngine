#pragma once

#include "Krystal.Web/SVG/Elements/SVGElement.hpp"
#include "Krystal.Web/SVG/Properties/AnimatedPropertyImpl.hpp"
#include "Krystal.Web/SVG/SVGUnitTypes.hpp"

namespace krys::web
{
  /// @brief The `<filter>` element: the filter primitives applied to the elements that reference it, within
  /// its filter region.
  /// @see https://drafts.csswg.org/filter-effects-1/#InterfaceSVGFilterElement
  class SVGFilterElement final : public SVGElement
  {
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(SVGFilterElement);

  private:
    Ref<SVGAnimatedEnumeration> _filterUnits;
    Ref<SVGAnimatedEnumeration> _primitiveUnits;
    Ref<SVGAnimatedLength> _x;
    Ref<SVGAnimatedLength> _y;
    Ref<SVGAnimatedLength> _width;
    Ref<SVGAnimatedLength> _height;

  public:
    explicit SVGFilterElement(Document &document) noexcept;

#pragma region SVGFilterElement

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfilterelement-filterunits
    KRYS_NODISCARD SVGAnimatedEnumeration &FilterUnitsAnimated() noexcept
    {
      return *_filterUnits;
    }

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfilterelement-primitiveunits
    KRYS_NODISCARD SVGAnimatedEnumeration &PrimitiveUnitsAnimated() noexcept
    {
      return *_primitiveUnits;
    }

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfilterelement-x
    KRYS_NODISCARD SVGAnimatedLength &XAnimated() noexcept
    {
      return *_x;
    }

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfilterelement-y
    KRYS_NODISCARD SVGAnimatedLength &YAnimated() noexcept
    {
      return *_y;
    }

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfilterelement-width
    KRYS_NODISCARD SVGAnimatedLength &WidthAnimated() noexcept
    {
      return *_width;
    }

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfilterelement-height
    KRYS_NODISCARD SVGAnimatedLength &HeightAnimated() noexcept
    {
      return *_height;
    }

#pragma endregion

    KRYS_NODISCARD SVGUnitTypes::SVGUnitType FilterUnits() const noexcept
    {
      return _filterUnits->CurrentValue<SVGUnitTypes::SVGUnitType>();
    }

    KRYS_NODISCARD SVGUnitTypes::SVGUnitType PrimitiveUnits() const noexcept
    {
      return _primitiveUnits->CurrentValue<SVGUnitTypes::SVGUnitType>();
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

    using PropertyRegistry = svg::PropertyOwnerRegistry<SVGFilterElement, SVGElement>;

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

    KRYS_NODISCARD bool ChildShouldCreateRenderer(const Node &child) const noexcept final;

    // A filter that doesn't exist yet isn't applied.
    KRYS_NODISCARD bool NeedsPendingResourceHandling() const noexcept final
    {
      return false;
    }

    // The region's lengths can be relative to the viewport.
    KRYS_NODISCARD bool SelfHasRelativeLengths() const noexcept final
    {
      return true;
    }
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::SVGFilterElement)
  KRYS_NODISCARD static bool IsType(const krys::web::SVGElement &target) noexcept
  {
    return target.IsSVGFilterElement();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END();
