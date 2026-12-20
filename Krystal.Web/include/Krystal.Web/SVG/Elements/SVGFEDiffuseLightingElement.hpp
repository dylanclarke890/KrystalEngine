#pragma once

#include "Krystal.Web/SVG/SVGFilterPrimitiveStandardAttributes.hpp"

namespace krys::web::svg
{
  class LightSourceElement;
}

namespace krys::web
{
  /// @brief The `<feDiffuseLighting>` element: its input's alpha as a bump map, lit by its light source
  /// child.
  /// @see https://drafts.csswg.org/filter-effects-1/#InterfaceSVGFEDiffuseLightingElement
  class SVGFEDiffuseLightingElement final : public SVGFilterPrimitiveStandardAttributes
  {
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(SVGFEDiffuseLightingElement);

  private:
    Ref<SVGAnimatedString> _in1;
    Ref<SVGAnimatedNumber> _surfaceScale;
    Ref<SVGAnimatedNumber> _diffuseConstant;
    Ref<SVGAnimatedNumber> _kernelUnitLengthX;
    Ref<SVGAnimatedNumber> _kernelUnitLengthY;

  public:
    explicit SVGFEDiffuseLightingElement(Document &document) noexcept;

#pragma region SVGFEDiffuseLightingElement

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfediffuselightingelement-in1
    KRYS_NODISCARD SVGAnimatedString &In1Animated() noexcept
    {
      return *_in1;
    }

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfediffuselightingelement-surfacescale
    KRYS_NODISCARD SVGAnimatedNumber &SurfaceScaleAnimated() noexcept
    {
      return *_surfaceScale;
    }

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfediffuselightingelement-diffuseconstant
    KRYS_NODISCARD SVGAnimatedNumber &DiffuseConstantAnimated() noexcept
    {
      return *_diffuseConstant;
    }

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfediffuselightingelement-kernelunitlengthx
    KRYS_NODISCARD SVGAnimatedNumber &KernelUnitLengthXAnimated() noexcept
    {
      return *_kernelUnitLengthX;
    }

    /// @see https://drafts.csswg.org/filter-effects-1/#dom-svgfediffuselightingelement-kernelunitlengthy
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

    KRYS_NODISCARD float DiffuseConstant() const noexcept
    {
      return _diffuseConstant->CurrentValue();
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
      svg::PropertyOwnerRegistry<SVGFEDiffuseLightingElement, SVGFilterPrimitiveStandardAttributes>;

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

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::SVGFEDiffuseLightingElement)
  KRYS_NODISCARD static bool IsType(const krys::web::SVGElement &target) noexcept
  {
    return target.IsSVGFEDiffuseLightingElement();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END();
