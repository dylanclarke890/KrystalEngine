#pragma once

#include "Krystal.Web/SVG/SVGFilterPrimitiveStandardAttributes.hpp"

namespace krys::web::svg
{
  class LightSourceElement;
}

namespace krys::web
{
  /// @brief The `<feSpecularLighting>` element: its input's alpha as a bump map, with its light source
  /// child's specular reflection.
  /// @see https://drafts.csswg.org/filter-effects-1/#InterfaceSVGFESpecularLightingElement
  class SVGFESpecularLightingElement final : public SVGFilterPrimitiveStandardAttributes
  {
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(SVGFESpecularLightingElement);

  private:
    Ref<SVGAnimatedString> _in1;
    Ref<SVGAnimatedNumber> _surfaceScale;
    Ref<SVGAnimatedNumber> _specularConstant;
    Ref<SVGAnimatedNumber> _specularExponent;
    Ref<SVGAnimatedNumber> _kernelUnitLengthX;
    Ref<SVGAnimatedNumber> _kernelUnitLengthY;

  public:
    explicit SVGFESpecularLightingElement(Document &document) noexcept;

#pragma region SVGFESpecularLightingElement

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfespecularlightingelement-in1
    KRYS_NODISCARD SVGAnimatedString &In1Animated() noexcept
    {
      return *_in1;
    }

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfespecularlightingelement-surfacescale
    KRYS_NODISCARD SVGAnimatedNumber &SurfaceScaleAnimated() noexcept
    {
      return *_surfaceScale;
    }

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfespecularlightingelement-specularconstant
    KRYS_NODISCARD SVGAnimatedNumber &SpecularConstantAnimated() noexcept
    {
      return *_specularConstant;
    }

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfespecularlightingelement-specularexponent
    KRYS_NODISCARD SVGAnimatedNumber &SpecularExponentAnimated() noexcept
    {
      return *_specularExponent;
    }

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfespecularlightingelement-kernelunitlengthx
    KRYS_NODISCARD SVGAnimatedNumber &KernelUnitLengthXAnimated() noexcept
    {
      return *_kernelUnitLengthX;
    }

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfespecularlightingelement-kernelunitlengthy
    KRYS_NODISCARD SVGAnimatedNumber &KernelUnitLengthYAnimated() noexcept
    {
      return *_kernelUnitLengthY;
    }

#pragma endregion

    KRYS_NODISCARD DOMString In1() const noexcept
    {
      return _in1->CurrentValue();
    }

    KRYS_NODISCARD float SurfaceScale() const noexcept
    {
      return _surfaceScale->CurrentValue();
    }

    KRYS_NODISCARD float SpecularConstant() const noexcept
    {
      return _specularConstant->CurrentValue();
    }

    KRYS_NODISCARD float SpecularExponent() const noexcept
    {
      return _specularExponent->CurrentValue();
    }

    KRYS_NODISCARD float KernelUnitLengthX() const noexcept
    {
      return _kernelUnitLengthX->CurrentValue();
    }

    KRYS_NODISCARD float KernelUnitLengthY() const noexcept
    {
      return _kernelUnitLengthY->CurrentValue();
    }

    /// @brief Rebuilds the primitive after an attribute of @p light changes, if it's the light source in use.
    void LightElementAttributeChanged(const svg::LightSourceElement &light,
                                      const QualifiedName &attributeName) noexcept;

    using PropertyRegistry =
      svg::PropertyOwnerRegistry<SVGFESpecularLightingElement, SVGFilterPrimitiveStandardAttributes>;

  private:
    void AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                          Maybe<DOMStringView> value) noexcept final;

    void SVGAttributeChanged(const QualifiedName &attributeName) noexcept final;

    KRYS_NODISCARD List<DOMStringAtom> FilterEffectInputsNames() const noexcept final
    {
      return {DOMStringAtom(In1())};
    }

    KRYS_NODISCARD Maybe<FilterPrimitive::Effect>
      CreateFilterPrimitive(const GraphicsContext &destinationContext) const noexcept final;
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::SVGFESpecularLightingElement)
  KRYS_NODISCARD static bool IsType(const krys::web::SVGElement &target) noexcept
  {
    return target.IsSVGFESpecularLightingElement();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END();
