#pragma once

#include "Krystal.Web/SVG/SVGFilterPrimitiveStandardAttributes.hpp"

namespace krys::web
{
  /// @brief The `<feOffset>` element: its input, moved.
  /// @see https://drafts.csswg.org/filter-effects-1/#InterfaceSVGFEOffsetElement
  class SVGFEOffsetElement final : public SVGFilterPrimitiveStandardAttributes
  {
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(SVGFEOffsetElement);

  private:
    Ref<SVGAnimatedString> _in1;
    Ref<SVGAnimatedNumber> _dx;
    Ref<SVGAnimatedNumber> _dy;

  public:
    explicit SVGFEOffsetElement(Document &document) noexcept;

#pragma region SVGFEOffsetElement

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfeoffsetelement-in1
    KRYS_NODISCARD SVGAnimatedString &In1Animated() noexcept
    {
      return *_in1;
    }

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfeoffsetelement-dx
    KRYS_NODISCARD SVGAnimatedNumber &DxAnimated() noexcept
    {
      return *_dx;
    }

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfeoffsetelement-dy
    KRYS_NODISCARD SVGAnimatedNumber &DyAnimated() noexcept
    {
      return *_dy;
    }

#pragma endregion

    KRYS_NODISCARD DOMString In1() const noexcept
    {
      return _in1->CurrentValue();
    }

    KRYS_NODISCARD float Dx() const noexcept
    {
      return _dx->CurrentValue();
    }

    KRYS_NODISCARD float Dy() const noexcept
    {
      return _dy->CurrentValue();
    }

    using PropertyRegistry =
      svg::PropertyOwnerRegistry<SVGFEOffsetElement, SVGFilterPrimitiveStandardAttributes>;

  private:
    void AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                          Maybe<DOMStringView> value) noexcept final;

    void SVGAttributeChanged(const QualifiedName &attributeName) noexcept final;

    KRYS_NODISCARD List<DOMStringAtom> FilterEffectInputsNames() const noexcept final
    {
      return {DOMStringAtom(In1())};
    }

    KRYS_NODISCARD bool IsIdentity() const noexcept final;

    KRYS_NODISCARD IntOutsets Outsets(const RectF &targetBoundingBox,
                                      SVGUnitTypes::SVGUnitType primitiveUnits) const noexcept final;

    KRYS_NODISCARD Maybe<FilterPrimitive::Effect>
      CreateFilterPrimitive(const GraphicsContext &destinationContext) const noexcept final;
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::SVGFEOffsetElement)
  KRYS_NODISCARD static bool IsType(const krys::web::SVGElement &target) noexcept
  {
    return target.IsSVGFEOffsetElement();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END();
