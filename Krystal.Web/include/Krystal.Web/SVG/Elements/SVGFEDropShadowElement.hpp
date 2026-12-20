#pragma once

#include "Krystal.Web/SVG/SVGFilterPrimitiveStandardAttributes.hpp"

namespace krys::web
{
  /// @brief The `<feDropShadow>` element: its input over a blurred, offset shadow of it in its `flood-color`
  /// and `flood-opacity`.
  /// @see https://drafts.csswg.org/filter-effects-1/#InterfaceSVGFEDropShadowElement
  class SVGFEDropShadowElement final : public SVGFilterPrimitiveStandardAttributes
  {
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(SVGFEDropShadowElement);

  private:
    Ref<SVGAnimatedString> _in1;
    Ref<SVGAnimatedNumber> _dx;
    Ref<SVGAnimatedNumber> _dy;
    Ref<SVGAnimatedNumber> _stdDeviationX;
    Ref<SVGAnimatedNumber> _stdDeviationY;

  public:
    explicit SVGFEDropShadowElement(Document &document) noexcept;

#pragma region SVGFEDropShadowElement

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfedropshadowelement-in1
    KRYS_NODISCARD SVGAnimatedString &In1Animated() noexcept
    {
      return *_in1;
    }

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfedropshadowelement-dx
    KRYS_NODISCARD SVGAnimatedNumber &DxAnimated() noexcept
    {
      return *_dx;
    }

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfedropshadowelement-dy
    KRYS_NODISCARD SVGAnimatedNumber &DyAnimated() noexcept
    {
      return *_dy;
    }

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfedropshadowelement-stddeviationx
    KRYS_NODISCARD SVGAnimatedNumber &StdDeviationXAnimated() noexcept
    {
      return *_stdDeviationX;
    }

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfedropshadowelement-stddeviationy
    KRYS_NODISCARD SVGAnimatedNumber &StdDeviationYAnimated() noexcept
    {
      return *_stdDeviationY;
    }

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfedropshadowelement-setstddeviation
    void SetStdDeviation(float stdDeviationX, float stdDeviationY) noexcept;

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

    KRYS_NODISCARD float StdDeviationX() const noexcept
    {
      return _stdDeviationX->CurrentValue();
    }

    KRYS_NODISCARD float StdDeviationY() const noexcept
    {
      return _stdDeviationY->CurrentValue();
    }

    using PropertyRegistry =
      svg::PropertyOwnerRegistry<SVGFEDropShadowElement, SVGFilterPrimitiveStandardAttributes>;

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

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::SVGFEDropShadowElement)
  KRYS_NODISCARD static bool IsType(const krys::web::SVGElement &target) noexcept
  {
    return target.IsSVGFEDropShadowElement();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END();
